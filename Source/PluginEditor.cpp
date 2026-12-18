#include "PluginEditor.h"


juce::Font Pa1000LookAndFeel::getTextButtonFont(juce::TextButton&, int buttonHeight) {
    const float fontHeight = juce::jlimit(7.0f, 13.0f, static_cast<float>(buttonHeight) * 0.48f);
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

    // Deep cast-metal shadow and machined outer bezel.
    g.setColour(juce::Colours::black.withAlpha(0.78f));
    g.fillEllipse(left - 4.0f, top + 3.0f, d + 8.0f, d + 8.0f);
    juce::ColourGradient bezel(juce::Colour(0xffaeb8c2), left, top,
                               juce::Colour(0xff242a31), left + d, top + d, false);
    g.setGradientFill(bezel); g.fillEllipse(left - 2.5f, top - 2.5f, d + 5.0f, d + 5.0f);
    g.setColour(juce::Colour(0xff080b0f)); g.drawEllipse(left - 2.5f, top - 2.5f, d + 5.0f, d + 5.0f, 1.4f);

    juce::ColourGradient face(juce::Colour(0xff626d79), left, top,
                              juce::Colour(0xff111820), left + d, top + d, false);
    g.setGradientFill(face); g.fillEllipse(left, top, d, d);
    g.setColour(juce::Colour(0xffaab7c4).withAlpha(0.8f)); g.drawEllipse(left + 3.0f, top + 3.0f, d - 6.0f, d - 6.0f, 1.0f);

    // Illuminated scale marks around the knob.
    const float start = rotaryStartAngle, end = rotaryEndAngle;
    for (int i = 0; i <= 20; ++i) {
        const float t = static_cast<float>(i) / 20.0f;
        const float a = start + t * (end - start);
        const float r1 = radius + 5.0f, r2 = radius + (i % 5 == 0 ? 11.0f : 8.0f);
        const auto p1 = juce::Point<float>(cx + std::cos(a) * r1, cy + std::sin(a) * r1);
        const auto p2 = juce::Point<float>(cx + std::cos(a) * r2, cy + std::sin(a) * r2);
        g.setColour(t <= sliderPosProportional ? juce::Colour(0xff45caff) : juce::Colour(0xff8995a1));
        g.drawLine(p1.x, p1.y, p2.x, p2.y, i % 5 == 0 ? 2.0f : 1.0f);
    }

    // Raised central cap with a bright indicator and subtle specular highlight.
    const float a = start + sliderPosProportional * (end - start);
    juce::ColourGradient cap(juce::Colour(0xffdce4ec), cx - radius * 0.45f, cy - radius * 0.5f,
                             juce::Colour(0xff3d4854), cx + radius * 0.45f, cy + radius * 0.5f, false);
    g.setGradientFill(cap); g.fillEllipse(cx - radius * 0.70f, cy - radius * 0.70f, radius * 1.40f, radius * 1.40f);
    g.setColour(juce::Colour(0xff080b0e)); g.drawEllipse(cx - radius * 0.70f, cy - radius * 0.70f, radius * 1.40f, radius * 1.40f, 1.2f);
    const juce::Point<float> tip(cx + std::cos(a) * radius * 0.52f, cy + std::sin(a) * radius * 0.52f);
    g.setColour(juce::Colour(0xff54dcff)); g.drawLine(cx, cy, tip.x, tip.y, 3.2f);
    g.setColour(juce::Colours::white.withAlpha(0.8f)); g.fillEllipse(cx - 2.2f, cy - 2.2f, 4.4f, 4.4f);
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
    const bool active = button.getToggleState() || shouldDrawButtonAsDown
                        || static_cast<bool>(button.getProperties()["activeSection"]);
    const auto caption = button.getButtonText().toUpperCase();
    juce::Colour base(0xff263442), rim(0xff8293a3), glow(0xff55cfff);
    if (caption.contains("MUTE")) { base = active ? juce::Colour(0xffa82d35) : juce::Colour(0xff292b31); rim = active ? juce::Colour(0xffff8585) : juce::Colour(0xff59616d); glow = juce::Colour(0xffff555d); }
    else if (caption.contains("SOLO")) { base = active ? juce::Colour(0xffb77a19) : juce::Colour(0xff30343a); rim = active ? juce::Colour(0xffffd477) : juce::Colour(0xff697583); glow = juce::Colour(0xffffc34f); }
    else if (active) { base = juce::Colour(0xff126f9f); rim = juce::Colour(0xff72d8ff); }
    else if (shouldDrawButtonAsHighlighted) base = base.brighter(0.28f);

    g.setColour(juce::Colours::black.withAlpha(0.82f)); g.fillRoundedRectangle(bounds.translated(0.0f, 2.5f), 5.0f);
    juce::ColourGradient body(base.brighter(0.48f), bounds.getX(), bounds.getY(),
                              base.darker(0.62f), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill(body); g.fillRoundedRectangle(bounds, 5.0f);
    g.setColour(rim); g.drawRoundedRectangle(bounds, 5.0f, 1.2f);
    g.setColour(juce::Colours::white.withAlpha(active ? 0.42f : 0.24f));
    g.drawHorizontalLine(juce::roundToInt(bounds.getY() + 2.0f), bounds.getX() + 5.0f, bounds.getRight() - 5.0f);
    g.setColour(juce::Colour(0xff080d12).withAlpha(0.85f));
    g.drawHorizontalLine(juce::roundToInt(bounds.getBottom() - 2.0f), bounds.getX() + 5.0f, bounds.getRight() - 5.0f);
    if (active) {
        g.setColour(glow.withAlpha(0.18f)); g.fillRoundedRectangle(bounds.reduced(2.0f), 3.5f);
        g.setColour(glow); g.fillEllipse(bounds.getCentreX() - 2.4f, bounds.getY() + 3.0f, 4.8f, 3.0f);
    } else {
        g.setColour(juce::Colour(0xff0d151d)); g.fillEllipse(bounds.getCentreX() - 2.0f, bounds.getY() + 3.0f, 4.0f, 2.5f);
    }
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
    addAndMakeVisible(vst2ListBox);
    addVst2Btn.setEnabled(false);
    removeVst2Btn.setEnabled(false);
    vst2ListBox.setEnabled(false);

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
    const juce::String title = forVst3
        ? "Wybierz folder z instrumentami VST3"
        : "Skanowanie VST2 DLL jest wyłączone. Dodaj folder VST3.";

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
    g.drawText("VST2 DLL (pomijane — skanowanie obejmuje wyłącznie VST3)", 16, 198, 580, 20, juce::Justification::left);

    g.setColour(juce::Colour(0xff2a2f38));
    g.drawRect(16, 36, 588, 120);
    g.drawRect(16, 222, 588, 120);
}

void VstPathsOptionsWindow::ContentComponent::resized() {
    addVst3Btn.setBounds(16, 162, 195, 26);
    removeVst3Btn.setBounds(218, 162, 195, 26);
    vst3ListBox.setBounds(17, 37, 586, 118);

    addVst2Btn.setBounds(16, 348, 215, 26);
    removeVst2Btn.setBounds(238, 348, 195, 26);
    vst2ListBox.setBounds(17, 223, 586, 118);

    rememberPluginsBtn.setBounds(16, 382, 330, 28);
    scanNowBtn.setBounds(360, 420, 120, 30);
    closeBtn.setBounds(488, 420, 116, 30);
}

juce::Font Pa1000LookAndFeel::getComboBoxFont(juce::ComboBox& comboBox) {
    // Combo-box text follows the actual control height, so selectors shrink
    // together with the plug-in instead of retaining a desktop-sized font.
    const float h = static_cast<float>(comboBox.getHeight());
    return juce::Font(juce::FontOptions(juce::jlimit(7.0f, 13.0f, h * 0.52f)));
}

VstPathsOptionsWindow::VstPathsOptionsWindow(TyrosArrangerProcessor& proc, std::function<void()> onScanRequested)
    : DocumentWindow("Opcje skanowania instrumentow VST3 (bezpieczny tryb)",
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

PanelResizeGrip::PanelResizeGrip(std::function<void(float, float)> dragCallback)
    : callback(std::move(dragCallback)) {
    setMouseCursor(juce::MouseCursor::BottomRightCornerResizeCursor);
}

void PanelResizeGrip::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat().reduced(1.0f);
    juce::ColourGradient grad(juce::Colour(0xffe4edf5), r.getX(), r.getY(),
                              juce::Colour(0xff56616d), r.getRight(), r.getBottom(), false);
    g.setGradientFill(grad); g.fillRoundedRectangle(r, 3.0f);
    g.setColour(juce::Colour(0xff111820)); g.drawRoundedRectangle(r, 3.0f, 1.0f);
    g.setColour(juce::Colour(0xff263746));
    for (int i = 0; i < 3; ++i)
        g.drawLine(r.getRight() - 4.0f - i * 3.0f, r.getBottom() - 3.0f,
                   r.getRight() - 3.0f, r.getBottom() - 4.0f - i * 3.0f, 1.0f);
}

void PanelResizeGrip::mouseDown(const juce::MouseEvent& e) { lastPosition = e.position; }
void PanelResizeGrip::mouseDrag(const juce::MouseEvent& e) {
    const auto delta = e.position - lastPosition;
    lastPosition = e.position;
    if (callback) callback(delta.x, delta.y);
}

PanelMoveGrip::PanelMoveGrip(std::function<void(float, float)> dragCallback)
    : callback(std::move(dragCallback)) {
    setMouseCursor(juce::MouseCursor::DraggingHandCursor);
}
void PanelMoveGrip::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff263746).withAlpha(0.94f));
    g.fillRoundedRectangle(r, 4.0f);
    g.setColour(juce::Colour(0xff9eabb6));
    g.drawRoundedRectangle(r.reduced(0.5f), 4.0f, 1.0f);
    g.setColour(juce::Colour(0xffdce7ef));
    for (int row=0; row<2; ++row) for (int col=0; col<3; ++col)
        g.fillEllipse(5.0f + col*5.0f, 4.0f + row*5.0f, 2.0f, 2.0f);
}
void PanelMoveGrip::mouseDown(const juce::MouseEvent& e) { lastPosition=e.position; }
void PanelMoveGrip::mouseDrag(const juce::MouseEvent& e) {
    auto d=e.position-lastPosition; lastPosition=e.position;
    if(callback) callback(d.x,d.y);
}

SplitPointMarker::SplitPointMarker(std::function<void(int)> changed)
    : onChanged(std::move(changed))
{
    setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
    // Custom juce::Component has no setTooltip(); the resize cursor indicates drag behavior.
}

void SplitPointMarker::setSplitPoint(int midiNote)
{
    splitNote = juce::jlimit(36, 84, midiNote);
    repaint();
}

float SplitPointMarker::xForNote(int midiNote) const
{
    static constexpr int whiteSemitones[7] = { 0, 2, 4, 5, 7, 9, 11 };
    const float whiteWidth = getWidth() / 36.0f;
    const int relative = juce::jlimit(0, 60, midiNote - 36);
    const int octave = relative / 12;
    const int semitone = relative % 12;
    for (int i = 0; i < 7; ++i) {
        if (whiteSemitones[i] == semitone)
            return (static_cast<float>(octave * 7 + i)) * whiteWidth;
        if (i < 6 && whiteSemitones[i] < semitone && semitone < whiteSemitones[i + 1])
            return (static_cast<float>(octave * 7 + i) + 0.5f) * whiteWidth;
    }
    if (semitone == 11) return static_cast<float>(octave * 7 + 7) * whiteWidth;
    return 0.0f;
}

int SplitPointMarker::noteFromX(float x) const
{
    static constexpr int whiteSemitones[7] = { 0, 2, 4, 5, 7, 9, 11 };
    const float whiteWidth = getWidth() / 36.0f;
    const float position = juce::jlimit(0.0f, 36.0f, x / juce::jmax(1.0f, whiteWidth));
    const int whiteBoundary = juce::jlimit(0, 35, static_cast<int>(std::floor(position)));
    const float fraction = position - static_cast<float>(whiteBoundary);
    if (fraction >= 0.25f && fraction <= 0.75f && whiteBoundary < 35) {
        const int octave = whiteBoundary / 7;
        const int degree = whiteBoundary % 7;
        if (degree != 2 && degree != 6)
            return 36 + octave * 12 + whiteSemitones[degree] + 1;
    }
    const int nearestBoundary = juce::jlimit(0, 35, static_cast<int>(std::round(position)));
    const int octave = nearestBoundary / 7;
    const int degree = nearestBoundary % 7;
    return juce::jlimit(36, 84, 36 + octave * 12 + whiteSemitones[degree]);
}

void SplitPointMarker::updateFromX(float x)
{
    const int next = noteFromX(x);
    if (next != splitNote) {
        splitNote = next;
        if (onChanged) onChanged(splitNote);
        repaint();
    }
}

void SplitPointMarker::paint(juce::Graphics& g)
{
    const float x = xForNote(splitNote);
    g.setColour(juce::Colour(0xff55b9e8).withAlpha(0.18f));
    g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(1.0f), 4.0f);
    g.setColour(juce::Colour(0xffd8e8f2));
    g.setFont(juce::Font(juce::FontOptions(10.0f).withStyle("Bold")));
    g.drawText("SPLIT  " + juce::MidiMessage::getMidiNoteName(splitNote, true, true, 3),
               getLocalBounds().withTrimmedLeft(juce::jmax(0, getWidth() - 112)), juce::Justification::centredRight);
    juce::Path marker;
    marker.addTriangle(x - 8.0f, 2.0f, x + 8.0f, 2.0f, x, static_cast<float>(getHeight() - 1));
    g.setColour(juce::Colour(0xff55b9e8));
    g.fillPath(marker);
    g.setColour(juce::Colour(0xffeaf8ff));
    g.strokePath(marker, juce::PathStrokeType(1.0f));
}

void SplitPointMarker::mouseDown(const juce::MouseEvent& e) { updateFromX(e.position.x); }
void SplitPointMarker::mouseDrag(const juce::MouseEvent& e) { updateFromX(e.position.x); }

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
    for (int i=0; i<6; ++i) {
        panelMoveGrips[static_cast<size_t>(i)] = std::make_unique<PanelMoveGrip>([this, i](float dx, float dy) {
            const float uiScale = juce::jmin(getWidth() / 1600.0f, getHeight() / 700.0f);
            auto& r = panelBounds[static_cast<size_t>(i)];
            r.translate(dx / juce::jmax(0.01f, uiScale), dy / juce::jmax(0.01f, uiScale));
            r.setPosition(juce::jlimit(0.0f, 1600.0f-r.getWidth(), r.getX()),
                          juce::jlimit(0.0f, 700.0f-r.getHeight(), r.getY()));
            resized(); repaint();
        });
        panelResizeGrips[static_cast<size_t>(i)] = std::make_unique<PanelResizeGrip>([this, i](float dx, float dy) {
            const float uiScale = juce::jmin(getWidth() / 1600.0f, getHeight() / 700.0f);
            auto& r = panelBounds[static_cast<size_t>(i)];
            static constexpr float minWidths[]  = {250.0f, 1200.0f, 300.0f, 250.0f, 1100.0f, 900.0f};
            static constexpr float minHeights[] = {180.0f, 190.0f, 150.0f, 180.0f, 55.0f, 90.0f};
            const auto idx = static_cast<size_t>(i);
            r.setSize(juce::jlimit(minWidths[idx], 1600.0f-r.getX(), r.getWidth()+dx / juce::jmax(0.01f, uiScale)),
                      juce::jlimit(minHeights[idx], 700.0f-r.getY(), r.getHeight()+dy / juce::jmax(0.01f, uiScale)));
            resized(); repaint();
        });
        addAndMakeVisible(*panelMoveGrips[static_cast<size_t>(i)]);
        addAndMakeVisible(*panelResizeGrips[static_cast<size_t>(i)]);
    }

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
    keyboardToggleBtn.setTooltip("Show or hide the on-screen performance keyboard");
    keyboardToggleBtn.onClick = [this]() {
        keyboardVisible = !keyboardVisible;
        keyboardToggleBtn.setButtonText(keyboardVisible ? "HIDE KEYBOARD" : "SHOW KEYBOARD");
        pianoKeyboard.setVisible(keyboardVisible);
        splitPointMarker.setVisible(keyboardVisible);
        panelMoveGrips[5]->setVisible(keyboardVisible);
        panelResizeGrips[5]->setVisible(keyboardVisible);
        if (keyboardVisible) {
            // Make room for the keyboard without overlapping the mixer.
            panelBounds[1].setHeight(210.0f);
            panelBounds[5] = {24.0f, 546.0f, 1552.0f, 144.0f};
        } else {
            panelBounds[1].setHeight(260.0f);
            panelBounds[5] = {24.0f, 596.0f, 1552.0f, 94.0f};
        }
        resized();
        repaint();
    };
    addAndMakeVisible(keyboardToggleBtn);
    startStopBtn.onClick = [this]() {
        processor.setPlaying(!processor.isPlaying.load());
    };

    // Choose the arranger start behavior for the left-hand chord area.
    startModeSelector.addItem("START: BUTTON", 1);
    startModeSelector.addItem("HOLD TO PLAY", 2);
    startModeSelector.addItem("PLAY UNTIL STOP", 3);
    startModeSelector.setSelectedId(processor.arrangerStartMode.load() + 1, juce::dontSendNotification);
    startModeSelector.setTooltip("BUTTON: use START. HOLD TO PLAY: play only while left-hand keys are held. PLAY UNTIL STOP: latch playback until STOP.");
    startModeSelector.onChange = [this]() {
        processor.arrangerStartMode.store(startModeSelector.getSelectedId() - 1);
    };
    addAndMakeVisible(startModeSelector);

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

    splitPointMarker.setSplitPoint(processor.splitPoint.load());
    addAndMakeVisible(splitPointMarker);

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

    loadStyBtn.setButtonText("SELECT STYLE");
    loadStyBtn.setTooltip("Choose a Yamaha style file (.STY)");
    addAndMakeVisible(loadStyBtn);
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
    pianoKeyboard.setVisible(false);
    splitPointMarker.setVisible(false);
    panelMoveGrips[5]->setVisible(false);
    panelResizeGrips[5]->setVisible(false);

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
        trackNameLabels[i].setTooltip(trackNames[i]);
        trackNameLabels[i].setJustificationType(juce::Justification::centred);
        trackNameLabels[i].setFont(juce::Font(juce::FontOptions(8.0f).withStyle("Bold")));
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

        octaveTransposeSelectors[i].addItem("- OCT", 1);
        octaveTransposeSelectors[i].addItem("0", 2);
        octaveTransposeSelectors[i].addItem("+ OCT", 3);
        const int savedOctaveShift = processor.tracks[i].octaveTranspose.load();
        octaveTransposeSelectors[i].setSelectedId(savedOctaveShift <= -12 ? 1 : (savedOctaveShift >= 12 ? 3 : 2),
                                                   juce::dontSendNotification);
        octaveTransposeSelectors[i].setTooltip("Track octave transpose: -12 semitones, 0, or +12 semitones");
        octaveTransposeSelectors[i].onChange = [this, i]() {
            const int selected = octaveTransposeSelectors[i].getSelectedId();
            const int semitones = selected == 1 ? -12 : (selected == 3 ? 12 : 0);
            processor.tracks[i].octaveTranspose.store(semitones);
        };
        addAndMakeVisible(octaveTransposeSelectors[i]);

        pluginSelectButtons[i].setColour(juce::TextButton::textColourOffId, juce::Colour(0xffa9dfff));
        pluginSelectButtons[i].setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        pluginSelectButtons[i].setButtonText(processor.tracks[i].hostedPluginName);
        pluginSelectButtons[i].onClick = [this, i]() {
            openPluginMenuForTrack(i);
        };
        addAndMakeVisible(pluginSelectButtons[i]);
    }

    // Rebuild labels when the editor is reopened after a style was loaded.
    refreshStyleTrackLabels();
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
        safeThis->processor.scanDefaultVst3Plugins();
        juce::MessageManager::callAsync([safeThis]() {
            if (safeThis == nullptr) return;
            safeThis->scanPluginsBtn.setEnabled(true);
            safeThis->scanPluginsBtn.setButtonText("SCAN VSTi");
            juce::String msg = "Znaleziono instrumentow VST3 (efekty pomijane): " + juce::String(safeThis->processor.knownPlugins.getNumTypes());
            if (safeThis->processor.lastPluginError.isNotEmpty()) {
                msg += "\nUwaga: " + safeThis->processor.lastPluginError;
            }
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

void TyrosArrangerEditor::refreshStyleTrackLabels() {
    // Keep every mixer lane clearly named at all times. Labels identify the
    // arranger part, not the Program Change embedded in the imported style.
    static const char* roles[16] = {
        "T1", "T2", "T3", "T4", "T5", "T6", "T7", "T8",
        "RHY1", "RHY2", "BASS", "CHD1", "CHD2", "PAD", "PHR1", "PHR2"
    };

    for (int ch = 0; ch < 16; ++ch) {
        const juce::String label(roles[ch]);
        trackNameLabels[static_cast<size_t>(ch)].setText(label, juce::dontSendNotification);
        trackNameLabels[static_cast<size_t>(ch)].setTooltip(
            label + " — instrument selected manually for this track");
    }
}

void TyrosArrangerEditor::timerCallback() {
    // Hosted instruments are restored asynchronously after Studio One supplies
    // the saved processor state. Keep the visible mixer controls in sync with
    // the restored processor values once those instances finish loading.
    for (int i = 0; i < 16; ++i) {
        if (pluginSelectButtons[i].getButtonText() != processor.tracks[i].hostedPluginName)
            pluginSelectButtons[i].setButtonText(processor.tracks[i].hostedPluginName);
        if (muteButtons[i].getToggleState() != processor.tracks[i].muted.load())
            muteButtons[i].setToggleState(processor.tracks[i].muted.load(), juce::dontSendNotification);
        if (soloButtons[i].getToggleState() != processor.tracks[i].solo.load())
            soloButtons[i].setToggleState(processor.tracks[i].solo.load(), juce::dontSendNotification);
        if (std::abs(volSliders[i].getValue() - processor.tracks[i].volume.load()) > 0.001)
            volSliders[i].setValue(processor.tracks[i].volume.load(), juce::dontSendNotification);
        const int transposeId = processor.tracks[i].octaveTranspose.load() <= -12 ? 1
                              : (processor.tracks[i].octaveTranspose.load() >= 12 ? 3 : 2);
        if (octaveTransposeSelectors[i].getSelectedId() != transposeId)
            octaveTransposeSelectors[i].setSelectedId(transposeId, juce::dontSendNotification);

        const float amplitude = juce::jmax(0.0f, processor.tracks[i].outputLevel.load());
        const float db = amplitude > 0.000001f ? 20.0f * std::log10(amplitude) : -72.0f;
        // A hardware-style dB scale: silence at the bottom, 0 dBFS at the top.
        const float level = juce::jlimit(0.0f, 1.0f, (db + 54.0f) / 54.0f);
        meterPeakHold[static_cast<size_t>(i)] = juce::jmax(level, meterPeakHold[static_cast<size_t>(i)] - 0.012f);
    }
    if (std::abs(tempoSlider.getValue() - processor.tempoBPM.load()) > 0.01)
        tempoSlider.setValue(processor.tempoBPM.load(), juce::dontSendNotification);
    if (startModeSelector.getSelectedId() != processor.arrangerStartMode.load() + 1)
        startModeSelector.setSelectedId(processor.arrangerStartMode.load() + 1, juce::dontSendNotification);
    splitPointMarker.setSplitPoint(processor.splitPoint.load());
    autoFillBtn.setToggleState(processor.autoFillIn.load(), juce::dontSendNotification);
    dawSyncBtn.setToggleState(processor.dawSync.load(), juce::dontSendNotification);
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

    // Instrument chassis: deep graphite body, brushed-metal lip and recessed control bays.
    g.fillAll(juce::Colour(0xff080a0d));
    auto body = juce::Rectangle<float>(14.0f, 10.0f, 1572.0f, 680.0f);
    juce::ColourGradient shell(juce::Colour(0xff555a60), 0.0f, 0.0f,
                               juce::Colour(0xff171a1e), 0.0f, 700.0f, false);
    g.setGradientFill(shell); g.fillRoundedRectangle(body, 16.0f);
    g.setColour(juce::Colour(0xff858b91)); g.drawRoundedRectangle(body, 16.0f, 2.0f);
    g.setColour(juce::Colour(0xff090b0e)); g.drawRoundedRectangle(body.reduced(5.0f), 12.0f, 1.0f);

    auto bay = [&g](juce::Rectangle<float> r, const juce::String& title) {
        g.setColour(juce::Colour(0xff050608)); g.fillRoundedRectangle(r.translated(0, 3), 9.0f);
        juce::ColourGradient grad(juce::Colour(0xff30353b), r.getX(), r.getY(),
                                  juce::Colour(0xff111418), r.getX(), r.getBottom(), false);
        g.setGradientFill(grad); g.fillRoundedRectangle(r, 8.0f);
        g.setColour(juce::Colour(0xff606970)); g.drawRoundedRectangle(r, 8.0f, 1.0f);
        g.setColour(juce::Colour(0xffaeb9c3)); g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
        g.drawText(title, r.toNearestInt().reduced(8, 3).removeFromTop(13), juce::Justification::centredLeft);
    };
    bay(panelBounds[0], "MASTER / PERFORMANCE");
    bay(panelBounds[1], "STYLE PART MIXER  |  16 PARTS - SINGLE ROW");
    bay(panelBounds[2], "MAIN DISPLAY");
    bay(panelBounds[3], "VOICE / TEMPO / REGISTRATION");
    bay(panelBounds[4], "STYLE CONTROL  |  INTRO  •  MAIN  •  FILL  •  ENDING");
    if (keyboardVisible) bay(panelBounds[5], "61-KEY PERFORMANCE KEYBOARD  |  C2 – C7");

    g.setColour(juce::Colour(0xffe6edf3));
    g.setFont(juce::Font(juce::FontOptions(21.0f).withStyle("Bold")));
    g.drawText("TYROS", 42, 18, 140, 25, juce::Justification::left);
    g.setColour(juce::Colour(0xff65bfff));
    g.setFont(juce::Font(juce::FontOptions(9.0f).withStyle("Bold")));
    g.drawText("ARRANGER WORKSTATION", 124, 26, 160, 14, juce::Justification::left);

    // The full-width horizontal divider lines were removed to keep the
    // workstation surface visually clean and avoid splitting the control area.
    g.setColour(juce::Colour(0xff080a0c));
    for (auto pt : {juce::Point<float>(34, 24), juce::Point<float>(1566, 24),
                    juce::Point<float>(34, 678), juce::Point<float>(1566, 678)}) {
        g.fillEllipse(pt.x-4, pt.y-4, 8, 8);
        g.setColour(juce::Colour(0xff8a9299)); g.drawLine(pt.x-2, pt.y, pt.x+2, pt.y, 1.0f);
        g.setColour(juce::Colour(0xff080a0c));
    }

    // Main display is laid out inside its frame. Resizing changes the screen area,
    // not the scale of its text and controls.
    {
        const auto r = panelBounds[2];
        auto disp = r.reduced(16.0f, 27.0f);
        disp.setY(r.getY() + 21.0f);
        disp.setHeight(juce::jmax(72.0f, r.getHeight() - 34.0f));
        g.setColour(juce::Colour(0xff03070b)); g.fillRoundedRectangle(disp.expanded(5.0f), 7.0f);
        juce::ColourGradient screen(juce::Colour(0xff173b59), disp.getX(), disp.getY(),
                                    juce::Colour(0xff07121e), disp.getX(), disp.getBottom(), false);
        g.setGradientFill(screen); g.fillRoundedRectangle(disp, 5.0f);
        const float headerH = 24.0f;
        g.setColour(juce::Colour(0xff248cc7)); g.fillRoundedRectangle(disp.withHeight(headerH), 4.0f);
        g.setColour(juce::Colours::white); g.setFont(juce::Font(juce::FontOptions(12).withStyle("Bold")));
        g.drawText("HOME   /   MAIN STYLE", disp.getX()+12.0f, disp.getY()+2.0f, juce::jmax(120.0f, disp.getWidth()-150.0f), 20.0f, juce::Justification::left);
        g.drawText("♪ " + juce::String((int)processor.tempoBPM.load()) + " BPM", disp.getRight()-125.0f, disp.getY()+2.0f, 112.0f, 20.0f, juce::Justification::right);
        const float contentY = disp.getY()+headerH+12.0f;
        g.setColour(juce::Colour(0xff91d8ff)); g.setFont(juce::Font(juce::FontOptions(10).withStyle("Bold")));
        g.drawText("STYLE", disp.getX()+14.0f, contentY, 58.0f, 15.0f, juce::Justification::left);
        g.setColour(juce::Colours::white); g.setFont(juce::Font(juce::FontOptions(16).withStyle("Bold")));
        g.drawText(processor.loadedStyleName.isEmpty() ? "No style loaded" : processor.loadedStyleName,
                   disp.getX()+14.0f, contentY+15.0f, juce::jmax(90.0f, disp.getWidth()-164.0f), 25.0f, juce::Justification::left, true);
        g.setColour(juce::Colour(0xff65f0b0)); g.setFont(juce::Font(juce::FontOptions(23).withStyle("Bold")));
        g.drawText(processor.currentChord.name, disp.getX()+14.0f, contentY+49.0f, juce::jmin(190.0f, disp.getWidth()*0.45f), 32.0f, juce::Justification::left);
        g.setColour(juce::Colour(0xffb8c8d6)); g.setFont(juce::Font(juce::FontOptions(11)));
        g.drawText("SECTION  " + getSectionName(processor.currentSection), disp.getX()+14.0f, disp.getBottom()-24.0f, 250.0f, 18.0f, juce::Justification::left);
        g.drawText(processor.isPlaying.load() ? "PLAYING" : "STOPPED", disp.getRight()-125.0f, disp.getBottom()-24.0f, 110.0f, 18.0f, juce::Justification::right);
    }

    // Engraved heading for the single horizontal bank of sixteen channel strips.
    const auto mixerFrame = panelBounds[1];
    g.setColour(juce::Colour(0xff87939e)); g.setFont(juce::Font(juce::FontOptions(8).withStyle("Bold")));
    g.drawText("16 TRACKS  |  SINGLE HORIZONTAL BANK", mixerFrame.getX()+12.0f, mixerFrame.getBottom()-14.0f, 360.0f, 10.0f, juce::Justification::left);
    g.drawText("LEVEL / SIGNAL", mixerFrame.getRight()-150.0f, mixerFrame.getBottom()-14.0f, 130.0f, 10.0f, juce::Justification::right);

    // Section legends follow the resized style-control frame.
    const auto styleFrame = panelBounds[4];
    g.setColour(juce::Colour(0xffb7c4ce)); g.setFont(juce::Font(juce::FontOptions(9).withStyle("Bold")));
    g.drawText("ARRANGER SECTIONS", styleFrame.getX()+14.0f, styleFrame.getY()+5.0f, 230.0f, 13.0f, juce::Justification::left);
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
        const auto mr = panelBounds[1];
        const float colStep = (mr.getWidth()-24.0f)/16.0f;
        const float stripTop = mr.getY() + 19.0f;
        const float stripBottom = mr.getBottom() - 8.0f;
        const float x = mr.getX() + 7.0f + static_cast<float>(i)*colStep + colStep*0.70f;
        const float y = stripTop + 52.0f;
        const float w = 4.0f;
        const float h = juce::jmax(12.0f, stripBottom - y - 14.0f);
        g.setColour(juce::Colour(0xff080a0c));
        g.fillRoundedRectangle(x, y, w, h, 3.0f);
        // Segmented LED ladder: green, amber and red zones like a hardware mixer.
        constexpr int segments = 24;
        const float gap = 1.8f;
        const float segmentH = (h - gap * (segments - 1)) / static_cast<float>(segments);
        const int lit = juce::jlimit(0, segments, juce::roundToInt(level * segments));
        for (int seg = 0; seg < segments; ++seg) {
            const float sy = y + h - segmentH - seg * (segmentH + gap);
            // Segment index 0 is physically at the bottom of the ladder.
            // Light the first N segments so the meter rises bottom-to-top.
            const bool on = seg < lit;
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


}

void TyrosArrangerEditor::resized() {
    const float scale = juce::jmin(getWidth()/1600.0f, getHeight()/700.0f);
    const float ox=(getWidth()-1600.0f*scale)*0.5f, oy=(getHeight()-700.0f*scale)*0.5f;

    // Panel-local layout: panel frames resize, while buttons, labels and sliders
    // keep their intended hardware dimensions. Only their positions reflow.
    auto place = [&](int panel, juce::Rectangle<float> base, float x, float y, int w, int h) {
        const auto r = panelBounds[static_cast<size_t>(panel)];
        const float nx = (x-base.getX()) / base.getWidth();
        const float ny = (y-base.getY()) / base.getHeight();
        const float px = r.getX() + nx*r.getWidth();
        const float py = r.getY() + ny*r.getHeight();
        return juce::Rectangle<int>(juce::roundToInt(ox+px*scale), juce::roundToInt(oy+py*scale),
                                    juce::jmax(1, juce::roundToInt(w*scale)),
                                    juce::jmax(1, juce::roundToInt(h*scale)));
    };
    auto left=[&](float x,float y,int w,int h){return place(0,{28,38,270,218},x,y,w,h);};
    auto right=[&](float x,float y,int w,int h){return place(3,{1298,38,274,218},x,y,w,h);};

    keyboardToggleBtn.setBounds(juce::roundToInt(300.0f*scale+ox), juce::roundToInt(18.0f*scale+oy),
                               juce::roundToInt(132.0f*scale), juce::roundToInt(25.0f*scale));
    // Style selection lives on the main display, beside the loaded style name.
    // Its geometry follows the display panel when that panel is resized.
    const auto displayFrame = panelBounds[2];
    loadStyBtn.setBounds(juce::roundToInt(ox + (displayFrame.getRight() - 16.0f - 132.0f) * scale),
                         juce::roundToInt(oy + (displayFrame.getY() + 55.0f) * scale),
                         juce::jmax(1, juce::roundToInt(124.0f * scale)),
                         juce::jmax(1, juce::roundToInt(23.0f * scale)));
    scanPluginsBtn.setBounds(left(132,98,88,23));
    vstOptionsBtn.setBounds(left(224,98,68,23)); autoFillBtn.setBounds(left(132,128,88,22));
    dawSyncBtn.setBounds(left(224,128,68,22)); liveTrackLabel.setBounds(left(42,178,100,14));
    liveTrackSelector.setBounds(left(42,194,94,24)); recordArmBtn.setBounds(left(142,194,92,24));
    exportMidiBtn.setBounds(left(238,194,54,24));

    const auto mr = panelBounds[1];
    const float columnStep = (mr.getWidth()-24.0f)/16.0f;
    const float stripTop = mr.getY()+19.0f;
    const float stripHeight = juce::jmax(1.0f, mr.getHeight()-28.0f);
    // Compact control header leaves the majority of the mixer bay for long faders.
    const float nameH = juce::jlimit(10.0f, 12.0f, stripHeight*0.065f);
    const float buttonH = juce::jlimit(11.0f, 13.0f, stripHeight*0.07f);
    const float transposeH = juce::jlimit(10.0f, 12.0f, stripHeight*0.065f);
    const float pluginH = juce::jlimit(10.0f, 12.0f, stripHeight*0.065f);
    const float controlsGap = 1.0f;
    const float faderY = stripTop + nameH + buttonH + transposeH + pluginH + controlsGap*3.0f;
    const float faderBottom = mr.getBottom()-8.0f;
    for(int i=0;i<16;++i) {
        const float x=mr.getX()+7.0f+static_cast<float>(i)*columnStep;
        const int cellW=juce::jmax(1, juce::roundToInt(columnStep-2.0f));
        auto toScreen=[&](float px,float py,int w,int h) {
            return juce::Rectangle<int>(juce::roundToInt(ox+px*scale),juce::roundToInt(oy+py*scale),
                                        juce::jmax(1, juce::roundToInt(w*scale)),
                                        juce::jmax(1, juce::roundToInt(h*scale)));
        };
        const int nameWidth=cellW;
        trackNameLabels[i].setBounds(toScreen(x,stripTop,nameWidth,juce::roundToInt(nameH)));
        const int halfW=juce::jmax(1,(cellW-2)/2);
        soloButtons[i].setBounds(toScreen(x,stripTop+nameH+1.0f,halfW,juce::roundToInt(buttonH)));
        muteButtons[i].setBounds(toScreen(x+halfW+2,stripTop+nameH+1.0f,halfW,juce::roundToInt(buttonH)));
        octaveTransposeSelectors[i].setBounds(toScreen(x,stripTop+nameH+buttonH+2.0f,cellW,juce::roundToInt(transposeH)));
        pluginSelectButtons[i].setBounds(toScreen(x,faderBottom-pluginH,cellW,juce::roundToInt(pluginH)));
        const float sliderW=juce::jmax(12.0f, columnStep*0.52f);
        volSliders[i].setBounds(toScreen(x+columnStep*0.10f,faderY,juce::roundToInt(sliderW),juce::roundToInt(juce::jmax(12.0f,faderBottom-pluginH-faderY-2.0f))));
    }
    tempoLabel.setBounds(right(1312,66,76,14)); tempoSlider.setBounds(right(1308,82,82,82));
    startStopBtn.setBounds(right(1398,88,112,42)); startModeSelector.setBounds(right(1380,145,190,24));
    liveTrackSelector.setTooltip("Select MIDI input track");

    const auto sf=panelBounds[4];
    const float sectionStartX=sf.getX()+12.0f;
    const float sectionStartY=sf.getY()+22.0f;
    const float sectionGap=juce::jmax(2.0f, sf.getWidth()*0.003f);
    const float sectionButtonW=juce::jmax(1.0f,(sf.getWidth()-24.0f-sectionGap*11.0f)/12.0f);
    const float sectionButtonH=juce::jmax(12.0f,sf.getHeight()-30.0f);
    for(int i=0;i<12;++i) {
        const float x=sectionStartX+static_cast<float>(i)*(sectionButtonW+sectionGap);
        sectionButtons[i].setBounds(juce::roundToInt(ox+x*scale),juce::roundToInt(oy+sectionStartY*scale),
                                    juce::jmax(1,juce::roundToInt(sectionButtonW*scale)),
                                    juce::jmax(1,juce::roundToInt(sectionButtonH*scale)));
    }
    const auto kf=panelBounds[5];
    const int keyboardX = juce::roundToInt(ox+(kf.getX()+10.0f)*scale);
    const int keyboardY = juce::roundToInt(oy+(kf.getY()+27.0f)*scale);
    const int keyboardW = juce::roundToInt((kf.getWidth()-20.0f)*scale);
    const int keyboardH = juce::roundToInt(juce::jmax(48.0f, kf.getHeight()-38.0f)*scale);
    pianoKeyboard.setBounds(keyboardX, keyboardY, keyboardW, keyboardH);
    splitPointMarker.setBounds(keyboardX, keyboardY - juce::roundToInt(25.0f*scale), keyboardW,
                               juce::jmax(20, juce::roundToInt(23.0f*scale)));
    splitPointMarker.setSplitPoint(processor.splitPoint.load());

    for(int i=0;i<6;++i) {
        const auto r=panelBounds[static_cast<size_t>(i)];
        auto px=[&](float x){return juce::roundToInt(ox+x*scale);};
        auto py=[&](float y){return juce::roundToInt(oy+y*scale);};
        panelMoveGrips[static_cast<size_t>(i)]->setBounds(px(r.getX()+5),py(r.getY()+3),juce::jmax(46,juce::roundToInt(58*scale)),juce::jmax(13,juce::roundToInt(16*scale)));
        panelResizeGrips[static_cast<size_t>(i)]->setBounds(px(r.getRight()-18),py(r.getBottom()-18),juce::jmax(14,juce::roundToInt(18*scale)),juce::jmax(14,juce::roundToInt(18*scale)));
        if (i != 5 || keyboardVisible) {
            panelMoveGrips[static_cast<size_t>(i)]->toFront(false);
            panelResizeGrips[static_cast<size_t>(i)]->toFront(false);
        }
    }
}

