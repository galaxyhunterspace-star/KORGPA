#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>
#include <utility>

namespace {
class LambdaThreadPoolJob final : public juce::ThreadPoolJob {
public:
    explicit LambdaThreadPoolJob(std::function<void()> function)
        : juce::ThreadPoolJob("Tyros Arranger VSTi loader"), task(std::move(function)) {}

    JobStatus runJob() override {
        if (task)
            task();
        return jobHasFinished;
    }

private:
    std::function<void()> task;
};
}

TyrosArrangerProcessor::TyrosArrangerProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    pluginFormatManager.addDefaultFormats();

    for (int i = 0; i < 16; ++i) {
        tracks[i].muted.store(false);
        tracks[i].volume.store((i == 9) ? 0.9f : 0.75f);
        tracks[i].hostedPluginName = "INT";
        tracks[i].recordArmed.store(false);
    }

    loadScanFoldersFromDisk();
    const auto rememberSetting = getRememberSettingFile();
    if (rememberSetting.existsAsFile())
        rememberScannedPlugins.store(rememberSetting.loadFileAsString().trim() != "0");
    loadKnownPluginsFromDisk();
}

TyrosArrangerProcessor::~TyrosArrangerProcessor() {
    // Wait for any in-flight factory call before destroying processor state.
    pluginLoadThread.removeAllJobs(true, -1);
    clearAllHostedPlugins();
}


void TyrosArrangerProcessor::getStateInformation(juce::MemoryBlock& destData) {
    // Studio One calls this when saving the song/state. Store the complete
    // arranger setup and each hosted instrument's own serialized state.
    juce::XmlElement root("UNIVERSAL_ARRANGER_STATE");
    root.setAttribute("version", 1);
    root.setAttribute("tempo", tempoBPM.load());
    root.setAttribute("splitPoint", splitPoint.load());
    root.setAttribute("liveInputTrack", liveInputTrack.load());
    root.setAttribute("autoFill", autoFillIn.load());
    root.setAttribute("dawSync", dawSync.load());
    root.setAttribute("startMode", arrangerStartMode.load());
    root.setAttribute("styleName", loadedStyleName);
    root.setAttribute("stylePath", loadedStylePath);

    {
        const juce::ScopedLock pluginGuard(pluginInstanceLock);
        for (int i = 0; i < 16; ++i) {
            auto* track = root.createNewChildElement("TRACK");
            track->setAttribute("index", i);
            track->setAttribute("volume", tracks[i].volume.load());
            track->setAttribute("muted", tracks[i].muted.load());
            track->setAttribute("solo", tracks[i].solo.load());
            track->setAttribute("octaveTranspose", tracks[i].octaveTranspose.load());
            track->setAttribute("recordArmed", tracks[i].recordArmed.load());
            if (tracks[i].pluginInstance != nullptr) {
                auto* hosted = track->createNewChildElement("HOSTED_PLUGIN");
                hosted->setAttribute("name", tracks[i].hostedPluginName);
                std::unique_ptr<juce::XmlElement> descriptionXml(
                    tracks[i].pluginInstance->getPluginDescription().createXml());
                if (descriptionXml != nullptr)
                    hosted->addChildElement(descriptionXml.release());
                juce::MemoryBlock pluginState;
                tracks[i].pluginInstance->getStateInformation(pluginState);
                hosted->setAttribute("state", pluginState.toBase64Encoding());
            }
        }
    }

    copyXmlToBinary(root, destData);
}

void TyrosArrangerProcessor::setStateInformation(const void* data, int sizeInBytes) {
    if (data == nullptr || sizeInBytes <= 0)
        return;

    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml == nullptr || !xml->hasTagName("UNIVERSAL_ARRANGER_STATE"))
        return;

    tempoBPM.store(juce::jlimit(30.0, 300.0, xml->getDoubleAttribute("tempo", 120.0)));
    splitPoint.store(juce::jlimit(0, 127, xml->getIntAttribute("splitPoint", 60)));
    liveInputTrack.store(juce::jlimit(0, 15, xml->getIntAttribute("liveInputTrack", 0)));
    autoFillIn.store(xml->getBoolAttribute("autoFill", true));
    dawSync.store(xml->getBoolAttribute("dawSync", false));
    arrangerStartMode.store(juce::jlimit(0, 2, xml->getIntAttribute("startMode", 0)));
    loadedStyleName = xml->getStringAttribute("styleName", "Brak (uzyj importu .sty)");
    loadedStylePath = xml->getStringAttribute("stylePath", {});

    // Re-load the style from its original file path when it is still available.
    if (loadedStylePath.isNotEmpty()) {
        const juce::File styleFile(loadedStylePath);
        if (styleFile.existsAsFile())
            styleParser.loadFromFile(styleFile, static_cast<StyleVendor>(preferredVendor.load()));
    }

    for (auto* track : xml->getChildIterator()) {
        if (!track->hasTagName("TRACK"))
            continue;
        const int index = track->getIntAttribute("index", -1);
        if (index < 0 || index >= 16)
            continue;
        tracks[index].volume.store(juce::jlimit(0.0f, 1.0f, (float)track->getDoubleAttribute("volume", 0.75)));
        tracks[index].muted.store(track->getBoolAttribute("muted", false));
        tracks[index].solo.store(track->getBoolAttribute("solo", false));
        const int transpose = track->getIntAttribute("octaveTranspose", 0);
        tracks[index].octaveTranspose.store(transpose <= -12 ? -12 : (transpose >= 12 ? 12 : 0));
        tracks[index].recordArmed.store(track->getBoolAttribute("recordArmed", false));

        auto* hosted = track->getChildByName("HOSTED_PLUGIN");
        auto* descXml = hosted != nullptr ? hosted->getChildByName("PLUGIN" ) : nullptr;
        if (hosted == nullptr || descXml == nullptr)
            continue;

        juce::PluginDescription description;
        if (!description.loadFromXml(*descXml) || !isInstrumentPlugin(description))
            continue;
        const juce::String encodedState = hosted->getStringAttribute("state");
        const juce::String savedName = hosted->getStringAttribute("name", description.name);

        bool expected = false;
        if (!pluginLoading[static_cast<size_t>(index)].compare_exchange_strong(expected, true))
            continue;

        pluginLoadThread.addJob(new LambdaThreadPoolJob(
            [this, index, description, encodedState, savedName]() {
                juce::String error;
                std::unique_ptr<juce::AudioPluginInstance> instance;
                const double sr = currentSampleRate > 1000.0 ? currentSampleRate : 44100.0;
                const int bs = currentBlockSize > 16 ? currentBlockSize : 512;
                try {
                    const juce::ScopedLock formatGuard(pluginLoadLock);
                    instance = pluginFormatManager.createPluginInstance(description, sr, bs, error);
                } catch (...) {
                    error = "Wyjatek podczas odtwarzania stanu instrumentu: " + description.name;
                }
                if (instance != nullptr) {
                    try {
                        instance->prepareToPlay(sr, bs);
                        juce::MemoryBlock pluginState;
                        if (encodedState.isNotEmpty() && pluginState.fromBase64Encoding(encodedState))
                            instance->setStateInformation(pluginState.getData(), (int)pluginState.getSize());
                    } catch (...) {
                        instance->releaseResources();
                        instance.reset();
                    }
                }
                if (instance != nullptr) {
                    std::unique_ptr<juce::AudioPluginInstance> previous;
                    {
                        const juce::ScopedLock pluginGuard(pluginInstanceLock);
                        previous = std::move(tracks[index].pluginInstance);
                        tracks[index].pluginInstance = std::move(instance);
                        tracks[index].hostedPluginName = savedName;
                    }
                    if (previous != nullptr) {
                        previous->releaseResources();
                        previous.reset();
                    }
                } else {
                    lastPluginError = "Nie udalo sie odtworzyc instrumentu " + description.name + ": " + error;
                }
                pluginLoading[static_cast<size_t>(index)].store(false);
            }), true);
    }
}

bool TyrosArrangerProcessor::isInstrumentPlugin(const juce::PluginDescription& desc) {
    // Use JUCE's explicit instrument flag. Category-name heuristics can
    // accidentally classify audio effects (for example, instrument effects)
    // as playable MIDI instruments.
    return desc.isInstrument;
}

void TyrosArrangerProcessor::filterKnownPluginsToInstrumentsOnly() {
    std::vector<juce::PluginDescription> toRemove;
    for (const auto& desc : knownPlugins.getTypes()) {
        if (!isInstrumentPlugin(desc))
            toRemove.push_back(desc);
    }
    for (const auto& desc : toRemove)
        knownPlugins.removeType(desc);
}

juce::File TyrosArrangerProcessor::getScanConfigFile() {
    const juce::File appData = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
    return appData.getChildFile("TyrosArrangerVST").getChildFile("vst_scan_paths.txt");
}

juce::File TyrosArrangerProcessor::getKnownPluginsFile() {
    const juce::File appData = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
    return appData.getChildFile("TyrosArrangerVST").getChildFile("known_vsti.xml");
}

juce::File TyrosArrangerProcessor::getRememberSettingFile() {
    const juce::File appData = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
    return appData.getChildFile("TyrosArrangerVST").getChildFile("remember_vsti.txt");
}

void TyrosArrangerProcessor::saveKnownPluginsToDisk() const {
    if (!rememberScannedPlugins.load())
        return;

    std::unique_ptr<juce::XmlElement> xml;
    {
        const juce::ScopedLock lock(pluginLoadLock);
        xml = knownPlugins.createXml();
    }
    if (xml == nullptr)
        return;

    const auto file = getKnownPluginsFile();
    file.getParentDirectory().createDirectory();
    file.replaceWithText(xml->toString());
}

void TyrosArrangerProcessor::loadKnownPluginsFromDisk() {
    if (!rememberScannedPlugins.load())
        return;

    const auto file = getKnownPluginsFile();
    if (!file.existsAsFile())
        return;

    auto xml = juce::XmlDocument::parse(file);
    if (xml == nullptr)
        return;

    const juce::ScopedLock lock(pluginLoadLock);
    knownPlugins.recreateFromXml(*xml);
    filterKnownPluginsToInstrumentsOnly();
}

void TyrosArrangerProcessor::setRememberScannedPlugins(bool shouldRemember) {
    const bool wasRemembering = rememberScannedPlugins.exchange(shouldRemember);
    const auto settingFile = getRememberSettingFile();
    settingFile.getParentDirectory().createDirectory();
    settingFile.replaceWithText(shouldRemember ? "1" : "0");
    if (shouldRemember && !wasRemembering) {
        // If remembering was disabled across a restart, merge the previous
        // on-disk catalogue back in before saving the current in-memory list.
        const auto file = getKnownPluginsFile();
        if (file.existsAsFile()) {
            auto xml = juce::XmlDocument::parse(file);
            if (xml != nullptr) {
                juce::KnownPluginList previouslySaved;
                previouslySaved.recreateFromXml(*xml);
                const juce::ScopedLock lock(pluginLoadLock);
                for (const auto& desc : previouslySaved.getTypes())
                    if (isInstrumentPlugin(desc))
                        knownPlugins.addType(desc);
            }
        }
        saveKnownPluginsToDisk();
    }
}

void TyrosArrangerProcessor::saveScanFoldersToDisk() const {
    const auto cfgFile = getScanConfigFile();
    cfgFile.getParentDirectory().createDirectory();

    juce::StringArray lines;
    for (const auto& p : vst3ScanFolders)
        lines.add("VST3|" + p);
    for (const auto& p : vst2ScanFolders)
        lines.add("VST2|" + p);

    cfgFile.replaceWithText(lines.joinIntoString("\n"));
}

void TyrosArrangerProcessor::loadScanFoldersFromDisk() {
    const auto cfgFile = getScanConfigFile();
    if (!cfgFile.existsAsFile()) return;

    const juce::ScopedLock loadGuard(pluginLoadLock);
    vst3ScanFolders.clear();
    vst2ScanFolders.clear();

    juce::StringArray lines;
    lines.addLines(cfgFile.loadFileAsString());
    for (const auto& rawLine : lines) {
        const auto line = rawLine.trim();
        if (line.startsWith("VST3|")) {
            const auto path = line.fromFirstOccurrenceOf("VST3|", false, false).trim();
            if (path.isNotEmpty() && !vst3ScanFolders.contains(path, true))
                vst3ScanFolders.add(path);
        } else if (line.startsWith("VST2|")) {
            const auto path = line.fromFirstOccurrenceOf("VST2|", false, false).trim();
            if (path.isNotEmpty() && !vst2ScanFolders.contains(path, true))
                vst2ScanFolders.add(path);
        }
    }
}

void TyrosArrangerProcessor::addVst3ScanFolder(const juce::File& folder) {
    if (!folder.isDirectory()) return;
    {
        const juce::ScopedLock loadGuard(pluginLoadLock);
        const auto fullPath = folder.getFullPathName();
        if (!vst3ScanFolders.contains(fullPath, true))
            vst3ScanFolders.add(fullPath);
    }
    saveScanFoldersToDisk();
}

void TyrosArrangerProcessor::addVst2ScanFolder(const juce::File& folder) {
    if (!folder.isDirectory()) return;
    {
        const juce::ScopedLock loadGuard(pluginLoadLock);
        const auto fullPath = folder.getFullPathName();
        if (!vst2ScanFolders.contains(fullPath, true))
            vst2ScanFolders.add(fullPath);
    }
    saveScanFoldersToDisk();
}

void TyrosArrangerProcessor::removeScanFolder(bool isVst3, int index) {
    {
        const juce::ScopedLock loadGuard(pluginLoadLock);
        auto& arr = isVst3 ? vst3ScanFolders : vst2ScanFolders;
        if (index >= 0 && index < arr.size())
            arr.remove(index);
    }
    saveScanFoldersToDisk();
}

void TyrosArrangerProcessor::releaseResources() {
    // The host may call releaseResources when the transport stops or when a
    // track is armed for recording. Release the plug-in's audio resources,
    // but keep the instrument instance assigned to its arranger lane. Moving
    // the unique_ptr out here destroyed the VSTi, so the next note fell back
    // to the built-in internal sound and the mixer button changed to INT.
    {
        const juce::ScopedLock pluginGuard(pluginInstanceLock);
        for (auto& track : tracks) {
            if (track.pluginInstance != nullptr)
                track.pluginInstance->releaseResources();
            track.pendingMidi.clear();
        }
    }
}

void TyrosArrangerProcessor::clearAllHostedPlugins() {
    for (int i = 0; i < 16; ++i) {
        clearPluginForTrack(i);
    }
}

juce::String TyrosArrangerProcessor::getTyrosTrackLabel(int trackIndex) {
    switch (trackIndex) {
        case 8:  return "RHY1";
        case 9:  return "RHY2";
        case 10: return "BASS";
        case 11: return "CHD1";
        case 12: return "CHD2";
        case 13: return "PAD";
        case 14: return "PHR1";
        case 15: return "PHR2";
        default: return "T" + juce::String(trackIndex + 1);
    }
}

void TyrosArrangerProcessor::scanDefaultVst3Plugins() {
    // Do not run two scans at once. The scan is deliberately limited to VST3.
    // VST2 discovery in JUCE requires loading each DLL to query its category;
    // that can execute arbitrary third-party code inside the DAW process and
    // is a common cause of hosts hanging during scans.
    if (isScanningPlugins.exchange(true))
        return;

    lastPluginError.clear();
    juce::KnownPluginList discoveredInstruments;
    int inspectedModules = 0;
    int acceptedInstruments = 0;
    int rejectedEffects = 0;
    int failedModules = 0;

    try {
        juce::FileSearchPath searchPaths;
        if (auto* vst3Format = [&]() -> juce::AudioPluginFormat* {
                for (int i = 0; i < pluginFormatManager.getNumFormats(); ++i) {
                    auto* format = pluginFormatManager.getFormat(i);
                    if (format != nullptr && format->getName().containsIgnoreCase("VST3"))
                        return format;
                }
                return nullptr;
            }()) {
            searchPaths = vst3Format->getDefaultLocationsToSearch();

#if JUCE_WINDOWS
            juce::File commonVst3("C:\\Program Files\\Common Files\\VST3");
            if (commonVst3.isDirectory())
                searchPaths.addIfNotAlreadyThere(commonVst3);

            // Do not crawl Studio One's entire AppData tree looking for paths.
            // Those settings/log files can contain stale or unrelated folders.
            // Use only JUCE defaults and folders explicitly selected by the user.
#endif

            // Only user-configured VST3 folders are considered. VST2 DLL paths
            // are intentionally not passed to any scanner.
            {
                const juce::ScopedLock pathLock(pluginLoadLock);
                for (const auto& path : vst3ScanFolders) {
                    juce::File folder(path);
                    if (folder.isDirectory())
                        searchPaths.addIfNotAlreadyThere(folder);
                }
            }

            // JUCE enumerates VST3 candidates. Only modules with standard
            // moduleinfo.json metadata declaring an instrument are queried.
            const auto candidates = vst3Format->searchPathsForPlugins(searchPaths, true, false);
            for (const auto& candidate : candidates) {
                ++inspectedModules;
                try {
                    // VST3 bundles normally provide moduleinfo.json with class
                    // categories. Pure effect bundles are rejected from this
                    // lightweight text metadata before JUCE queries the module.
                    juce::File moduleFile(candidate);
                    // Read only the standard VST3 bundle metadata locations.
                    // Avoid recursive searches inside arbitrary plugin folders.
                    juce::File moduleInfo;
                    const auto checkMetadata = [&moduleInfo](const juce::File& bundle) {
                        if (moduleInfo.existsAsFile()) return;
                        const auto possible = bundle.getChildFile("Contents")
                            .getChildFile("Resources").getChildFile("moduleinfo.json");
                        if (possible.existsAsFile()) moduleInfo = possible;
                    };
                    checkMetadata(moduleFile);
                    auto ancestor = moduleFile.getParentDirectory();
                    for (int depth = 0; depth < 3; ++depth) {
                        checkMetadata(ancestor);
                        ancestor = ancestor.getParentDirectory();
                    }

                    // If metadata is absent, skip this module instead of loading
                    // an unclassified third-party binary inside the host process.
                    if (!moduleInfo.existsAsFile()) {
                        ++failedModules;
                        continue;
                    }

                    const auto metadata = moduleInfo.loadFileAsString();
                    if (metadata.isEmpty() || !metadata.containsIgnoreCase("Instrument")) {
                        ++rejectedEffects;
                        continue;
                    }

                    juce::OwnedArray<juce::PluginDescription> descriptions;
                    {
                        const juce::ScopedLock formatLock(pluginLoadLock);
                        vst3Format->findAllTypesForFile(descriptions, candidate);
                    }

                    for (const auto* description : descriptions) {
                        if (description == nullptr)
                            continue;
                        if (description->isInstrument) {
                            discoveredInstruments.addType(*description);
                            ++acceptedInstruments;
                        } else {
                            ++rejectedEffects;
                        }
                    }
                } catch (...) {
                    ++failedModules;
                }
            }
        } else {
            lastPluginError = "Nie znaleziono formatu VST3 w JUCE.";
        }
    } catch (...) {
        lastPluginError = "Skanowanie VST3 przerwane przez blad formatu lub pliku.";
    }

    // Publish the completed list in one short critical section. The audio
    // processing thread is not held behind a directory scan.
    {
        // Merge discoveries into the existing catalogue. Loading one VSTi or
        // running another scan must never wipe instruments remembered earlier.
        const juce::ScopedLock publishLock(pluginLoadLock);
        for (const auto& description : discoveredInstruments.getTypes())
            knownPlugins.addType(description);
        filterKnownPluginsToInstrumentsOnly();
    }
    saveKnownPluginsToDisk();

    if (lastPluginError.isEmpty() || failedModules > 0) {
        lastPluginError = "Tryb bezpieczny: tylko VST3. Moduly sprawdzone: "
            + juce::String(inspectedModules) + ", instrumenty: "
            + juce::String(acceptedInstruments) + ", efekty pominięte: "
            + juce::String(rejectedEffects) + ", bledne moduly: "
            + juce::String(failedModules)
            + ". VST2 DLL sa celowo pomijane. Foldery VST2 nie sa przeszukiwane.";
    }

    isScanningPlugins.store(false);
}

bool TyrosArrangerProcessor::loadPluginForTrack(int trackIndex, const juce::PluginDescription& desc,
                                                   std::function<void(bool, juce::String)> completion) {
    if (trackIndex < 0 || trackIndex >= 16) return false;
    if (!isInstrumentPlugin(desc)) {
        lastPluginError = "Dozwolone sa wylacznie instrumenty VST3 / VSTi: " + desc.name;
        return false;
    }

    bool expected = false;
    if (!pluginLoading[static_cast<size_t>(trackIndex)].compare_exchange_strong(expected, true)) {
        lastPluginError = "Instrument na tej sciezce jest juz w trakcie ladowania.";
        return false;
    }

    const auto description = desc;
    pluginLoadThread.addJob(new LambdaThreadPoolJob([this, trackIndex, description, completion = std::move(completion)]() mutable {
        juce::String errorMessage;
        std::unique_ptr<juce::AudioPluginInstance> instance;
        const double sr = (currentSampleRate > 1000.0) ? currentSampleRate : 44100.0;
        const int bs = (currentBlockSize > 16) ? currentBlockSize : 512;

        try {
            // Plugin factories may block for several seconds; never run them on the UI thread.
            const juce::ScopedLock formatGuard(pluginLoadLock);
            instance = pluginFormatManager.createPluginInstance(description, sr, bs, errorMessage);
        } catch (...) {
            errorMessage = "Wyjatek podczas tworzenia instancji: " + description.name;
        }

        if (instance != nullptr) {
            try {
                // Keep the instrument's declared bus layout. Forcing 0-in/2-out
                // breaks some VST3 instruments (mono outs, aux buses, or custom layouts).
                // The processing path below adapts its buffer to the actual bus counts.
                instance->prepareToPlay(sr, bs);
            } catch (...) {
                errorMessage = "Blad inicjalizacji instrumentu: " + description.name;
                instance.reset();
            }
        } else if (errorMessage.isEmpty()) {
            errorMessage = "Nie udalo sie utworzyc instancji: " + description.name;
        }

        std::unique_ptr<juce::AudioPluginInstance> previous;
        const bool succeeded = (instance != nullptr);
        if (succeeded) {
            // The audio callback uses pluginInstanceLock while processing each instance,
            // so the swap cannot destroy a plugin during processBlock.
            const juce::ScopedLock pluginGuard(pluginInstanceLock);
            previous = std::move(tracks[trackIndex].pluginInstance);
            tracks[trackIndex].pluginInstance = std::move(instance);
            tracks[trackIndex].hostedPluginName = description.name;
        }

        if (previous != nullptr) {
            previous->releaseResources();
            previous.reset();
        }

        pluginLoading[static_cast<size_t>(trackIndex)].store(false);
        if (completion) {
            juce::MessageManager::callAsync([completion = std::move(completion), succeeded, errorMessage]() mutable {
                completion(succeeded, errorMessage);
            });
        }
    }), true);

    return true; // Request accepted; completion is reported asynchronously.
}

bool TyrosArrangerProcessor::isPluginLoadingForTrack(int trackIndex) const {
    return trackIndex >= 0 && trackIndex < 16
        && pluginLoading[static_cast<size_t>(trackIndex)].load();
}

void TyrosArrangerProcessor::clearPluginForTrack(int trackIndex) {
    if (trackIndex < 0 || trackIndex >= 16) return;

    std::unique_ptr<juce::AudioPluginInstance> previous;
    {
        const juce::ScopedLock pluginGuard(pluginInstanceLock);
        previous = std::move(tracks[trackIndex].pluginInstance);
        tracks[trackIndex].hostedPluginName = "INT";
    }
    {
        const juce::ScopedLock sl(stateLock);
        tracks[trackIndex].pendingMidi.clear();
    }

    if (previous != nullptr) {
        previous->releaseResources();
        previous.reset();
    }
}


bool TyrosArrangerProcessor::exportRecordedMidi(int trackIndex, const juce::File& destination) {
    if (trackIndex < 0 || trackIndex >= 16 || !destination.getParentDirectory().isDirectory())
        return false;

    juce::MidiMessageSequence sequence;
    {
        const juce::ScopedLock sl(stateLock);
        sequence = tracks[trackIndex].recordedMidi;
    }
    if (sequence.getNumEvents() == 0) return false;

    constexpr int ticksPerQuarter = 960;
    constexpr double tempoBpmForExport = 120.0;
    for (int i = 0; i < sequence.getNumEvents(); ++i) {
        auto* event = sequence.getEventPointer(i);
        if (event != nullptr)
            event->message.setTimeStamp(event->message.getTimeStamp() * tempoBpmForExport / 60.0 * ticksPerQuarter);
    }
    sequence.updateMatchedPairs();
    juce::MidiFile midiFile;
    midiFile.setTicksPerQuarterNote(ticksPerQuarter);
    midiFile.addTrack(sequence);
    juce::FileOutputStream stream(destination);
    if (!stream.openedOk()) return false;
    return midiFile.writeTo(stream);
}

void TyrosArrangerProcessor::clearRecordedMidi(int trackIndex) {
    if (trackIndex < 0 || trackIndex >= 16) return;
    const juce::ScopedLock sl(stateLock);
    tracks[trackIndex].recordedMidi.clear();
    tracks[trackIndex].recordedMidiOriginSeconds = -1.0;
}

void TyrosArrangerProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    currentSampleRate = sampleRate;
    currentBlockSize = samplesPerBlock;
    recordingTimeSeconds = 0.0;

    const juce::ScopedLock pluginGuard(pluginInstanceLock);
    for (auto& tr : tracks) {
        if (tr.pluginInstance != nullptr) {
            // Do not overwrite a hosted instrument's own bus configuration here.
            // Re-prepare it with the new host rate/block size while preserving layout.
            tr.pluginInstance->prepareToPlay(sampleRate, samplesPerBlock);
        }
    }
}

void TyrosArrangerProcessor::setPlaying(bool play) {
    isPlaying.store(play);
    if (play) {
        currentBeat = 0.0;
    } else {
        const juce::ScopedLock sl(stateLock);
        for (auto& v : voices) v.active = false;
        for (auto& tr : tracks) tr.pendingMidi.clear();
    }
}

void TyrosArrangerProcessor::requestSection(SectionType next) {
    const juce::ScopedLock sl(stateLock);
    bool isMainSwitch =
        (currentSection == SectionType::MainA || currentSection == SectionType::MainB ||
         currentSection == SectionType::MainC || currentSection == SectionType::MainD) &&
        (next == SectionType::MainA || next == SectionType::MainB ||
         next == SectionType::MainC || next == SectionType::MainD) &&
        (next != currentSection);

    if (autoFillIn.load() && isMainSwitch) {
        SectionType fill = SectionType::FillA;
        if (next == SectionType::MainB) fill = SectionType::FillB;
        if (next == SectionType::MainC) fill = SectionType::FillC;
        if (next == SectionType::MainD) fill = SectionType::FillD;
        pendingSection = fill;
        postFillSection = next;
        playingFillBeforeNext = true;
    } else {
        pendingSection = next;
        playingFillBeforeNext = false;
    }
    sectionChangePending = true;
}

void TyrosArrangerProcessor::handleVirtualKeyNote(int midiNote, bool isDown) {
    // The on-screen keyboard spans both hands. Notes at/above the split point
    // are live right-hand performance notes, never arranger start/stop triggers.
    if (midiNote >= splitPoint.load()) {
        const auto message = isDown
            ? juce::MidiMessage::noteOn(1, midiNote, 0.8f)
            : juce::MidiMessage::noteOff(1, midiNote);
        const juce::ScopedLock midiLock(virtualMidiLock);
        virtualMidiInput.addEvent(message, 0);
        return;
    }

    bool shouldStart = false;
    bool shouldStop = false;
    {
        const juce::ScopedLock sl(stateLock);
        const bool wasEmpty = heldLeftHandNotes.empty();
        if (isDown)
            heldLeftHandNotes.insert(midiNote);
        else
            heldLeftHandNotes.erase(midiNote);

        const bool isEmpty = heldLeftHandNotes.empty();
        const int mode = arrangerStartMode.load();

        // Mode 1: momentary playback, started by the first left-hand key and
        // stopped only after the final held left-hand key is released.
        if (mode == 1) {
            shouldStart = isDown && wasEmpty && !isPlaying.load();
            shouldStop = !isDown && isEmpty && !wasEmpty && isPlaying.load();
        }
        // Mode 2: latch playback on the first key press; releases do not stop it.
        else if (mode == 2) {
            shouldStart = isDown && wasEmpty && !isPlaying.load();
        }

        if (!isEmpty) {
            // Update the arranger harmony from the currently held left-hand keys.
            // A single key is interpreted as its major chord by ChordDetector.
            currentChord = chordDetector.detect(heldLeftHandNotes, static_cast<ChordRecognitionMode>(chordMode.load()));
        } else if (mode != 2) {
            // HOLD TO PLAY and button mode clear the live chord when the left hand
            // is released. PLAY UNTIL STOP (mode 2) deliberately keeps the last
            // detected chord latched, so the accompaniment does not fall back to
            // the untransposed/default C harmony after Note Off.
            currentChord = DetectedChord{};
        }
    }

    // Call outside stateLock because setPlaying(false) also acquires that lock.
    if (shouldStart) setPlaying(true);
    else if (shouldStop) setPlaying(false);
}

int TyrosArrangerProcessor::transposeNoteSTT(int note, int channel) const {
    if (channel == 10) return note;
    if (!currentChord.valid) return note;

    int semitones = ((channel == 11) ? currentChord.bass : currentChord.root) + masterTranspose.load();
    int transposed = note + semitones;
    while (transposed > 108) transposed -= 12;
    while (transposed < 24)  transposed += 12;
    return transposed;
}

void TyrosArrangerProcessor::advanceSectionAtBarBoundary() {
    if (sectionChangePending) {
        currentSection = pendingSection;
        sectionChangePending = false;
    } else if (playingFillBeforeNext) {
        currentSection = postFillSection;
        playingFillBeforeNext = false;
    } else if (currentSection == SectionType::Intro1 || currentSection == SectionType::Intro2) {
        currentSection = SectionType::MainA;
    } else if (currentSection == SectionType::Outro1 || currentSection == SectionType::Outro2) {
        setPlaying(false);
    }
}

void TyrosArrangerProcessor::triggerInternalVoice(int trackIndex, int channel, int note, float velocity, bool noteOn) {
    trackIndex = juce::jlimit(0, 15, trackIndex);
    if (!noteOn) {
        for (auto& v : voices) {
            if (v.active && v.trackIndex == trackIndex && v.channel == channel && v.note == note)
                v.active = false;
        }
        return;
    }
    for (auto& v : voices) {
        if (!v.active) {
            v.active = true;
            v.channel = channel;
            v.trackIndex = trackIndex;
            v.note = note;
            v.phase = 0.0;
            v.velocity = velocity;
            v.env = 1.0f;
            break;
        }
    }
}

void TyrosArrangerProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
    buffer.clear();
    juce::MidiBuffer outMidi;

    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0) return;

    const double bpm = juce::jlimit(40.0, 240.0, tempoBPM.load());
    const int split = splitPoint.load();
    const int liveTrack = juce::jlimit(0, 15, liveInputTrack.load());
    const double blockDurationSeconds = numSamples / juce::jmax(1.0, currentSampleRate);

    // Merge notes generated by the on-screen keyboard into this audio block.
    juce::MidiBuffer virtualEvents;
    {
        const juce::ScopedLock midiLock(virtualMidiLock);
        virtualEvents.swapWith(virtualMidiInput);
    }
    for (const auto event : virtualEvents)
        midiMessages.addEvent(event.getMessage(), 0);

    for (const auto metadata : midiMessages) {
        auto msg = metadata.getMessage();

        if (dawSync.load()) {
            if (msg.isMidiStart() || msg.isMidiContinue()) {
                setPlaying(true);
            } else if (msg.isMidiStop()) {
                setPlaying(false);
            } else if (msg.isMidiClock()) {
                clockTickCounter++;
            }
        }

        if (msg.isNoteOnOrOff() && msg.getNoteNumber() < split) {
            // Notes below the split point control the arranger's left-hand chord area.
            handleVirtualKeyNote(msg.getNoteNumber(), msg.isNoteOn());
        } else if (msg.isNoteOnOrOff()) {
            // Right hand: always monitor the selected track while playing, regardless
            // of Record Arm. Recording is an additional operation, not a substitute
            // for live monitoring.
            auto& targetTrack = tracks[liveTrack];

            if (targetTrack.recordArmed.load()) {
                const double eventTime = recordingTimeSeconds
                    + metadata.samplePosition / juce::jmax(1.0, currentSampleRate);
                const juce::ScopedLock recordLock(stateLock);
                if (targetTrack.recordedMidiOriginSeconds < 0.0)
                    targetTrack.recordedMidiOriginSeconds = eventTime;

                auto recordedMessage = msg;
                recordedMessage.setTimeStamp(0.0);
                targetTrack.recordedMidi.addEvent(
                    recordedMessage, eventTime - targetTrack.recordedMidiOriginSeconds);
            }

            if (!targetTrack.muted.load()) {
                bool routedToHostedInstrument = false;
                {
                    const juce::ScopedLock pluginGuard(pluginInstanceLock);
                    if (targetTrack.pluginInstance != nullptr) {
                        // Each arranger lane owns one instrument instance. Many single-part
                        // VSTi presets listen on MIDI channel 1 only, so normalize the lane's
                        // incoming notes for the hosted instance. The DAW output below keeps
                        // the original incoming MIDI channel unchanged.
                        auto instrumentMessage = msg;
                        instrumentMessage.setChannel(1);
                        targetTrack.pendingMidi.addEvent(instrumentMessage, metadata.samplePosition);
                        routedToHostedInstrument = true;
                    }
                }

                // When no hosted VST is assigned, use the built-in voice generator.
                // This path is deliberately independent of Record Arm.
                if (!routedToHostedInstrument) {
                    triggerInternalVoice(liveTrack, msg.getChannel(), msg.getNoteNumber(),
                        msg.isNoteOn() ? msg.getFloatVelocity() : 0.0f,
                        msg.isNoteOn());
                }
            }

            // Also expose live right-hand notes at the plug-in MIDI output so the
            // DAW can route them to a separate instrument track.
            outMidi.addEvent(msg, metadata.samplePosition);
        }
    }

    recordingTimeSeconds += blockDurationSeconds;
    const juce::ScopedLock sl(stateLock);

    if (isPlaying.load()) {
        double beatsPerBlock = (bpm / 60.0) * (numSamples / currentSampleRate);
        double nextBeat = currentBeat + beatsPerBlock;

        auto it = styParser.sections.find(currentSection);
        if (it == styParser.sections.end() && !styParser.sections.empty()) {
            it = styParser.sections.find(SectionType::MainA);
            if (it == styParser.sections.end()) it = styParser.sections.begin();
        }

        if (it != styParser.sections.end()) {
            const auto& sec = it->second;
            double secLen = std::max(4.0, sec.lengthInBeats);
            double prevMod = std::fmod(currentBeat, secLen);
            double nextMod = std::fmod(nextBeat, secLen);

            for (const auto& ev : sec.events) {
                bool wrapped = (nextMod < prevMod);
                bool hit = (!wrapped && ev.beatOffset >= prevMod && ev.beatOffset < nextMod) ||
                           (wrapped && (ev.beatOffset >= prevMod || ev.beatOffset < nextMod));

                if (hit) {
                    int ch = ev.message.getChannel();
                    if (ch >= 1 && ch <= 16) {
                        int idx = ch - 1;
                        auto& tr = tracks[idx];
                        if (!tr.muted.load()) {
                            int outNote = 0;
                            if (ev.message.isNoteOnOrOff()) {
                                outNote = transposeNoteSTT(ev.message.getNoteNumber(), ch);
                                // Apply the mixer strip's octave shift after chord/root
                                // transposition. Keep both Yamaha rhythm parts' drum-note
                                // maps intact (RHY1/RHY2 are track indices 8 and 9).
                                if (idx != 8 && idx != 9)
                                    outNote = juce::jlimit(0, 127,
                                        outNote + tr.octaveTranspose.load());
                            }

                            int samplePos = juce::jlimit(0, std::max(0, numSamples - 1),
                                static_cast<int>(((ev.beatOffset - prevMod) / std::max(1e-6, beatsPerBlock)) * numSamples));

                            const juce::ScopedLock pluginGuard(pluginInstanceLock);
                            // Style voice selection is deliberately ignored. The user
                            // chooses every track's instrument manually; do not forward
                            // Program Change or Bank Select (CC 0/32) to its VSTi or DAW.
                            const bool isBankSelect = ev.message.isController()
                                && (ev.message.getControllerNumber() == 0
                                    || ev.message.getControllerNumber() == 32);
                            const bool isVoiceSelection = ev.message.isProgramChange() || isBankSelect;

                            if (!isVoiceSelection) {
                                if (tr.pluginInstance != nullptr) {
                                    if (ev.message.isNoteOn()) {
                                        const float vel = juce::jlimit(0.01f, 1.0f, ev.message.getFloatVelocity());
                                        tr.pendingMidi.addEvent(juce::MidiMessage::noteOn(1, outNote, vel), samplePos);
                                    } else if (ev.message.isNoteOff()) {
                                        tr.pendingMidi.addEvent(juce::MidiMessage::noteOff(1, outNote), samplePos);
                                    } else if (ev.message.isController() || ev.message.isPitchWheel()
                                               || ev.message.isAftertouch() || ev.message.isChannelPressure()) {
                                        auto instrumentMessage = ev.message;
                                        instrumentMessage.setChannel(1);
                                        tr.pendingMidi.addEvent(instrumentMessage, samplePos);
                                    }
                                } else {
                                    if (ev.message.isNoteOn())
                                        triggerInternalVoice(idx, ch, outNote, ev.message.getFloatVelocity(), true);
                                    else if (ev.message.isNoteOff())
                                        triggerInternalVoice(idx, ch, outNote, 0.0f, false);
                                }

                                // Pass ordinary performance controllers to the DAW,
                                // but never send style voice-selection messages.
                                if (ev.message.isController() && !isBankSelect)
                                    outMidi.addEvent(ev.message, samplePos);
                            }
                        }
                    }
                }
            }

            if (static_cast<int>(nextBeat / 4.0) > static_cast<int>(currentBeat / 4.0)) {
                advanceSectionAtBarBoundary();
            }
        }
        currentBeat = nextBeat;
    }

    // Render the built-in synth into one mono lane per track so SOLO/MUTE and
    // individual meters work for internal sounds as well as hosted VST instruments.
    juce::AudioBuffer<float> internalTrackAudio(16, numSamples);
    internalTrackAudio.clear();
    for (int s = 0; s < numSamples; ++s) {
        for (auto& v : voices) {
            if (!v.active) continue;
            const double freq = (v.channel == 10)
                ? 110.0 * v.env + 45.0
                : juce::MidiMessage::getMidiNoteInHertz(v.note);
            v.phase += freq / currentSampleRate;
            if (v.phase >= 1.0) v.phase -= 1.0;

            const float osc = (v.channel == 10)
                ? static_cast<float>(std::sin(v.phase * juce::MathConstants<double>::twoPi)) * 0.8f
                : static_cast<float>(v.phase * 2.0 - 1.0) * 0.3f;
            internalTrackAudio.addSample(juce::jlimit(0, 15, v.trackIndex), s,
                                         osc * v.velocity * v.env * 0.25f);
            v.env *= (v.channel == 10) ? 0.9985f : 0.9997f;
            if (v.env < 0.001f) v.active = false;
        }
    }

    bool anySolo = false;
    for (const auto& tr : tracks)
        anySolo = anySolo || tr.solo.load();

    juce::AudioBuffer<float> trackAudio(2, numSamples);
    for (int i = 0; i < 16; ++i) {
        auto& tr = tracks[i];
        const bool audible = !tr.muted.load() && (!anySolo || tr.solo.load());
        const float gain = tr.volume.load();
        float peak = 0.0f;

        // Built-in synth lane: meter it independently, then mix only when audible.
        const float* internal = internalTrackAudio.getReadPointer(i);
        for (int s = 0; s < numSamples; ++s)
            peak = juce::jmax(peak, std::abs(internal[s] * gain));
        if (audible) {
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                buffer.addFrom(ch, 0, internalTrackAudio, i, 0, numSamples, gain);
        }

        const juce::ScopedLock pluginUseGuard(pluginInstanceLock);
        if (tr.pluginInstance != nullptr) {
            trackAudio.clear();
            juce::MidiBuffer midiForBlock;
            midiForBlock.swapWith(tr.pendingMidi);

            const int instIns = juce::jmax(0, tr.pluginInstance->getTotalNumInputChannels());
            const int instOuts = juce::jmax(0, tr.pluginInstance->getTotalNumOutputChannels());
            if (instOuts > 0) {
                // JUCE processors receive a buffer containing input channels followed
                // by output channels. Build exactly that layout instead of assuming stereo.
                juce::AudioBuffer<float> pluginBuffer(juce::jmax(1, instIns + instOuts), numSamples);
                pluginBuffer.clear();
                try {
                    tr.pluginInstance->processBlock(pluginBuffer, midiForBlock);
                } catch (...) {
                    // Keep the host alive if a third-party plug-in throws from processBlock.
                    pluginBuffer.clear();
                }

                const int outputStart = instIns;
                const int hostChannels = buffer.getNumChannels();
                for (int s = 0; s < numSamples; ++s) {
                    float samplePeak = 0.0f;
                    for (int ch = 0; ch < instOuts; ++ch)
                        samplePeak = juce::jmax(samplePeak, std::abs(pluginBuffer.getSample(outputStart + ch, s) * gain));
                    peak = juce::jmax(peak, samplePeak);
                }

                if (audible && hostChannels > 0) {
                    for (int ch = 0; ch < hostChannels; ++ch) {
                        const int sourceChannel = outputStart + juce::jmin(ch, instOuts - 1);
                        buffer.addFrom(ch, 0, pluginBuffer, sourceChannel, 0, numSamples, gain);
                    }
                }
            }
        } else {
            tr.pendingMidi.clear();
        }

        // Fast attack / gentle release keeps short notes visible without a stale meter.
        const float previous = tr.outputLevel.load();
        const float released = previous * 0.82f;
        tr.outputLevel.store(juce::jmax(peak, released));
    }

    buffer.applyGain(juce::jlimit(0.0f, 1.5f, masterVolume.load()));
    midiMessages.swapWith(outMidi);
}

juce::AudioProcessorEditor* TyrosArrangerProcessor::createEditor() {
    return new TyrosArrangerEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new TyrosArrangerProcessor();
}
