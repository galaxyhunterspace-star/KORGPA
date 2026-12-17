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
    g.setColour(juce::Colour(0xff299ed6));
    g.fillPath(p);
}

void Pa1000LookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                      float sliderPos, float, float,
                                      const juce::Slider::SliderStyle, juce::Slider&) {
    const float trackX = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float top = static_cast<float>(y) + 5.0f;
    const float bottom = static_cast<float>(y + height) - 5.0f;
    g.setColour(juce::Colour(0xff05070a));
    g.fillRoundedRectangle(trackX - 5.0f, top, 10.0f, bottom - top, 4.0f);
    g.setColour(juce::Colour(0xff59616d));
    g.drawRoundedRectangle(trackX - 5.0f, top, 10.0f, bottom - top, 4.0f, 1.0f);

    const float filledTop = juce::jlimit(top, bottom, sliderPos);
    const float filledH = bottom - filledTop;
    juce::ColourGradient railGlow(juce::Colour(0xff38a9ff), trackX, filledTop,
                                  juce::Colour(0xff1264a6), trackX, bottom, false);
    g.setGradientFill(railGlow);
    g.fillRoundedRectangle(trackX - 2.0f, filledTop, 4.0f, juce::jmax(0.0f, filledH), 2.0f);

    // Machined, raised metal fader cap with a dark bevel and a bright top edge.
    const auto cap = juce::Rectangle<float>(trackX - 14.0f, filledTop - 8.0f, 28.0f, 16.0f);
    g.setColour(juce::Colours::black.withAlpha(0.65f));
    g.fillRoundedRectangle(cap.translated(0.0f, 2.0f), 3.5f);
    juce::ColourGradient capGrad(juce::Colour(0xfff0f3f7), cap.getX(), cap.getY(),
                                 juce::Colour(0xff59616d), cap.getX(), cap.getBottom(), false);
    g.setGradientFill(capGrad);
    g.fillRoundedRectangle(cap, 3.5f);
    g.setColour(juce::Colour(0xff252a31));
    g.drawRoundedRectangle(cap, 3.5f, 1.0f);
    g.setColour(juce::Colours::white.withAlpha(0.88f));
    g.drawHorizontalLine(juce::roundToInt(cap.getY() + 2.0f), cap.getX() + 4.0f, cap.getRight() - 4.0f);
    g.setColour(juce::Colour(0xff313943));
    g.drawHorizontalLine(juce::roundToInt(cap.getCentreY()), cap.getX() + 4.0f, cap.getRight() - 4.0f);
}

void Pa1000LookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                           const juce::Colour&,
                                           bool shouldDrawButtonAsHighlighted,
                                           bool shouldDrawButtonAsDown) {
    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    bool isOn = button.getToggleState();
    bool activeState = isOn || shouldDrawButtonAsDown || static_cast<bool>(button.getProperties()["activeSection"]);

    const auto caption = button.getButtonText().toUpperCase();
    juce::Colour base(0xff202832);
    juce::Colour edge(0xff596675);
    if (caption.contains("MUTE")) {
        base = activeState ? juce::Colour(0xff9f252c) : juce::Colour(0xff25272c);
        edge = activeState ? juce::Colour(0xffff7474) : juce::Colour(0xff515761);
    } else if (caption.contains("SOLO")) {
        base = activeState ? juce::Colour(0xffb77a16) : juce::Colour(0xff252a31);
        edge = activeState ? juce::Colour(0xffffd477) : juce::Colour(0xff59616d);
    } else if (activeState) {
        base = juce::Colour(0xff12699c);
        edge = juce::Colour(0xff54c7ff);
    } else if (shouldDrawButtonAsHighlighted) {
        base = juce::Colour(0xff394654);
    }
    juce::ColourGradient buttonGrad(base.brighter(0.28f), bounds.getX(), bounds.getY(),
                                    base.darker(0.38f), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill(buttonGrad);
    g.fillRoundedRectangle(bounds, 4.0f);
    g.setColour(edge);
    g.drawRoundedRectangle(bounds, 4.0f, 1.0f);
    g.setColour(activeState ? juce::Colour(0xff55e6ff) : juce::Colour(0xff111820));
    g.fillEllipse(bounds.getCentreX() - 2.5f, bounds.getY() + 3.0f, 5.0f, 3.0f);
}

void VstPathsOptionsWindow::ContentComponent::StringListModel::paintListBoxItem(
    int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) {
    if (rowNumber < 0 || rowNumber >= items.size()) return;

    if (rowIsSelected)
        g.fillAll(juce::Colour(0xff299ed6).withAlpha(0.35f));
    else if (rowNumber % 2 == 1)
        g.fillAll(juce::Colour(0xff22262d));

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(juce::FontOptions(12.0f)));
    g.drawText(items[rowNumber], 8, 0, width - 16, height, juce::Justification::centredLeft, true);
}

VstPathsOptionsWindow::ContentComponent::ContentComponent(
    TyrosArrangerProcessor& proc, VstPathsOptionsWindow& owner, std::function<void()> onScanRequested)
    : processor(proc), ownerWindow(owner), scanCallback(std::move(onScanRequested))
{
    setSize(620, 466);

    vst3ListBox.setModel(&vst3Model);
    vst2ListBox.setModel(&vst2Model);

    addAndMakeVisible(addVst3Btn);
    addAndMakeVisible(removeVst3Btn);
    addAndMakeVisible(vst3ListBox);

    addAndMakeVisible(addVst2Btn);
    addAndMakeVisible(removeVst2Btn);
    addAndMakeVisible(clearVst2BlacklistBtn);
    addAndMakeVisible(vst2ListBox);
    const bool vst2Available = processor.isVst2HostingAvailable();
    addVst2Btn.setEnabled(vst2Available);
    removeVst2Btn.setEnabled(vst2Available);
    clearVst2BlacklistBtn.setEnabled(vst2Available);
    vst2ListBox.setEnabled(vst2Available);
    if (!vst2Available) {
        addVst2Btn.setButtonText("VST2 WYMAGA SDK");
        removeVst2Btn.setButtonText("NIEDOSTEPNE");
        clearVst2BlacklistBtn.setButtonText("NIEDOSTEPNE");
    }

    rememberPluginsBtn.setToggleState(processor.isRememberingScannedPlugins(), juce::dontSendNotification);
    rememberPluginsBtn.onClick = [this]() {
        processor.setRememberScannedPlugins(rememberPluginsBtn.getToggleState());
    };
    addAndMakeVisible(rememberPluginsBtn);
    addAndMakeVisible(scanNowBtn);
    addAndMakeVisible(closeBtn);

    addVst3Btn.onClick = [this]() { addFolder(true); };
    addVst2Btn.onClick = [this]() { addFolder(false); };

    removeVst3Btn.onClick = [this]() {
        const int sel = vst3ListBox.getSelectedRow();
        if (sel >= 0) {
            processor.removeScanFolder(true, sel);
            refreshLists();
        }
    };

    removeVst2Btn.onClick = [this]() {
        const int sel = vst2ListBox.getSelectedRow();
        if (sel >= 0) {
            processor.removeScanFolder(false, sel);
            refreshLists();
        }
    };

    clearVst2BlacklistBtn.onClick = [this]() {
        processor.clearVst2ScanBlacklist();
        juce::AlertWindow::showMessageBoxAsync(
            juce::MessageBoxIconType::InfoIcon,
            "Lista pominiętych VST2",
            "Lista pominiętych DLL została wyczyszczona. Przy kolejnym skanowaniu moduły zostaną sprawdzone ponownie.");
    };

    scanNowBtn.onClick = [this]() {
        ownerWindow.setVisible(false);
        if (scanCallback) scanCallback();
    };

    closeBtn.onClick = [this]() {
        ownerWindow.setVisible(false);
    };

    refreshLists();
}

void VstPathsOptionsWindow::ContentComponent::refreshLists() {
    vst3ListBox.updateContent();
    vst3ListBox.repaint();
    vst2ListBox.updateContent();
    vst2ListBox.repaint();
}

void VstPathsOptionsWindow::ContentComponent::addFolder(bool forVst3) {
    if (!forVst3 && !processor.isVst2HostingAvailable()) {
        juce::AlertWindow::showMessageBoxAsync(
            juce::MessageBoxIconType::InfoIcon,
            "VST2 DLL",
            "Ta kompilacja nie zawiera hostingu VST2. Aby go aktywowac, potrzebny jest zewnetrzny, legalnie pozyskany VST2 SDK oraz kompilacja z opcja TYROS_ENABLE_VST2=ON.");
        return;
    }

    const juce::String title = forVst3
        ? "Wybierz folder z instrumentami VST3"
        : "Wybierz folder z instrumentami VST2 (.DLL)";

    folderChooser = std::make_unique<juce::FileChooser>(title, juce::File{});
    folderChooser->launchAsync(
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
        [this, forVst3](const juce::FileChooser& fc) {
            const auto folder = fc.getResult();
            if (folder.isDirectory()) {
                if (forVst3) processor.addVst3ScanFolder(folder);
                else processor.addVst2ScanFolder(folder);
                refreshLists();
            }
        });
}

void VstPathsOptionsWindow::ContentComponent::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xff16191e));

    g.setColour(juce::Colour(0xff55b9e8));
    g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
    g.drawText("SCIEZKI INSTRUMENTOW VST3 (.vst3)", 16, 12, 580, 20, juce::Justification::left);
    const auto vst2Heading = processor.isVst2HostingAvailable()
        ? "SCIEZKI INSTRUMENTOW VST2 (.DLL)"
        : "VST2 DLL — nieaktywne w tej kompilacji (brak SDK)";
    g.drawText(vst2Heading, 16, 198, 580, 20, juce::Justification::left);

    g.setColour(juce::Colour(0xff2a2f38));
    g.drawRect(16, 36, 588, 120);
    g.drawRect(16, 222, 588, 120);
}

void VstPathsOptionsWindow::ContentComponent::resized() {
    addVst3Btn.setBounds(16, 162, 195, 26);
    removeVst3Btn.setBounds(218, 162, 195, 26);
    vst3ListBox.setBounds(17, 37, 586, 118);

    addVst2Btn.setBounds(16, 348, 188, 26);
    removeVst2Btn.setBounds(211, 348, 180, 26);
    clearVst2BlacklistBtn.setBounds(398, 348, 206, 26);
    vst2ListBox.setBounds(17, 223, 586, 118);

    rememberPluginsBtn.setBounds(16, 382, 330, 28);
    scanNowBtn.setBounds(360, 420, 120, 30);
    closeBtn.setBounds(488, 420, 116, 30);
}

VstPathsOptionsWindow::VstPathsOptionsWindow(TyrosArrangerProcessor& proc, std::function<void()> onScanRequested)
    : DocumentWindow("Opcje skanowania instrumentow VST3 / VST2",
                     juce::Colour(0xff16191e),
                     DocumentWindow::closeButton)
{
    content = std::make_unique<ContentComponent>(proc, *this, std::move(onScanRequested));
    setContentNonOwned(content.get(), true);
    setResizable(false, false);
    centreWithSize(getWidth(), getHeight());
    setVisible(true);
}

void VstPathsOptionsWindow::closeButtonPressed() {
    setVisible(false);
}

HostedPluginEditorWindow::HostedPluginEditorWindow(juce::AudioPluginInstance& plugin)
    : DocumentWindow(plugin.getName(), juce::Colours::darkgrey, DocumentWindow::allButtons)
{
    setUsingNativeTitleBar(true);
    setResizable(true, true);
    pluginEditor = plugin.createEditorIfNeeded();

    if (pluginEditor != nullptr) {
        setContentNonOwned(pluginEditor, true);
        const int w = juce::jlimit(420, 1600, pluginEditor->getWidth());
        const int h = juce::jlimit(300, 1200, pluginEditor->getHeight());
        centreWithSize(w, h);
        setVisible(true);
        toFront(true);
    }
}

HostedPluginEditorWindow::~HostedPluginEditorWindow()
{
    // Detach the non-owned editor before its AudioPluginInstance is released.
    setContentNonOwned(nullptr, false);
    pluginEditor = nullptr;
}

void HostedPluginEditorWindow::closeButtonPressed()
{
    // Keep the editor alive so it can be shown again from the track menu.
    setVisible(false);
}

FiveOctaveKeyboard::FiveOctaveKeyboard(std::function<void(int, bool)> noteCallback)
    : callback(std::move(noteCallback))
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

int FiveOctaveKeyboard::getNoteAt(juce::Point<float> pos) const
{
    auto area = getLocalBounds().toFloat();
    if (!area.contains(pos) || area.getWidth() <= 0.0f || area.getHeight() <= 0.0f)
        return -1;

    constexpr int firstMidiNote = 36; // C2
    constexpr int whiteKeyCount = 36; // C2 through B6
    const float whiteWidth = area.getWidth() / static_cast<float>(whiteKeyCount);
    const float blackWidth = whiteWidth * 0.58f;
    const float blackHeight = area.getHeight() * 0.62f;
    static constexpr bool hasBlackAfterWhite[7] = { true, true, false, true, true, true, false };

    // Test the black key on either side of the pointer's white-key column.
    const int column = juce::jlimit(0, whiteKeyCount - 1,
        static_cast<int>(pos.x / whiteWidth));
    for (int candidate = juce::jmax(0, column - 1); candidate <= juce::jmin(whiteKeyCount - 2, column); ++candidate) {
        const int pitchClass = candidate % 7;
        if (!hasBlackAfterWhite[pitchClass])
            continue;
        const float keyStart = (static_cast<float>(candidate) + 1.0f) * whiteWidth - blackWidth * 0.5f;
        if (juce::Rectangle<float>(keyStart, 0.0f, blackWidth, blackHeight).contains(pos)) {
            const int blackOffset = pitchClass == 0 ? 1 : pitchClass == 1 ? 3 :
                                    pitchClass == 3 ? 6 : pitchClass == 4 ? 8 : 10;
            return firstMidiNote + (candidate / 7) * 12 + blackOffset;
        }
    }

    static constexpr int whiteSemitones[7] = { 0, 2, 4, 5, 7, 9, 11 };
    return firstMidiNote + (column / 7) * 12 + whiteSemitones[column % 7];
}

void FiveOctaveKeyboard::updateHeldNote(int newNote)
{
    if (newNote == heldNote)
        return;
    if (heldNote >= 0 && callback)
        callback(heldNote, false);
    heldNote = newNote;
    if (heldNote >= 0 && callback)
        callback(heldNote, true);
    repaint();
}

void FiveOctaveKeyboard::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff08090b));
    g.fillRoundedRectangle(area, 5.0f);
    constexpr int whiteKeyCount = 36;
    const float whiteWidth = area.getWidth() / static_cast<float>(whiteKeyCount);
    const float blackWidth = whiteWidth * 0.58f;
    const float blackHeight = area.getHeight() * 0.62f;
    static constexpr int whiteSemitones[7] = { 0, 2, 4, 5, 7, 9, 11 };
    static constexpr bool hasBlackAfterWhite[7] = { true, true, false, true, true, true, false };

    for (int i = 0; i < whiteKeyCount; ++i) {
        const int note = 36 + (i / 7) * 12 + whiteSemitones[i % 7];
        juce::Rectangle<float> key(i * whiteWidth, 0.0f, whiteWidth, area.getHeight());
        g.setColour(note == heldNote ? juce::Colour(0xffffb35c) : juce::Colour(0xfff0f0eb));
        g.fillRect(key.reduced(0.5f, 0.0f));
        g.setColour(juce::Colour(0xff55585d));
        g.drawRect(key, 0.7f);
        if (i % 7 == 0) {
            g.setColour(juce::Colour(0xff777777));
            g.setFont(juce::Font(juce::FontOptions(9.0f)));
            g.drawText("C" + juce::String(2 + i / 7), key.toNearestInt().withHeight(14).withY(getHeight() - 16),
                       juce::Justification::centred);
        }
    }

    for (int i = 0; i < whiteKeyCount; ++i) {
        const int pc = i % 7;
        if (!hasBlackAfterWhite[pc])
            continue;
        const int note = 37 + (i / 7) * 12 + (pc == 0 ? 0 : pc == 1 ? 2 : pc == 3 ? 5 : pc == 4 ? 7 : 9);
        const float x = (static_cast<float>(i) + 1.0f) * whiteWidth - blackWidth * 0.5f;
        juce::Rectangle<float> key(x, 0.0f, blackWidth, blackHeight);
        g.setColour(note == heldNote ? juce::Colour(0xff55b9e8) : juce::Colour(0xff17191d));
        g.fillRoundedRectangle(key, 2.0f);
        g.setColour(juce::Colour(0xff050607));
        g.drawRoundedRectangle(key, 2.0f, 0.8f);
    }
}

void FiveOctaveKeyboard::mouseDown(const juce::MouseEvent& e) { updateHeldNote(getNoteAt(e.position)); }
void FiveOctaveKeyboard::mouseDrag(const juce::MouseEvent& e) { updateHeldNote(getNoteAt(e.position)); }
void FiveOctaveKeyboard::mouseUp(const juce::MouseEvent&) { updateHeldNote(-1); }
void FiveOctaveKeyboard::mouseExit(const juce::MouseEvent&) { updateHeldNote(-1); }

TyrosArrangerEditor::TyrosArrangerEditor(TyrosArrangerProcessor& p)
    : AudioProcessorEditor(&p), processor(p),
      pianoKeyboard([this](int note, bool isDown) { processor.handleVirtualKeyNote(note, isDown); })
{
    setResizable(true, true);
    setResizeLimits(1120, 490, 2600, 1138);
    getConstrainer()->setFixedAspectRatio(1600.0 / 700.0);

    // Start large while respecting the available desktop work area. The user
    // can still resize the plug-in down to the configured minimum size.
    int initialWidth = 1600;
    if (auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) {
        const auto workArea = display->userArea;
        if (workArea.getWidth() > 0 && workArea.getHeight() > 0) {
            const int widthByDesktop = juce::roundToInt(workArea.getWidth() * 0.92f);
            const int widthByHeight = juce::roundToInt(workArea.getHeight() * 0.90f * (1600.0f / 700.0f));
            initialWidth = juce::jlimit(1120, 2400, juce::jmin(widthByDesktop, widthByHeight));
        }
    }
    const int initialHeight = juce::roundToInt(initialWidth * (700.0f / 1600.0f));
    setSize(initialWidth, initialHeight);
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
    tempoLabel.setColour(juce::Label::textColourId, juce::Colour(0xff55b9e8));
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
    splitLabel.setColour(juce::Label::textColourId, juce::Colour(0xff55b9e8));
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
                    if (processor.styParser.loadFromFile(file)) {
                        processor.loadedStyleName = file.getFileName();
                        static const char* roles[16] = {
                            "CH 1", "CH 2", "CH 3", "CH 4", "CH 5", "CH 6", "CH 7", "CH 8",
                            "RHY1", "RHY2", "BASS", "CHD1", "CHD2", "PAD", "PHR1", "PHR2"
                        };
                        for (int ch = 0; ch < 16; ++ch) {
                            const int program = processor.styParser.programByChannel[static_cast<size_t>(ch)];
                            juce::String label = roles[ch];
                            if (program >= 0)
                                label += " PC " + juce::String(program + 1);
                            trackNameLabels[static_cast<size_t>(ch)].setText(label, juce::dontSendNotification);
                        }
                    } else {
                        processor.loadedStyleName = "Blad odczytu stylu";
                        juce::AlertWindow::showMessageBoxAsync(
                            juce::MessageBoxIconType::WarningIcon,
                            "Blad importu stylu (.sty)",
                            "Nie udalo sie wczytac stylu: " + file.getFileName() +
                            "\nPowod: " + processor.styParser.lastDiagnostic
                        );
                    }
                }
            });
    };

    addAndMakeVisible(scanPluginsBtn);
    scanPluginsBtn.onClick = [this]() {
        triggerAsyncScan();
    };

    addAndMakeVisible(vstOptionsBtn);
    vstOptionsBtn.onClick = [this]() {
        openVstOptionsDialog();
    };

    liveTrackLabel.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
    liveTrackLabel.setColour(juce::Label::textColourId, juce::Colour(0xff55b9e8));
    addAndMakeVisible(liveTrackLabel);
    static const char* liveNames[16] = {"T1", "T2", "T3", "T4", "T5", "T6", "T7", "T8", "RHY1", "RHY2", "BASS", "CHD1", "CHD2", "PAD", "PHR1", "PHR2"};
    for (int i = 0; i < 16; ++i) liveTrackSelector.addItem(liveNames[i], i + 1);
    liveTrackSelector.setSelectedId(processor.liveInputTrack.load() + 1, juce::dontSendNotification);
    liveTrackSelector.onChange = [this]() {
        const int idx = liveTrackSelector.getSelectedId() - 1;
        if (idx >= 0 && idx < 16) processor.liveInputTrack.store(idx);
        recordArmBtn.setToggleState(processor.tracks[juce::jmax(0, idx)].recordArmed.load(), juce::dontSendNotification);
    };
    addAndMakeVisible(liveTrackSelector);
    recordArmBtn.onClick = [this]() {
        const int idx = juce::jlimit(0, 15, processor.liveInputTrack.load());
        processor.tracks[idx].recordArmed.store(recordArmBtn.getToggleState());
    };
    addAndMakeVisible(recordArmBtn);
    exportMidiBtn.onClick = [this]() {
        const int idx = juce::jlimit(0, 15, processor.liveInputTrack.load());
        fileChooser = std::make_unique<juce::FileChooser>("Zapisz nagrane MIDI", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Tyros-Track-" + juce::String(idx + 1) + ".mid"), "*.mid");
        fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
            [this, idx](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file != juce::File{}) {
                    if (!file.hasFileExtension("mid")) file = file.withFileExtension("mid");
                    const bool ok = processor.exportRecordedMidi(idx, file);
                    juce::AlertWindow::showMessageBoxAsync(ok ? juce::MessageBoxIconType::InfoIcon : juce::MessageBoxIconType::WarningIcon,
                        "Eksport MIDI", ok ? "Zapisano plik MIDI." : "Brak nagranych nut albo nie udalo sie zapisac pliku.");
                }
            });
    };
    addAndMakeVisible(exportMidiBtn);
    addAndMakeVisible(pianoKeyboard);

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
        "RHY1", "RHY2", "BASS", "CHD1", "CHD2", "PAD", "PHR1", "PHR2"
    };

    for (int i = 0; i < 16; ++i) {
        trackNameLabels[i].setText(trackNames[i], juce::dontSendNotification);
        trackNameLabels[i].setJustificationType(juce::Justification::centred);
        trackNameLabels[i].setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
        trackNameLabels[i].setColour(juce::Label::textColourId, juce::Colour(0xffdce7f2));
        addAndMakeVisible(trackNameLabels[i]);

        soloButtons[i].setColour(juce::TextButton::textColourOffId, juce::Colour(0xffdbe7f3));
        soloButtons[i].setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        soloButtons[i].setButtonText("SOLO");
        soloButtons[i].setToggleState(processor.tracks[i].solo.load(), juce::dontSendNotification);
        soloButtons[i].onClick = [this, i]() {
            processor.tracks[i].solo.store(soloButtons[i].getToggleState());
        };
        addAndMakeVisible(soloButtons[i]);

        muteButtons[i].setColour(juce::TextButton::textColourOffId, juce::Colour(0xffdbe7f3));
        muteButtons[i].setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        muteButtons[i].setButtonText("MUTE");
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

        pluginSelectButtons[i].setColour(juce::TextButton::textColourOffId, juce::Colour(0xffa9dfff));
        pluginSelectButtons[i].setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        pluginSelectButtons[i].setButtonText(processor.tracks[i].hostedPluginName);
        pluginSelectButtons[i].onClick = [this, i]() {
            openPluginMenuForTrack(i);
        };
        addAndMakeVisible(pluginSelectButtons[i]);
    }

    startTimerHz(15);
}

TyrosArrangerEditor::~TyrosArrangerEditor() {
    for (auto& window : pluginEditorWindows)
        window.reset();
    optionsWindow.reset();
    setLookAndFeel(nullptr);
    removeKeyListener(this);
}

void TyrosArrangerEditor::triggerAsyncScan() {
    scanPluginsBtn.setEnabled(false);
    scanPluginsBtn.setButtonText("SCANNING...");

    juce::Component::SafePointer<TyrosArrangerEditor> safeThis(this);
    juce::Thread::launch([safeThis]() {
        if (safeThis == nullptr) return;
        safeThis->processor.scanPlugins();
        juce::MessageManager::callAsync([safeThis]() {
            if (safeThis == nullptr) return;
            safeThis->scanPluginsBtn.setEnabled(true);
            safeThis->scanPluginsBtn.setButtonText("SCAN VSTi");
            juce::String msg = "Znaleziono instrumentow VSTi (VST3/VST2): "
                + juce::String(safeThis->processor.knownPlugins.getNumTypes());
            if (safeThis->processor.lastPluginError.isNotEmpty())
                msg += "\n\n" + safeThis->processor.lastPluginError;
            juce::AlertWindow::showMessageBoxAsync(
                juce::MessageBoxIconType::InfoIcon,
                "Skanowanie instrumentow VSTi",
                msg
            );
        });
    });
}

void TyrosArrangerEditor::openVstOptionsDialog() {
    juce::Component::SafePointer<TyrosArrangerEditor> safeThis(this);
    optionsWindow = std::make_unique<VstPathsOptionsWindow>(processor, [safeThis]() {
        if (safeThis != nullptr)
            safeThis->triggerAsyncScan();
    });
}

void TyrosArrangerEditor::openPluginEditorForTrack(int trackIndex) {
    if (trackIndex < 0 || trackIndex >= static_cast<int>(processor.tracks.size()))
        return;

    auto* plugin = processor.tracks[trackIndex].pluginInstance.get();
    if (plugin == nullptr)
        return;

    if (pluginEditorWindows[trackIndex] == nullptr)
        pluginEditorWindows[trackIndex] = std::make_unique<HostedPluginEditorWindow>(*plugin);

    auto& window = pluginEditorWindows[trackIndex];
    if (!window->hasPluginEditor()) {
        window.reset();
        juce::AlertWindow::showMessageBoxAsync(
            juce::MessageBoxIconType::InfoIcon,
            "Interfejs instrumentu",
            "Ten instrument nie udostepnia wlasnego okna graficznego.");
        return;
    }

    window->setVisible(true);
    window->toFront(true);
}

void TyrosArrangerEditor::openPluginMenuForTrack(int trackIndex) {
    if (trackIndex < 0 || trackIndex >= static_cast<int>(processor.tracks.size()))
        return;

    juce::PopupMenu menu;
    const bool hasLoadedPlugin = processor.tracks[trackIndex].pluginInstance != nullptr;
    menu.addItem(1, "Wbudowane brzmienie (INT)", true, !hasLoadedPlugin);
    menu.addItem(3, "Otworz okno instrumentu / wybierz brzmienie", hasLoadedPlugin);
    menu.addSeparator();

    std::vector<juce::PluginDescription> instrumentDescriptions;
    const int numTypes = processor.knownPlugins.getNumTypes();
    if (numTypes == 0) {
        menu.addItem(2, "Brak zeskanowanych instrumentow (kliknij SCAN VSTi)", false);
    } else {
        for (const auto& desc : processor.knownPlugins.getTypes()) {
            if (!TyrosArrangerProcessor::isInstrumentPlugin(desc))
                continue;

            const bool isSelected = (processor.tracks[trackIndex].hostedPluginName == desc.name && hasLoadedPlugin);
            const int itemId = 100 + static_cast<int>(instrumentDescriptions.size());
            const juce::String label = desc.name + " [" + desc.pluginFormatName + "]";
            menu.addItem(itemId, label, true, isSelected);
            instrumentDescriptions.push_back(desc);
        }
    }

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&pluginSelectButtons[trackIndex]),
        [this, trackIndex, instrumentDescriptions = std::move(instrumentDescriptions)](int result) {
            if (result == 1) {
                pluginEditorWindows[trackIndex].reset();
                processor.clearPluginForTrack(trackIndex);
                pluginSelectButtons[trackIndex].setButtonText("INT");
                return;
            }

            if (result == 3) {
                openPluginEditorForTrack(trackIndex);
                return;
            }

            if (result >= 100) {
                const int targetIndex = result - 100;
                if (targetIndex < 0 || targetIndex >= static_cast<int>(instrumentDescriptions.size()))
                    return;

                const auto desc = instrumentDescriptions[static_cast<size_t>(targetIndex)];
                // Detach the old editor before the worker thread can replace its instance.
                pluginEditorWindows[trackIndex].reset();
                pluginSelectButtons[trackIndex].setButtonText("Ladowanie...");

                juce::Component::SafePointer<TyrosArrangerEditor> safeThis(this);
                const bool accepted = processor.loadPluginForTrack(trackIndex, desc,
                    [safeThis, trackIndex, desc](bool succeeded, juce::String error) {
                        if (safeThis == nullptr) return;
                        if (succeeded) {
                            // Loading the instrument and opening its optional GUI are
                            // separate operations. A faulty editor must not abort loading.
                            safeThis->pluginSelectButtons[trackIndex].setButtonText(desc.name);
                        } else {
                            safeThis->pluginSelectButtons[trackIndex].setButtonText(
                                safeThis->processor.tracks[trackIndex].hostedPluginName);
                            juce::AlertWindow::showMessageBoxAsync(
                                juce::MessageBoxIconType::WarningIcon,
                                "Blad wczytania instrumentu",
                                error.isNotEmpty() ? error : ("Nie udalo sie zaladowac instrumentu: " + desc.name));
                        }
                    });

                if (!accepted) {
                    pluginSelectButtons[trackIndex].setButtonText(processor.tracks[trackIndex].hostedPluginName);
                    juce::AlertWindow::showMessageBoxAsync(
                        juce::MessageBoxIconType::WarningIcon,
                        "Nie mozna wczytac instrumentu",
                        processor.lastPluginError);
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
    for (int i = 0; i < 16; ++i) {
        const float amplitude = juce::jmax(0.0f, processor.tracks[i].outputLevel.load());
        const float db = amplitude > 0.000001f ? 20.0f * std::log10(amplitude) : -72.0f;
        // A hardware-style dB scale: silence at the bottom, 0 dBFS at the top.
        const float level = juce::jlimit(0.0f, 1.0f, (db + 54.0f) / 54.0f);
        meterPeakHold[static_cast<size_t>(i)] = juce::jmax(level, meterPeakHold[static_cast<size_t>(i)] - 0.012f);
    }
    const int liveTrack = juce::jlimit(0, 15, processor.liveInputTrack.load());
    recordArmBtn.setToggleState(processor.tracks[liveTrack].recordArmed.load(), juce::dontSendNotification);
    recordArmBtn.setButtonText(processor.tracks[liveTrack].recordArmed.load() ? "RECORDING" : "REC ARM");
    for (int i = 0; i < 12; ++i) {
        bool isCurrent = (static_cast<int>(processor.currentSection) == i);
        sectionButtons[i].getProperties().set("activeSection", isCurrent);
        sectionButtons[i].repaint();
    }
    startStopBtn.getProperties().set("activeSection", processor.isPlaying.load());
    startStopBtn.repaint();
    repaint();
}

void TyrosArrangerEditor::paint(juce::Graphics& g) {
    const float scale = juce::jmin(getWidth() / 1600.0f, getHeight() / 700.0f);
    const float ox = (getWidth() - 1600.0f * scale) * 0.5f;
    const float oy = (getHeight() - 700.0f * scale) * 0.5f;
    g.addTransform(juce::AffineTransform(scale, 0.0f, ox, 0.0f, scale, oy));
    juce::ColourGradient chassisGrad(juce::Colour(0xff454e59), 0.0f, 0.0f,
                                   juce::Colour(0xff171d25), 0.0f, 700.0f, false);
    g.setGradientFill(chassisGrad);
    g.fillAll();

    auto body = juce::Rectangle<float>(18.0f, 12.0f, 1564.0f, 676.0f);
    g.setColour(juce::Colours::black.withAlpha(0.7f));
    g.fillRoundedRectangle(body.translated(0.0f, 5.0f), 12.0f);
    juce::ColourGradient bodyGrad(juce::Colour(0xff252d37), body.getX(), body.getY(),
                                  juce::Colour(0xff0d131a), body.getX(), body.getBottom(), false);
    g.setGradientFill(bodyGrad);
    g.fillRoundedRectangle(body, 12.0f);
    g.setColour(juce::Colour(0xff758392));
    g.drawRoundedRectangle(body, 12.0f, 1.6f);
    g.setColour(juce::Colour(0xff080c11));
    g.drawRoundedRectangle(body.reduced(5.0f), 9.0f, 1.0f);

    // Hardware-style inset panels and brushed-metal separators.
    auto panel = [&g](juce::Rectangle<float> r, juce::String caption) {
        g.setColour(juce::Colour(0xff070b10));
        g.fillRoundedRectangle(r.translated(0.0f, 2.0f), 7.0f);
        juce::ColourGradient pg(juce::Colour(0xff222b36), r.getX(), r.getY(),
                                juce::Colour(0xff111820), r.getX(), r.getBottom(), false);
        g.setGradientFill(pg);
        g.fillRoundedRectangle(r, 7.0f);
        g.setColour(juce::Colour(0xff465463));
        g.drawRoundedRectangle(r, 7.0f, 1.0f);
        g.setColour(juce::Colour(0xff9db0c2));
        g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
        g.drawText(caption, r.toNearestInt().reduced(10, 4).removeFromTop(15), juce::Justification::left);
    };
    panel({28.0f, 48.0f, 430.0f, 112.0f}, "STYLE / PERFORMANCE CONTROL");
    panel({478.0f, 42.0f, 610.0f, 118.0f}, "MAIN DISPLAY");
    panel({1370.0f, 48.0f, 202.0f, 112.0f}, "TEMPO / TRANSPORT");
    panel({28.0f, 208.0f, 1544.0f, 306.0f}, "STYLE PARTS  /  CHANNEL MIXER");
    panel({22.0f, 530.0f, 1556.0f, 146.0f}, "FIVE-OCTAVE KEYBOARD  |  C2 – C7");

    // Small recessed fasteners emphasize the instrument chassis.
    for (auto pt : {juce::Point<float>(28, 26), juce::Point<float>(1572, 26),
                    juce::Point<float>(28, 674), juce::Point<float>(1572, 674)}) {
        g.setColour(juce::Colour(0xff090d12)); g.fillEllipse(pt.x - 4.0f, pt.y - 4.0f, 8.0f, 8.0f);
        g.setColour(juce::Colour(0xff8995a2)); g.drawLine(pt.x - 2.0f, pt.y, pt.x + 2.0f, pt.y, 1.0f);
    }

    g.setColour(juce::Colour(0xffeef5fb));
    g.setFont(juce::Font(juce::FontOptions(26.0f).withStyle("Bold")));
    g.drawText("TYROS ARRANGER", 36, 24, 280, 34, juce::Justification::left);
    g.setColour(juce::Colour(0xff63caff));
    g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
    g.drawText("ARRANGER STYLE ENGINE", 36, 56, 210, 16, juce::Justification::left);

    g.setColour(juce::Colour(0xff61caff));
    g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
    g.setColour(juce::Colour(0xff61caff));
    g.drawText("C2                                      C3                                      C4                                      C5                                      C6                                      C7", 36, 548, 1500, 18, juce::Justification::centred);
}

void TyrosArrangerEditor::paintOverChildren(juce::Graphics& g) {
    const float scale = juce::jmin(getWidth() / 1600.0f, getHeight() / 700.0f);
    const float ox = (getWidth() - 1600.0f * scale) * 0.5f;
    const float oy = (getHeight() - 700.0f * scale) * 0.5f;
    g.addTransform(juce::AffineTransform(scale, 0.0f, ox, 0.0f, scale, oy));

    // Per-track post-fader activity meters. The processor publishes smoothed peak levels.
    for (int i = 0; i < 16; ++i) {
        const float amplitude = juce::jmax(0.0f, processor.tracks[i].outputLevel.load());
        const float db = amplitude > 0.000001f ? 20.0f * std::log10(amplitude) : -72.0f;
        const float level = juce::jlimit(0.0f, 1.0f, (db + 54.0f) / 54.0f);
        const float x = 32.0f + static_cast<float>(i) * 96.0f + 69.0f;
        const float y = 288.0f;
        const float w = 9.0f;
        const float h = 122.0f;
        g.setColour(juce::Colour(0xff080a0c));
        g.fillRoundedRectangle(x, y, w, h, 3.0f);
        // Segmented LED ladder: green, amber and red zones like a hardware mixer.
        constexpr int segments = 24;
        const float gap = 1.8f;
        const float segmentH = (h - gap * (segments - 1)) / static_cast<float>(segments);
        const int lit = juce::jlimit(0, segments, juce::roundToInt(level * segments));
        for (int seg = 0; seg < segments; ++seg) {
            const float sy = y + h - segmentH - seg * (segmentH + gap);
            const bool on = seg >= segments - lit;
            const float portion = static_cast<float>(seg) / static_cast<float>(segments);
            const auto led = portion > 0.88f ? juce::Colour(0xfff04444)
                           : portion > 0.68f ? juce::Colour(0xffffc247)
                                             : juce::Colour(0xff36db83);
            g.setColour(on ? led : juce::Colour(0xff26313a));
            g.fillRoundedRectangle(x, sy, w, segmentH, 1.2f);
        }
        g.setColour(juce::Colour(0xff8292a2));
        for (int mark = 1; mark < 4; ++mark)
            g.drawHorizontalLine(juce::roundToInt(y + h * mark / 4.0f), x - 3.0f, x + w + 3.0f);
        const float peakY = y + h - h * juce::jlimit(0.0f, 1.0f, meterPeakHold[static_cast<size_t>(i)]);
        g.setColour(juce::Colours::white.withAlpha(0.95f));
        g.drawHorizontalLine(juce::roundToInt(peakY), x - 2.0f, x + w + 2.0f);
    }

    auto disp = juce::Rectangle<float>(500.0f, 52.0f, 566.0f, 96.0f);
    const auto dispInt = disp.toNearestInt();
    g.setColour(juce::Colour(0xff05080c));
    g.fillRoundedRectangle(disp.expanded(4.0f), 6.0f);
    juce::ColourGradient screenGrad(juce::Colour(0xff172c3c), disp.getX(), disp.getY(),
                                    juce::Colour(0xff09131d), disp.getX(), disp.getBottom(), false);
    g.setGradientFill(screenGrad);
    g.fillRoundedRectangle(disp, 4.0f);
    g.setColour(juce::Colour(0xff238cc3));
    g.fillRect(disp.getX(), disp.getY(), disp.getWidth(), 20.0f);
    g.setColour(juce::Colours::black);
    g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
    g.drawText("TYROS STYLE  |  " + juce::String(processor.isPlaying.load() ? "PLAY" : "STOP"),
               dispInt.getX() + 10, dispInt.getY(), 240, 24, juce::Justification::left);
    g.drawText("BPM: " + juce::String(static_cast<int>(processor.tempoBPM.load())),
               dispInt.getRight() - 110, dispInt.getY(), 100, 20, juce::Justification::right);

    g.setColour(juce::Colour(0xff6bcfff));
    g.setFont(juce::Font(juce::FontOptions(12.0f).withStyle("Bold")));
    g.drawText("STYLE:", dispInt.getX() + 12, dispInt.getY() + 25, 70, 16, juce::Justification::left);

    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(juce::FontOptions(15.0f).withStyle("Bold")));
    g.drawText(processor.loadedStyleName, dispInt.getX() + 75, dispInt.getY() + 23, 470, 20, juce::Justification::left);

    g.setColour(juce::Colour(0xff38b6ff));
    g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
    g.drawText("SECTION: " + getSectionName(processor.currentSection),
               dispInt.getX() + 12, dispInt.getY() + 39, 250, 16, juce::Justification::left);

    g.setColour(juce::Colour(0xff65f0b0));
    g.setFont(juce::Font(juce::FontOptions(26.0f).withStyle("Bold")));
    g.drawText("CHORD: " + processor.currentChord.name,
               dispInt.getX() + 280, dispInt.getY() + 36, 270, 30, juce::Justification::left);

    g.setColour(juce::Colours::lightgrey);
    g.setFont(juce::Font(juce::FontOptions(11.0f)));
    g.drawText("Split: " + juce::String(processor.splitPoint.load()) +
               " | VSTi: " + juce::String(processor.knownPlugins.getNumTypes()) +
               " | Sync: " + juce::String(processor.dawSync.load() ? "DAW CLOCK" : "INTERNAL"),
               dispInt.getX() + 12, dispInt.getBottom() - 17, 530, 14, juce::Justification::left);
}

void TyrosArrangerEditor::resized() {
    // Compact, extra-wide keyboard layout: upper controls are arranged in one shallow horizontal band.
    const float scale = juce::jmin(getWidth() / 1600.0f, getHeight() / 700.0f);
    const float ox = (getWidth() - 1600.0f * scale) * 0.5f;
    const float oy = (getHeight() - 700.0f * scale) * 0.5f;
    auto bounds = [scale, ox, oy](int x, int y, int w, int h) {
        return juce::Rectangle<int>(juce::roundToInt(ox + x * scale),
                                    juce::roundToInt(oy + y * scale),
                                    juce::roundToInt(w * scale),
                                    juce::roundToInt(h * scale));
    };

    // Left: style loading, split and performance/MIDI controls in compact rows.
    splitLabel.setBounds(bounds(40, 66, 70, 14));
    splitSlider.setBounds(bounds(34, 78, 82, 68));
    loadStyBtn.setBounds(bounds(130, 66, 142, 23));
    scanPluginsBtn.setBounds(bounds(280, 66, 82, 23));
    vstOptionsBtn.setBounds(bounds(370, 66, 80, 23));
    autoFillBtn.setBounds(bounds(130, 94, 92, 21));
    dawSyncBtn.setBounds(bounds(226, 94, 82, 21));
    liveTrackLabel.setBounds(bounds(130, 119, 112, 13));
    liveTrackSelector.setBounds(bounds(244, 116, 92, 22));
    recordArmBtn.setBounds(bounds(342, 116, 108, 22));
    exportMidiBtn.setBounds(bounds(130, 140, 126, 18));

    // Center: main display occupies the broad central space, without increasing panel height.
    // Display itself is painted at x=500..1066 and y=62..170.

    // Right: tempo and transport share a single compact horizontal group.
    tempoLabel.setBounds(bounds(1380, 66, 78, 14));
    tempoSlider.setBounds(bounds(1374, 78, 86, 68));
    startStopBtn.setBounds(bounds(1470, 72, 92, 62));

    // Twelve style sections run in one broad, shallow row beneath the top control strip.
    int sx = 36;
    for (int i = 0; i < 12; ++i) {
        sectionButtons[i].setBounds(bounds(sx, 166, 118, 34));
        sx += 126;
    }

    // Mixer is shorter; all sixteen strips remain evenly distributed across the full width.
    for (int i = 0; i < 16; ++i) {
        const int tx = 32 + i * 96;
        trackNameLabels[i].setBounds(bounds(tx, 236, 82, 16));
        soloButtons[i].setBounds(bounds(tx, 254, 39, 18));
        muteButtons[i].setBounds(bounds(tx + 42, 254, 40, 18));
        volSliders[i].setBounds(bounds(tx + 12, 278, 42, 132));
        pluginSelectButtons[i].setBounds(bounds(tx, 418, 82, 24));
    }
    pianoKeyboard.setBounds(bounds(24, 556, 1552, 108));
}
