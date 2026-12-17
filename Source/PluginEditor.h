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
    void openPluginMenuForTrack(int trackIndex);
    int mapComputerKeyToNote(int keyCode) const;
    juce::String getSectionName(SectionType s) const;

    TyrosArrangerProcessor& processor;
    Pa1000LookAndFeel paLookAndFeel;

    juce::TextButton startStopBtn{"START / STOP"};
    juce::Slider tempoSlider;
    juce::Label tempoLabel{"tempoLabel", "TEMPO"};
    juce::Slider splitSlider;
    juce::Label splitLabel{"splitLabel", "SPLIT"};
    juce::ToggleButton autoFillBtn{"AUTO FILL"};
    juce::ToggleButton dawSyncBtn{"SYNC"};
    juce::TextButton loadStyBtn{"LOAD .STY"};
    juce::TextButton scanPluginsBtn{"SCAN VST2/3"};
    juce::TextButton addFolderBtn{"+ FOLDER"};

    std::array<juce::TextButton, 12> sectionButtons;

    std::array<juce::ToggleButton, 16> muteButtons;
    std::array<juce::Slider, 16> volSliders;
    std::array<juce::TextButton, 16> pluginSelectButtons;

    std::set<int> pressedKeys;
    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TyrosArrangerEditor)
};
