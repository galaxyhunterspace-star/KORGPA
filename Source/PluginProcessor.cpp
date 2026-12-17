#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>

TyrosArrangerProcessor::TyrosArrangerProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    juce::addDefaultFormatsToFormatManager(pluginFormatManager);

    for (int i = 0; i < 16; ++i) {
        tracks[i].muted.store(false);
        tracks[i].volume.store((i == 9) ? 0.9f : 0.75f);
        tracks[i].hostedPluginName = "INT";
    }
}

void TyrosArrangerProcessor::scanDefaultVst3Plugins() {
    knownPlugins.clear();
    for (int i = 0; i < pluginFormatManager.getNumFormats(); ++i) {
        auto* fmt = pluginFormatManager.getFormat(i);
        if (fmt->getName().containsIgnoreCase("VST3")) {
            auto searchPaths = fmt->getDefaultLocationsToSearch();
            juce::PluginDirectoryScanner scanner(knownPlugins, *fmt, searchPaths, true, juce::File());
            juce::String name;
            while (scanner.scanNextFile(true, name)) {}
        }
    }
}

bool TyrosArrangerProcessor::loadPluginForTrack(int trackIndex, const juce::PluginDescription& desc) {
    if (trackIndex < 0 || trackIndex >= 16) return false;
    juce::String errorMsg;
    auto instance = pluginFormatManager.createPluginInstance(desc, currentSampleRate, currentBlockSize, errorMsg);
    if (instance == nullptr) return false;

    instance->setPlayConfigDetails(0, 2, currentSampleRate, currentBlockSize);
    instance->prepareToPlay(currentSampleRate, currentBlockSize);

    const juce::ScopedLock sl(stateLock);
    tracks[trackIndex].pluginInstance = std::move(instance);
    tracks[trackIndex].hostedPluginName = desc.name;
    tracks[trackIndex].pendingMidi.clear();
    return true;
}

void TyrosArrangerProcessor::clearPluginForTrack(int trackIndex) {
    if (trackIndex < 0 || trackIndex >= 16) return;
    const juce::ScopedLock sl(stateLock);
    tracks[trackIndex].pluginInstance.reset();
    tracks[trackIndex].hostedPluginName = "INT";
    tracks[trackIndex].pendingMidi.clear();
}

void TyrosArrangerProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    currentSampleRate = sampleRate;
    currentBlockSize = samplesPerBlock;
    const juce::ScopedLock sl(stateLock);
    for (auto& tr : tracks) {
        if (tr.pluginInstance != nullptr) {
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
    const juce::ScopedLock sl(stateLock);
    if (isDown) heldLeftHandNotes.insert(midiNote);
    else heldLeftHandNotes.erase(midiNote);

    if (!heldLeftHandNotes.empty()) {
        auto detected = chordDetector.detect(heldLeftHandNotes);
        if (detected.valid) currentChord = detected;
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

void TyrosArrangerProcessor::triggerInternalVoice(int channel, int note, float velocity, bool noteOn) {
    if (!noteOn) {
        for (auto& v : voices) {
            if (v.active && v.channel == channel && v.note == note)
                v.active = false;
        }
        return;
    }
    for (auto& v : voices) {
        if (!v.active) {
            v.active = true;
            v.channel = channel;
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
    const double bpm = juce::jlimit(40.0, 240.0, tempoBPM.load());
    const int split = splitPoint.load();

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
            handleVirtualKeyNote(msg.getNoteNumber(), msg.isNoteOn());
        } else if (msg.isNoteOnOrOff()) {
            outMidi.addEvent(msg, metadata.samplePosition);
        }
    }

    const juce::ScopedLock sl(stateLock);

    if (isPlaying.load()) {
        double beatsPerBlock = (bpm / 60.0) * (numSamples / currentSampleRate);
        double nextBeat = currentBeat + beatsPerBlock;

        auto it = styParser.sections.find(currentSection);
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

                            if (tr.pluginInstance != nullptr) {
                                // Wyślij nutę bezpośrednio do wybranego pluginu VST3 na tej ścieżce
                                if (ev.message.isNoteOn()) {
                                    float vel = juce::jlimit(0.01f, 1.0f, ev.message.getFloatVelocity() * tr.volume.load());
                                    tr.pendingMidi.addEvent(juce::MidiMessage::noteOn(ch, outNote, vel), samplePos);
                                } else if (ev.message.isNoteOff()) {
                                    tr.pendingMidi.addEvent(juce::MidiMessage::noteOff(ch, outNote), samplePos);
                                }
                            } else {
                                // Brzmienie wbudowane w aranżer
                                if (ev.message.isNoteOn())
                                    triggerInternalVoice(ch, outNote, ev.message.getFloatVelocity() * tr.volume.load(), true);
                                else if (ev.message.isNoteOff())
                                    triggerInternalVoice(ch, outNote, 0.0f, false);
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

    // Wbudowany syntezator
    auto* left = buffer.getWritePointer(0);
    auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;

    for (int s = 0; s < numSamples; ++s) {
        float sample = 0.0f;
        for (auto& v : voices) {
            if (!v.active) continue;
            double freq = (v.channel == 10)
                ? 110.0 * v.env + 45.0
                : juce::MidiMessage::getMidiNoteInHertz(v.note);
            double inc = freq / currentSampleRate;
            v.phase += inc;
            if (v.phase >= 1.0) v.phase -= 1.0;

            float osc = (v.channel == 10)
                ? (static_cast<float>(std::sin(v.phase * juce::MathConstants<double>::twoPi)) * 0.8f)
                : (static_cast<float>(v.phase * 2.0 - 1.0) * 0.3f);

            sample += osc * v.velocity * v.env;
            v.env *= (v.channel == 10) ? 0.9985f : 0.9997f;
            if (v.env < 0.001f) v.active = false;
        }
        left[s] = sample * 0.25f;
        if (right) right[s] = sample * 0.25f;
    }

    // Renderuj wybrane na poszczególnych ścieżkach wtyczki VST3 i zmiksuj do wyjścia
    juce::AudioBuffer<float> trackAudio(2, numSamples);
    for (int i = 0; i < 16; ++i) {
        auto& tr = tracks[i];
        if (tr.pluginInstance != nullptr) {
            trackAudio.clear();
            tr.pluginInstance->processBlock(trackAudio, tr.pendingMidi);
            tr.pendingMidi.clear();
            if (!tr.muted.load()) {
                float gain = tr.volume.load();
                for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
                    buffer.addFrom(ch, 0, trackAudio, juce::jmin(ch, trackAudio.getNumChannels() - 1), 0, numSamples, gain);
                }
            }
        } else {
            tr.pendingMidi.clear();
        }
    }

    midiMessages.swapWith(outMidi);
}

juce::AudioProcessorEditor* TyrosArrangerProcessor::createEditor() {
    return new TyrosArrangerEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new TyrosArrangerProcessor();
}
