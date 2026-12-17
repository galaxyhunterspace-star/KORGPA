#include "PluginEditor.h"

void Pa1000LookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPosProportional, float rotaryStartAngle,
                                       float rotaryEndAngle, juce::Slider&) {
    auto radius = static_cast<float>(juce::jmin(width, height)) * 0.42f;
    auto centreX = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    auto centreY = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    auto rx = centreX - radius;
    auto ry = centreY - radius;
    auto rw = radius * 2.0f;

    g.setColour(juce::Colour(0xff2b2e33));
    g.fillEllipse(rx - 3.0f, ry - 3.0f, rw + 6.0f, rw + 6.0f);

    juce::ColourGradient grad(juce::Colour(0xffe2e6ec), rx, ry,
                            juce::Colour(0xff6b727d), rx + rw, ry + rw, false);
    g.setGradientFill(grad);
    g.fillEllipse(rx, ry, rw, rw);

    g.setColour(juce::Colour(0xff181a1e));
    g.drawEllipse(rx, ry, rw, rw, 1.5f);

    auto angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
    juce::Path p;
    p.addRectangle(-1.8f, -radius + 4.0f, 3.6f, radius * 0.45f);
    p.applyTransform(juce::AffineTransform::rotation(angle).translated(centreX, centreY));
    g.setColour(juce::Colour(0xffff6a00));
    g.fillPath(p);
}

void Pa1000LookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                      float sliderPos, float, float,
                                      const juce::Slider::SliderStyle, juce::Slider&) {
    float trackX = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    g.setColour(juce::Colour(0xff0f1114));
    g.fillRoundedRectangle(trackX - 3.0f, static_cast<float>(y) + 4.0f, 6.0f, static_cast<float>(height) - 8.0f, 3.0f);

    float filledTop = juce::jlimit(static_cast<float>(y) + 4.0f, static_cast<float>(y) + static_cast<float>(height) - 4.0f, sliderPos);
    float filledH = (static_cast<float>(y) + static_cast<float>(height) - 4.0f) - filledTop;
    g.setColour(juce::Colour(0xffff6a00));
    g.fillRoundedRectangle(trackX - 2.5f, filledTop, 5.0f, std::max(0.0f, filledH), 2.5f);

    g.setColour(juce::Colour(0xff4a4f57));
    g.fillRoundedRectangle(trackX - 11.0f, filledTop - 5.0f, 22.0f, 10.0f, 2.0f);
    g.setColour(juce::Colours::white.withAlpha(0.7f));
    g.drawHorizontalLine(static_cast<int>(filledTop), trackX - 8.0f, trackX + 8.0f);
}

void Pa1000LookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                           const juce::Colour&,
                                           bool shouldDrawButtonAsHighlighted,
                                           bool shouldDrawButtonAsDown) {
    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    bool isOn = button.getToggleState();
    bool activeState = isOn || shouldDrawButtonAsDown || static_cast<bool>(button.getProperties()["activeSection"]);

    juce::Colour base = juce::Colour(0xff26292e);
    if (activeState)
        base = juce::Colour(0xffff6a00);
    else if (shouldDrawButtonAsHighlighted)
        base = juce::Colour(0xff383d46);

    g.setColour(base);
    g.fillRoundedRectangle(bounds, 4.0f);

    g.setColour(activeState ? juce::Colour(0xffffb366) : juce::Colour(0xff474c56));
    g.drawRoundedRectangle(bounds, 4.0f, 1.0f);

    g.setColour(activeState ? juce::Colour(0xff00ff88) : juce::Colour(0xff141619));
    g.fillEllipse(bounds.getCentreX() - 3.0f, bounds.getY() + 3.0f, 6.0f, 3.0f);
}

TyrosArrangerEditor::TyrosArrangerEditor(TyrosArrangerProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(1040, 620);
    setWantsKeyboardFocus(true);
    addKeyListener(this);
    setLookAndFeel(&paLookAndFeel);

    addAndMakeVisible(startStopBtn);
    startStopBtn.onClick = [this]() {
        processor.setPlaying(!processor.isPlaying.load());
    };

    tempoSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    tempoSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 18);
    tempoSlider.setRange(40.0, 240.0, 1.0);
    tempoSlider.setValue(processor.tempoBPM.load());
    tempoSlider.onValueChange = [this]() {
        processor.tempoBPM.store(tempoSlider.getValue());
    };
    addAndMakeVisible(tempoSlider);

    tempoLabel.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
    tempoLabel.setColour(juce::Label::textColourId, juce::Colour(0xffff8c24));
    tempoLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(tempoLabel);

    splitSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    splitSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 56, 18);
    splitSlider.setRange(36, 84, 1);
    splitSlider.setValue(processor.splitPoint.load());
    splitSlider.onValueChange = [this]() {
        processor.splitPoint.store(static_cast<int>(splitSlider.getValue()));
    };
    addAndMakeVisible(splitSlider);

    splitLabel.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
    splitLabel.setColour(juce::Label::textColourId, juce::Colour(0xffff8c24));
    splitLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(splitLabel);

    autoFillBtn.setToggleState(processor.autoFillIn.load(), juce::dontSendNotification);
    autoFillBtn.onClick = [this]() {
        processor.autoFillIn.store(autoFillBtn.getToggleState());
    };
    addAndMakeVisible(autoFillBtn);

    dawSyncBtn.setToggleState(processor.dawSync.load(), juce::dontSendNotification);
    dawSyncBtn.onClick = [this]() {
        processor.dawSync.store(dawSyncBtn.getToggleState());
    };
    addAndMakeVisible(dawSyncBtn);

    addAndMakeVisible(loadStyBtn);
    loadStyBtn.onClick = [this]() {
        fileChooser = std::make_unique<juce::FileChooser>("Wybierz styl Yamaha Tyros (.sty)", juce::File{}, "*.sty;*.mid;*.kar");
        fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.existsAsFile()) {
                    if (processor.styParser.loadFromFile(file))
                        processor.loadedStyleName = file.getFileName();
                    else
                        processor.loadedStyleName = "Blad odczytu stylu";
                }
            });
    };

    addAndMakeVisible(scanPluginsBtn);
    scanPluginsBtn.onClick = [this]() {
        scanPluginsBtn.setEnabled(false);
        scanPluginsBtn.setButtonText("SCANNING...");

        juce::Component::SafePointer<TyrosArrangerEditor> safeThis(this);
        juce::Thread::launch([safeThis]() {
            if (safeThis == nullptr) return;
            safeThis->processor.scanDefaultVst3Plugins();
            juce::MessageManager::callAsync([safeThis]() {
                if (safeThis == nullptr) return;
                safeThis->scanPluginsBtn.setEnabled(true);
                safeThis->scanPluginsBtn.setButtonText("SCAN VST2/3");
                juce::String msg = "Znaleziono pluginow (VST3 / VST2 .dll): " + juce::String(safeThis->processor.knownPlugins.getNumTypes());
                if (safeThis->processor.lastPluginError.isNotEmpty()) {
                    msg += "\nUwaga: " + safeThis->processor.lastPluginError;
                }
                juce::AlertWindow::showMessageBoxAsync(
                    juce::MessageBoxIconType::InfoIcon,
                    "Skanowanie VST2 / VST3",
                    msg
                );
            });
        });
    };

    addAndMakeVisible(addFolderBtn);
    addFolderBtn.onClick = [this]() {
        fileChooser = std::make_unique<juce::FileChooser>("Wybierz folder z wtyczkami VST2 (.dll) lub VST3", juce::File{});
        fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
            [this](const juce::FileChooser& fc) {
                auto folder = fc.getResult();
                if (folder.isDirectory()) {
                    processor.addCustomScanFolder(folder);
                    juce::AlertWindow::showMessageBoxAsync(
                        juce::MessageBoxIconType::InfoIcon,
                        "Dodano folder VST",
                        "Dodano sciezke:\n" + folder.getFullPathName() + "\nKliknij SCAN VST2/3, aby przeskanowac folder."
                    );
                }
            });
    };

    static const char* secNames[12] = {
        "INTRO 1", "INTRO 2",
        "VAR 1", "VAR 2", "VAR 3", "VAR 4",
        "FILL 1", "FILL 2", "FILL 3", "FILL 4",
        "END 1", "END 2"
    };
    for (int i = 0; i < 12; ++i) {
        sectionButtons[i].setButtonText(secNames[i]);
        sectionButtons[i].onClick = [this, i]() {
            processor.requestSection(static_cast<SectionType>(i));
        };
        addAndMakeVisible(sectionButtons[i]);
    }

    static const char* trackNames[16] = {
        "T1", "T2", "T3", "T4", "T5", "T6", "T7", "T8",
        "RHY2", "DRUM", "BASS", "CHD1", "CHD2", "PAD", "PHR1", "PHR2"
    };

    for (int i = 0; i < 16; ++i) {
        muteButtons[i].setButtonText(trackNames[i]);
        muteButtons[i].setToggleState(processor.tracks[i].muted.load(), juce::dontSendNotification);
        muteButtons[i].onClick = [this, i]() {
            processor.tracks[i].muted.store(muteButtons[i].getToggleState());
        };
        addAndMakeVisible(muteButtons[i]);

        volSliders[i].setSliderStyle(juce::Slider::LinearVertical);
        volSliders[i].setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        volSliders[i].setRange(0.0, 1.0, 0.01);
        volSliders[i].setValue(processor.tracks[i].volume.load());
        volSliders[i].onValueChange = [this, i]() {
            processor.tracks[i].volume.store(static_cast<float>(volSliders[i].getValue()));
        };
        addAndMakeVisible(volSliders[i]);

        pluginSelectButtons[i].setButtonText(processor.tracks[i].hostedPluginName);
        pluginSelectButtons[i].onClick = [this, i]() {
            openPluginMenuForTrack(i);
        };
        addAndMakeVisible(pluginSelectButtons[i]);
    }

    startTimerHz(15);
}

TyrosArrangerEditor::~TyrosArrangerEditor() {
    setLookAndFeel(nullptr);
    removeKeyListener(this);
}

void TyrosArrangerEditor::openPluginMenuForTrack(int trackIndex) {
    juce::PopupMenu menu;
    menu.addItem(1, "Wbudowane brzmienie (INT)", true, processor.tracks[trackIndex].pluginInstance == nullptr);
    menu.addSeparator();

    const int numTypes = processor.knownPlugins.getNumTypes();
    if (numTypes == 0) {
        menu.addItem(2, "Brak zeskanowanych VST2/VST3 (kliknij SCAN VST2/3)", false);
    } else {
        for (int i = 0; i < numTypes; ++i) {
            auto desc = processor.knownPlugins.getType(i);
            bool isSelected = (desc != nullptr &&
                               processor.tracks[trackIndex].hostedPluginName == desc->name &&
                               processor.tracks[trackIndex].pluginInstance != nullptr);
            juce::String label = desc != nullptr ? (desc->name + " [" + desc->pluginFormatName + "]") : juce::String("Plugin");
            menu.addItem(100 + i, label, true, isSelected);
        }
    }

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&pluginSelectButtons[trackIndex]),
        [this, trackIndex](int result) {
            if (result == 1) {
                processor.clearPluginForTrack(trackIndex);
                pluginSelectButtons[trackIndex].setButtonText("INT");
            } else if (result >= 100) {
                int idx = result - 100;
                auto desc = processor.knownPlugins.getType(idx);
                if (desc != nullptr) {
                    if (processor.loadPluginForTrack(trackIndex, *desc)) {
                        pluginSelectButtons[trackIndex].setButtonText(desc->name);
                    } else {
                        juce::AlertWindow::showMessageBoxAsync(
                            juce::MessageBoxIconType::WarningIcon,
                            "Blad wczytania wtyczki",
                            processor.lastPluginError.isNotEmpty()
                                ? processor.lastPluginError
                                : ("Nie udalo sie zaladowac wtyczki: " + desc->name)
                        );
                    }
                }
            }
        });
}

juce::String TyrosArrangerEditor::getSectionName(SectionType s) const {
    switch (s) {
        case SectionType::Intro1: return "INTRO 1 (A)";
        case SectionType::Intro2: return "INTRO 2 (B)";
        case SectionType::MainA:  return "MAIN A";
        case SectionType::MainB:  return "MAIN B";
        case SectionType::MainC:  return "MAIN C";
        case SectionType::MainD:  return "MAIN D";
        case SectionType::FillA:  return "FILL IN AA";
        case SectionType::FillB:  return "FILL IN BB";
        case SectionType::FillC:  return "FILL IN CC";
        case SectionType::FillD:  return "FILL IN DD";
        case SectionType::Outro1: return "ENDING A";
        case SectionType::Outro2: return "ENDING B";
        default: return "-";
    }
}

int TyrosArrangerEditor::mapComputerKeyToNote(int keyCode) const {
    switch (juce::CharacterFunctions::toLowerCase(static_cast<juce::juce_wchar>(keyCode))) {
        case 'z': return 48;
        case 's': return 49;
        case 'x': return 50;
        case 'd': return 51;
        case 'c': return 52;
        case 'v': return 53;
        case 'g': return 54;
        case 'b': return 55;
        case 'h': return 56;
        case 'n': return 57;
        case 'j': return 58;
        case 'm': return 59;
        default: return -1;
    }
}

bool TyrosArrangerEditor::keyPressed(const juce::KeyPress& key, juce::Component*) {
    int note = mapComputerKeyToNote(key.getKeyCode());
    if (note >= 0 && pressedKeys.find(note) == pressedKeys.end()) {
        pressedKeys.insert(note);
        processor.handleVirtualKeyNote(note, true);
        return true;
    }
    return false;
}

bool TyrosArrangerEditor::keyStateChanged(bool, juce::Component*) {
    static const char* keys = "zsxdcvgbhnjm";
    for (int i = 0; keys[i] != 0; ++i) {
        int note = 48 + i;
        bool down = juce::KeyPress::isKeyCurrentlyDown(keys[i]) ||
                    juce::KeyPress::isKeyCurrentlyDown(juce::CharacterFunctions::toUpperCase(keys[i]));
        if (!down && pressedKeys.find(note) != pressedKeys.end()) {
            pressedKeys.erase(note);
            processor.handleVirtualKeyNote(note, false);
        }
    }
    return false;
}

void TyrosArrangerEditor::timerCallback() {
    for (int i = 0; i < 12; ++i) {
        bool isCurrent = (static_cast<int>(processor.currentSection) == i);
        sectionButtons[i].getProperties().set("activeSection", isCurrent);
        sectionButtons[i].repaint();
    }
    startStopBtn.getProperties().set("activeSection", processor.isPlaying.load());
    startStopBtn.repaint();
    repaint(290, 68, 460, 210);
}

void TyrosArrangerEditor::paint(juce::Graphics& g) {
    juce::ColourGradient chassisGrad(juce::Colour(0xff6b1d24), 0.0f, 0.0f,
                                   juce::Colour(0xff3b0d12), 0.0f, static_cast<float>(getHeight()), false);
    g.setGradientFill(chassisGrad);
    g.fillAll();

    g.setColour(juce::Colour(0xff141619));
    g.fillRoundedRectangle(18.0f, 16.0f, static_cast<float>(getWidth()) - 36.0f, static_cast<float>(getHeight()) - 32.0f, 10.0f);
    g.setColour(juce::Colour(0xff8c2d35));
    g.drawRoundedRectangle(18.0f, 16.0f, static_cast<float>(getWidth()) - 36.0f, static_cast<float>(getHeight()) - 32.0f, 10.0f, 1.5f);

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(juce::FontOptions(26.0f).withStyle("Bold")));
    g.drawText("TYROS / PA", 36, 24, 180, 34, juce::Justification::left);
    g.setColour(juce::Colour(0xffff8c24));
    g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
    g.drawText("ARRANGER STYLE ENGINE", 36, 56, 210, 16, juce::Justification::left);

    g.setColour(juce::Colour(0xff1c1f24));
    g.fillRoundedRectangle(32.0f, 368.0f, static_cast<float>(getWidth()) - 64.0f, 222.0f, 6.0f);
    g.setColour(juce::Colour(0xffff8c24));
    g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
    g.drawText("16 TRACKS (TYROS CH9-16: RHY2/DRUM/BASS/CHD1/CHD2/PAD/PHR1/PHR2 | VST2 .DLL & VST3 PER TRACK)", 44, 374, 880, 18, juce::Justification::left);
}

void TyrosArrangerEditor::paintOverChildren(juce::Graphics& g) {
    auto disp = juce::Rectangle<float>(290.0f, 68.0f, 460.0f, 206.0f);
    g.setColour(juce::Colour(0xff090b0e));
    g.fillRoundedRectangle(disp.expanded(4.0f), 6.0f);
    g.setColour(juce::Colour(0xff262a30));
    g.fillRoundedRectangle(disp, 4.0f);

    g.setColour(juce::Colour(0xffff6a00));
    g.fillRect(disp.getX(), disp.getY(), disp.getWidth(), 24.0f);
    g.setColour(juce::Colours::black);
    g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
    g.drawText("TYROS STYLE  |  " + juce::String(processor.isPlaying.load() ? "PLAY" : "STOP"),
               disp.getX() + 10.0f, disp.getY(), 240.0f, 24.0f, juce::Justification::left);
    g.drawText("BPM: " + juce::String(static_cast<int>(processor.tempoBPM.load())),
               disp.getRight() - 110.0f, disp.getY(), 100.0f, 24.0f, juce::Justification::right);

    g.setColour(juce::Colour(0xffff9d3b));
    g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
    g.drawText("STYLE:", disp.getX() + 12.0f, disp.getY() + 34.0f, 70.0f, 18.0f, juce::Justification::left);

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(juce::FontOptions(15.0f).withStyle("Bold")));
    g.drawText(processor.loadedStyleName, disp.getX() + 75.0f, disp.getY() + 32.0f, 370.0f, 22.0f, juce::Justification::left);

    g.setColour(juce::Colour(0xff38b6ff));
    g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
    g.drawText("SECTION: " + getSectionName(processor.currentSection),
               disp.getX() + 12.0f, disp.getY() + 62.0f, 230.0f, 22.0f, juce::Justification::left);

    g.setColour(juce::Colour(0xff00e676));
    g.setFont(juce::Font(juce::FontOptions(26.0f).withStyle("Bold")));
    g.drawText("CHORD: " + processor.currentChord.name,
               disp.getX() + 12.0f, disp.getY() + 94.0f, 436.0f, 36.0f, juce::Justification::left);

    g.setColour(juce::Colours::lightgrey);
    g.setFont(juce::Font(juce::FontOptions(11.0f)));
    g.drawText("Split: " + juce::String(processor.splitPoint.load()) +
               " | VST2/3: " + juce::String(processor.knownPlugins.getNumTypes()) +
               " | Sync: " + juce::String(processor.dawSync.load() ? "DAW CLOCK" : "INTERNAL"),
               disp.getX() + 12.0f, disp.getBottom() - 28.0f, 436.0f, 20.0f, juce::Justification::left);
}

void TyrosArrangerEditor::resized() {
    splitLabel.setBounds(36, 80, 70, 16);
    splitSlider.setBounds(36, 98, 70, 82);

    loadStyBtn.setBounds(118, 86, 150, 26);
    scanPluginsBtn.setBounds(118, 115, 86, 26);
    addFolderBtn.setBounds(207, 115, 61, 26);
    autoFillBtn.setBounds(118, 146, 72, 24);
    dawSyncBtn.setBounds(196, 146, 72, 24);

    tempoLabel.setBounds(775, 72, 100, 16);
    tempoSlider.setBounds(775, 90, 100, 92);
    startStopBtn.setBounds(888, 92, 114, 86);

    int sx = 36;
    int sy = 294;
    for (int i = 0; i < 12; ++i) {
        sectionButtons[i].setBounds(sx, sy, 78, 54);
        sx += 81;
    }

    int tx = 44;
    int tw = 56;
    for (int i = 0; i < 16; ++i) {
        muteButtons[i].setBounds(tx, 398, tw, 24);
        volSliders[i].setBounds(tx + 8, 426, tw - 16, 128);
        pluginSelectButtons[i].setBounds(tx, 558, tw, 24);
        tx += 59;
    }
}
