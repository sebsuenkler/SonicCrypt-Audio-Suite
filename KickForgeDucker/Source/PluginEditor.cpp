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
const juce::Colour kGreen        { 0xff38e688 };
const juce::Colour kTextBright   { 0xfff2edf0 };
const juce::Colour kTextDim      { 0xff9b8a91 };
}

DuckerLookAndFeel::DuckerLookAndFeel()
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

void DuckerLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                          juce::Slider& slider)
{
    const float radius  = juce::jmin (static_cast<float> (width), static_cast<float> (height)) * 0.42f;
    const float cx      = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
    const float cy      = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    const float angle   = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const auto accent   = slider.findColour (juce::Slider::rotarySliderFillColourId);

    juce::Path bgArc;
    bgArc.addCentredArc (cx, cy, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (0xff261b20));
    g.strokePath (bgArc, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path valArc;
    valArc.addCentredArc (cx, cy, radius, radius, 0.0f, rotaryStartAngle, angle, true);
    g.setColour (accent.withAlpha (0.28f));
    g.strokePath (valArc, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (accent);
    g.strokePath (valArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float bodyR = radius * 0.74f;
    juce::ColourGradient grad (juce::Colour (0xff2a2025), cx - bodyR, cy - bodyR,
                               juce::Colour (0xff0c080a), cx + bodyR, cy + bodyR, false);
    g.setGradientFill (grad);
    g.fillEllipse (cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f);
    g.setColour (juce::Colour (0xff3c2b33));
    g.drawEllipse (cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.0f);

    juce::Path ptr;
    ptr.addRoundedRectangle (-1.4f, -bodyR * 0.85f, 2.8f, bodyR * 0.52f, 1.2f);
    g.setColour (kTextBright);
    g.fillPath (ptr, juce::AffineTransform::rotation (angle).translated (cx, cy));
}

void DuckerLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                              bool isHighlighted, bool isDown)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool toggled = b.getToggleState();
    auto base = juce::Colour (0xff1c1318);
    if (toggled)            base = kCrimson;
    else if (isDown)        base = base.brighter (0.22f);
    else if (isHighlighted) base = base.brighter (0.12f);

    g.setColour (base);
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (toggled ? kCrimsonGlow : kPanelBorder.brighter (0.2f));
    g.drawRoundedRectangle (r, 4.0f, 1.0f);
}

void DuckerLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b,
                                          bool isHighlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    auto accent = b.getButtonText().contains ("DELTA") ? kAmber : kCrimson;

    g.setColour (on ? accent.withAlpha (0.85f) : juce::Colour (0xff191116).brighter (isHighlighted ? 0.1f : 0.0f));
    g.fillRoundedRectangle (r, 3.5f);
    g.setColour (on ? accent.brighter (0.3f) : kPanelBorder);
    g.drawRoundedRectangle (r, 3.5f, 1.0f);

    g.setColour (on ? juce::Colours::white : kTextDim);
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    g.drawText (b.getButtonText(), r, juce::Justification::centred, false);
}

void DuckerLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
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
// DuckerKnob
// =============================================================================
DuckerKnob::DuckerKnob (KickForgeDuckerAudioProcessor& proc, const juce::String& id,
                        const juce::String& title, juce::Colour accent)
    : processor (proc), paramID (id), labelText (title), accentColour (accent)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::rotarySliderFillColourId, accentColour);
    slider.onValueChange = [this] { repaint(); };
    slider.addMouseListener (this, false);
    addAndMakeVisible (slider);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, paramID, slider);
    if (auto* p = processor.apvts.getParameter (paramID))
        slider.setDoubleClickReturnValue (true, static_cast<double> (p->convertFrom0to1 (p->getDefaultValue())));
}

void DuckerKnob::resized()
{
    auto r = getLocalBounds();
    r.removeFromTop (14);
    r.removeFromBottom (15);
    slider.setBounds (r);
}

void DuckerKnob::paint (juce::Graphics& g)
{
    auto r = getLocalBounds();
    const bool learning = (processor.getMidiLearnTarget() == paramID);
    const int mappedCC  = processor.getMappedCC (paramID);

    g.setFont (juce::FontOptions (9.6f, juce::Font::bold));
    g.setColour (learning ? kAmber : kTextDim);
    juce::String topText = learning ? "LEARN CC..." : labelText;
    if (! learning && mappedCC >= 0)
        topText += " [CC" + juce::String (mappedCC) + "]";
    g.drawText (topText, r.removeFromTop (14), juce::Justification::centred, false);

    juce::String valStr;
    if (auto* p = processor.apvts.getParameter (paramID))
        valStr = p->getCurrentValueAsText();
    else
        valStr = juce::String (slider.getValue(), 1);

    g.setFont (juce::FontOptions (10.0f, juce::Font::plain));
    g.setColour (kTextBright);
    g.drawText (valStr, getLocalBounds().removeFromBottom (15), juce::Justification::centred, false);
}

void DuckerKnob::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
    {
        juce::PopupMenu menu;
        menu.addItem (1, "MIDI CC Learn");
        if (processor.getMappedCC (paramID) >= 0)
            menu.addItem (2, "Clear MIDI CC Mapping");
        menu.addItem (3, "Reset to Default");

        juce::Component::SafePointer<DuckerKnob> safeThis (this);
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
// Live Bass FFT Spectrum + Dynamic Surgical Notch EQ Curve Visualizer
// =============================================================================
DuckerSpectrumDisplay::DuckerSpectrumDisplay (KickForgeDuckerAudioProcessor& proc)
    : processor (proc),
      fft (KickForgeDuckerAudioProcessor::kFftOrder),
      window (KickForgeDuckerAudioProcessor::kFftSize, juce::dsp::WindowingFunction<float>::hann)
{
}

float DuckerSpectrumDisplay::freqToX (float hz, const juce::Rectangle<float>& r) noexcept
{
    const float clamped = juce::jlimit (20.0f, 16000.0f, hz);
    const float norm = (std::log10 (clamped) - std::log10 (20.0f)) / (std::log10 (16000.0f) - std::log10 (20.0f));
    return r.getX() + norm * r.getWidth();
}

void DuckerSpectrumDisplay::updateData()
{
    snap = processor.getUiSnapshot();
    if (processor.popFftData (fftBuf))
    {
        window.multiplyWithWindowingTable (fftBuf.data(), KickForgeDuckerAudioProcessor::kFftSize);
        fft.performFrequencyOnlyForwardTransform (fftBuf.data());

        constexpr int half = KickForgeDuckerAudioProcessor::kFftSize / 2;
        for (int i = 0; i < half; ++i)
        {
            const float mag = fftBuf[static_cast<size_t> (i)] / static_cast<float> (half);
            const float db  = juce::Decibels::gainToDecibels (mag, -90.0f);
            const float norm = juce::jlimit (0.0f, 1.0f, (db + 78.0f) / 78.0f);
            smoothedMag[static_cast<size_t> (i)] = std::max (norm, smoothedMag[static_cast<size_t> (i)] * 0.80f);
        }
    }
    else
    {
        for (auto& m : smoothedMag)
            m *= 0.92f;
    }
    repaint();
}

void DuckerSpectrumDisplay::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0a0709));
    g.fillRoundedRectangle (b, 6.0f);
    g.setColour (kPanelBorder);
    g.drawRoundedRectangle (b, 6.0f, 1.0f);

    auto plot = b.reduced (10.0f, 22.0f);
    const float zeroDbY = plot.getY() + 18.0f;

    // Log frequency grid
    static constexpr float kGridFreqs[] = { 30.0f, 50.0f, 80.0f, 120.0f, 200.0f, 500.0f, 1000.0f, 2500.0f, 5000.0f, 10000.0f };
    g.setFont (juce::FontOptions (9.0f, juce::Font::plain));
    for (float f : kGridFreqs)
    {
        const float x = freqToX (f, plot);
        g.setColour (juce::Colour (0xff1d1419));
        g.drawVerticalLine (static_cast<int> (x), plot.getY(), plot.getBottom());
        g.setColour (kTextDim.withAlpha (0.75f));
        juce::String lbl = (f >= 1000.0f) ? (juce::String (f / 1000.0f, (f == 2500.0f ? 1 : 0)) + "k") : juce::String (static_cast<int> (f));
        g.drawText (lbl, static_cast<int> (x - 18), static_cast<int> (plot.getBottom() + 2), 36, 12, juce::Justification::centred);
    }

    // dB reference lines (0, -12, -24, -36 dB)
    for (int db : { 0, -12, -24, -36 })
    {
        const float y = zeroDbY + (static_cast<float> (-db) / 38.0f) * (plot.getHeight() - 22.0f);
        g.setColour (db == 0 ? juce::Colour (0xff36252c) : juce::Colour (0xff1c1317));
        g.drawHorizontalLine (static_cast<int> (y), plot.getX(), plot.getRight());
        g.setColour (kTextDim.withAlpha (0.6f));
        g.drawText (juce::String (db) + "dB", static_cast<int> (plot.getX() + 2), static_cast<int> (y - 11), 34, 10, juce::Justification::centredLeft);
    }

    // 1. Live Bassline FFT Spectrum Fill (Cyan)
    juce::Path specPath;
    const double sr = std::max (8000.0, snap.sampleRate);
    constexpr int half = KickForgeDuckerAudioProcessor::kFftSize / 2;
    specPath.startNewSubPath (plot.getX(), plot.getBottom());
    for (int i = 1; i < half; ++i)
    {
        const float freq = static_cast<float> (i) * static_cast<float> (sr) / static_cast<float> (KickForgeDuckerAudioProcessor::kFftSize);
        if (freq < 20.0f || freq > 16000.0f) continue;
        const float x = freqToX (freq, plot);
        const float y = plot.getBottom() - smoothedMag[static_cast<size_t> (i)] * (plot.getHeight() - 12.0f);
        specPath.lineTo (x, y);
    }
    specPath.lineTo (plot.getRight(), plot.getBottom());
    specPath.closeSubPath();
    g.setColour (kCyan.withAlpha (0.14f));
    g.fillPath (specPath);
    g.setColour (kCyan.withAlpha (0.52f));
    g.strokePath (specPath, juce::PathStrokeType (1.2f));

    // 2. Live 3-Band Surgical Tracking EQ Notch Curve (Crimson Glow)
    juce::Path eqPath;
    juce::Path eqFill;
    const int numPts = 220;
    eqFill.startNewSubPath (plot.getX(), zeroDbY);
    for (int i = 0; i <= numPts; ++i)
    {
        const float norm = static_cast<float> (i) / static_cast<float> (numPts);
        const float hz   = 20.0f * std::pow (800.0f, norm); // 20 Hz .. 16 kHz log
        const float x    = plot.getX() + norm * plot.getWidth();

        float totalDb = snap.tel.broadbandDb;
        totalDb += SonicCrypt::TptSvfBell::responseDbAt (hz, snap.tel.coreFreqHz,  snap.coreQ,  snap.tel.coreCutDb);
        totalDb += SonicCrypt::TptSvfBell::responseDbAt (hz, snap.tel.subFreqHz,   snap.subQ,   snap.tel.subCutDb);
        totalDb += SonicCrypt::TptSvfBell::responseDbAt (hz, snap.tel.clickFreqHz, snap.clickQ, snap.tel.clickCutDb);
        totalDb = juce::jlimit (-38.0f, 3.0f, totalDb);

        const float y = zeroDbY + (-totalDb / 38.0f) * (plot.getHeight() - 22.0f);
        if (i == 0) eqPath.startNewSubPath (x, y);
        else        eqPath.lineTo (x, y);
        eqFill.lineTo (x, y);
    }
    eqFill.lineTo (plot.getRight(), zeroDbY);
    eqFill.closeSubPath();

    g.setColour (kCrimsonGlow.withAlpha (0.20f));
    g.fillPath (eqFill);
    g.setColour (kCrimsonGlow.withAlpha (0.35f));
    g.strokePath (eqPath, juce::PathStrokeType (4.5f));
    g.setColour (kCrimsonGlow);
    g.strokePath (eqPath, juce::PathStrokeType (2.0f));

    // 3. Live Tracked Kick Frequency Vertical Markers (Sub, Core Sweep, Click - staggered so labels never overlap!)
    auto drawMarker = [&] (float hz, const juce::String& tag, juce::Colour col, float cutDb, int rowOffset)
    {
        const float x = freqToX (hz, plot);
        g.setColour (col.withAlpha (0.75f));
        g.drawVerticalLine (static_cast<int> (x), plot.getY(), plot.getBottom());
        g.fillEllipse (x - 3.5f, zeroDbY - 3.5f, 7.0f, 7.0f);
        g.setFont (juce::FontOptions (9.2f, juce::Font::bold));
        const int lblX = static_cast<int> (juce::jlimit (plot.getX() + 36.0f, plot.getRight() - 122.0f, x - 56.0f));
        const int lblY = static_cast<int> (plot.getY() - 2) + rowOffset * 13;
        g.setColour (juce::Colour (0xc80a0709));
        g.fillRoundedRectangle (static_cast<float> (lblX), static_cast<float> (lblY), 118.0f, 12.0f, 2.5f);
        g.setColour (col);
        g.drawText (tag + " " + juce::String (hz, 0) + "Hz (" + juce::String (cutDb, 1) + "dB)",
                    lblX, lblY, 118, 12, juce::Justification::centred);
    };

    drawMarker (snap.tel.coreFreqHz,  "SWEEP", kCrimsonGlow, snap.tel.coreCutDb,  0);
    drawMarker (snap.tel.subFreqHz,   "SUB",   kAmber,       snap.tel.subCutDb,   1);
    drawMarker (snap.tel.clickFreqHz, "CLICK", kCyan,        snap.tel.clickCutDb, 0);

    // Top Status Bar inside Spectrum
    g.setFont (juce::FontOptions (10.5f, juce::Font::bold));
    juce::String status;
    juce::Colour statusCol = kTextDim;
    if (snap.tel.usingExtSc)
    {
        status    = "MODE: EXTERNAL DAW SIDECHAIN (LIVE PITCH + 3-BAND TRACKER)";
        statusCol = kAmber;
    }
    else if (snap.tel.linkActive)
    {
        status    = "KICKFORGE LINKED  [LIVE]  CH " + juce::String (snap.linkChannel + 1) + " TELEMETRY";
        statusCol = kGreen;
    }
    else
    {
        status    = "WAITING FOR KICKFORGE ON CH " + juce::String (snap.linkChannel + 1) + "  (OR SWITCH TO EXT SIDECHAIN)";
        statusCol = kTextDim;
    }
    g.setColour (statusCol);
    g.drawText (status, static_cast<int> (b.getX() + 12), static_cast<int> (b.getY() + 4),
                static_cast<int> (b.getWidth() - 160), 15, juce::Justification::centredLeft);

    g.setColour (snap.tel.totalGrDb < -0.5f ? kCrimsonGlow : kTextDim);
    g.drawText ("PEAK CARVE: " + juce::String (snap.tel.totalGrDb, 1) + " dB",
                static_cast<int> (b.getRight() - 152), static_cast<int> (b.getY() + 4), 140, 15,
                juce::Justification::centredRight);
}

// =============================================================================
// Preset Overlay
// =============================================================================
DuckerPresetOverlay::DuckerPresetOverlay (KickForgeDuckerAudioProcessor& proc, std::function<void()> onCloseCb)
    : processor (proc), onClose (std::move (onCloseCb))
{
    categoryBox.addItemList ({ "All Categories", "Surgical", "Techno", "Psytrance", "EBM & Dark", "Groove", "External SC", "Utility", "User" }, 1);
    categoryBox.setSelectedId (1, juce::dontSendNotification);
    categoryBox.onChange = [this] { refresh(); };
    addAndMakeVisible (categoryBox);

    saveNameEdit.setTextToShowWhenEmpty ("New ducker preset name...", kTextDim);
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

void DuckerPresetOverlay::refresh()
{
    allEntries.clear();
    const auto factory = SonicCrypt::getKickForgeDuckerFactoryPresets();
    for (int i = 0; i < static_cast<int> (factory.size()); ++i)
        allEntries.push_back ({ factory[static_cast<size_t> (i)].name,
                                factory[static_cast<size_t> (i)].category,
                                factory[static_cast<size_t> (i)].description,
                                true, i, {} });

    auto userFiles = processor.getUserPresetsDirectory().findChildFiles (juce::File::findFiles, false, "*.sckd");
    for (const auto& f : userFiles)
        allEntries.push_back ({ f.getFileNameWithoutExtension(), "User", "Saved user ducker preset", false, -1, f });

    const auto filterCat = categoryBox.getText();
    rows.clear();
    listContainer.removeAllChildren();

    int y = 4;
    const int rowW = juce::jmax (500, viewport.getWidth() - 18);
    for (const auto& e : allEntries)
    {
        if (filterCat != "All Categories" && e.category != filterCat)
            continue;

        struct RowComp : public juce::Component
        {
            Entry entry;
            KickForgeDuckerAudioProcessor& proc;
            std::function<void()> onDone, onRefresh;
            juce::TextButton delBtn { "DEL" };

            RowComp (const Entry& en, KickForgeDuckerAudioProcessor& p, std::function<void()> done, std::function<void()> ref)
                : entry (en), proc (p), onDone (std::move (done)), onRefresh (std::move (ref))
            {
                if (! entry.isFactory)
                {
                    delBtn.onClick = [this] { proc.deleteUserPreset (entry.userFile); if (onRefresh) onRefresh(); };
                    addAndMakeVisible (delBtn);
                }
            }
            void resized() override { if (! entry.isFactory) delBtn.setBounds (getWidth() - 48, 6, 42, 22); }
            void paint (juce::Graphics& g) override
            {
                const bool active = (proc.getCurrentPresetName() == entry.name);
                g.setColour (active ? kCrimson.withAlpha (0.28f) : juce::Colour (0xff150f13));
                g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 4.0f);
                g.setColour (active ? kCrimsonGlow : kPanelBorder);
                g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 4.0f, 1.0f);

                g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
                g.setColour (kTextBright);
                g.drawText (entry.name, 10, 3, 215, 16, juce::Justification::centredLeft);

                g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
                g.setColour (kCyan);
                g.drawText (entry.category.toUpperCase(), 230, 3, 105, 16, juce::Justification::centredLeft);

                g.setFont (juce::FontOptions (10.0f, juce::Font::plain));
                g.setColour (kTextDim);
                g.drawText (entry.desc, 10, 18, getWidth() - 62, 14, juce::Justification::centredLeft);
            }
            void mouseUp (const juce::MouseEvent&) override
            {
                if (entry.isFactory) proc.loadFactoryPreset (entry.factoryIndex);
                else                 proc.loadUserPreset (entry.userFile);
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

void DuckerPresetOverlay::resized()
{
    auto r = getLocalBounds().reduced (26);
    auto top = r.removeFromTop (34);
    categoryBox.setBounds (top.removeFromLeft (165));
    top.removeFromLeft (8);
    closeBtn.setBounds (top.removeFromRight (76));
    top.removeFromRight (8);
    saveBtn.setBounds (top.removeFromRight (92));
    top.removeFromRight (8);
    saveNameEdit.setBounds (top);
    r.removeFromTop (10);
    viewport.setBounds (r);
    refresh();
}

void DuckerPresetOverlay::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.82f));
    auto card = getLocalBounds().reduced (16).toFloat();
    g.setColour (kBgCarbon);
    g.fillRoundedRectangle (card, 8.0f);
    g.setColour (kCrimsonGlow);
    g.drawRoundedRectangle (card, 8.0f, 1.5f);
}

// =============================================================================
// Main KickForgeDucker Editor
// =============================================================================
KickForgeDuckerAudioProcessorEditor::KickForgeDuckerAudioProcessorEditor (KickForgeDuckerAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p), spectrumDisplay (p)
{
    setLookAndFeel (&lnf);
    setSize (1140, 620);

    prevPresetBtn.onClick = [this]
    {
        const int n = processor.getNumPrograms();
        processor.loadFactoryPreset ((processor.getCurrentProgram() - 1 + n) % n);
    };
    nextPresetBtn.onClick = [this]
    {
        const int n = processor.getNumPrograms();
        processor.loadFactoryPreset ((processor.getCurrentProgram() + 1) % n);
    };
    presetBtn.onClick = [this] { openPresetBrowser(); };
    slotABtn.onClick  = [this] { processor.setABSlot (false); };
    slotBBtn.onClick  = [this] { processor.setABSlot (true); };
    copyABBtn.onClick = [this] { processor.copyAtoB(); };

    sourceModeBox.addItemList ({ "KickForge Link", "Ext Sidechain" }, 1);
    for (int i = 1; i <= 8; ++i)
        linkChBox.addItem ("RX: CH " + juce::String (i), i);

    sourceModeAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "sourceMode", sourceModeBox);
    linkChAtt     = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "linkChannel", linkChBox);
    deltaAtt      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>   (processor.apvts, "listenDelta", deltaBtn);
    activeAtt     = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>   (processor.apvts, "enabled", activeBtn);

    guideBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff142630));
    guideBtn.setColour (juce::TextButton::textColourOffId, kCyan);
    guideBtn.setTooltip ("Open Interactive Quick-Start Guide & Tutorial");
    guideBtn.onClick = [this] { openTutorial(); };

    addAndMakeVisible (prevPresetBtn);
    addAndMakeVisible (presetBtn);
    addAndMakeVisible (nextPresetBtn);
    addAndMakeVisible (slotABtn);
    addAndMakeVisible (slotBBtn);
    addAndMakeVisible (copyABBtn);
    addAndMakeVisible (guideBtn);
    addAndMakeVisible (sourceModeBox);
    addAndMakeVisible (linkChBox);
    addAndMakeVisible (deltaBtn);
    addAndMakeVisible (activeBtn);
    addAndMakeVisible (spectrumDisplay);

    auto addTo = [this] (std::vector<std::unique_ptr<DuckerKnob>>& dst, const char* id, const char* lbl, juce::Colour col)
    {
        auto k = std::make_unique<DuckerKnob> (processor, id, lbl, col);
        addAndMakeVisible (*k);
        dst.push_back (std::move (k));
    };

    addTo (coreKnobs,  "coreDepthDb",  "DEPTH dB", kCrimsonGlow);
    addTo (coreKnobs,  "coreQ",        "WIDTH (Q)", kCrimsonGlow);

    addTo (subKnobs,   "subDepthDb",   "DEPTH dB", kAmber);
    addTo (subKnobs,   "subQ",         "WIDTH (Q)", kAmber);

    addTo (clickKnobs, "clickDepthDb", "DEPTH dB", kCyan);
    addTo (clickKnobs, "clickQ",       "WIDTH (Q)", kCyan);

    addTo (masterKnobs, "amount",         "AMOUNT",    kCrimsonGlow);
    addTo (masterKnobs, "broadbandBlend", "BB BLEND",  kAmber);
    addTo (masterKnobs, "attackMs",       "ATTACK",    kCyan);
    addTo (masterKnobs, "releaseMs",      "RELEASE",   kCyan);
    addTo (masterKnobs, "sensitivity",    "SENSITIVITY", kCrimsonGlow);
    addTo (masterKnobs, "freqOffsetPct",  "FREQ TRIM", kAmber);
    addTo (masterKnobs, "outputGainDb",   "OUT GAIN",  kGreen);

    startTimerHz (30);
    resized();
}

KickForgeDuckerAudioProcessorEditor::~KickForgeDuckerAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void KickForgeDuckerAudioProcessorEditor::openPresetBrowser()
{
    presetOverlay = std::make_unique<DuckerPresetOverlay> (processor, [this] { closePresetBrowser(); });
    addAndMakeVisible (*presetOverlay);
    presetOverlay->setBounds (getLocalBounds());
    presetOverlay->toFront (true);
}

void KickForgeDuckerAudioProcessorEditor::closePresetBrowser()
{
    presetOverlay.reset();
    presetBtn.setButtonText (processor.getCurrentPresetName());
}

void KickForgeDuckerAudioProcessorEditor::openTutorial()
{
    closePresetBrowser();
    std::vector<SonicCrypt::TutorialStep> steps = {
        {
            "1. QUICK START",
            "Zero-Routing Surgical Bass Ducking with KickForge",
            "Unlike ordinary sidechain compressors that crush your whole bassline, KickForge Ducker carves ONLY the exact frequencies your kick is playing at every millisecond.",
            "[KICKFORGE (CH 1)]  == LIVE TELEMETRY (ZERO ROUTING) ==>  [BASS TRACK -> KICKFORGE DUCKER (RX: CH 1)]\n"
            "  31 dB cut on colliding kick sweep/sub  |  Upper bass harmonics stay 100% untouched!",
            {
                { "STEP 1 - INSERT ON YOUR BASS",
                  "Place KickForge Ducker on your Bass track, Synth Bass bus, or Sub track. Keep the top selector on 'KickForge Link' and 'RX: CH 1'." },
                { "STEP 2 - PLAY KICKFORGE",
                  "Run KickForge on your Kick track set to 'LINK TX: CH 1'. The top bar turns green: KICKFORGE LINKED [LIVE] CH 1 TELEMETRY." },
                { "STEP 3 - WATCH THE RED NOTCH",
                  "In the spectrum display, cyan is your live bassline and the glowing red curve shows the surgical 3-band EQ notch moving dynamically with each kick hit." },
                { "ZERO LATENCY & PHASE SAFE",
                  "Powered by unconditionally stable Cytomic TPT-SVF Bell filters - zero latency, zero zipper noise even during extreme 1500 Hz -> 45 Hz pitch sweeps." }
            }
        },
        {
            "2. 3 SURGICAL BANDS",
            "Control Every Frequency Zone Independently",
            "Dial exact attenuation depth (0 to 36 dB) and filter width (Q) for each of the three tracked kick components.",
            "1. CORE SWEEP TRACKER (Red)   +   2. SUB ANCHOR GUARD (Amber)   +   3. CLICK CLARITY DIP (Cyan)",
            {
                { "1. CORE SWEEP TRACKER",
                  "Follows KickForge's live downward pitch envelope in real time. Higher Q = narrower laser-surgical notch; lower Q = wider smooth carve." },
                { "2. SUB ANCHOR GUARD",
                  "Locks onto the kick's fundamental sub note (e.g. 49 Hz) to stop low-end phase cancellation and club mud without thinning out the bass mids." },
                { "3. CLICK CLARITY DIP",
                  "Opens a fast micro-notch around the kick's Click frequency (e.g. 3-5 kHz) so the beater transient cuts effortlessly through distorted saw basses." },
                { "BROADBAND BLEND (BB BLEND)",
                  "Keep at 0.00 for pure surgical frequency carving with zero pumping, or raise BB BLEND (0.15-0.65) to blend in classic rhythmic sidechain volume ducking." }
            }
        },
        {
            "3. EXT SC & DELTA",
            "Use With ANY Kick Sample & Audit What You Carve",
            "KickForge Ducker also works universally with audio drum loops or third-party kick synths, plus lets you solo the exact carved frequencies.",
            "SWITCH MODE: [KickForge Link] <--> [Ext Sidechain]    |    AUDIT BUTTON: [LISTEN DELTA]",
            {
                { "EXTERNAL DAW SIDECHAIN MODE",
                  "Switch top-right mode to 'Ext Sidechain' and route any kick track to the plugin's Sidechain input. The built-in pitch + 3-band tracker follows it live!" },
                { "LISTEN DELTA (SOLO CARVE)",
                  "Click LISTEN DELTA in the header to hear ONLY the exact bass frequencies being removed (Dry minus Wet). Ideal for dialing Q, Depth, and Release with precision." },
                { "ATTACK, RELEASE & SENSITIVITY",
                  "Fast Attack (0.5-1.5 ms) catches sharp transients; tight Release (35-75 ms) keeps 16th-note psy/techno bass rolling; Sensitivity scales trigger response." },
                { "FREQ TRIM (-25% .. +25%)",
                  "Fine-tunes all three tracked notch centers slightly higher or lower to match bass harmonics or compensate for external kick pitch detection." }
            }
        },
        {
            "4. PRESETS & PRO TIPS",
            "Presets, A/B Comparison & MIDI CC Learn",
            "Start from 11 genre-tuned factory presets (Surgical, Techno, Psytrance, EBM, External SC) and customize for your mix.",
            "PRESET BROWSER (.sckd)   |   A / B / A>B COMPARE   |   RIGHT-CLICK ANY KNOB = MIDI CC LEARN",
            {
                { "PRESET LOADING KEEPS YOUR CHANNEL",
                  "Switching presets automatically preserves your RX Link Channel (CH 1-8) so your routing never breaks while auditioning ducking styles." },
                { "SUB-ONLY PHASE GUARD TRICK",
                  "Try the 'Sub-Only Phase Guard' preset on rolling darkwave/EBM basslines: it carves 28 dB strictly at the sub root while leaving mid/high grit untouched." },
                { "MULTI-GROUP ROUTING (CH 1-8)",
                  "Run multiple KickForge + Ducker pairs simultaneously on separate channels (e.g. CH 1 Kick -> Sub Bass, CH 2 Snare/Perc -> Leads)." },
                { "MIDI CC LEARN & RESET",
                  "Right-click any knob for MIDI CC Learn, clear mapping, or double-click / right-click to reset to default." }
            }
        }
    };

    tutorialOverlay = std::make_unique<SonicCrypt::TutorialOverlay> (
        "KICKFORGE DUCKER", kCyan, std::move (steps), [this] { closeTutorial(); });
    addAndMakeVisible (*tutorialOverlay);
    tutorialOverlay->setBounds (getLocalBounds());
    tutorialOverlay->toFront (true);
    tutorialOverlay->grabKeyboardFocus();
}

void KickForgeDuckerAudioProcessorEditor::closeTutorial()
{
    tutorialOverlay.reset();
}

void KickForgeDuckerAudioProcessorEditor::timerCallback()
{
    spectrumDisplay.updateData();
    const auto snap = processor.getUiSnapshot();
    smoothedGr  = std::max (std::abs (snap.tel.totalGrDb), smoothedGr * 0.84f);
    smoothedIn  = std::max (snap.inPeak,  smoothedIn * 0.86f);
    smoothedOut = std::max (snap.outPeak, smoothedOut * 0.86f);

    presetBtn.setButtonText (processor.getCurrentPresetName());
    slotABtn.setToggleState (! processor.isSlotB(), juce::dontSendNotification);
    slotBBtn.setToggleState (processor.isSlotB(), juce::dontSendNotification);
    linkChBox.setEnabled (! snap.tel.usingExtSc);
    repaint (meterBox);
}

void KickForgeDuckerAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (10);

    // Header
    auto header = area.removeFromTop (48);
    header.removeFromLeft (354); // Logo + Title + Subtitle (zero overlap!)
    prevPresetBtn.setBounds (header.removeFromLeft (24).reduced (1, 10));
    presetBtn.setBounds     (header.removeFromLeft (168).reduced (2, 10));
    nextPresetBtn.setBounds (header.removeFromLeft (24).reduced (1, 10));
    header.removeFromLeft (6);
    slotABtn.setBounds  (header.removeFromLeft (26).reduced (1, 10));
    slotBBtn.setBounds  (header.removeFromLeft (26).reduced (1, 10));
    copyABBtn.setBounds (header.removeFromLeft (44).reduced (1, 10));
    header.removeFromLeft (6);
    guideBtn.setBounds  (header.removeFromLeft (56).reduced (2, 10));

    activeBtn.setBounds     (header.removeFromRight (64).reduced (2, 10));
    deltaBtn.setBounds      (header.removeFromRight (96).reduced (2, 10));
    linkChBox.setBounds     (header.removeFromRight (88).reduced (2, 10));
    sourceModeBox.setBounds (header.removeFromRight (126).reduced (2, 10));

    area.removeFromTop (8);

    // Top Spectrum + GR/IO Meter Deck
    auto topDeck = area.removeFromTop (245);
    meterBox = topDeck.removeFromRight (96);
    topDeck.removeFromRight (8);
    spectrumDisplay.setBounds (topDeck);

    area.removeFromTop (10);

    // Bottom Row 1: 3 Surgical Tracking Band Cards
    auto bandsRow = area.removeFromTop (148);
    const int bw = (bandsRow.getWidth() - 16) / 3;
    cardBoxes[0] = bandsRow.removeFromLeft (bw);
    bandsRow.removeFromLeft (8);
    cardBoxes[1] = bandsRow.removeFromLeft (bw);
    bandsRow.removeFromLeft (8);
    cardBoxes[2] = bandsRow;

    auto layoutBandKnobs = [] (const juce::Rectangle<int>& box, std::vector<std::unique_ptr<DuckerKnob>>& knobs)
    {
        auto r = box.reduced (10);
        r.removeFromTop (24);
        const int kw = r.getWidth() / juce::jmax (1, static_cast<int> (knobs.size()));
        for (size_t i = 0; i < knobs.size(); ++i)
            knobs[i]->setBounds (r.getX() + static_cast<int> (i) * kw, r.getY(), kw, r.getHeight());
    };
    layoutBandKnobs (cardBoxes[0], coreKnobs);
    layoutBandKnobs (cardBoxes[1], subKnobs);
    layoutBandKnobs (cardBoxes[2], clickKnobs);

    area.removeFromTop (10);

    // Bottom Row 2: Master Timing, Broadband Blend & Output Card
    cardBoxes[3] = area;
    layoutBandKnobs (cardBoxes[3], masterKnobs);

    if (presetOverlay != nullptr)
        presetOverlay->setBounds (getLocalBounds());
    if (tutorialOverlay != nullptr)
        tutorialOverlay->setBounds (getLocalBounds());
}

void KickForgeDuckerAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBgObsidian);

    // Header gradient bar
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff191016), 0.0f, 0.0f,
                                             kBgObsidian, 0.0f, 58.0f, false));
    g.fillRect (0, 0, getWidth(), 58);
    g.setColour (kCrimson.withAlpha (0.55f));
    g.drawHorizontalLine (58, 0.0f, static_cast<float> (getWidth()));

    SonicCrypt::drawLogo (g, juce::Rectangle<float> (12.0f, 8.0f, 166.0f, 22.0f), kCrimsonGlow);
    g.setFont (juce::FontOptions (14.5f, juce::Font::bold));
    g.setColour (kTextBright);
    g.drawText ("KICKFORGE DUCKER", 182, 8, 174, 22, juce::Justification::centredLeft);
    g.setFont (juce::FontOptions (9.4f, juce::Font::plain));
    g.setColour (kTextDim);
    g.drawText ("SURGICAL FREQUENCY-TRACKING BASS DUCKER  |  ZERO LATENCY", 14, 33, 344, 14, juce::Justification::centredLeft);

    auto drawCard = [&] (const juce::Rectangle<int>& box, const juce::String& title, juce::Colour accent)
    {
        auto f = box.toFloat();
        g.setColour (kBgCarbon);
        g.fillRoundedRectangle (f, 6.0f);
        g.setColour (kPanelBorder);
        g.drawRoundedRectangle (f, 6.0f, 1.0f);
        g.setColour (accent.withAlpha (0.85f));
        g.fillRoundedRectangle (f.getX() + 1.0f, f.getY() + 1.0f, f.getWidth() - 2.0f, 3.0f, 1.5f);
        g.setFont (juce::FontOptions (10.8f, juce::Font::bold));
        g.setColour (accent);
        g.drawText (title, box.getX() + 10, box.getY() + 8, box.getWidth() - 20, 16, juce::Justification::centredLeft);
    };

    drawCard (cardBoxes[0], "1. CORE SWEEP TRACKER",  kCrimsonGlow);
    drawCard (cardBoxes[1], "2. SUB ANCHOR GUARD",    kAmber);
    drawCard (cardBoxes[2], "3. CLICK CLARITY DIP",   kCyan);
    drawCard (cardBoxes[3], "TIMING, BROADBAND BLEND & MASTER OUTPUT", kCrimsonGlow);

    // GR + I/O Meter Panel
    drawCard (meterBox, "METERS", kCrimsonGlow);
    auto mr = meterBox.reduced (10);
    mr.removeFromTop (24);
    mr.removeFromBottom (16);
    const int barW = 14;
    const int gap = 10;
    const int startX = mr.getCentreX() - (barW * 3 + gap * 2) / 2;

    auto drawBar = [&] (int x, float norm, juce::Colour col, const juce::String& lbl, bool topDown)
    {
        auto barRect = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (mr.getY()),
                                               static_cast<float> (barW), static_cast<float> (mr.getHeight()));
        g.setColour (juce::Colour (0xff1a1216));
        g.fillRoundedRectangle (barRect, 3.0f);
        const float h = barRect.getHeight() * juce::jlimit (0.0f, 1.0f, norm);
        g.setColour (col);
        if (topDown)
            g.fillRoundedRectangle (barRect.getX(), barRect.getY(), barRect.getWidth(), h, 3.0f);
        else
            g.fillRoundedRectangle (barRect.getX(), barRect.getBottom() - h, barRect.getWidth(), h, 3.0f);

        g.setFont (juce::FontOptions (9.0f, juce::Font::bold));
        g.setColour (kTextDim);
        g.drawText (lbl, x - 4, mr.getBottom() + 2, barW + 8, 12, juce::Justification::centred);
    };

    drawBar (startX,                 smoothedIn,         kCyan,        "IN",  false);
    drawBar (startX + barW + gap,    smoothedGr / 36.0f, kCrimsonGlow, "GR",  true);
    drawBar (startX + (barW + gap) * 2, smoothedOut,     kGreen,       "OUT", false);
}
