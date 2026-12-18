#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include <array>
#include <set>

class Pa1000LookAndFeel : public juce::LookAndFeel_V4 {
public:
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override;

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          const juce::Slider::SliderStyle style, juce::Slider& slider) override;

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;
    juce::Font getTextButtonFont(juce::TextButton& button, int buttonHeight) override;
    juce::Font getComboBoxFont(juce::ComboBox& comboBox) override;
};

class VstPathsOptionsWindow : public juce::DocumentWindow {
public:
    VstPathsOptionsWindow(TyrosArrangerProcessor& proc, std::function<void()> onScanRequested);
    void closeButtonPressed() override;

private:
    class ContentComponent : public juce::Component {
    public:
        ContentComponent(TyrosArrangerProcessor& proc, VstPathsOptionsWindow& owner, std::function<void()> onScanRequested);
        void paint(juce::Graphics& g) override;
        void resized() override;

    private:
        void refreshLists();
        void addFolder(bool forVst3);

        TyrosArrangerProcessor& processor;
        VstPathsOptionsWindow& ownerWindow;
        std::function<void()> scanCallback;

        juce::TextButton addVst3Btn{"+ DODAJ FOLDER VST3"};
        juce::TextButton removeVst3Btn{"USUN ZAZNACZONY VST3"};
        juce::ListBox vst3ListBox;

        juce::TextButton addVst2Btn{"+ DODAJ FOLDER VST2 (.DLL)"};
        juce::TextButton removeVst2Btn{"USUN ZAZNACZONY VST2"};
        juce::ListBox vst2ListBox;

        juce::ToggleButton rememberPluginsBtn{"ZAPAMIĘTUJ ZESKANOWANE INSTRUMENTY"};
        juce::TextButton scanNowBtn{"SKANUJ TERAZ"};
        juce::TextButton closeBtn{"ZAMKNIJ"};

        class StringListModel : public juce::ListBoxModel {
        public:
            explicit StringListModel(juce::StringArray& itemsRef) : items(itemsRef) {}
            int getNumRows() override { return items.size(); }
            void paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override;
        private:
            juce::StringArray& items;
        };

        StringListModel vst3Model{processor.vst3ScanFolders};
        StringListModel vst2Model{processor.vst2ScanFolders};
        std::unique_ptr<juce::FileChooser> folderChooser;
    };

    std::unique_ptr<ContentComponent> content;
};

// Hosts the plug-in's own editor in a separate top-level window.
// The editor component is owned by AudioPluginInstance, not by this window.
class HostedPluginEditorWindow : public juce::DocumentWindow {
public:
    explicit HostedPluginEditorWindow(juce::AudioPluginInstance& plugin);
    ~HostedPluginEditorWindow() override;
    void closeButtonPressed() override;
    bool hasPluginEditor() const { return pluginEditor != nullptr; }

private:
    juce::AudioProcessorEditor* pluginEditor = nullptr;
};



// Small draggable grip used to independently resize a functional panel.
class PanelResizeGrip : public juce::Component {
public:
    explicit PanelResizeGrip(std::function<void(float, float)> dragCallback);
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
private:
    std::function<void(float, float)> callback;
    juce::Point<float> lastPosition;
};


class PanelMoveGrip : public juce::Component {
public:
    explicit PanelMoveGrip(std::function<void(float, float)> dragCallback);
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
private:
    std::function<void(float, float)> callback;
    juce::Point<float> lastPosition;
};

// Draggable split-point marker positioned directly above the on-screen keyboard.
class SplitPointMarker : public juce::Component {
public:
    explicit SplitPointMarker(std::function<void(int)> changed);
    void setSplitPoint(int midiNote);
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
private:
    int noteFromX(float x) const;
    float xForNote(int midiNote) const;
    void updateFromX(float x);
    int splitNote = 60;
    std::function<void(int)> onChanged;
};

// Five-octave on-screen MIDI keyboard (C2-C7).
class FiveOctaveKeyboard : public juce::Component {
public:
    explicit FiveOctaveKeyboard(std::function<void(int, bool)> noteCallback);
    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;
private:
    int getNoteAt(juce::Point<float> position) const;
    void updateHeldNote(int newNote);
    std::function<void(int, bool)> callback;
    int heldNote = -1;
};

class TyrosArrangerEditor : public juce::AudioProcessorEditor,
                            public juce::KeyListener,
                            private juce::Timer {
public:
    explicit TyrosArrangerEditor(TyrosArrangerProcessor&);
    ~TyrosArrangerEditor() override;

    void paint(juce::Graphics&) override;
    void paintOverChildren(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress& key, juce::Component*) override;
    bool keyStateChanged(bool isKeyDown, juce::Component*) override;

private:
    void timerCallback() override;
    void triggerAsyncScan();
    void openVstOptionsDialog();
    void openPluginMenuForTrack(int trackIndex);
    void openPluginEditorForTrack(int trackIndex);
    void refreshStyleTrackLabels();
    int mapComputerKeyToNote(int keyCode) const;
    juce::String getSectionName(SectionType s) const;

    TyrosArrangerProcessor& processor;
    Pa1000LookAndFeel paLookAndFeel;

    juce::TextButton startStopBtn{"START / STOP"};
    juce::TextButton keyboardToggleBtn{"SHOW KEYBOARD"};
    bool keyboardVisible = false;
    juce::ComboBox startModeSelector;
    juce::Slider tempoSlider;
    juce::Label tempoLabel{"tempoLabel", "TEMPO"};
    SplitPointMarker splitPointMarker{[this](int note) { processor.splitPoint.store(note); }};
    juce::ToggleButton autoFillBtn{"AUTO FILL"};
    juce::ToggleButton dawSyncBtn{"SYNC"};
    juce::TextButton loadStyBtn{"SELECT STYLE"};
    juce::TextButton scanPluginsBtn{"SCAN VSTi"};
    juce::TextButton vstOptionsBtn{"VST OPTIONS"};
    juce::ComboBox liveTrackSelector;
    juce::Label liveTrackLabel{"liveTrackLabel", "LIVE MIDI TRACK"};
    juce::ToggleButton recordArmBtn{"REC ARM"};
    juce::TextButton exportMidiBtn{"EXPORT MIDI"};
    FiveOctaveKeyboard pianoKeyboard;

    // Independently movable/resizable panel frames in the 1600x700 design space.
    std::array<juce::Rectangle<float>, 6> panelBounds{{
        {28,38,270,218}, {28,330,1544,260}, {850,38,438,218},
        {1298,38,274,218}, {28,260,1544,65}, {24,596,1552,94}
    }};
    std::array<std::unique_ptr<PanelResizeGrip>, 6> panelResizeGrips;
    std::array<std::unique_ptr<PanelMoveGrip>, 6> panelMoveGrips;

    std::array<juce::TextButton, 12> sectionButtons;

    std::array<juce::Label, 16> trackNameLabels;
    std::array<juce::ToggleButton, 16> soloButtons;
    std::array<float, 16> meterPeakHold{};
    std::array<juce::ToggleButton, 16> muteButtons;
    std::array<juce::Slider, 16> volSliders;
    std::array<juce::ComboBox, 16> octaveTransposeSelectors;
    std::array<juce::TextButton, 16> pluginSelectButtons;

    std::set<int> pressedKeys;
    std::unique_ptr<juce::FileChooser> fileChooser;
    std::unique_ptr<VstPathsOptionsWindow> optionsWindow;
    std::array<std::unique_ptr<HostedPluginEditorWindow>, 16> pluginEditorWindows;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TyrosArrangerEditor)
};
