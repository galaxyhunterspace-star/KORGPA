#include "PluginEditor.h"

juce::Font Pa1000LookAndFeel::getTextButtonFont(juce::TextButton&, int buttonHeight) {
    const float fontHeight = juce::jlimit(7.5f, 12.5f, static_cast<float>(buttonHeight) * 0.48f);
    return juce::Font(juce::FontOptions(fontHeight).withStyle("Bold"));
}

void Pa1000LookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                       float sliderPosProportional, float rotaryStartAngle,
                                       float rotaryEndAngle, juce::Slider&) {
    const float radius = static_cast<float>(juce::jmin(width, height)) * 0.40f;
    const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.46f;
    const float d = radius * 2.0f;
    const float left = cx - radius, top = cy - radius;

    g.setColour(juce::Colours::black.withAlpha(0.75f));
    g.fillEllipse(left - 3.0f, top + 3.0f, d + 6.0f, d + 6.0f);
    juce::ColourGradient bezel(juce::Colour(0xff4b5c70), left, top,
                               juce::Colour(0xff141b24), left + d, top + d, false);
    g.setGradientFill(bezel); g.fillEllipse(left - 2.0f, top - 2.0f, d + 4.0f, d + 4.0f);

    juce::ColourGradient face(juce::Colour(0xff232d3b), left, top,
                              juce::Colour(0xff0b0f14), left + d, top + d, false);
    g.setGradientFill(face); g.fillEllipse(left, top, d, d);

    const float start = rotaryStartAngle, end = rotaryEndAngle;
    for (int i = 0; i <= 20; ++i) {
        const float t = static_cast<float>(i) / 20.0f;
        const float a = start + t * (end - start);
        const float r1 = radius + 4.5f, r2 = radius + (i % 5 == 0 ? 10.0f : 7.5f);
        const auto p1 = juce::Point<float>(cx + std::cos(a) * r1, cy + std::sin(a) * r1);
        const auto p2 = juce::Point<float>(cx + std::cos(a) * r2, cy + std::sin(a) * r2);
        g.setColour(t <= sliderPosProportional ? juce::Colour(0xff38bdf8) : juce::Colour(0xff485668));
        g.drawLine(p1.x, p1.y, p2.x, p2.y, i % 5 == 0 ? 2.0f : 1.0f);
    }

    const float a = start + sliderPosProportional * (end - start);
    const juce::Point<float> tip(cx + std::cos(a) * radius * 0.72f, cy + std::sin(a) * radius * 0.72f);
    g.setColour(juce::Colour(0xff38bdf8));
    g.drawLine(cx, cy, tip.x, tip.y, 3.0f);
    g.setColour(juce::Colour(0xffe2f1ff));
    g.fillEllipse(cx - 3.0f, cy - 3.0f, 6.0f, 6.0f);
}

void Pa1000LookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                      float sliderPos, float, float,
                                      const juce::Slider::SliderStyle, juce::Slider&) {
    const float trackX = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float top = static_cast<float>(y) + 5.0f;
    const float bottom = static_cast<float>(y + height) - 5.0f;
    g.setColour(juce::Colour(0xff070a0e));
    g.fillRoundedRectangle(trackX - 4.5f, top, 9.0f, bottom - top, 4.0f);
    g.setColour(juce::Colour(0xff2b3746));
    g.drawRoundedRectangle(trackX - 4.5f, top, 9.0f, bottom - top, 4.0f, 1.0f);

    const float filledTop = juce::jlimit(top, bottom, sliderPos);
    const float filledH = bottom - filledTop;
    juce::ColourGradient railGlow(juce::Colour(0xff38bdf8), trackX, filledTop,
                                  juce::Colour(0xff0ea5e9), trackX, bottom, false);
    g.setGradientFill(railGlow);
    g.fillRoundedRectangle(trackX - 1.8f, filledTop, 3.6f, juce::jmax(0.0f, filledH), 2.0f);

    const auto cap = juce::Rectangle<float>(trackX - 13.0f, filledTop - 6.5f, 26.0f, 13.0f);
    g.setColour(juce::Colours::black.withAlpha(0.65f));
    g.fillRoundedRectangle(cap.translated(0.0f, 2.0f), 3.5f);
    g.setColour(juce::Colour(0xffdce6f0));
    g.fillRoundedRectangle(cap, 3.5f);
    g.setColour(juce::Colour(0xff11161d));
    g.drawRoundedRectangle(cap, 3.5f, 1.0f);
}

void Pa1000LookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                           const juce::Colour&,
                                           bool shouldDrawButtonAsHighlighted,
                                           bool shouldDrawButtonAsDown) {
    auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
    const bool active = button.getToggleState() || shouldDrawButtonAsDown
                        || static_cast<bool>(button.getProperties()["activeSection"]);
    const auto caption = button.getButtonText().toUpperCase();

    juce::Colour base(0xff171d26), rim(0xff344152), glow(0xff38bdf8);
    if (caption.contains("MUTE") || caption == "M") {
        base = active ? juce::Colour(0xff4c1820) : juce::Colour(0xff1b222c);
        rim  = active ? juce::Colour(0xfff43f5e) : juce::Colour(0xff364252);
        glow = juce::Colour(0xfff43f5e);
    } else if (caption.contains("SOLO") || caption == "S") {
        base = active ? juce::Colour(0xff4a3512) : juce::Colour(0xff1b222c);
        rim  = active ? juce::Colour(0xfff59e0b) : juce::Colour(0xff364252);
        glow = juce::Colour(0xfff59e0b);
    } else if (caption.contains("FILL")) {
        base = active ? juce::Colour(0xff4a3512) : juce::Colour(0xff231f19);
        rim  = active ? juce::Colour(0xfff59e0b) : juce::Colour(0xff7c5c2e);
        glow = juce::Colour(0xfff59e0b);
    } else if (caption.contains("START") || caption.contains("REC")) {
        base = active ? juce::Colour(0xff0f3d2e) : juce::Colour(0xff171e28);
        rim  = active ? juce::Colour(0xff34d399) : juce::Colour(0xff3a485a);
        glow = juce::Colour(0xff34d399);
    } else if (active) {
        base = juce::Colour(0xff133144);
        rim  = juce::Colour(0xff38bdf8);
    } else if (shouldDrawButtonAsHighlighted) {
        base = base.brighter(0.22f);
    }

    const float radius = juce::jmin(bounds.getHeight() * 0.5f, 9.0f);
    g.setColour(base);
    g.fillRoundedRectangle(bounds, radius);
    g.setColour(rim);
    g.drawRoundedRectangle(bounds, radius, active ? 1.4f : 1.0f);

    if (active) {
        g.setColour(glow);
        g.fillEllipse(bounds.getX() + 9.0f, bounds.getCentreY() - 3.0f, 6.0f, 6.0f);
    }
}

void VstPathsOptionsWindow::ContentComponent::StringListModel::paintListBoxItem(
    int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) {
    if (rowNumber < 0 || rowNumber >= items.size()) return;
    if (rowIsSelected) g.fillAll(juce::Colour(0xff38bdf8).withAlpha(0.30f));
    else if (rowNumber % 2 == 1) g.fillAll(juce::Colour(0xff1b222c));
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
    addAndMakeVisible(addVst3Btn); addAndMakeVisible(removeVst3Btn); addAndMakeVisible(vst3ListBox);
    addAndMakeVisible(addVst2Btn); addAndMakeVisible(removeVst2Btn); addAndMakeVisible(vst2ListBox);
    addVst2Btn.setEnabled(false); removeVst2Btn.setEnabled(false); vst2ListBox.setEnabled(false);

    rememberPluginsBtn.setToggleState(processor.isRememberingScannedPlugins(), juce::dontSendNotification);
    rememberPluginsBtn.onClick = [this]() { processor.setRememberScannedPlugins(rememberPluginsBtn.getToggleState()); };
    addAndMakeVisible(rememberPluginsBtn);
    addAndMakeVisible(scanNowBtn);
    addAndMakeVisible(closeBtn);

    addVst3Btn.onClick = [this]() { addFolder(true); };
    addVst2Btn.onClick = [this]() { addFolder(false); };
    removeVst3Btn.onClick = [this]() { const int s = vst3ListBox.getSelectedRow(); if (s >= 0) { processor.removeScanFolder(true, s); refreshLists(); } };
    removeVst2Btn.onClick = [this]() { const int s = vst2ListBox.getSelectedRow(); if (s >= 0) { processor.removeScanFolder(false, s); refreshLists(); } };
    scanNowBtn.onClick = [this]() { ownerWindow.setVisible(false); if (scanCallback) scanCallback(); };
    closeBtn.onClick = [this]() { ownerWindow.setVisible(false); };
    refreshLists();
}

void VstPathsOptionsWindow::ContentComponent::refreshLists() {
    vst3ListBox.updateContent(); vst3ListBox.repaint();
    vst2ListBox.updateContent(); vst2ListBox.repaint();
}

void VstPathsOptionsWindow::ContentComponent::addFolder(bool forVst3) {
    const juce::String title = forVst3 ? "Wybierz folder z instrumentami VST3" : "Skanowanie VST2 DLL jest wyłączone.";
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
    g.fillAll(juce::Colour(0xff10151c));
    g.setColour(juce::Colour(0xff38bdf8));
    g.setFont(juce::Font(juce::FontOptions(13.0f).withStyle("Bold")));
    g.drawText("SCIEZKI INSTRUMENTOW VST3 (.vst3)", 16, 12, 580, 20, juce::Justification::left);
    g.drawText("VST2 DLL (pomijane — tylko VST3)", 16, 198, 580, 20, juce::Justification::left);
    g.setColour(juce::Colour(0xff273241));
    g.drawRect(16, 36, 588, 120);
    g.drawRect(16, 222, 588, 120);
}

void VstPathsOptionsWindow::ContentComponent::resized() {
    addVst3Btn.setBounds(16, 162, 195, 26); removeVst3Btn.setBounds(218, 162, 195, 26); vst3ListBox.setBounds(17, 37, 586, 118);
    addVst2Btn.setBounds(16, 348, 215, 26); removeVst2Btn.setBounds(238, 348, 195, 26); vst2ListBox.setBounds(17, 223, 586, 118);
    rememberPluginsBtn.setBounds(16, 382, 330, 28); scanNowBtn.setBounds(360, 420, 120, 30); closeBtn.setBounds(488, 420, 116, 30);
}

juce::Font Pa1000LookAndFeel::getComboBoxFont(juce::ComboBox& comboBox) {
    const float h = static_cast<float>(comboBox.getHeight());
    return juce::Font(juce::FontOptions(juce::jlimit(7.5f, 12.5f, h * 0.52f)).withStyle("Bold"));
}

VstPathsOptionsWindow::VstPathsOptionsWindow(TyrosArrangerProcessor& proc, std::function<void()> onScanRequested)
    : DocumentWindow("Opcje skanowania instrumentow VST3", juce::Colour(0xff10151c), DocumentWindow::closeButton) {
    content = std::make_unique<ContentComponent>(proc, *this, std::move(onScanRequested));
    setContentNonOwned(content.get(), true);
    setResizable(false, false);
    centreWithSize(getWidth(), getHeight());
    setVisible(true);
}
void VstPathsOptionsWindow::closeButtonPressed() { setVisible(false); }

HostedPluginEditorWindow::HostedPluginEditorWindow(juce::AudioPluginInstance& plugin)
    : DocumentWindow(plugin.getName(), juce::Colours::darkgrey, DocumentWindow::allButtons) {
    setUsingNativeTitleBar(true); setResizable(true, true);
    pluginEditor = plugin.createEditorIfNeeded();
    if (pluginEditor != nullptr) {
        setContentNonOwned(pluginEditor, true);
        centreWithSize(juce::jlimit(420, 1600, pluginEditor->getWidth()), juce::jlimit(300, 1200, pluginEditor->getHeight()));
        setVisible(true); toFront(true);
    }
}
HostedPluginEditorWindow::~HostedPluginEditorWindow() { setContentNonOwned(nullptr, false); pluginEditor = nullptr; }
void HostedPluginEditorWindow::closeButtonPressed() { setVisible(false); }

PanelResizeGrip::PanelResizeGrip(std::function<void(float, float)> dragCallback) : callback(std::move(dragCallback)) {
    setMouseCursor(juce::MouseCursor::BottomRightCornerResizeCursor);
}
void PanelResizeGrip::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(1.0f);
    g.setColour(juce::Colour(0xff273241)); g.fillRoundedRectangle(r, 3.0f);
    g.setColour(juce::Colour(0xff9fb0c3));
    for (int i = 0; i < 3; ++i)
        g.drawLine(r.getRight() - 4.0f - i * 3.0f, r.getBottom() - 3.0f, r.getRight() - 3.0f, r.getBottom() - 4.0f - i * 3.0f, 1.0f);
}
void PanelResizeGrip::mouseDown(const juce::MouseEvent& e) { lastPosition = e.position; }
void PanelResizeGrip::mouseDrag(const juce::MouseEvent& e) { auto d = e.position - lastPosition; lastPosition = e.position; if (callback) callback(d.x, d.y); }

PanelMoveGrip::PanelMoveGrip(std::function<void(float, float)> dragCallback) : callback(std::move(dragCallback)) {
    setMouseCursor(juce::MouseCursor::DraggingHandCursor);
}
void PanelMoveGrip::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff1b2430)); g.fillRoundedRectangle(r, 4.0f);
    g.setColour(juce::Colour(0xff9fb0c3));
    for (int row = 0; row < 2; ++row) for (int col = 0; col < 3; ++col)
        g.fillEllipse(5.0f + col * 5.0f, 4.0f + row * 5.0f, 2.0f, 2.0f);
}
void PanelMoveGrip::mouseDown(const juce::MouseEvent& e) { lastPosition = e.position; }
void PanelMoveGrip::mouseDrag(const juce::MouseEvent& e) { auto d = e.position - lastPosition; lastPosition = e.position; if (callback) callback(d.x, d.y); }

SplitPointMarker::SplitPointMarker(std::function<void(int)> changed) : onChanged(std::move(changed)) {
    setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
}
void SplitPointMarker::setSplitPoint(int midiNote) { splitNote = juce::jlimit(36, 84, midiNote); repaint(); }
float SplitPointMarker::xForNote(int midiNote) const {
    static constexpr int whiteSemitones[7] = { 0, 2, 4, 5, 7, 9, 11 };
    const float whiteWidth = getWidth() / 36.0f;
    const int relative = juce::jlimit(0, 60, midiNote - 36);
    const int octave = relative / 12, semitone = relative % 12;
    for (int i = 0; i < 7; ++i) {
        if (whiteSemitones[i] == semitone) return (octave * 7 + i) * whiteWidth;
        if (i < 6 && whiteSemitones[i] < semitone && semitone < whiteSemitones[i + 1]) return (octave * 7 + i + 0.5f) * whiteWidth;
    }
    return semitone == 11 ? (octave * 7 + 7) * whiteWidth : 0.0f;
}
int SplitPointMarker::noteFromX(float x) const {
    static constexpr int whiteSemitones[7] = { 0, 2, 4, 5, 7, 9, 11 };
    const float whiteWidth = getWidth() / 36.0f;
    const float position = juce::jlimit(0.0f, 36.0f, x / juce::jmax(1.0f, whiteWidth));
    const int whiteBoundary = juce::jlimit(0, 35, static_cast<int>(std::floor(position)));
    const float fraction = position - whiteBoundary;
    if (fraction >= 0.25f && fraction <= 0.75f && whiteBoundary < 35) {
        const int octave = whiteBoundary / 7, degree = whiteBoundary % 7;
        if (degree != 2 && degree != 6) return 36 + octave * 12 + whiteSemitones[degree] + 1;
    }
    const int nearest = juce::jlimit(0, 35, static_cast<int>(std::round(position)));
    return juce::jlimit(36, 84, 36 + (nearest / 7) * 12 + whiteSemitones[nearest % 7]);
}
void SplitPointMarker::updateFromX(float x) { const int next = noteFromX(x); if (next != splitNote) { splitNote = next; if (onChanged) onChanged(splitNote); repaint(); } }
void SplitPointMarker::paint(juce::Graphics& g) {
    const float x = xForNote(splitNote);
    g.setColour(juce::Colour(0xff38bdf8).withAlpha(0.18f));
    g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(1.0f), 4.0f);
    g.setColour(juce::Colour(0xffdff4ff));
    g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
    g.drawText("SPLIT  " + juce::MidiMessage::getMidiNoteName(splitNote, true, true, 3),
               getLocalBounds().withTrimmedLeft(juce::jmax(0, getWidth() - 112)), juce::Justification::centredRight);
    juce::Path marker;
    marker.addTriangle(x - 8.0f, 2.0f, x + 8.0f, 2.0f, x, static_cast<float>(getHeight() - 1));
    g.setColour(juce::Colour(0xff38bdf8)); g.fillPath(marker);
}
void SplitPointMarker::mouseDown(const juce::MouseEvent& e) { updateFromX(e.position.x); }
void SplitPointMarker::mouseDrag(const juce::MouseEvent& e) { updateFromX(e.position.x); }

FiveOctaveKeyboard::FiveOctaveKeyboard(std::function<void(int, bool)> noteCallback) : callback(std::move(noteCallback)) {
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}
void FiveOctaveKeyboard::setHighlightedPitchClasses(const std::array<bool, 12>& activePC, int splitNote) {
    chordPitchClasses = activePC;
    splitMidiNote = splitNote;
    repaint();
}
int FiveOctaveKeyboard::getNoteAt(juce::Point<float> pos) const {
    auto area = getLocalBounds().toFloat();
    if (!area.contains(pos) || area.getWidth() <= 0.0f || area.getHeight() <= 0.0f) return -1;
    constexpr int firstMidiNote = 36, whiteKeyCount = 36;
    const float whiteWidth = area.getWidth() / whiteKeyCount, blackWidth = whiteWidth * 0.58f, blackHeight = area.getHeight() * 0.62f;
    static constexpr bool hasBlackAfterWhite[7] = { true, true, false, true, true, true, false };
    const int column = juce::jlimit(0, whiteKeyCount - 1, static_cast<int>(pos.x / whiteWidth));
    for (int cand = juce::jmax(0, column - 1); cand <= juce::jmin(whiteKeyCount - 2, column); ++cand) {
        const int pc = cand % 7;
        if (!hasBlackAfterWhite[pc]) continue;
        const float keyStart = (cand + 1.0f) * whiteWidth - blackWidth * 0.5f;
        if (juce::Rectangle<float>(keyStart, 0.0f, blackWidth, blackHeight).contains(pos)) {
            const int blackOffset = pc == 0 ? 1 : pc == 1 ? 3 : pc == 3 ? 6 : pc == 4 ? 8 : 10;
            return firstMidiNote + (cand / 7) * 12 + blackOffset;
        }
    }
    static constexpr int whiteSemitones[7] = { 0, 2, 4, 5, 7, 9, 11 };
    return firstMidiNote + (column / 7) * 12 + whiteSemitones[column % 7];
}
void FiveOctaveKeyboard::updateHeldNote(int newNote) {
    if (newNote == heldNote) return;
    if (heldNote >= 0 && callback) callback(heldNote, false);
    heldNote = newNote;
    if (heldNote >= 0 && callback) callback(heldNote, true);
    repaint();
}
void FiveOctaveKeyboard::paint(juce::Graphics& g) {
    auto area = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff08090b)); g.fillRoundedRectangle(area, 5.0f);
    constexpr int whiteKeyCount = 36;
    const float whiteWidth = area.getWidth() / whiteKeyCount, blackWidth = whiteWidth * 0.58f, blackHeight = area.getHeight() * 0.62f;
    static constexpr int whiteSemitones[7] = { 0, 2, 4, 5, 7, 9, 11 };
    static constexpr bool hasBlackAfterWhite[7] = { true, true, false, true, true, true, false };

    for (int i = 0; i < whiteKeyCount; ++i) {
        const int note = 36 + (i / 7) * 12 + whiteSemitones[i % 7];
        juce::Rectangle<float> key(i * whiteWidth, 0.0f, whiteWidth, area.getHeight());
        const bool inChord = (note < splitMidiNote) && chordPitchClasses[static_cast<size_t>(note % 12)];
        g.setColour(note == heldNote ? juce::Colour(0xffffb35c) : (inChord ? juce::Colour(0xff6ee7b7) : juce::Colour(0xfff0f0eb)));
        g.fillRect(key.reduced(0.5f, 0.0f));
        g.setColour(juce::Colour(0xff55585d)); g.drawRect(key, 0.7f);
        if (i % 7 == 0) {
            g.setColour(juce::Colour(0xff64748b));
            g.setFont(juce::Font(juce::FontOptions(9.0f)));
            g.drawText("C" + juce::String(2 + i / 7), key.toNearestInt().withHeight(14).withY(getHeight() - 16), juce::Justification::centred);
        }
    }
    for (int i = 0; i < whiteKeyCount; ++i) {
        const int pc = i % 7;
        if (!hasBlackAfterWhite[pc]) continue;
        const int note = 37 + (i / 7) * 12 + (pc == 0 ? 0 : pc == 1 ? 2 : pc == 3 ? 5 : pc == 4 ? 7 : 9);
        const float x = (i + 1.0f) * whiteWidth - blackWidth * 0.5f;
        juce::Rectangle<float> key(x, 0.0f, blackWidth, blackHeight);
        const bool inChord = (note < splitMidiNote) && chordPitchClasses[static_cast<size_t>(note % 12)];
        g.setColour(note == heldNote ? juce::Colour(0xff38bdf8) : (inChord ? juce::Colour(0xff10b981) : juce::Colour(0xff17191d)));
        g.fillRoundedRectangle(key, 2.0f);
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
    for (int i = 0; i < 6; ++i) {
        panelMoveGrips[static_cast<size_t>(i)] = std::make_unique<PanelMoveGrip>([this, i](float dx, float dy) {
            const float uiScale = juce::jmin(getWidth() / 1600.0f, getHeight() / 700.0f);
            auto& r = panelBounds[static_cast<size_t>(i)];
            r.translate(dx / juce::jmax(0.01f, uiScale), dy / juce::jmax(0.01f, uiScale));
            r.setPosition(juce::jlimit(0.0f, 1600.0f - r.getWidth(), r.getX()), juce::jlimit(0.0f, 700.0f - r.getHeight(), r.getY()));
            resized(); repaint();
        });
        panelResizeGrips[static_cast<size_t>(i)] = std::make_unique<PanelResizeGrip>([this, i](float dx, float dy) {
            const float uiScale = juce::jmin(getWidth() / 1600.0f, getHeight() / 700.0f);
            auto& r = panelBounds[static_cast<size_t>(i)];
            static constexpr float minWidths[] = {250.0f, 1200.0f, 300.0f, 250.0f, 1100.0f, 900.0f};
            static constexpr float minHeights[] = {180.0f, 180.0f, 150.0f, 180.0f, 55.0f, 90.0f};
            const auto idx = static_cast<size_t>(i);
            r.setSize(juce::jlimit(minWidths[idx], 1600.0f - r.getX(), r.getWidth() + dx / juce::jmax(0.01f, uiScale)),
                      juce::jlimit(minHeights[idx], 700.0f - r.getY(), r.getHeight() + dy / juce::jmax(0.01f, uiScale)));
            resized(); repaint();
        });
        addAndMakeVisible(*panelMoveGrips[static_cast<size_t>(i)]);
        addAndMakeVisible(*panelResizeGrips[static_cast<size_t>(i)]);
    }

    setResizable(true, true);
    setResizeLimits(1120, 490, 2600, 1138);
    getConstrainer()->setFixedAspectRatio(1600.0 / 700.0);

    int initialWidth = 1600;
    if (auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) {
        const auto workArea = display->userArea;
        if (workArea.getWidth() > 0 && workArea.getHeight() > 0) {
            const int widthByDesktop = juce::roundToInt(workArea.getWidth() * 0.92f);
            const int widthByHeight = juce::roundToInt(workArea.getHeight() * 0.90f * (1600.0f / 700.0f));
            initialWidth = juce::jlimit(1120, 2400, juce::jmin(widthByDesktop, widthByHeight));
        }
    }
    setSize(initialWidth, juce::roundToInt(initialWidth * (700.0f / 1600.0f)));
    setWantsKeyboardFocus(true);
    addKeyListener(this);
    setLookAndFeel(&paLookAndFeel);

    addAndMakeVisible(startStopBtn);
    startStopBtn.onClick = [this]() { processor.setPlaying(!processor.isPlaying.load()); };

    keyboardToggleBtn.onClick = [this]() {
        keyboardVisible = !keyboardVisible;
        keyboardToggleBtn.setButtonText(keyboardVisible ? "HIDE KEYBOARD" : "SHOW KEYBOARD");
        pianoKeyboard.setVisible(keyboardVisible);
        splitPointMarker.setVisible(keyboardVisible);
        panelMoveGrips[5]->setVisible(keyboardVisible);
        panelResizeGrips[5]->setVisible(keyboardVisible);
        if (keyboardVisible) {
            panelBounds[1] = {28.0f, 384.0f, 1544.0f, 158.0f};
            panelBounds[5] = {24.0f, 548.0f, 1552.0f, 142.0f};
        } else {
            panelBounds[1] = {28.0f, 384.0f, 1544.0f, 288.0f};
            panelBounds[5] = {24.0f, 546.0f, 1552.0f, 144.0f};
        }
        resized(); repaint();
    };
    addAndMakeVisible(keyboardToggleBtn);

    startModeSelector.addItem("START: BUTTON", 1);
    startModeSelector.addItem("HOLD TO PLAY", 2);
    startModeSelector.addItem("PLAY UNTIL STOP", 3);
    startModeSelector.setSelectedId(processor.arrangerStartMode.load() + 1, juce::dontSendNotification);
    startModeSelector.onChange = [this]() { processor.arrangerStartMode.store(startModeSelector.getSelectedId() - 1); };
    addAndMakeVisible(startModeSelector);

    tempoSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    tempoSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 64, 18);
    tempoSlider.setRange(40.0, 240.0, 1.0);
    tempoSlider.setValue(processor.tempoBPM.load());
    tempoSlider.onValueChange = [this]() { processor.tempoBPM.store(tempoSlider.getValue()); };
    addAndMakeVisible(tempoSlider);

    tempoLabel.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
    tempoLabel.setColour(juce::Label::textColourId, juce::Colour(0xff9fb0c3));
    tempoLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(tempoLabel);

    splitPointMarker.setSplitPoint(processor.splitPoint.load());
    addAndMakeVisible(splitPointMarker);

    autoFillBtn.setToggleState(processor.autoFillIn.load(), juce::dontSendNotification);
    autoFillBtn.onClick = [this]() { processor.autoFillIn.store(autoFillBtn.getToggleState()); };
    addAndMakeVisible(autoFillBtn);

    dawSyncBtn.setToggleState(processor.dawSync.load(), juce::dontSendNotification);
    dawSyncBtn.onClick = [this]() { processor.dawSync.store(dawSyncBtn.getToggleState()); };
    addAndMakeVisible(dawSyncBtn);

    loadStyBtn.onClick = [this]() {
        fileChooser = std::make_unique<juce::FileChooser>("Wybierz styl Yamaha Tyros (.sty)", juce::File{}, "*.sty;*.mid;*.kar");
        fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.existsAsFile()) {
                    if (processor.styParser.loadFromFile(file)) {
                        processor.loadedStyleName = file.getFileName();
                        processor.loadedStylePath = file.getFullPathName();
                        refreshStyleTrackLabels();
                    } else {
                        processor.loadedStyleName = "Blad odczytu stylu";
                        juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Blad importu stylu (.sty)",
                            "Nie udalo sie wczytac stylu: " + file.getFileName() + "
Powod: " + processor.styParser.lastDiagnostic);
                    }
                }
            });
    };
    addAndMakeVisible(loadStyBtn);

    scanPluginsBtn.onClick = [this]() { triggerAsyncScan(); };
    addAndMakeVisible(scanPluginsBtn);
    vstOptionsBtn.onClick = [this]() { openVstOptionsDialog(); };
    addAndMakeVisible(vstOptionsBtn);

    liveTrackLabel.setFont(juce::Font(juce::FontOptions(9.5f).withStyle("Bold")));
    liveTrackLabel.setColour(juce::Label::textColourId, juce::Colour(0xff9fb0c3));
    addAndMakeVisible(liveTrackLabel);
    static const char* liveNames[16] = {"T1","T2","T3","T4","T5","T6","T7","T8","RHY1","RHY2","BASS","CHD1","CHD2","PAD","PHR1","PHR2"};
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

    exportMidiBtn.setButtonText("MID");
    exportMidiBtn.onClick = [this]() {
        const int idx = juce::jlimit(0, 15, processor.liveInputTrack.load());
        fileChooser = std::make_unique<juce::FileChooser>("Zapisz nagrane MIDI", juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("UniversalArranger-Track-" + juce::String(idx + 1) + ".mid"), "*.mid");
        fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
            [this, idx](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file != juce::File{}) {
                    if (!file.hasFileExtension("mid")) file = file.withFileExtension("mid");
                    const bool ok = processor.exportRecordedMidi(idx, file);
                    juce::AlertWindow::showMessageBoxAsync(ok ? juce::MessageBoxIconType::InfoIcon : juce::MessageBoxIconType::WarningIcon,
                        "Eksport MIDI", ok ? "Zapisano plik MIDI." : "Brak nagranych nut.");
                }
            });
    };
    addAndMakeVisible(exportMidiBtn);

    addAndMakeVisible(pianoKeyboard);
    pianoKeyboard.setVisible(false);
    splitPointMarker.setVisible(false);
    panelMoveGrips[5]->setVisible(false);
    panelResizeGrips[5]->setVisible(false);

    static const char* secNames[12] = {"INTRO 1","INTRO 2","VAR 1","VAR 2","VAR 3","VAR 4","FILL 1","FILL 2","FILL 3","FILL 4","END 1","END 2"};
    for (int i = 0; i < 12; ++i) {
        sectionButtons[i].setButtonText(secNames[i]);
        sectionButtons[i].onClick = [this, i]() { processor.requestSection(static_cast<SectionType>(i)); };
        addAndMakeVisible(sectionButtons[i]);
    }

    static const char* trackNames[16] = {"T1","T2","T3","T4","T5","T6","T7","T8","RHY1","RHY2","BASS","CHD1","CHD2","PAD","PHR1","PHR2"};
    for (int i = 0; i < 16; ++i) {
        trackNameLabels[i].setText(trackNames[i], juce::dontSendNotification);
        trackNameLabels[i].setJustificationType(juce::Justification::centred);
        trackNameLabels[i].setFont(juce::Font(juce::FontOptions(8.5f).withStyle("Bold")));
        trackNameLabels[i].setColour(juce::Label::textColourId, juce::Colour(0xffdce8f5));
        addAndMakeVisible(trackNameLabels[i]);

        soloButtons[i].setButtonText("S");
        soloButtons[i].setToggleState(processor.tracks[i].solo.load(), juce::dontSendNotification);
        soloButtons[i].onClick = [this, i]() { processor.tracks[i].solo.store(soloButtons[i].getToggleState()); };
        addAndMakeVisible(soloButtons[i]);

        muteButtons[i].setButtonText("M");
        muteButtons[i].setToggleState(processor.tracks[i].muted.load(), juce::dontSendNotification);
        muteButtons[i].onClick = [this, i]() { processor.tracks[i].muted.store(muteButtons[i].getToggleState()); };
        addAndMakeVisible(muteButtons[i]);

        volSliders[i].setSliderStyle(juce::Slider::LinearVertical);
        volSliders[i].setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        volSliders[i].setRange(0.0, 1.0, 0.01);
        volSliders[i].setValue(processor.tracks[i].volume.load());
        volSliders[i].onValueChange = [this, i]() { processor.tracks[i].volume.store(static_cast<float>(volSliders[i].getValue())); };
        addAndMakeVisible(volSliders[i]);

        octaveTransposeSelectors[i].addItem("- OCT", 1); octaveTransposeSelectors[i].addItem("0 OCT", 2); octaveTransposeSelectors[i].addItem("+ OCT", 3);
        const int shift = processor.tracks[i].octaveTranspose.load();
        octaveTransposeSelectors[i].setSelectedId(shift <= -12 ? 1 : (shift >= 12 ? 3 : 2), juce::dontSendNotification);
        octaveTransposeSelectors[i].onChange = [this, i]() {
            const int sel = octaveTransposeSelectors[i].getSelectedId();
            processor.tracks[i].octaveTranspose.store(sel == 1 ? -12 : (sel == 3 ? 12 : 0));
        };
        addAndMakeVisible(octaveTransposeSelectors[i]);

        pluginSelectButtons[i].setButtonText(processor.tracks[i].hostedPluginName);
        pluginSelectButtons[i].onClick = [this, i]() { openPluginMenuForTrack(i); };
        addAndMakeVisible(pluginSelectButtons[i]);
    }

    refreshStyleTrackLabels();
    startTimerHz(15);
}

TyrosArrangerEditor::~TyrosArrangerEditor() {
    for (auto& window : pluginEditorWindows) window.reset();
    optionsWindow.reset();
    setLookAndFeel(nullptr);
    removeKeyListener(this);
}

void TyrosArrangerEditor::triggerAsyncScan() {
    scanPluginsBtn.setEnabled(false); scanPluginsBtn.setButtonText("SCANNING...");
    juce::Component::SafePointer<TyrosArrangerEditor> safeThis(this);
    juce::Thread::launch([safeThis]() {
        if (safeThis == nullptr) return;
        safeThis->processor.scanDefaultVst3Plugins();
        juce::MessageManager::callAsync([safeThis]() {
            if (safeThis == nullptr) return;
            safeThis->scanPluginsBtn.setEnabled(true); safeThis->scanPluginsBtn.setButtonText("SCAN VSTi");
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::InfoIcon, "Skanowanie VST3",
                "Znaleziono instrumentow VST3: " + juce::String(safeThis->processor.knownPlugins.getNumTypes()));
        });
    });
}

void TyrosArrangerEditor::openVstOptionsDialog() {
    juce::Component::SafePointer<TyrosArrangerEditor> safeThis(this);
    optionsWindow = std::make_unique<VstPathsOptionsWindow>(processor, [safeThis]() { if (safeThis != nullptr) safeThis->triggerAsyncScan(); });
}

void TyrosArrangerEditor::openPluginEditorForTrack(int trackIndex) {
    if (trackIndex < 0 || trackIndex >= 16) return;
    auto* plugin = processor.tracks[trackIndex].pluginInstance.get();
    if (plugin == nullptr) return;
    if (pluginEditorWindows[trackIndex] == nullptr)
        pluginEditorWindows[trackIndex] = std::make_unique<HostedPluginEditorWindow>(*plugin);
    auto& window = pluginEditorWindows[trackIndex];
    if (!window->hasPluginEditor()) { window.reset(); return; }
    window->setVisible(true); window->toFront(true);
}

void TyrosArrangerEditor::openPluginMenuForTrack(int trackIndex) {
    if (trackIndex < 0 || trackIndex >= 16) return;
    juce::PopupMenu menu;
    const bool hasPlugin = processor.tracks[trackIndex].pluginInstance != nullptr;
    menu.addItem(1, "Wbudowane brzmienie (INT)", true, !hasPlugin);
    menu.addItem(3, "Otworz okno instrumentu", hasPlugin);
    menu.addSeparator();
    std::vector<juce::PluginDescription> descs;
    for (const auto& desc : processor.knownPlugins.getTypes()) {
        if (!TyrosArrangerProcessor::isInstrumentPlugin(desc)) continue;
        const int id = 100 + static_cast<int>(descs.size());
        menu.addItem(id, desc.name + " [" + desc.pluginFormatName + "]", true, processor.tracks[trackIndex].hostedPluginName == desc.name && hasPlugin);
        descs.push_back(desc);
    }
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&pluginSelectButtons[trackIndex]),
        [this, trackIndex, descs = std::move(descs)](int result) {
            if (result == 1) { pluginEditorWindows[trackIndex].reset(); processor.clearPluginForTrack(trackIndex); pluginSelectButtons[trackIndex].setButtonText("INT"); return; }
            if (result == 3) { openPluginEditorForTrack(trackIndex); return; }
            if (result >= 100 && result - 100 < static_cast<int>(descs.size())) {
                const auto desc = descs[static_cast<size_t>(result - 100)];
                pluginEditorWindows[trackIndex].reset();
                pluginSelectButtons[trackIndex].setButtonText("...");
                juce::Component::SafePointer<TyrosArrangerEditor> safeThis(this);
                processor.loadPluginForTrack(trackIndex, desc, [safeThis, trackIndex, desc](bool ok, juce::String) {
                    if (safeThis != nullptr) safeThis->pluginSelectButtons[trackIndex].setButtonText(ok ? desc.name : "INT");
                });
            }
        });
}

juce::String TyrosArrangerEditor::getSectionName(SectionType s) const {
    switch (s) {
        case SectionType::Intro1: return "INTRO 1"; case SectionType::Intro2: return "INTRO 2";
        case SectionType::MainA:  return "MAIN A";  case SectionType::MainB:  return "MAIN B";
        case SectionType::MainC:  return "MAIN C";  case SectionType::MainD:  return "MAIN D";
        case SectionType::FillA:  return "FILL 1";  case SectionType::FillB:  return "FILL 2";
        case SectionType::FillC:  return "FILL 3";  case SectionType::FillD:  return "FILL 4";
        case SectionType::Outro1: return "END 1";   case SectionType::Outro2: return "END 2";
        default: return "-";
    }
}

int TyrosArrangerEditor::mapComputerKeyToNote(int keyCode) const {
    switch (juce::CharacterFunctions::toLowerCase(static_cast<juce::juce_wchar>(keyCode))) {
        case 'z': return 48; case 's': return 49; case 'x': return 50; case 'd': return 51;
        case 'c': return 52; case 'v': return 53; case 'g': return 54; case 'b': return 55;
        case 'h': return 56; case 'n': return 57; case 'j': return 58; case 'm': return 59;
        default: return -1;
    }
}

bool TyrosArrangerEditor::keyPressed(const juce::KeyPress& key, juce::Component*) {
    int note = mapComputerKeyToNote(key.getKeyCode());
    if (note >= 0 && pressedKeys.find(note) == pressedKeys.end()) { pressedKeys.insert(note); processor.handleVirtualKeyNote(note, true); return true; }
    return false;
}
bool TyrosArrangerEditor::keyStateChanged(bool, juce::Component*) {
    static const char* keys = "zsxdcvgbhnjm";
    for (int i = 0; keys[i] != 0; ++i) {
        int note = 48 + i;
        bool down = juce::KeyPress::isKeyCurrentlyDown(keys[i]) || juce::KeyPress::isKeyCurrentlyDown(juce::CharacterFunctions::toUpperCase(keys[i]));
        if (!down && pressedKeys.find(note) != pressedKeys.end()) { pressedKeys.erase(note); processor.handleVirtualKeyNote(note, false); }
    }
    return false;
}
void TyrosArrangerEditor::refreshStyleTrackLabels() {}

void TyrosArrangerEditor::timerCallback() {
    for (int i = 0; i < 16; ++i) {
        if (pluginSelectButtons[i].getButtonText() != processor.tracks[i].hostedPluginName)
            pluginSelectButtons[i].setButtonText(processor.tracks[i].hostedPluginName);
        if (muteButtons[i].getToggleState() != processor.tracks[i].muted.load())
            muteButtons[i].setToggleState(processor.tracks[i].muted.load(), juce::dontSendNotification);
        if (soloButtons[i].getToggleState() != processor.tracks[i].solo.load())
            soloButtons[i].setToggleState(processor.tracks[i].solo.load(), juce::dontSendNotification);
        if (std::abs(volSliders[i].getValue() - processor.tracks[i].volume.load()) > 0.001)
            volSliders[i].setValue(processor.tracks[i].volume.load(), juce::dontSendNotification);
        const int shift = processor.tracks[i].octaveTranspose.load();
        const int id = shift <= -12 ? 1 : (shift >= 12 ? 3 : 2);
        if (octaveTransposeSelectors[i].getSelectedId() != id)
            octaveTransposeSelectors[i].setSelectedId(id, juce::dontSendNotification);

        const float amp = juce::jmax(0.0f, processor.tracks[i].outputLevel.load());
        const float db = amp > 0.000001f ? 20.0f * std::log10(amp) : -72.0f;
        const float level = juce::jlimit(0.0f, 1.0f, (db + 54.0f) / 54.0f);
        meterPeakHold[static_cast<size_t>(i)] = juce::jmax(level, meterPeakHold[static_cast<size_t>(i)] - 0.012f);
    }

    std::array<bool, 12> activePC{};
    if (processor.currentChord.valid) {
        const int r = ((processor.currentChord.root % 12) + 12) % 12;
        activePC[static_cast<size_t>(r)] = true;
        activePC[static_cast<size_t>((r + 4) % 12)] = true;
        activePC[static_cast<size_t>((r + 7) % 12)] = true;
    }
    pianoKeyboard.setHighlightedPitchClasses(activePC, processor.splitPoint.load());

    if (std::abs(tempoSlider.getValue() - processor.tempoBPM.load()) > 0.01)
        tempoSlider.setValue(processor.tempoBPM.load(), juce::dontSendNotification);
    if (startModeSelector.getSelectedId() != processor.arrangerStartMode.load() + 1)
        startModeSelector.setSelectedId(processor.arrangerStartMode.load() + 1, juce::dontSendNotification);
    splitPointMarker.setSplitPoint(processor.splitPoint.load());
    autoFillBtn.setToggleState(processor.autoFillIn.load(), juce::dontSendNotification);
    dawSyncBtn.setToggleState(processor.dawSync.load(), juce::dontSendNotification);
    for (int i = 0; i < 12; ++i)
        sectionButtons[i].getProperties().set("activeSection", static_cast<int>(processor.currentSection) == i);
    startStopBtn.getProperties().set("activeSection", processor.isPlaying.load());
    repaint();
}

void TyrosArrangerEditor::paint(juce::Graphics& g) {
    const float scale = juce::jmin(getWidth() / 1600.0f, getHeight() / 700.0f);
    const float ox = (getWidth() - 1600.0f * scale) * 0.5f, oy = (getHeight() - 700.0f * scale) * 0.5f;
    g.addTransform(juce::AffineTransform(scale, 0.0f, ox, 0.0f, scale, oy));

    g.fillAll(juce::Colour(0xff07090d));
    g.setColour(juce::Colour(0xff12161c)); g.fillRoundedRectangle(12.0f, 10.0f, 1576.0f, 680.0f, 18.0f);
    g.setColour(juce::Colour(0xff3a4554)); g.drawRoundedRectangle(12.0f, 10.0f, 1576.0f, 680.0f, 18.0f, 1.8f);

    g.setColour(juce::Colour(0xfff3f7fb)); g.setFont(juce::Font(juce::FontOptions(20.0f).withStyle("Bold")));
    g.drawText("UNIVERSAL ARRANGER", 42, 24, 300, 32, juce::Justification::left);
    g.setColour(juce::Colour(0xff4cc9f0)); g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
    g.drawText("PRO STUDIO EDITION  •  VST3", 285, 30, 220, 20, juce::Justification::left);

    auto bay = [&g](juce::Rectangle<float> r, const juce::String& title) {
        g.setColour(juce::Colour(0xff10151c)); g.fillRoundedRectangle(r, 10.0f);
        g.setColour(juce::Colour(0xff273241)); g.drawRoundedRectangle(r, 10.0f, 1.2f);
        g.setColour(juce::Colour(0xff161d27)); g.fillRoundedRectangle(r.getX() + 1.0f, r.getY() + 1.0f, r.getWidth() - 2.0f, 24.0f, 9.0f);
        g.setColour(juce::Colour(0xff9fb0c3)); g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
        g.drawText(title, r.toNearestInt().withTrimmedLeft(14).removeFromTop(24), juce::Justification::centredLeft);
    };
    bay(panelBounds[0], "MASTER / PERFORMANCE");
    bay(panelBounds[1], "STYLE PART MIXER  •  16 CHANNELS  •  VSTi HOSTING & LED METERS");
    bay(panelBounds[2], "MAIN DISPLAY  •  ARRANGER TELEMETRY");
    bay(panelBounds[3], "TRANSPORT / TEMPO");
    bay(panelBounds[4], "STYLE CONTROL  •  INTRO  /  VARIATION  /  FILL  /  ENDING");
    if (keyboardVisible) bay(panelBounds[5], "61-KEY PERFORMANCE KEYBOARD  •  C2 – C7");

    // OLED Display
    const auto disp = panelBounds[2].reduced(16.0f, 34.0f).withY(panelBounds[2].getY() + 34.0f).withHeight(panelBounds[2].getHeight() - 46.0f);
    g.setColour(juce::Colour(0xff06101a)); g.fillRoundedRectangle(disp, 10.0f);
    g.setColour(juce::Colour(0xff1f5a7d)); g.drawRoundedRectangle(disp, 10.0f, 1.4f);
    g.setColour(juce::Colour(0xff0e2c42)); g.fillRoundedRectangle(disp.withHeight(30.0f), 8.0f);
    g.setColour(juce::Colour(0xffdff4ff)); g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
    g.drawText("HOME  /  MAIN STYLE", disp.getX() + 16, disp.getY() + 5, 280, 20, juce::Justification::left);
    g.setColour(juce::Colour(0xff67d5ff));
    g.drawText(juce::String((int)processor.tempoBPM.load()) + " BPM  •  4/4", disp.getRight() - 190, disp.getY() + 5, 174, 20, juce::Justification::right);

    g.setColour(juce::Colour(0xff6aa4c4)); g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
    g.drawText("ACTIVE STYLE", disp.getX() + 18, disp.getY() + 42, 160, 14, juce::Justification::left);
    g.setColour(juce::Colours::white); g.setFont(juce::Font(juce::FontOptions(17.0f).withStyle("Bold")));
    g.drawText(processor.loadedStyleName, disp.getX() + 18, disp.getY() + 58, disp.getWidth() - 210, 26, juce::Justification::left, true);

    g.setColour(juce::Colour(0xff34d399)); g.setFont(juce::Font(juce::FontOptions(26.0f).withStyle("Bold")));
    g.drawText(processor.currentChord.name, disp.getX() + 18, disp.getY() + 96, 220, 36, juce::Justification::left);
    g.setColour(juce::Colour(0xffcbd5e1)); g.setFont(juce::Font(juce::FontOptions(11.0f).withStyle("Bold")));
    g.drawText("SECTION: " + getSectionName(processor.currentSection), disp.getX() + 220, disp.getY() + 106, 260, 22, juce::Justification::left);
}

void TyrosArrangerEditor::paintOverChildren(juce::Graphics& g) {
    const float scale = juce::jmin(getWidth() / 1600.0f, getHeight() / 700.0f);
    const float ox = (getWidth() - 1600.0f * scale) * 0.5f, oy = (getHeight() - 700.0f * scale) * 0.5f;
    g.addTransform(juce::AffineTransform(scale, 0.0f, ox, 0.0f, scale, oy));

    const auto mr = panelBounds[1];
    const float colStep = (mr.getWidth() - 24.0f) / 16.0f;
    const float meterTop = mr.getY() + 96.0f;
    const float meterBottom = mr.getBottom() - 34.0f;
    const float h = juce::jmax(16.0f, meterBottom - meterTop);

    for (int i = 0; i < 16; ++i) {
        const float amp = juce::jmax(0.0f, processor.tracks[i].outputLevel.load());
        const float db = amp > 0.000001f ? 20.0f * std::log10(amp) : -72.0f;
        const float level = juce::jlimit(0.0f, 1.0f, (db + 54.0f) / 54.0f);
        const float x = mr.getX() + 12.0f + i * colStep + colStep * 0.74f;
        constexpr int segs = 18;
        const int lit = juce::jlimit(0, segs, juce::roundToInt(level * segs));
        const float segH = (h - (segs - 1) * 1.8f) / segs;
        for (int s = 0; s < segs; ++s) {
            const float sy = meterTop + h - segH - s * (segH + 1.8f);
            const auto col = s >= 15 ? juce::Colour(0xffef4444) : (s >= 12 ? juce::Colour(0xfff59e0b) : juce::Colour(0xff10b981));
            g.setColour(s < lit ? col : juce::Colour(0xff1e2733));
            g.fillRect(x, sy, 4.5f, segH);
        }
    }
}

void TyrosArrangerEditor::resized() {
    const float scale = juce::jmin(getWidth() / 1600.0f, getHeight() / 700.0f);
    const float ox = (getWidth() - 1600.0f * scale) * 0.5f, oy = (getHeight() - 700.0f * scale) * 0.5f;
    auto toScreen = [&](float px, float py, float pw, float ph) {
        return juce::Rectangle<int>(juce::roundToInt(ox + px * scale), juce::roundToInt(oy + py * scale),
                                    juce::jmax(1, juce::roundToInt(pw * scale)), juce::jmax(1, juce::roundToInt(ph * scale)));
    };

    // Top pills
    keyboardToggleBtn.setBounds(toScreen(1170, 26, 136, 30));
    dawSyncBtn.setBounds(toScreen(1316, 26, 118, 30));
    autoFillBtn.setBounds(toScreen(1444, 26, 118, 30));

    // Bay 0: Master / Performance
    const auto b0 = panelBounds[0];
    scanPluginsBtn.setBounds(toScreen(b0.getX() + 16, b0.getY() + 40, 122, 32));
    vstOptionsBtn.setBounds(toScreen(b0.getX() + 148, b0.getY() + 40, 120, 32));
    liveTrackLabel.setBounds(toScreen(b0.getX() + 16, b0.getY() + 86, 140, 16));
    liveTrackSelector.setBounds(toScreen(b0.getX() + 16, b0.getY() + 104, 104, 32));
    recordArmBtn.setBounds(toScreen(b0.getX() + 130, b0.getY() + 104, 82, 32));
    exportMidiBtn.setBounds(toScreen(b0.getX() + 220, b0.getY() + 104, 48, 32));

    // Bay 2: Select Style button on OLED
    const auto b2 = panelBounds[2];
    loadStyBtn.setBounds(toScreen(b2.getRight() - 184, b2.getY() + 94, 154, 30));

    // Bay 3: Transport / Tempo
    const auto b3 = panelBounds[3];
    tempoLabel.setBounds(toScreen(b3.getX() + 24, b3.getY() + 158, 82, 16));
    tempoSlider.setBounds(toScreen(b3.getX() + 24, b3.getY() + 56, 86, 104));
    startStopBtn.setBounds(toScreen(b3.getX() + 126, b3.getY() + 54, 140, 56));
    startModeSelector.setBounds(toScreen(b3.getX() + 126, b3.getY() + 122, 140, 34));

    // Bay 4: Sections
    const auto b4 = panelBounds[4];
    const float sw = (b4.getWidth() - 28.0f - 11.0f * 8.0f) / 12.0f;
    for (int i = 0; i < 12; ++i)
        sectionButtons[i].setBounds(toScreen(b4.getX() + 14.0f + i * (sw + 8.0f), b4.getY() + 30.0f, sw, 28.0f));

    // Bay 1: 16-track mixer
    const auto mr = panelBounds[1];
    const float cw = (mr.getWidth() - 24.0f - 15.0f * 6.0f) / 16.0f;
    const float stripTop = mr.getY() + 32.0f;
    const float stripBottom = mr.getBottom() - 10.0f;
    const float pluginH = 22.0f;
    const float faderY = stripTop + 64.0f;
    const float faderH = juce::jmax(20.0f, stripBottom - pluginH - faderY - 8.0f);
    for (int i = 0; i < 16; ++i) {
        const float tx = mr.getX() + 12.0f + i * (cw + 6.0f);
        trackNameLabels[i].setBounds(toScreen(tx, stripTop, cw, 16.0f));
        const float hw = (cw - 10.0f) * 0.5f;
        soloButtons[i].setBounds(toScreen(tx + 4.0f, stripTop + 18.0f, hw, 18.0f));
        muteButtons[i].setBounds(toScreen(tx + 6.0f + hw, stripTop + 18.0f, hw, 18.0f));
        octaveTransposeSelectors[i].setBounds(toScreen(tx + 4.0f, stripTop + 39.0f, cw - 8.0f, 17.0f));
        volSliders[i].setBounds(toScreen(tx + cw * 0.14f, faderY, cw * 0.52f, faderH));
        pluginSelectButtons[i].setBounds(toScreen(tx + 4.0f, stripBottom - pluginH, cw - 8.0f, pluginH));
    }

    // Bay 5: Keyboard
    const auto kf = panelBounds[5];
    const int kx = juce::roundToInt(ox + (kf.getX() + 12.0f) * scale);
    const int ky = juce::roundToInt(oy + (kf.getY() + 48.0f) * scale);
    const int kw = juce::roundToInt((kf.getWidth() - 24.0f) * scale);
    const int kh = juce::roundToInt(juce::jmax(44.0f, kf.getHeight() - 58.0f) * scale);
    pianoKeyboard.setBounds(kx, ky, kw, kh);
    splitPointMarker.setBounds(kx, ky - juce::roundToInt(22.0f * scale), kw, juce::roundToInt(20.0f * scale));
    splitPointMarker.setSplitPoint(processor.splitPoint.load());

    for (int i = 0; i < 6; ++i) {
        const auto r = panelBounds[static_cast<size_t>(i)];
        panelMoveGrips[static_cast<size_t>(i)]->setBounds(toScreen(r.getX() + 6, r.getY() + 4, 54, 15));
        panelResizeGrips[static_cast<size_t>(i)]->setBounds(toScreen(r.getRight() - 18, r.getBottom() - 18, 16, 16));
        if (i != 5 || keyboardVisible) {
            panelMoveGrips[static_cast<size_t>(i)]->toFront(false);
            panelResizeGrips[static_cast<size_t>(i)]->toFront(false);
        }
    }
}
