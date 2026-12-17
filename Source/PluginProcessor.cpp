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

bool TyrosArrangerProcessor::isVst2HostingAvailable() {
#if JUCE_PLUGINHOST_VST
    return true;
#else
    return false;
#endif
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

namespace {
juce::File getVst2ScanInProgressFile() {
    const auto appData = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
    return appData.getChildFile("TyrosArrangerVST").getChildFile("vst2_scan_in_progress.txt");
}

juce::File getVst2ScanBlacklistFile() {
    const auto appData = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);
    return appData.getChildFile("TyrosArrangerVST").getChildFile("vst2_scan_blacklist.txt");
}

juce::StringArray loadVst2ScanBlacklist() {
    juce::StringArray result;
    const auto blacklistFile = getVst2ScanBlacklistFile();
    if (blacklistFile.existsAsFile())
        result.addLines(blacklistFile.loadFileAsString());

    // If a previous process ended while a VST2 module was being queried, mark
    // that module as interrupted and skip it on future scans. This cannot stop
    // a first-time crash in the DAW process, but prevents endless crash loops.
    const auto inProgressFile = getVst2ScanInProgressFile();
    if (inProgressFile.existsAsFile()) {
        const auto interrupted = inProgressFile.loadFileAsString().trim();
        if (interrupted.isNotEmpty() && !result.contains(interrupted, true)) {
            result.add(interrupted);
            blacklistFile.getParentDirectory().createDirectory();
            blacklistFile.replaceWithText(result.joinIntoString("\n"));
        }
        inProgressFile.deleteFile();
    }
    return result;
}

void saveVst2ScanBlacklist(const juce::StringArray& paths) {
    const auto blacklistFile = getVst2ScanBlacklistFile();
    blacklistFile.getParentDirectory().createDirectory();
    blacklistFile.replaceWithText(paths.joinIntoString("\n"));
}

juce::AudioPluginFormat* findPluginFormat(juce::AudioPluginFormatManager& manager,
                                          const juce::String& formatName,
                                          bool excludeVst3 = false) {
    for (int i = 0; i < manager.getNumFormats(); ++i) {
        auto* format = manager.getFormat(i);
        if (format == nullptr)
            continue;
        const auto name = format->getName();
        if (name.containsIgnoreCase(formatName)
            && (!excludeVst3 || !name.containsIgnoreCase("VST3")))
            return format;
    }
    return nullptr;
}
}

void TyrosArrangerProcessor::clearVst2ScanBlacklist() {
    getVst2ScanBlacklistFile().deleteFile();
    getVst2ScanInProgressFile().deleteFile();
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
    for (int i = 0; i < 16; ++i) {
        std::unique_ptr<juce::AudioPluginInstance> toRelease;
        {
            const juce::ScopedLock pluginGuard(pluginInstanceLock);
            toRelease = std::move(tracks[i].pluginInstance);
        }
        {
            const juce::ScopedLock sl(stateLock);
            tracks[i].pendingMidi.clear();
        }
        if (toRelease != nullptr) {
            toRelease->releaseResources();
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

void TyrosArrangerProcessor::scanPlugins() {
    // One scan at a time. VST3 is pre-filtered using bundle metadata. VST2
    // modules must be loaded to discover their category, so they are scanned
    // only when the build has been explicitly configured with the legacy SDK.
    if (isScanningPlugins.exchange(true))
        return;

    lastPluginError.clear();
    juce::KnownPluginList discoveredInstruments;
    int inspectedVst3 = 0;
    int inspectedVst2 = 0;
    int acceptedVst3 = 0;
    int acceptedVst2 = 0;
    int rejectedEffects = 0;
    int failedModules = 0;
    juce::StringArray vst2Blacklist;

    try {
        // ------------------------------ VST3 ------------------------------
        if (auto* vst3Format = findPluginFormat(pluginFormatManager, "VST3")) {
            auto searchPaths = vst3Format->getDefaultLocationsToSearch();

#if JUCE_WINDOWS
            juce::File commonVst3("C:\\Program Files\\Common Files\\VST3");
            if (commonVst3.isDirectory())
                searchPaths.addIfNotAlreadyThere(commonVst3);
#endif
            {
                const juce::ScopedLock pathLock(pluginLoadLock);
                for (const auto& path : vst3ScanFolders) {
                    const juce::File folder(path);
                    if (folder.isDirectory())
                        searchPaths.addIfNotAlreadyThere(folder);
                }
            }

            const auto candidates = vst3Format->searchPathsForPlugins(searchPaths, true, false);
            for (const auto& candidate : candidates) {
                ++inspectedVst3;
                try {
                    const juce::File moduleFile(candidate);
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
                        if (description == nullptr) continue;
                        if (description->isInstrument) {
                            discoveredInstruments.addType(*description);
                            ++acceptedVst3;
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

        // ------------------------------ VST2 ------------------------------
#if JUCE_PLUGINHOST_VST
        if (auto* vst2Format = findPluginFormat(pluginFormatManager, "VST", true)) {
            auto searchPaths = vst2Format->getDefaultLocationsToSearch();
#if JUCE_WINDOWS
            juce::StringArray commonVst2Paths;
            commonVst2Paths.add("C:\\Program Files\\VstPlugins");
            commonVst2Paths.add("C:\\Program Files\\Steinberg\\VstPlugins");
            commonVst2Paths.add("C:\\Program Files\\Common Files\\VST2");
            commonVst2Paths.add("C:\\Program Files (x86)\\VstPlugins");
            commonVst2Paths.add("C:\\Program Files (x86)\\Steinberg\\VstPlugins");
            for (const auto& path : commonVst2Paths) {
                const juce::File folder(path);
                if (folder.isDirectory())
                    searchPaths.addIfNotAlreadyThere(folder);
            }
#endif
            {
                const juce::ScopedLock pathLock(pluginLoadLock);
                for (const auto& path : vst2ScanFolders) {
                    const juce::File folder(path);
                    if (folder.isDirectory())
                        searchPaths.addIfNotAlreadyThere(folder);
                }
            }

            vst2Blacklist = loadVst2ScanBlacklist();
            const auto candidates = vst2Format->searchPathsForPlugins(searchPaths, true, false);
            for (const auto& candidate : candidates) {
                const juce::File dll(candidate);
                if (!dll.existsAsFile() || !dll.hasFileExtension("dll"))
                    continue;

                const auto fullPath = dll.getFullPathName();
                if (vst2Blacklist.contains(fullPath, true)) {
                    ++failedModules;
                    continue;
                }

                ++inspectedVst2;
                // The in-progress marker survives a hard crash (e.g. an access
                // violation inside a third-party DLL). On the next launch the
                // file is added to the blacklist above and is not retried.
                const auto progressFile = getVst2ScanInProgressFile();
                progressFile.getParentDirectory().createDirectory();
                progressFile.replaceWithText(fullPath);

                try {
                    juce::OwnedArray<juce::PluginDescription> descriptions;
                    {
                        const juce::ScopedLock formatLock(pluginLoadLock);
                        vst2Format->findAllTypesForFile(descriptions, fullPath);
                    }

                    for (const auto* description : descriptions) {
                        if (description == nullptr) continue;
                        if (description->isInstrument) {
                            discoveredInstruments.addType(*description);
                            ++acceptedVst2;
                        } else {
                            ++rejectedEffects;
                        }
                    }
                    progressFile.deleteFile();
                } catch (...) {
                    ++failedModules;
                    if (!vst2Blacklist.contains(fullPath, true))
                        vst2Blacklist.add(fullPath);
                    saveVst2ScanBlacklist(vst2Blacklist);
                    progressFile.deleteFile();
                }
            }
        } else {
            lastPluginError = "Hosting VST2 jest wlaczony w kompilacji, ale format VST2 nie zostal zarejestrowany.";
        }
#else
        // VST2 folders remain stored, so configuring a later build with the
        // legacy SDK does not require the user to enter them again.
        lastPluginError = "Ta kompilacja obsluguje VST3. Aby aktywowac VST2 DLL, zbuduj projekt z VST2 SDK.";
#endif
    } catch (...) {
        lastPluginError = "Skanowanie instrumentow przerwane przez blad formatu lub pliku.";
    }

    {
        const juce::ScopedLock publishLock(pluginLoadLock);
        for (const auto& description : discoveredInstruments.getTypes())
            knownPlugins.addType(description);
        filterKnownPluginsToInstrumentsOnly();
    }
    saveKnownPluginsToDisk();

    juce::String summary = "Skanowanie zakonczone. VST3: " + juce::String(acceptedVst3)
        + ", VST2: " + juce::String(acceptedVst2)
        + ", moduly VST3 sprawdzone: " + juce::String(inspectedVst3)
        + ", DLL VST2 sprawdzone: " + juce::String(inspectedVst2)
        + ", efekty pominiete: " + juce::String(rejectedEffects)
        + ", bledne/pominiete moduly: " + juce::String(failedModules);

#if ! JUCE_PLUGINHOST_VST
    summary += "\nVST2 nie jest wlaczone w tej binarce — brak SDK podczas kompilacji.";
#else
    if (!vst2Blacklist.isEmpty())
        summary += "\nLista pomijanych DLL po przerwanym skanowaniu: " + juce::String(vst2Blacklist.size())
            + " (vst2_scan_blacklist.txt w AppData/TyrosArrangerVST).";
#endif
    if (lastPluginError.isNotEmpty())
        summary += "\nUwaga: " + lastPluginError;
    lastPluginError = summary;
    isScanningPlugins.store(false);
}

bool TyrosArrangerProcessor::loadPluginForTrack(int trackIndex, const juce::PluginDescription& desc,
                                                   std::function<void(bool, juce::String)> completion) {
    if (trackIndex < 0 || trackIndex >= 16) return false;
    if (!isInstrumentPlugin(desc)) {
        lastPluginError = "Dozwolone sa wylacznie instrumenty VST3/VST2 / VSTi: " + desc.name;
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
    // are live right-hand performance notes, not chord-detection input.
    if (midiNote >= splitPoint.load()) {
        const auto message = isDown
            ? juce::MidiMessage::noteOn(1, midiNote, 0.8f)
            : juce::MidiMessage::noteOff(1, midiNote);
        const juce::ScopedLock midiLock(virtualMidiLock);
        virtualMidiInput.addEvent(message, 0);
        return;
    }

    const juce::ScopedLock sl(stateLock);
    if (isDown) heldLeftHandNotes.insert(midiNote);
    else heldLeftHandNotes.erase(midiNote);

    if (!heldLeftHandNotes.empty()) {
        auto detected = chordDetector.detect(heldLeftHandNotes);
        if (detected.valid) currentChord = detected;
    } else {
        currentChord = DetectedChord{};
    }
}

int TyrosArrangerProcessor::transposeNoteSTT(int note, int channel) const {
    if (channel == 10) return note;
    if (!currentChord.valid) return note;

    int semitones = (channel == 11) ? currentChord.bass : currentChord.root;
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
                            int outNote = ev.message.isNoteOnOrOff()
                                ? transposeNoteSTT(ev.message.getNoteNumber(), ch)
                                : 0;

                            int samplePos = juce::jlimit(0, std::max(0, numSamples - 1),
                                static_cast<int>(((ev.beatOffset - prevMod) / std::max(1e-6, beatsPerBlock)) * numSamples));

                            const juce::ScopedLock pluginGuard(pluginInstanceLock);
                            // Forward every relevant style event, not only notes. Program
                            // Change and bank-select controllers carry the style's voice setup.
                            if (tr.pluginInstance != nullptr) {
                                if (ev.message.isNoteOn()) {
                                    const float vel = juce::jlimit(0.01f, 1.0f, ev.message.getFloatVelocity());
                                    tr.pendingMidi.addEvent(juce::MidiMessage::noteOn(1, outNote, vel), samplePos);
                                } else if (ev.message.isNoteOff()) {
                                    tr.pendingMidi.addEvent(juce::MidiMessage::noteOff(1, outNote), samplePos);
                                } else if (ev.message.isProgramChange() || ev.message.isController()
                                           || ev.message.isPitchWheel() || ev.message.isAftertouch()
                                           || ev.message.isChannelPressure()) {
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
                            if (ev.message.isProgramChange() || ev.message.isController())
                                outMidi.addEvent(ev.message, samplePos);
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

    midiMessages.swapWith(outMidi);
}

juce::AudioProcessorEditor* TyrosArrangerProcessor::createEditor() {
    return new TyrosArrangerEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new TyrosArrangerProcessor();
}
