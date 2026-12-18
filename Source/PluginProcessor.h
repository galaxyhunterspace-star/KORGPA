#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "ChordDetector.h"
#include "StyleParser.h"
#include "StyParser.h"
#include <array>
#include <atomic>
#include <set>
#include <vector>
#include <memory>
#include <functional>

struct HostedTrackSlot {
    std::atomic<bool> muted{false};
    std::atomic<bool> solo{false};
    std::atomic<float> volume{0.8f};
    // Per-part octave transpose: -12, 0, or +12 semitones.
    std::atomic<int> octaveTranspose{0};
    std::atomic<float> outputLevel{0.0f};
    juce::String hostedPluginName{"INT"};
    std::unique_ptr<juce::AudioPluginInstance> pluginInstance;
    juce::MidiBuffer pendingMidi;
    std::atomic<bool> recordArmed{false};
    juce::MidiMessageSequence recordedMidi;
    double recordedMidiOriginSeconds = -1.0;
};

class TyrosArrangerProcessor : public juce::AudioProcessor {
public:
    TyrosArrangerProcessor();
    ~TyrosArrangerProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Universal Arranger"; }

    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioPluginFormatManager pluginFormatManager;
    juce::KnownPluginList knownPlugins;
    std::atomic<bool> isScanningPlugins{false};
    std::atomic<bool> rememberScannedPlugins{true};
    juce::String lastPluginError;
    juce::StringArray vst3ScanFolders;
    juce::StringArray vst2ScanFolders;

    void addVst3ScanFolder(const juce::File& folder);
    void addVst2ScanFolder(const juce::File& folder);
    void removeScanFolder(bool isVst3, int index);
    void saveScanFoldersToDisk() const;
    void loadScanFoldersFromDisk();
    bool isRememberingScannedPlugins() const { return rememberScannedPlugins.load(); }
    void setRememberScannedPlugins(bool shouldRemember);
    void saveKnownPluginsToDisk() const;
    void loadKnownPluginsFromDisk();

    static bool isInstrumentPlugin(const juce::PluginDescription& desc);
    void filterKnownPluginsToInstrumentsOnly();
    void scanDefaultVst3Plugins();
    bool loadPluginForTrack(int trackIndex, const juce::PluginDescription& desc,
                            std::function<void(bool, juce::String)> completion = {});
    bool isPluginLoadingForTrack(int trackIndex) const;
    void clearPluginForTrack(int trackIndex);
    void clearAllHostedPlugins();
    bool exportRecordedMidi(int trackIndex, const juce::File& destination);
    void clearRecordedMidi(int trackIndex);

    std::array<HostedTrackSlot, 16> tracks;
    std::atomic<bool> isPlaying{false};
    std::atomic<double> tempoBPM{120.0};
    std::atomic<int> splitPoint{60};
    std::atomic<int> liveInputTrack{0};
    std::atomic<bool> autoFillIn{true};
    std::atomic<bool> dawSync{false};
    // 0 = START button only, 1 = hold left-hand keys to play,
    // 2 = latch playback until STOP is pressed.
    std::atomic<int> arrangerStartMode{0};
    std::atomic<int> masterTranspose{0};
    std::atomic<float> masterVolume{0.9f};
    std::atomic<int> chordMode{0};
    std::atomic<int> preferredVendor{0};

    SectionType currentSection = SectionType::MainA;
    SectionType pendingSection = SectionType::MainA;
    bool sectionChangePending = false;
    bool playingFillBeforeNext = false;
    SectionType postFillSection = SectionType::MainA;

    ChordDetector chordDetector;
    DetectedChord currentChord;
    StyleParser styleParser;
    StyParser& styParser = styleParser;

    void requestSection(SectionType next);
    void setPlaying(bool play);
    void handleVirtualKeyNote(int midiNote, bool isDown);

    juce::String loadedStyleName = "Brak (uzyj importu .sty)";
    juce::String loadedStylePath;

private:
    double currentSampleRate = 44100.0;
    int currentBlockSize = 512;
    double currentBeat = 0.0;
    double recordingTimeSeconds = 0.0;
    int clockTickCounter = 0;

    std::set<int> heldLeftHandNotes;
    juce::MidiBuffer virtualMidiInput;
    juce::CriticalSection virtualMidiLock;
    juce::CriticalSection stateLock;
    juce::CriticalSection pluginInstanceLock;
    juce::CriticalSection pluginLoadLock;
    juce::ThreadPool pluginLoadThread{ 1 };
    std::array<std::atomic<bool>, 16> pluginLoading{};

    struct SynthVoice {
        bool active = false;
        int note = 0;
        int channel = 1;
        int trackIndex = 0;
        double phase = 0.0;
        float velocity = 0.0f;
        float env = 0.0f;
    };
    std::array<SynthVoice, 32> voices;

    static juce::File getScanConfigFile();
    static juce::File getKnownPluginsFile();
    static juce::File getRememberSettingFile();
    static juce::String getTyrosTrackLabel(int trackIndex);
    void triggerInternalVoice(int trackIndex, int channel, int note, float velocity, bool noteOn);
    int transposeNoteSTT(int note, int channel) const;
    void advanceSectionAtBarBoundary();
};
