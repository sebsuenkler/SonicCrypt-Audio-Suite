#include "PluginEditor.h"
#include "../../Assets/SonicCryptLogo.h"
#include "SonicCryptTutorialOverlay.h"

namespace
{
const juce::Colour kBgObsidian   { 0xff070507 };
const juce::Colour kBgCarbon     { 0xff110c0f };
const juce::Colour kPanelBorder  { 0xff2b1c22 };
const juce::Colour kCrimson      { 0xffc81428 };
const juce::Colour kCrimsonGlow  { 0xffff2e46 };
const juce::Colour kAmber        { 0xffff8828 };
const juce::Colour kCyan         { 0xff3ad8ff };
const juce::Colour kViolet       { 0xffb85cff };
const juce::Colour kTextBright   { 0xfff2edf0 };
const juce::Colour kTextDim      { 0xff9b8a91 };
}

// =============================================================================
// SonicCrypt LookAndFeel
// =============================================================================
KickForgeLookAndFeel::KickForgeLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, kBgObsidian);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff160f13));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, kCrimson);
    setColour (juce::PopupMenu::textColourId, kTextBright);
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff181115));
    setColour (juce::ComboBox::outlineColourId, kPanelBorder);
    setColour (juce::ComboBox::textColourId, kTextBright);
    setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff140e12));
    setColour (juce::TextEditor::outlineColourId, kPanelBorder);
    setColour (juce::TextEditor::textColourId, kTextBright);
}

void KickForgeLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                             float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                             juce::Slider& slider)
{
    const float radius  = juce::jmin (static_cast<float> (width), static_cast<float> (height)) * 0.42f;
    const float cx      = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
    const float cy      = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    const float angle   = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const auto accent   = slider.findColour (juce::Slider::rotarySliderFillColourId);

    // Track arc
    juce::Path bgArc;
    bgArc.addCentredArc (cx, cy, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (0xff261b20));
    g.strokePath (bgArc, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active glow arc
    juce::Path valArc;
    valArc.addCentredArc (cx, cy, radius, radius, 0.0f, rotaryStartAngle, angle, true);
    g.setColour (accent.withAlpha (0.28f));
    g.strokePath (valArc, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (accent);
    g.strokePath (valArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Metallic bevel body
    const float bodyR = radius * 0.74f;
    juce::ColourGradient grad (juce::Colour (0xff2a2025), cx - bodyR, cy - bodyR,
                               juce::Colour (0xff0c080a), cx + bodyR, cy + bodyR, false);
    g.setGradientFill (grad);
    g.fillEllipse (cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f);
    g.setColour (juce::Colour (0xff3c2b33));
    g.drawEllipse (cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);

    // Indicator pointer
    juce::Path ptr;
    ptr.addRoundedRectangle (-1.4f, -bodyR * 0.85f, 2.8f, bodyR * 0.52f, 1.2f);
    g.setColour (kTextBright);
    g.fillPath (ptr, juce::AffineTransform::rotation (angle).translated (cx, cy));
}

void KickForgeLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                                 bool isHighlighted, bool isDown)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool toggled = b.getToggleState();
    auto base = b.findColour (juce::TextButton::buttonColourId);
    if (base.isTransparent())
        base = juce::Colour (0xff1c1318);
    if (toggled)
        base = kCrimson;
    else if (isDown)
        base = base.brighter (0.22f);
    else if (isHighlighted)
        base = base.brighter (0.12f);

    g.setColour (base);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (toggled ? kCrimsonGlow : kPanelBorder.brighter (0.2f));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

void KickForgeLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b,
                                             bool isHighlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    auto accent = kCrimson;
    if (b.getButtonText() == "S") accent = kAmber;
    else if (b.getButtonText() == "M") accent = juce::Colour (0xff882230);
    else if (b.getButtonText().contains ("KEY") || b.getButtonText().contains ("DUCK")) accent = kCyan;

    g.setColour (on ? accent.withAlpha (0.85f) : juce::Colour (0xff191116).brighter (isHighlighted ? 0.1f : 0.0f));
    g.fillRoundedRectangle (r, 3.5f);
    g.setColour (on ? accent.brighter (0.3f) : kPanelBorder);
    g.drawRoundedRectangle (r, 3.5f, 1.0f);

    g.setColour (on ? juce::Colours::white : kTextDim);
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText (b.getButtonText(), r, juce::Justification::centred, false);
}

void KickForgeLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                         int, int, int, int, juce::ComboBox&)
{
    auto r = juce::Rectangle<float> (0.5f, 0.5f, static_cast<float> (width) - 1.0f, static_cast<float> (height) - 1.0f);
    g.setColour (juce::Colour (0xff181115));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (kPanelBorder.brighter (0.15f));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);

    juce::Path arrow;
    const float ax = static_cast<float> (width) - 11.0f;
    const float ay = static_cast<float> (height) * 0.5f;
    arrow.addTriangle (ax - 3.5f, ay - 2.0f, ax + 3.5f, ay - 2.0f, ax, ay + 3.0f);
    g.setColour (kTextDim);
    g.fillPath (arrow);
}

// =============================================================================
// KickForgeKnob (with Right-Click MIDI CC Learn + Musical Note readout)
// =============================================================================
KickForgeKnob::KickForgeKnob (KickForgeAudioProcessor& proc, const juce::String& id,
                              const juce::String& title, juce::Colour accent, bool showNote)
    : processor (proc), paramID (id), labelText (title), accentColour (accent), musicalNoteMode (showNote)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accentColour);
    slider.setDoubleClickReturnValue (true, 0.0);
    slider.onValueChange = [this] { repaint(); };
    slider.addMouseListener (this, false);
    addAndMakeVisible (slider);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, paramID, slider);
    if (auto* p = processor.apvts.getParameter (paramID))
        slider.setDoubleClickReturnValue (true, static_cast<double> (p->convertFrom0to1 (p->getDefaultValue())));
}

void KickForgeKnob::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop (14);
    r.removeFromBottom (15);
    slider.setBounds (r);
}

void KickForgeKnob::paint (juce::Graphics& g)
{
    auto r = getLocalBounds();
    const bool learning = (processor.getMidiLearnTarget() == paramID);
    const int mappedCC  = processor.getMappedCC (paramID);

    g.setFont (juce::FontOptions (9.5f, juce::Font::bold));
    g.setColour (learning ? kAmber : kTextDim);
    juce::String topText = learning ? "LEARN CC..." : labelText;
    if (! learning && mappedCC >= 0)
        topText += " [CC" + juce::String (mappedCC) + "]";
    g.drawText (topText, r.removeFromTop (14), juce::Justification::centred, false);

    // Value string
    juce::String valStr;
    if (musicalNoteMode)
        valStr = SonicCrypt::freqToMusicalNote (static_cast<float> (slider.getValue()));
    else if (auto* p = processor.apvts.getParameter (paramID))
        valStr = p->getCurrentValueAsText();
    else
        valStr = juce::String (slider.getValue(), 1);

    g.setFont (juce::FontOptions (9.8f, juce::Font::plain));
    g.setColour (kTextBright);
    g.drawText (valStr, getLocalBounds().removeFromBottom (15), juce::Justification::centred, false);
}

void KickForgeKnob::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        juce::PopupMenu menu;
        menu.addItem (1, "MIDI CC Learn");
        if (processor.getMappedCC (paramID) >= 0)
            menu.addItem (2, "Clear MIDI CC Mapping");
        menu.addItem (3, "Reset to Default");

        juce::Component::SafePointer<KickForgeKnob> safeThis (this);
        menu.showMenuAsync (juce::PopupMenu::Options(), [this, safeThis] (int res)
        {
            if (safeThis == nullptr) return; // editor was closed while the menu was open
            if (res == 1) processor.startMidiLearn (paramID);
            else if (res == 2) processor.clearMidiMapping (paramID);
            else if (res == 3)
            {
                if (auto* p = processor.apvts.getParameter (paramID))
                    p->setValueNotifyingHost (p->getDefaultValue());
            }
            repaint();
        });
    }
}

// =============================================================================
// Trigger-Locked Oscilloscope + Pitch-Sweep Hz Curve Display
// =============================================================================
void KickForgeScopeDisplay::updateData()
{
    snap = processor.getUiSnapshot();
    processor.getWaveDisplay (wave);
    processor.getPitchDisplay (pitch);
    repaint();
}

void KickForgeScopeDisplay::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0a0709));
    g.fillRoundedRectangle (b, 6.0f);
    g.setColour (kPanelBorder);
    g.drawRoundedRectangle (b, 6.0f, 1.0f);

    auto plot = b.reduced (8.0f, 8.0f);
    const float midY = plot.getCentreY();

    // Grid lines
    g.setColour (juce::Colour (0xff1e151a));
    g.drawHorizontalLine (static_cast<int> (midY), plot.getX(), plot.getRight());
    g.drawHorizontalLine (static_cast<int> (plot.getY() + plot.getHeight() * 0.25f), plot.getX(), plot.getRight());
    g.drawHorizontalLine (static_cast<int> (plot.getY() + plot.getHeight() * 0.75f), plot.getX(), plot.getRight());
    for (int i = 1; i < 8; ++i)
    {
        const float gx = plot.getX() + plot.getWidth() * (static_cast<float> (i) / 8.0f);
        g.drawVerticalLine (static_cast<int> (gx), plot.getY(), plot.getBottom());
    }

    // 1. Trigger-locked Kick Waveform (Crimson glow)
    juce::Path wavePath;
    for (size_t i = 0; i < wave.size(); ++i)
    {
        const float px = plot.getX() + plot.getWidth() * (static_cast<float> (i) / static_cast<float> (wave.size() - 1));
        const float py = midY - juce::jlimit (-1.0f, 1.0f, wave[i]) * (plot.getHeight() * 0.44f);
        if (i == 0) wavePath.startNewSubPath (px, py);
        else        wavePath.lineTo (px, py);
    }
    g.setColour (kCrimsonGlow.withAlpha (0.25f));
    g.strokePath (wavePath, juce::PathStrokeType (4.2f));
    g.setColour (kCrimsonGlow);
    g.strokePath (wavePath, juce::PathStrokeType (1.8f));

    // 2. Pitch-Sweep Hz Curve overlay (Cyan log scale 25 Hz .. 2500 Hz)
    juce::Path pitchPath;
    const float logMin = std::log10 (25.0f);
    const float logMax = std::log10 (2500.0f);
    for (size_t i = 0; i < pitch.size(); ++i)
    {
        const float hz = juce::jlimit (25.0f, 2500.0f, pitch[i]);
        const float norm = (std::log10 (hz) - logMin) / (logMax - logMin);
        const float px = plot.getX() + plot.getWidth() * (static_cast<float> (i) / static_cast<float> (pitch.size() - 1));
        const float py = plot.getBottom() - norm * plot.getHeight() * 0.90f - 4.0f;
        if (i == 0) pitchPath.startNewSubPath (px, py);
        else        pitchPath.lineTo (px, py);
    }
    g.setColour (kCyan.withAlpha (0.24f));
    g.strokePath (pitchPath, juce::PathStrokeType (3.8f));
    g.setColour (kCyan);
    g.strokePath (pitchPath, juce::PathStrokeType (1.5f));

    // Top-left Legend
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.setColour (kCrimsonGlow);
    g.drawText ("WAVEFORM", static_cast<int> (plot.getX() + 4), static_cast<int> (plot.getY() + 2), 78, 14, juce::Justification::centredLeft);
    g.setColour (kCyan);
    g.drawText ("PITCH SWEEP (Hz)", static_cast<int> (plot.getX() + 86), static_cast<int> (plot.getY() + 2), 120, 14, juce::Justification::centredLeft);

    // Top-right Live Telemetry Badge
    juce::String badge = "ROOT: " + SonicCrypt::freqToMusicalNote (snap.subFreqHz)
                       + "   |   LIVE: " + juce::String (snap.coreFreqHz, 0) + " Hz"
                       + "   |   LINK TX: CH " + juce::String (snap.linkChannel + 1)
                       + (snap.linkAttached ? " (READY)" : " (OFF)");
    g.setColour (snap.voiceActive ? kAmber : kTextDim);
    g.drawText (badge, static_cast<int> (plot.getX() + 205), static_cast<int> (plot.getY() + 2),
                static_cast<int> (plot.getWidth() - 210), 14, juce::Justification::centredRight);
}

// =============================================================================
// Preset Browser Overlay
// =============================================================================
KickForgePresetOverlay::KickForgePresetOverlay (KickForgeAudioProcessor& proc, std::function<void()> onCloseCb)
    : processor (proc), onClose (std::move (onCloseCb))
{
    categoryBox.addItem ("All Categories", 1);
    categoryBox.addItem ("Hard Techno", 2);
    categoryBox.addItem ("EBM & Dark", 3);
    categoryBox.addItem ("Psytrance", 4);
    categoryBox.addItem ("House & Analog", 5);
    categoryBox.addItem ("Bass & Trap", 6);
    categoryBox.addItem ("Utility", 7);
    categoryBox.addItem ("User", 8);
    categoryBox.setSelectedId (1, juce::dontSendNotification);
    categoryBox.onChange = [this] { refresh(); };
    addAndMakeVisible (categoryBox);

    saveNameEdit.setTextToShowWhenEmpty ("New kick preset name...", kTextDim);
    addAndMakeVisible (saveNameEdit);

    saveBtn.onClick = [this]
    {
        if (processor.saveUserPreset (saveNameEdit.getText()))
        {
            saveNameEdit.clear();
            refresh();
        }
    };
    addAndMakeVisible (saveBtn);

    closeBtn.onClick = [this] { if (onClose) onClose(); };
    addAndMakeVisible (closeBtn);

    viewport.setViewedComponent (&listContainer, false);
    viewport.setScrollBarsShown (true, false);
    addAndMakeVisible (viewport);

    refresh();
}

void KickForgePresetOverlay::refresh()
{
    allEntries.clear();
    const auto factory = SonicCrypt::getKickForgeFactoryPresets();
    for (int i = 0; i < static_cast<int> (factory.size()); ++i)
        allEntries.push_back ({ factory[static_cast<size_t> (i)].name,
                                factory[static_cast<size_t> (i)].category,
                                factory[static_cast<size_t> (i)].description,
                                true, i, {} });

    auto userFiles = processor.getUserPresetsDirectory().findChildFiles (juce::File::findFiles, false, "*.sckf");
    for (const auto& f : userFiles)
        allEntries.push_back ({ f.getFileNameWithoutExtension(), "User", "Saved user kick preset", false, -1, f });

    const auto filterCat = categoryBox.getText();
    rows.clear();
    listContainer.removeAllChildren();

    int y = 4;
    const int rowW = juce::jmax (520, viewport.getWidth() - 18);
    for (const auto& e : allEntries)
    {
        if (filterCat != "All Categories" && e.category != filterCat)
            continue;

        struct RowComp : public juce::Component
        {
            Entry entry;
            KickForgeAudioProcessor& proc;
            std::function<void()> onDone;
            std::function<void()> onRefresh;
            juce::TextButton delBtn { "DEL" };

            RowComp (const Entry& en, KickForgeAudioProcessor& p, std::function<void()> done, std::function<void()> ref)
                : entry (en), proc (p), onDone (std::move (done)), onRefresh (std::move (ref))
            {
                if (! entry.isFactory)
                {
                    delBtn.onClick = [this] { proc.deleteUserPreset (entry.userFile); if (onRefresh) onRefresh(); };
                    addAndMakeVisible (delBtn);
                }
            }

            void resized() override
            {
                if (! entry.isFactory)
                    delBtn.setBounds (getWidth() - 48, 6, 42, 22);
            }

            void paint (juce::Graphics& g) override
            {
                const bool active = (proc.getCurrentPresetName() == entry.name);
                g.setColour (active ? kCrimson.withAlpha (0.28f) : juce::Colour (0xff150f13));
                g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 4.0f);
                g.setColour (active ? kCrimsonGlow : kPanelBorder);
                g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 4.0f, 1.0f);

                g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
                g.setColour (kTextBright);
                g.drawText (entry.name, 10, 3, 220, 16, juce::Justification::centredLeft);

                g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
                g.setColour (kAmber);
                g.drawText (entry.category.toUpperCase(), 234, 3, 100, 16, juce::Justification::centredLeft);

                g.setFont (juce::FontOptions (10.0f, juce::Font::plain));
                g.setColour (kTextDim);
                g.drawText (entry.desc, 10, 18, getWidth() - 64, 14, juce::Justification::centredLeft);
            }

            void mouseUp (const juce::MouseEvent&) override
            {
                if (entry.isFactory) proc.loadFactoryPreset (entry.factoryIndex);
                else                 proc.loadUserPreset (entry.userFile);
                proc.triggerAudition();
                if (onDone) onDone();
            }
        };

        auto row = std::make_unique<RowComp> (e, processor, onClose, [this] { refresh(); });
        row->setBounds (4, y, rowW - 8, 36);
        listContainer.addAndMakeVisible (*row);
        rows.push_back (std::move (row));
        y += 40;
    }

    listContainer.setSize (rowW, juce::jmax (y + 8, viewport.getHeight()));
}

void KickForgePresetOverlay::resized()
{
    auto r = getLocalBounds().reduced (28);
    auto top = r.removeFromTop (34);
    categoryBox.setBounds (top.removeFromLeft (180));
    top.removeFromLeft (10);
    closeBtn.setBounds (top.removeFromRight (80));
    top.removeFromRight (8);
    saveBtn.setBounds (top.removeFromRight (96));
    top.removeFromRight (8);
    saveNameEdit.setBounds (top);
    r.removeFromTop (10);
    viewport.setBounds (r);
    refresh();
}

void KickForgePresetOverlay::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.82f));
    auto card = getLocalBounds().reduced (18).toFloat();
    g.setColour (kBgCarbon);
    g.fillRoundedRectangle (card, 8.0f);
    g.setColour (kCrimsonGlow);
    g.drawRoundedRectangle (card, 8.0f, 1.5f);
}

// =============================================================================
// Main KickForge Editor
// =============================================================================
KickForgeAudioProcessorEditor::KickForgeAudioProcessorEditor (KickForgeAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p), scopeDisplay (p)
{
    setLookAndFeel (&lnf);
    setWantsKeyboardFocus (true);
    setSize (1140, 720);

    // Header Controls
    prevPresetBtn.onClick = [this]
    {
        const int n = processor.getNumPrograms();
        processor.loadFactoryPreset ((processor.getCurrentProgram() - 1 + n) % n);
        processor.triggerAudition();
    };
    nextPresetBtn.onClick = [this]
    {
        const int n = processor.getNumPrograms();
        processor.loadFactoryPreset ((processor.getCurrentProgram() + 1) % n);
        processor.triggerAudition();
    };
    presetBtn.onClick = [this] { openPresetBrowser(); };

    slotABtn.onClick  = [this] { processor.setABSlot (false); };
    slotBBtn.onClick  = [this] { processor.setABSlot (true); };
    copyABBtn.onClick = [this] { processor.copyAtoB(); };

    triggerBtn.setColour (juce::TextButton::buttonColourId, kCrimson);
    triggerBtn.onClick = [this] { processor.triggerAudition(); };

    randomBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff4d2108));
    randomBtn.setColour (juce::TextButton::textColourOffId, kAmber.brighter (0.25f));
    randomBtn.setTooltip ("Left-click: Randomize kick & audition | Right-click: Choose style");
    randomBtn.onClick = [this] { processor.randomizeKick (KickForgeAudioProcessor::KickRandomMode::FullKick); };
    randomBtn.onRightClick = [this]
    {
        juce::PopupMenu m;
        m.addItem (1, "Randomize Full Kick");
        m.addItem (2, "Hard Techno / Industrial Rumble");
        m.addItem (3, "Clean Psy / Club Kick");
        m.addItem (4, "Randomize Click & Punch Only");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&randomBtn), [this] (int r)
        {
            if (r == 1)      processor.randomizeKick (KickForgeAudioProcessor::KickRandomMode::FullKick);
            else if (r == 2) processor.randomizeKick (KickForgeAudioProcessor::KickRandomMode::HardTechnoRumble);
            else if (r == 3) processor.randomizeKick (KickForgeAudioProcessor::KickRandomMode::CleanPsyClub);
            else if (r == 4) processor.randomizeKick (KickForgeAudioProcessor::KickRandomMode::ClickAndPunchOnly);
        });
    };

    guideBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff142630));
    guideBtn.setColour (juce::TextButton::textColourOffId, kCyan);
    guideBtn.setTooltip ("Open Interactive Quick-Start Guide & Tutorial");
    guideBtn.onClick = [this] { openTutorial(); };

    for (int i = 1; i <= 8; ++i)
        linkChBox.addItem ("LINK TX: CH " + juce::String (i), i);
    linkChAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "linkChannel", linkChBox);

    addAndMakeVisible (prevPresetBtn);
    addAndMakeVisible (presetBtn);
    addAndMakeVisible (nextPresetBtn);
    addAndMakeVisible (slotABtn);
    addAndMakeVisible (slotBBtn);
    addAndMakeVisible (copyABBtn);
    addAndMakeVisible (triggerBtn);
    addAndMakeVisible (randomBtn);
    addAndMakeVisible (guideBtn);
    addAndMakeVisible (linkChBox);
    addAndMakeVisible (scopeDisplay);

    // Layer 1: Sub / Body Core
    coreShapeBox.addItemList ({ "Pure Sine", "Warm Tri-Sine", "Analog Pulse", "Sat Sine" }, 1);
    coreShapeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "coreShape", coreShapeBox);
    keytrackAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "keytrack", keytrackBtn);
    coreSoloAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "coreSolo", coreSoloBtn);
    coreMuteAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "coreMute", coreMuteBtn);
    addAndMakeVisible (coreShapeBox);
    addAndMakeVisible (keytrackBtn);
    addAndMakeVisible (coreSoloBtn);
    addAndMakeVisible (coreMuteBtn);

    auto addCore = [this] (const char* id, const char* lbl, bool note = false)
    {
        auto k = std::make_unique<KickForgeKnob> (processor, id, lbl, kCrimsonGlow, note);
        addAndMakeVisible (*k);
        coreKnobs.push_back (std::move (k));
    };
    addCore ("pitchStartHz",  "START Hz");
    addCore ("pitchMidHz",    "MID Hz");
    addCore ("subRootHz",     "SUB ROOT", true);
    addCore ("pitchTime1Ms",  "SWEEP 1");
    addCore ("pitchTime2Ms",  "SWEEP 2");
    addCore ("pitchCurve",    "P.CURVE");
    addCore ("coreAttackMs",  "ATTACK");
    addCore ("coreHoldMs",    "HOLD");
    addCore ("coreDecayMs",   "DECAY");
    addCore ("coreAmpCurve",  "A.CURVE");
    addCore ("phaseStartDeg", "PHASE");
    addCore ("coreLevel",     "LEVEL");

    // Layer 2: Punch / Mid-Body
    punchSoloAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "punchSolo", punchSoloBtn);
    punchMuteAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "punchMute", punchMuteBtn);
    addAndMakeVisible (punchSoloBtn);
    addAndMakeVisible (punchMuteBtn);

    auto addPunch = [this] (const char* id, const char* lbl)
    {
        auto k = std::make_unique<KickForgeKnob> (processor, id, lbl, kAmber);
        addAndMakeVisible (*k);
        punchKnobs.push_back (std::move (k));
    };
    addPunch ("punchFreqHz",   "FREQ Hz");
    addPunch ("punchSweepOct", "BEND OCT");
    addPunch ("punchDecayMs",  "DECAY");
    addPunch ("punchDrive",    "DRIVE");
    addPunch ("punchLevel",    "LEVEL");

    // Layer 3: Click / Transient
    clickModeBox.addItemList ({ "Crisp Impulse", "Filtered Noise", "Analog Rim", "Metallic FM", "Vinyl Snap", "Hard Techno Tick" }, 1);
    clickModeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "clickMode", clickModeBox);
    clickSoloAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "clickSolo", clickSoloBtn);
    clickMuteAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "clickMute", clickMuteBtn);
    addAndMakeVisible (clickModeBox);
    addAndMakeVisible (clickSoloBtn);
    addAndMakeVisible (clickMuteBtn);

    auto addClick = [this] (const char* id, const char* lbl)
    {
        auto k = std::make_unique<KickForgeKnob> (processor, id, lbl, kCyan);
        addAndMakeVisible (*k);
        clickKnobs.push_back (std::move (k));
    };
    addClick ("clickFreqHz",  "FREQ Hz");
    addClick ("clickQ",       "Q / RES");
    addClick ("clickDecayMs", "DECAY");
    addClick ("clickLevel",   "LEVEL");

    // Layer 4: Industrial Rumble
    rumbleSyncBox.addItemList ({ "Free", "1/16", "1/8", "1/16D" }, 1);
    rumbleSyncAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "rumbleSync", rumbleSyncBox);
    rumbleSoloAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "rumbleSolo", rumbleSoloBtn);
    rumbleMuteAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "rumbleMute", rumbleMuteBtn);
    addAndMakeVisible (rumbleSyncBox);
    addAndMakeVisible (rumbleSoloBtn);
    addAndMakeVisible (rumbleMuteBtn);

    auto addRumble = [this] (const char* id, const char* lbl)
    {
        auto k = std::make_unique<KickForgeKnob> (processor, id, lbl, kViolet);
        addAndMakeVisible (*k);
        rumbleKnobs.push_back (std::move (k));
    };
    addRumble ("rumbleLevel",    "LEVEL");
    addRumble ("rumbleCutoffHz", "CUTOFF");
    addRumble ("rumbleDecay",    "DECAY");
    addRumble ("rumbleDrive",    "DRIVE");
    addRumble ("rumbleDuck",     "AUTO-DUCK");

    // Master 4x OS Drive + Inline Bass Duck
    driveModeBox.addItemList ({ "Clean", "Tube Warmth", "Hard Clip", "Schranz", "Wavefold" }, 1);
    driveModeAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "driveMode", driveModeBox);
    inlineDuckAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "inlineDuckEnabled", inlineDuckBtn);
    addAndMakeVisible (driveModeBox);
    addAndMakeVisible (inlineDuckBtn);

    auto addMaster = [this] (const char* id, const char* lbl)
    {
        auto k = std::make_unique<KickForgeKnob> (processor, id, lbl, kCrimsonGlow);
        addAndMakeVisible (*k);
        masterKnobs.push_back (std::move (k));
    };
    addMaster ("masterDrive",  "4x DRIVE");
    addMaster ("masterTone",   "TILT TONE");
    addMaster ("masterClip",   "CLIPPER");
    addMaster ("masterGainDb", "OUT GAIN");

    auto addInline = [this] (const char* id, const char* lbl)
    {
        auto k = std::make_unique<KickForgeKnob> (processor, id, lbl, kCyan);
        addAndMakeVisible (*k);
        inlineDuckKnobs.push_back (std::move (k));
    };
    addInline ("inlineDuckDepthDb", "DEPTH");
    addInline ("inlineDuckQ",       "Q");
    addInline ("inlineDuckRelMs",   "RELEASE");
    addInline ("inlineDuckBbBlend", "BB BLEND");

    startTimerHz (30);
    resized();
}

KickForgeAudioProcessorEditor::~KickForgeAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

bool KickForgeAudioProcessorEditor::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::spaceKey)
    {
        processor.triggerAudition();
        return true;
    }
    return false;
}

void KickForgeAudioProcessorEditor::openPresetBrowser()
{
    presetOverlay = std::make_unique<KickForgePresetOverlay> (processor, [this] { closePresetBrowser(); });
    addAndMakeVisible (*presetOverlay);
    presetOverlay->setBounds (getLocalBounds());
    presetOverlay->toFront (true);
}

void KickForgeAudioProcessorEditor::closePresetBrowser()
{
    presetOverlay.reset();
    presetBtn.setButtonText (processor.getCurrentPresetName());
}

void KickForgeAudioProcessorEditor::openTutorial()
{
    closePresetBrowser();
    std::vector<SonicCrypt::TutorialStep> steps = {
        {
            "1. QUICK START",
            "30-Second Kick + Frequency-Tracking Bass Ducking Setup",
            "KickForge knows the exact instantaneous frequency of every part of your kick and beams it live to KickForge Ducker on your bassline - zero DAW sidechain routing required!",
            "[TRACK 1: KICKFORGE (MIDI)]  == LIVE FREQ LINK (CH 1) ==>  [TRACK 2: BASS + KICKFORGE DUCKER]\n"
            "  Sub Root + Pitch Sweep + Click Hz sent every block         Carves ONLY colliding kick frequencies!",
            {
                { "STEP 1 - LOAD KICKFORGE",
                  "Insert KickForge on a MIDI instrument track and program a kick pattern (or press SPACE / HIT KICK to audition). Leave LINK TX on CH 1." },
                { "STEP 2 - LOAD KICKFORGE DUCKER ON BASS",
                  "Insert KickForge Ducker on your bass track or bass bus. Keep Source on 'KickForge Link' and RX on CH 1. No DAW sidechain routing needed!" },
                { "STEP 3 - DIAL YOUR KICK KEY",
                  "Tune SUB ROOT to match your track key (note readout shows e.g. 49.0 Hz G1), or enable KEYTRACK so MIDI notes automatically pitch the kick." },
                { "STEP 4 - WATCH IT LOCK LIVE",
                  "Press Play in your DAW: KickForge Ducker automatically tracks your kick's pitch sweep, sub fundamental, and click frequency with zero latency." }
            }
        },
        {
            "2. 4 KICK LAYERS",
            "Modular 4-Layer Kick Synthesis + 4x OS Master Drive",
            "Shape every stage of the kick independently with dedicated Solo (S) and Mute (M) buttons on each layer.",
            "LAYER 1: SUB/BODY CORE  +  LAYER 2: PUNCH/MID  +  LAYER 3: CLICK  +  LAYER 4: RUMBLE  -->  4x OS DRIVE & CLIPPER",
            {
                { "1. SUB / BODY CORE",
                  "4 waveforms + 3-point Pitch Envelope (START Hz -> MID Hz -> SUB ROOT) + Attack/Hold/Decay. PHASE (0-360 deg) locks every hit to the exact same start phase." },
                { "2. PUNCH / MID-BODY",
                  "Adds chest-hitting 70-480 Hz body with downward pitch bend (BEND OCT), harmonic drive, and fast decay so the kick hits hard on club PA and headphones." },
                { "3. CLICK / TRANSIENT (6 MODES)",
                  "Choose Crisp Impulse, Filtered Noise, Analog Rim, Metallic FM, Vinyl Snap, or Hard Techno Tick. Tune FREQ Hz & Q so your attack cuts through dense mixes." },
                { "4. INDUSTRIAL RUMBLE & 4x OS MASTER",
                  "BPM-synced dark warehouse rumble (Free, 1/16, 1/8, 1/16D) that auto-ducks against your own kick core (AUTO-DUCK), finished with 4x oversampled Drive & Clipper." }
            }
        },
        {
            "3. LINK & INLINE DUCK",
            "Three Ways to Carve Your Bassline",
            "Choose the workflow that fits your DAW and track layout best - all three use the exact same zero-latency TPT-SVF surgical frequency tracker.",
            "MODE A: LINK CH 1-8 (Multi-Track)   |   MODE B: INLINE DUCK (Single Bus)   |   MODE C: EXT SIDECHAIN (Any Sample)",
            {
                { "MULTI-TRACK LINK (CH 1 - CH 8)",
                  "Use up to 8 independent link channels in one project (e.g. CH 1 for Main Kick -> Main Bass, CH 2 for Tom/Sub -> Pad). Completely isolated across channels." },
                { "SINGLE-TRACK INLINE BASS DUCK",
                  "Want everything in one plugin? Route your bassline audio into KickForge's stereo Audio Input and enable INLINE DUCK in the top-right panel." },
                { "LIVE OSCILLOSCOPE + SWEEP CURVE",
                  "Red trace shows your trigger-locked kick waveform. Cyan trace shows the exact pitch sweep from Start Hz down to Sub Root Hz." },
                { "CONSTANT DAW LATENCY (PDC)",
                  "KickForge's 4x Polyphase IIR Oversampler runs continuously so your DAW's Plugin Delay Compensation stays rock-solid with zero timing drift." }
            }
        },
        {
            "4. PRO TIPS & MIDI",
            "Fast Sound Design, Randomizer & DAW Shortcuts",
            "Speed up your kick building workflow with built-in auditioning, styled randomization, A/B compare, and right-click MIDI CC mapping.",
            "SPACE = Audition Kick   |   LEFT-CLICK RANDOM = New Club Kick   |   RIGHT-CLICK ANY KNOB = MIDI CC Learn",
            {
                { "RANDOM KICK GENERATOR",
                  "Left-click RANDOM to roll a musical club kick tuned to a real key and audition it immediately. Right-click RANDOM to pick Hard Techno, Clean Psy, or Snap Only." },
                { "A / B COMPARE & USER PRESETS",
                  "Click A or B to compare two kick variations, A>B to copy settings across, and click the Preset Name to browse 20 Factory Presets or save .sckf User Presets." },
                { "RIGHT-CLICK MIDI CC LEARN",
                  "Right-click any rotary knob to assign a hardware MIDI controller CC, clear a mapping, or reset the parameter to its default value." },
                { "PHASE-LOCK TIP FOR PSY & TECHNO",
                  "Keep PHASE at 0 deg and KEYTRACK off when dialing fixed-key club kicks so every single beat sums identically against rolling 16th basslines." }
            }
        }
    };

    tutorialOverlay = std::make_unique<SonicCrypt::TutorialOverlay> (
        "KICKFORGE", kCrimsonGlow, std::move (steps), [this] { closeTutorial(); });
    addAndMakeVisible (*tutorialOverlay);
    tutorialOverlay->setBounds (getLocalBounds());
    tutorialOverlay->toFront (true);
    tutorialOverlay->grabKeyboardFocus();
}

void KickForgeAudioProcessorEditor::closeTutorial()
{
    tutorialOverlay.reset();
    grabKeyboardFocus();
}

void KickForgeAudioProcessorEditor::timerCallback()
{
    scopeDisplay.updateData();
    const auto snap = processor.getUiSnapshot();
    smoothedPeak = std::max (snap.outputPeak, smoothedPeak * 0.86f);

    presetBtn.setButtonText (processor.getCurrentPresetName());
    slotABtn.setToggleState (! processor.isSlotB(), juce::dontSendNotification);
    slotBBtn.setToggleState (processor.isSlotB(), juce::dontSendNotification);
    repaint (masterBox);
    repaint (inlineBox);
}

void KickForgeAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (10);

    // 1. Header (50px)
    auto header = area.removeFromTop (48);
    header.removeFromLeft (296); // Logo + Title
    prevPresetBtn.setBounds (header.removeFromLeft (26).reduced (1, 10));
    presetBtn.setBounds     (header.removeFromLeft (180).reduced (2, 10));
    nextPresetBtn.setBounds (header.removeFromLeft (26).reduced (1, 10));
    header.removeFromLeft (6);
    slotABtn.setBounds  (header.removeFromLeft (26).reduced (1, 10));
    slotBBtn.setBounds  (header.removeFromLeft (26).reduced (1, 10));
    copyABBtn.setBounds (header.removeFromLeft (44).reduced (1, 10));
    header.removeFromLeft (8);
    triggerBtn.setBounds (header.removeFromLeft (134).reduced (2, 8));
    header.removeFromLeft (4);
    randomBtn.setBounds  (header.removeFromLeft (76).reduced (2, 10));
    linkChBox.setBounds  (header.removeFromRight (136).reduced (2, 10));
    header.removeFromRight (4);
    guideBtn.setBounds   (header.removeFromRight (58).reduced (2, 10));

    area.removeFromTop (8);

    // 2. Visualizer + Master + Inline Duck Deck (175px)
    auto deck = area.removeFromTop (176);
    scopeDisplay.setBounds (deck.removeFromLeft (570));
    deck.removeFromLeft (8);

    masterBox = deck.removeFromLeft (276);
    deck.removeFromLeft (8);
    inlineBox = deck;

    // Master knobs inside masterBox
    {
        auto r = masterBox.reduced (8);
        auto top = r.removeFromTop (24);
        top.removeFromLeft (95);
        driveModeBox.setBounds (top.removeFromRight (115));
        r.removeFromTop (8);
        r.removeFromRight (14); // Peak meter slot
        const int kw = r.getWidth() / 4;
        for (size_t i = 0; i < masterKnobs.size(); ++i)
            masterKnobs[i]->setBounds (r.getX() + static_cast<int> (i) * kw, r.getY() + 18, kw, 96);
    }

    // Inline Bass Duck inside inlineBox
    {
        auto r = inlineBox.reduced (8);
        auto top = r.removeFromTop (24);
        inlineDuckBtn.setBounds (top.removeFromRight (102));
        r.removeFromTop (8);
        const int kw = r.getWidth() / 4;
        for (size_t i = 0; i < inlineDuckKnobs.size(); ++i)
            inlineDuckKnobs[i]->setBounds (r.getX() + static_cast<int> (i) * kw, r.getY() + 18, kw, 96);
    }

    area.removeFromTop (8);

    // 3. 4-Layer Modular Strip (bottom ~460px)
    // Layer 1 Core gets wider column (38%), Layers 2/3/4 share remaining 62%
    const int gap = 8;
    const int coreW = static_cast<int> (area.getWidth() * 0.37f);
    const int remW  = (area.getWidth() - coreW - gap * 3) / 3;

    layerBoxes[0] = area.removeFromLeft (coreW);
    area.removeFromLeft (gap);
    layerBoxes[1] = area.removeFromLeft (remW);
    area.removeFromLeft (gap);
    layerBoxes[2] = area.removeFromLeft (remW);
    area.removeFromLeft (gap);
    layerBoxes[3] = area;

    // Layout Layer 1 (Core): 4 rows x 3 cols
    {
        auto r = layerBoxes[0].reduced (8);
        auto hdr = r.removeFromTop (24);
        coreMuteBtn.setBounds (hdr.removeFromRight (24));
        hdr.removeFromRight (3);
        coreSoloBtn.setBounds (hdr.removeFromRight (24));
        hdr.removeFromRight (6);
        keytrackBtn.setBounds (hdr.removeFromRight (72));
        r.removeFromTop (6);
        coreShapeBox.setBounds (r.removeFromTop (24));
        r.removeFromTop (6);

        const int cols = 3, rows = 4;
        const int cw = r.getWidth() / cols;
        const int ch = r.getHeight() / rows;
        for (size_t i = 0; i < coreKnobs.size(); ++i)
        {
            const int c = static_cast<int> (i) % cols;
            const int row = static_cast<int> (i) / cols;
            coreKnobs[i]->setBounds (r.getX() + c * cw, r.getY() + row * ch, cw, ch);
        }
    }

    // Layout Layer 2 (Punch): 2 cols x 3 rows
    {
        auto r = layerBoxes[1].reduced (8);
        auto hdr = r.removeFromTop (24);
        punchMuteBtn.setBounds (hdr.removeFromRight (24));
        hdr.removeFromRight (3);
        punchSoloBtn.setBounds (hdr.removeFromRight (24));
        r.removeFromTop (14);

        const int cw = r.getWidth() / 2;
        const int ch = r.getHeight() / 3;
        for (size_t i = 0; i < punchKnobs.size(); ++i)
        {
            const int c = static_cast<int> (i) % 2;
            const int row = static_cast<int> (i) / 2;
            if (i == 4)
                punchKnobs[i]->setBounds (r.getX() + cw / 2, r.getY() + row * ch, cw, ch);
            else
                punchKnobs[i]->setBounds (r.getX() + c * cw, r.getY() + row * ch, cw, ch);
        }
    }

    // Layout Layer 3 (Click): Mode combo + 2x2 knobs
    {
        auto r = layerBoxes[2].reduced (8);
        auto hdr = r.removeFromTop (24);
        clickMuteBtn.setBounds (hdr.removeFromRight (24));
        hdr.removeFromRight (3);
        clickSoloBtn.setBounds (hdr.removeFromRight (24));
        r.removeFromTop (6);
        clickModeBox.setBounds (r.removeFromTop (24));
        r.removeFromTop (12);

        const int cw = r.getWidth() / 2;
        const int ch = r.getHeight() / 2;
        for (size_t i = 0; i < clickKnobs.size(); ++i)
        {
            const int c = static_cast<int> (i) % 2;
            const int row = static_cast<int> (i) / 2;
            clickKnobs[i]->setBounds (r.getX() + c * cw, r.getY() + row * ch, cw, juce::jmin (ch, 130));
        }
    }

    // Layout Layer 4 (Rumble): Sync combo + 2x3 knobs
    {
        auto r = layerBoxes[3].reduced (8);
        auto hdr = r.removeFromTop (24);
        rumbleMuteBtn.setBounds (hdr.removeFromRight (24));
        hdr.removeFromRight (3);
        rumbleSoloBtn.setBounds (hdr.removeFromRight (24));
        r.removeFromTop (6);
        rumbleSyncBox.setBounds (r.removeFromTop (24));
        r.removeFromTop (8);

        const int cw = r.getWidth() / 2;
        const int ch = r.getHeight() / 3;
        for (size_t i = 0; i < rumbleKnobs.size(); ++i)
        {
            const int c = static_cast<int> (i) % 2;
            const int row = static_cast<int> (i) / 2;
            if (i == 4)
                rumbleKnobs[i]->setBounds (r.getX() + cw / 2, r.getY() + row * ch, cw, ch);
            else
                rumbleKnobs[i]->setBounds (r.getX() + c * cw, r.getY() + row * ch, cw, ch);
        }
    }

    if (presetOverlay != nullptr)
        presetOverlay->setBounds (getLocalBounds());
    if (tutorialOverlay != nullptr)
        tutorialOverlay->setBounds (getLocalBounds());
}

void KickForgeAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBgObsidian);

    // Header gradient bar
    auto headerBar = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (getWidth()), 58.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff191016), 0.0f, 0.0f,
                                             kBgObsidian, 0.0f, 58.0f, false));
    g.fillRect (headerBar);
    g.setColour (kCrimson.withAlpha (0.55f));
    g.drawHorizontalLine (58, 0.0f, static_cast<float> (getWidth()));

    // Official SonicCrypt Vector Logo + Plugin Title
    SonicCrypt::drawLogo (g, juce::Rectangle<float> (12.0f, 8.0f, 168.0f, 22.0f), kCrimsonGlow);
    g.setFont (juce::FontOptions (15.5f, juce::Font::bold));
    g.setColour (kTextBright);
    g.drawText ("KICKFORGE", 184, 8, 118, 22, juce::Justification::centredLeft);
    g.setFont (juce::FontOptions (9.4f, juce::Font::plain));
    g.setColour (kTextDim);
    g.drawText ("MODULAR KICK SYNTH  |  4x OS  |  FREQ-LINK TX", 14, 33, 286, 14, juce::Justification::centredLeft);

    // Draw panel helper
    auto drawCard = [&] (const juce::Rectangle<int>& box, const juce::String& title, juce::Colour accent)
    {
        auto f = box.toFloat();
        g.setColour (kBgCarbon);
        g.fillRoundedRectangle (f, 6.0f);
        g.setColour (kPanelBorder);
        g.drawRoundedRectangle (f, 6.0f, 1.0f);
        g.setColour (accent.withAlpha (0.85f));
        g.fillRoundedRectangle (f.getX() + 1.0f, f.getY() + 1.0f, f.getWidth() - 2.0f, 3.0f, 1.5f);
        g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
        g.setColour (accent);
        g.drawText (title, box.getX() + 10, box.getY() + 10, box.getWidth() - 20, 18, juce::Justification::centredLeft);
    };

    drawCard (masterBox,     "MASTER 4x OS",       kCrimsonGlow);
    drawCard (inlineBox,     "INLINE BASS DUCK",   kCyan);
    drawCard (layerBoxes[0], "1. SUB / BODY CORE", kCrimsonGlow);
    drawCard (layerBoxes[1], "2. PUNCH / MID",     kAmber);
    drawCard (layerBoxes[2], "3. CLICK TRANSIENT", kCyan);
    drawCard (layerBoxes[3], "4. INDUSTRIAL RUMBLE", kViolet);

    // Peak Meter inside Master box
    {
        auto mRect = juce::Rectangle<float> (static_cast<float> (masterBox.getRight() - 16),
                                             static_cast<float> (masterBox.getY() + 38),
                                             8.0f, static_cast<float> (masterBox.getHeight() - 48));
        g.setColour (juce::Colour (0xff1a1216));
        g.fillRoundedRectangle (mRect, 3.0f);
        const float h = mRect.getHeight() * juce::jlimit (0.0f, 1.0f, smoothedPeak);
        g.setColour (smoothedPeak > 0.92f ? kAmber : kCrimsonGlow);
        g.fillRoundedRectangle (mRect.getX(), mRect.getBottom() - h, mRect.getWidth(), h, 3.0f);
    }

    // Inline Duck GR readout
    const auto snap = processor.getUiSnapshot();
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.setColour (snap.inlineGrDb < -0.5f ? kCyan : kTextDim);
    g.drawText ("GR: " + juce::String (snap.inlineGrDb, 1) + " dB  |  Route Bass into KickForge Audio In",
                inlineBox.getX() + 10, inlineBox.getBottom() - 22, inlineBox.getWidth() - 20, 16,
                juce::Justification::centred);
}
