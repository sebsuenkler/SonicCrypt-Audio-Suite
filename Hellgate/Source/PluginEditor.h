#pragma once

#include "PluginProcessor.h"
#include "../../Shared/SonicCryptSuiteUI.h"
#include <JuceHeader.h>
#include <array>
#include <functional>
#include <memory>
#include <vector>

//==============================================================================
// Hellgate LookAndFeel - Black & Dark Crimson Cyber-Industrial Look
//==============================================================================
class HellgateLookAndFeel : public juce::LookAndFeel_V4
{
public:
    static inline const juce::Colour kObsidianBg  { 0xff070608 };
    static inline const juce::Colour kCarbonPanel { 0xff100c0e };
    static inline const juce::Colour kCarbonCard  { 0xff161013 };
    static inline const juce::Colour kDarkCrimson { 0xff5a0c14 };
    static inline const juce::Colour kCrimsonCore { 0xffc81428 };
    static inline const juce::Colour kCrimsonGlow { 0xffff2e46 };
    static inline const juce::Colour kCyberAmber  { 0xffff6a28 };
    static inline const juce::Colour kSteelBorder { 0xff3a161c };
    static inline const juce::Colour kCyberWhite  { 0xffece6e8 };
    static inline const juce::Colour kCyberDim    { 0xff9a8288 };

    HellgateLookAndFeel()
    {
        setColour (juce::ResizableWindow::backgroundColourId, kObsidianBg);
        setColour (juce::Slider::textBoxTextColourId,         kCyberWhite);
        setColour (juce::Slider::textBoxBackgroundColourId,   juce::Colour (0xff0b080a));
        setColour (juce::Slider::textBoxOutlineColourId,      kSteelBorder);
        setColour (juce::ComboBox::backgroundColourId,        juce::Colour (0xff0d090b));
        setColour (juce::ComboBox::textColourId,              kCyberWhite);
        setColour (juce::ComboBox::outlineColourId,           kSteelBorder);
        setColour (juce::ComboBox::arrowColourId,             kCrimsonGlow);
        setColour (juce::PopupMenu::backgroundColourId,       juce::Colour (0xff120c0f));
        setColour (juce::Slider::textBoxOutlineColourId,         SonicCrypt::Palette::border);
        setColour (juce::TextButton::buttonColourId,              juce::Colour (0xff1c1318));
        setColour (juce::PopupMenu::textColourId,             kCyberWhite);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, kCrimsonCore);
        setColour (juce::PopupMenu::highlightedTextColourId,  kCyberWhite);
        setColour (juce::TextEditor::backgroundColourId,      juce::Colour (0xff0b080a));
        setColour (juce::TextEditor::textColourId,            kCyberWhite);
        setColour (juce::TextEditor::outlineColourId,         kSteelBorder);
        setColour (juce::TextEditor::focusedOutlineColourId,  kCrimsonGlow);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        const float cx = x + width * 0.5f;
        const float cy = y + height * 0.5f;
        const float radius = juce::jmax (9.5f, juce::jmin (width, height) * 0.40f);
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
        if (accent.isTransparent()) accent = kCrimsonCore;

        // Cyber LED scale ticks
        for (int i = 0; i <= 10; ++i)
        {
            const float norm = static_cast<float> (i) / 10.0f;
            const float a = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
            const float r0 = radius + 4.2f;
            const float r1 = radius + (i % 5 == 0 ? 7.6f : 6.0f);
            g.setColour (norm <= sliderPos ? accent : juce::Colour (0xff3a181e));
            g.drawLine (cx + std::cos (a) * r0, cy + std::sin (a) * r0,
                        cx + std::cos (a) * r1, cy + std::sin (a) * r1, i % 5 == 0 ? 1.5f : 1.0f);
        }

        // Background track + neon crimson arc
        juce::Path bgArc; bgArc.addCentredArc (cx, cy, radius + 2.4f, radius + 2.4f, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (0xff260e12));
        g.strokePath (bgArc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path valArc; valArc.addCentredArc (cx, cy, radius + 2.4f, radius + 2.4f, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (accent.withAlpha (0.30f));
        g.strokePath (valArc, juce::PathStrokeType (5.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (accent);
        g.strokePath (valArc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Matte black metallic cyber knob cap
        juce::ColourGradient grad (juce::Colour (0xff241c20), cx - radius * 0.4f, cy - radius * 0.4f,
                                   juce::Colour (0xff070506), cx + radius * 0.5f, cy + radius * 0.5f, true);
        g.setGradientFill (grad);
        g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
        g.setColour (juce::Colour (0xff561c26));
        g.drawEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.3f);

        // Laser indicator line
        juce::Path ptr;
        ptr.startNewSubPath (0.0f, -radius + 2.0f);
        ptr.lineTo (0.0f, -radius * 0.25f);
        g.setColour (accent.brighter (0.4f));
        g.strokePath (ptr, juce::PathStrokeType (2.4f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded),
                      juce::AffineTransform::rotation (angle).translated (cx, cy));
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& bg, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.8f);
        auto c = bg;
        if (down) c = c.brighter (0.18f);
        else if (over) c = c.brighter (0.10f);

        const float ch = 4.0f;
        juce::Path p;
        p.startNewSubPath (r.getX() + ch, r.getY());
        p.lineTo (r.getRight(), r.getY());
        p.lineTo (r.getRight(), r.getBottom() - ch);
        p.lineTo (r.getRight() - ch, r.getBottom());
        p.lineTo (r.getX(), r.getBottom());
        p.lineTo (r.getX(), r.getY() + ch);
        p.closeSubPath();

        juce::ColourGradient grad (c.brighter (0.06f), r.getX(), r.getY(), c.darker (0.20f), r.getX(), r.getBottom(), false);
        g.setGradientFill (grad);
        g.fillPath (p);
        g.setColour (over ? kCrimsonGlow : kSteelBorder);
        g.strokePath (p, juce::PathStrokeType (1.15f));
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool) override
    {
        auto r = b.getLocalBounds().toFloat();
        const bool on = b.getToggleState();
        const float sz = 13.0f;
        auto box = juce::Rectangle<float> (r.getX() + 2.0f, r.getCentreY() - sz * 0.5f, sz, sz);
        g.setColour (on ? kCrimsonCore : juce::Colour (0xff120b0d));
        g.fillRect (box);
        g.setColour (on ? kCrimsonGlow : (over ? kCyberWhite : kSteelBorder));
        g.drawRect (box, 1.2f);
        if (on)
        {
            g.setColour (kCyberWhite);
            g.fillRect (box.reduced (3.5f));
        }
        g.setColour (on ? kCyberWhite : kCyberDim);
        g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
        g.drawFittedText (b.getButtonText(), r.withTrimmedLeft (sz + 6.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.72f);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override
    {
        return juce::Font (juce::FontOptions (juce::jlimit (10.5f, 12.5f, static_cast<float> (buttonHeight) * 0.44f), juce::Font::bold));
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override
    {
        return juce::Font (juce::FontOptions (11.5f, juce::Font::bold));
    }

    juce::Font getPopupMenuFont() override
    {
        return juce::Font (juce::FontOptions (12.0f));
    }
};

//==============================================================================
// MIDI-Learn Rotary Slider
//==============================================================================
class HgMidiLearnSlider : public juce::Slider
{
public:
    HgMidiLearnSlider (HellgateAudioProcessor& p, juce::String pid)
        : processor (p), paramId (std::move (pid)) {}

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
        {
            juce::PopupMenu m;
            const int cc = processor.getMidiCcForParam (paramId);
            m.addItem (1, processor.isLearningParam (paramId) ? "Cancel MIDI Learn" : "MIDI Learn (Move CC)");
            if (cc >= 0) m.addItem (2, "Clear CC " + juce::String (cc));
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                [this] (int r)
                {
                    if (r == 1) { if (processor.isLearningParam (paramId)) processor.cancelMidiLearn(); else processor.startMidiLearn (paramId); }
                    else if (r == 2) processor.clearMidiLearnForParam (paramId);
                });
            return;
        }
        juce::Slider::mouseDown (e);
    }

private:
    HellgateAudioProcessor& processor;
    juce::String paramId;
};

//==============================================================================
// Button that starts an external file drag while the mouse is still held down
//==============================================================================
class HgDragButton : public juce::TextButton
{
public:
    using juce::TextButton::TextButton;
    std::function<void()> onDragStart;

    void mouseDown (const juce::MouseEvent& e) override { dragStarted = false; juce::TextButton::mouseDown (e); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragStarted) return;
        juce::TextButton::mouseDrag (e);
        if (e.getDistanceFromDragStart() < 5) return;
        dragStarted = true;
        setState (juce::Button::buttonNormal);
        if (onDragStart) onDragStart();
    }

private:
    bool dragStarted = false;
};

//==============================================================================
// Interactive Mini Keyboard
//==============================================================================
class HgMiniKeyboard : public juce::Component
{
public:
    explicit HgMiniKeyboard (HellgateAudioProcessor& p) : processor (p)
    {
        octDownBtn.onClick = [this]() { baseOctave = juce::jmax (0, baseOctave - 1); repaint(); };
        octUpBtn.onClick   = [this]() { baseOctave = juce::jmin (5, baseOctave + 1); repaint(); };
        panicBtn.setColour (juce::TextButton::buttonColourId, HellgateLookAndFeel::kDarkCrimson);
        panicBtn.onClick   = [this]() { processor.requestPanic(); };
        addAndMakeVisible (octDownBtn); addAndMakeVisible (octUpBtn); addAndMakeVisible (panicBtn);
    }
    ~HgMiniKeyboard() override { if (mouseNote >= 0) processor.pushUiMidiNote (mouseNote, false); } // editor closed with a key held
    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    int noteAtPoint (juce::Point<float> p) const;
    HellgateAudioProcessor& processor;
    juce::TextButton octDownBtn { "OCT -" }, octUpBtn { "OCT +" }, panicBtn { "PANIC" };
    juce::Rectangle<float> keysRect;
    int baseOctave = 2, mouseNote = -1;
};

//==============================================================================
// Interactive 16-Step Trance Gate Grid
//==============================================================================
class HgTranceGateGrid : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit HgTranceGateGrid (HellgateAudioProcessor& p) : processor (p) {}
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;

private:
    HellgateAudioProcessor& processor;
};

//==============================================================================
// Interactive 16-Step Pitch Sequencer Grid
//==============================================================================
class HgSynthSeqGrid : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit HgSynthSeqGrid (HellgateAudioProcessor& p) : processor (p) {}
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;

private:
    void handleMouse (const juce::MouseEvent& e);
    HellgateAudioProcessor& processor;
};

//==============================================================================
// Interactive 16-Step DS Thorn-Style Glitch Sequencer Grid
//==============================================================================
class HgGlitchGrid : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit HgGlitchGrid (HellgateAudioProcessor& p) : processor (p) {}
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;

private:
    HellgateAudioProcessor& processor;
};

//==============================================================================
// Interactive 8x16 Aggrotech Drum Matrix
//==============================================================================
class HgDrumMatrix : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit HgDrumMatrix (HellgateAudioProcessor& p) : processor (p) {}
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override { handleCell (e.position, true); }
    void mouseDrag (const juce::MouseEvent& e) override { handleCell (e.position, false); }
    void mouseUp (const juce::MouseEvent&) override     { lastPad = lastStep = -1; }

private:
    void handleCell (juce::Point<float> pos, bool isDown);
    HellgateAudioProcessor& processor;
    bool paintVal = true;
    int lastPad = -1, lastStep = -1;
};

//==============================================================================
// Preset Manager Overlay (Dynamic Counter + 1-Click Favorites)
//==============================================================================
class HgPresetOverlay : public juce::Component
{
public:
    HgPresetOverlay (HellgateAudioProcessor& p, std::function<void()> onClosed);
    void refreshEntries();
    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    struct Model : public juce::ListBoxModel
    {
        explicit Model (HgPresetOverlay& o) : owner (o) {}
        int getNumRows() override { return static_cast<int> (owner.filteredEntries.size()); }
        void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool sel) override;
        void listBoxItemClicked (int row, const juce::MouseEvent& e) override;
        HgPresetOverlay& owner;
    };

    void rebuildFilteredList();
    void loadEntry (const Hellgate::PresetEntry& e);
    void showUserMenu (const Hellgate::PresetEntry& e);

    HellgateAudioProcessor& processor;
    std::function<void()> closeCallback;
    std::vector<Hellgate::PresetEntry> allEntries, filteredEntries;
    juce::String selectedCategory { "All" };
    juce::StringArray activeFilterTags;
    bool favoritesOnly = false, userOnly = false;

    juce::TextButton closeBtn { "CLOSE" }, favFilterBtn { "* FAVORITES" }, userFilterBtn { "USER ONLY" };
    juce::TextEditor searchBox;
    std::vector<std::unique_ptr<juce::TextButton>> catButtons;
    Model listModel { *this };
    juce::ListBox listBox { "HgPresets", &listModel };
    juce::TextEditor saveNameBox;
    juce::ComboBox saveCatBox;
    juce::TextButton saveBtn { "SAVE .HGATE" };
    juce::Label statusLabel;
};

//==============================================================================
// English Help & Quick-Reference Overlay
//==============================================================================
class HgHelpOverlay : public juce::Component
{
public:
    explicit HgHelpOverlay (std::function<void()> onClosed);
    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    std::function<void()> closeCallback;
    juce::TextButton closeBtn { "CLOSE" };
    juce::TextEditor helpText;
};

//==============================================================================
// Main Content View (1380 x 800 Cyber Canvas)
//==============================================================================
class HellgateMainContentView : public juce::Component, public juce::DragAndDropContainer
{
public:
    static constexpr int kBaseW = 1380;
    static constexpr int kBaseH = 800;

    HellgateMainContentView (HellgateAudioProcessor& p, std::function<void (float)> onZoom);
    ~HellgateMainContentView() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override;
    void resized() override;
    void tickUI();
    void updateZoomBox (float scale);

private:
    using LNF = HellgateLookAndFeel;

    struct LabeledKnob
    {
        std::unique_ptr<HgMidiLearnSlider> slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
        void setBounds (juce::Rectangle<int> r) { label.setBounds (r.removeFromTop (16)); if (slider != nullptr) slider->setBounds (r); }
        void setVisible (bool v) { label.setVisible (v); if (slider != nullptr) slider->setVisible (v); }
    };

    struct LabeledCombo
    {
        juce::ComboBox box;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
        void setBounds (juce::Rectangle<int> r) { label.setBounds (r.removeFromTop (16)); box.setBounds (r); }
        void setVisible (bool v) { label.setVisible (v); box.setVisible (v); }
    };

    struct LabeledToggle
    {
        juce::ToggleButton btn;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> att;
        void setBounds (juce::Rectangle<int> r) { btn.setBounds (r); }
        void setVisible (bool v) { btn.setVisible (v); }
    };

    void setupKnob   (LabeledKnob& k, const juce::String& pid, const juce::String& lbl, juce::Colour accent);
    void setupCombo  (LabeledCombo& c, const juce::String& pid, const juce::String& lbl, const juce::StringArray& items);
    void setupToggle (LabeledToggle& t, const juce::String& pid, const juce::String& lbl);
    void buildCyberTexture();
    void applyAllTooltips();
    void selectTab (int idx);
    void updateTabVisibility();
    void refreshHeaderLabels();

    HellgateAudioProcessor& processor;
    std::function<void (float)> zoomCallback;
    HellgateLookAndFeel lnf;
    juce::Image carbonBgTex;

    int activeTab = 0;
    bool prevKitMode = false;
    int quickSaveFlash = 0;
    float dancePhase = 0.0f;
    float danceEnergy = 0.0f;

    SonicCrypt::BrandHeader brand { "HELLGATE", "",
                                    "Hybrid virtual analogue and wavetable synthesizer with drum machine, trance gate and glitch sequencer.", SonicCrypt::Palette::crimsonGlow };
    juce::Rectangle<int> headerRect, rndStripRect, scopeRect, dancerRect, ledBarRect, meterRect, tabAreaRect, keyboardRect;
    std::array<juce::Rectangle<int>, 8> subCardRects;

    // Header
    juce::TextButton prevPresetBtn { "<" }, presetBarBtn { "PRESETS" }, nextPresetBtn { ">" };
    juce::TextButton quickSaveBtn { "SAVE" }, midiLearnBannerBtn { "MIDI LEARN" };
    juce::TextButton abToggleBtn { "A/B: A" }, abCopyBtn { "A>B" }, helpBtn { "?" };
    LabeledToggle kitModeTog, glideOnTog, headerSeqOnTog;
    juce::ComboBox zoomBox;

    // Direct 2-Row 1-Click Randomizer Strip (Instant Access + Musical MUTATE + UNDO)
    juce::TextButton rndBrutalBtn    { "RND BRUTAL" },   rndMysticBtn { "RND MYSTIC" };
    juce::TextButton rndBassBtn      { "RND BASS" },     rndRevBtn    { "RND REVBASS" }, rndAcidBtn   { "RND ACID" },   rndPadBtn { "RND PAD" };
    juce::TextButton rndGateBtn      { "RND GATE" },     rndChoirBtn  { "RND CHOIR" },   rndArpBtn    { "RND ARP/SEQ" };
    juce::TextButton rndFxBtn        { "RND FX" },       rndKitBtn    { "RND KIT" },     rndBeatBtn   { "RND BEAT" };
    juce::TextButton mutateBtn       { "MUTATE" },       undoBtn      { "UNDO" };

    std::array<juce::TextButton, 5> tabButtons;

    // Tab 0: Dual Wavetable + Unison + Warp + 8-Mode Studio Filter + Dark Chord Mode
    LabeledCombo  osc1WaveCmb, osc1WarpModeCmb, osc2WaveCmb, fltModeCmb, chordModeCmb;
    LabeledToggle oscRetrigTog;
    LabeledKnob   osc1WtPosKnob, osc1WarpKnob, osc1UniKnob, osc1DetKnob, osc1SprKnob, osc1MixKnob;
    LabeledKnob   osc2WtPosKnob, osc2SemiKnob, osc2FineKnob, osc2UniKnob, osc2DetKnob, osc2MixKnob;
    LabeledKnob   fmKnob, ringModKnob, subMixKnob, noiseMixKnob, driftKnob;
    LabeledKnob   fltCutKnob, fltResKnob, fltDrvKnob, fltEnvKnob, fltKeyTrackKnob, pitchEnvKnob;
    LabeledKnob   ampAKnob, ampDKnob, ampSKnob, ampRKnob, fltAKnob, fltDKnob, fltSKnob, fltRKnob;
    juce::Rectangle<int> wt1WaveRect, wt2WaveRect;

    // Tab 1: Dual LFOs, Mod Envelope, 4 Performance Macros, Glide & Pitch Bend
    LabeledCombo  lfo1WaveCmb, lfoDivCmb, lfo1Dest1Cmb, lfo1Dest2Cmb;
    LabeledToggle lfoSyncTog, lfo1RetrigTog;
    LabeledKnob   lfoRateKnob, lfoAmtKnob, lfoPitchKnob;

    LabeledCombo  lfo2WaveCmb, lfo2DivCmb, lfo2Dest1Cmb, lfo2Dest2Cmb;
    LabeledToggle lfo2SyncTog, lfo2RetrigTog;
    LabeledKnob   lfo2RateKnob, lfo2Amt1Knob, lfo2Amt2Knob;

    LabeledCombo  modEnvDestCmb;
    LabeledKnob   modEnvAKnob, modEnvDKnob, modEnvAmtKnob;
    LabeledKnob   macDarkColdKnob, macAggroKnob, macMotionKnob, macSpaceKnob;

    LabeledToggle monoLegatoTog;
    LabeledCombo  mwDestCmb;
    LabeledKnob   glideKnob, pbRangeKnob, mwAmtKnob, velToFltKnob;
    juce::Rectangle<int> lfo1MeterRect, lfo2MeterRect;

    // Tab 2: Trance Gate, Arp/Seq & DS Thorn Glitch Sequencer
    LabeledToggle gateOnTog, arpOnTog, seqOnTog, dawSyncTog, glitchOnTog;
    LabeledCombo  gateDivCmb, arpModeCmb, seqDivCmb, seqScaleCmb, glitchDivCmb;
    LabeledKnob   gateStepsKnob, gateDepthKnob, gateLenKnob, gateSmoothKnob, gatePanKnob;
    LabeledKnob   seqStepsKnob, seqGateKnob, seqSwingKnob, arpOctKnob, manualBpmKnob;
    LabeledKnob   glitchStepsKnob, glitchMixKnob;
    juce::TextButton gPre1 { "CLASSIC 16" }, gPre2 { "STUTTER" }, gPre3 { "OFFBEAT" }, gPre4 { "SYNCOPATED" }, gPreRnd { "RND GATE" };
    juce::TextButton sPre1 { "PHRYGIAN" }, sPre2 { "GOTHIC" }, sPre3 { "EBM OCT" }, sPre4 { "ACID 303" }, sPreRnd { "RND SEQ" };
    HgDragButton seqDragMidiBtn { "DRAG MIDI" };
    juce::TextButton glPre1 { "STUTTER" }, glPre2 { "BRUTAL" }, glPre3 { "REV/TAPE" }, glPre4 { "CHOP" }, glPreRnd { "RND GLITCH" };
    HgTranceGateGrid gateGrid;
    HgSynthSeqGrid   synthSeqGrid;
    HgGlitchGrid     glitchGrid;

    // Tab 3: 8-Part Aggrotech Drums + 8x16 Matrix
    LabeledToggle drumSeqOnTog, drumKeyTrigTog, drumLockTog;
    juce::TextButton dPat1 { "STOMP 4/4" }, dPat2 { "EBM DRIVE" }, dPat3 { "INDUSTRIAL" }, dPat4 { "HARD 4/4" }, dPatRnd { "RND BEAT" }, dKitRnd { "RND KIT" };
    HgDragButton dragMidiBtn { "DRAG MIDI" };
    struct DrumPadUI
    {
        juce::TextButton trigBtn, rndBtn { "R" }, muteBtn { "M" }, soloBtn { "S" };
        juce::ComboBox   modelBox;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> muteAtt, soloAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modelAtt;
        LabeledKnob pitchK, decayK, toneK, driveK, levelK;
        void setVisible (bool v)
        {
            trigBtn.setVisible (v); rndBtn.setVisible (v); muteBtn.setVisible (v); soloBtn.setVisible (v); modelBox.setVisible (v);
            pitchK.setVisible (v); decayK.setVisible (v); toneK.setVisible (v); driveK.setVisible (v); levelK.setVisible (v);
        }
    };
    std::array<DrumPadUI, Hellgate::kNumDrumPads> drumPadUIs;
    HgDrumMatrix drumMatrix;

    // Tab 4: Saturation, Dark Phaser, Hyper-Chorus, Delay, Cathedral Shimmer, 3-Band EQ & 4/4 Sidechain Ducker
    LabeledToggle distOnTog, delaySyncTog, bassMonoTog;
    LabeledCombo  distModeCmb, delayDivCmb;
    LabeledKnob   distDriveKnob, distMixKnob, phaserMixKnob, chorusMixKnob;
    LabeledKnob   delayMsKnob, delayFbKnob, delayMixKnob;
    LabeledKnob   revSizeKnob, revDampKnob, revShimmerKnob, revMixKnob;
    LabeledKnob   lowCutKnob, eqLowKnob, eqMidKnob, eqHighKnob, analogWarmthKnob, coldAirKnob;
    LabeledKnob   duckAmtKnob, pumpKnob, masterGainKnob;

    HgMiniKeyboard miniKeyboard;
    std::unique_ptr<HgPresetOverlay> presetOverlay;
    std::unique_ptr<HgHelpOverlay>   helpOverlay;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HellgateMainContentView)
};

//==============================================================================
// Resizable HiDPI Editor
//==============================================================================
class HellgateAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HellgateAudioProcessorEditor (HellgateAudioProcessor&);
    ~HellgateAudioProcessorEditor() override;
    void paint (juce::Graphics&) override {}
    void resized() override;
    void applyZoomScale (float scale);

private:
    void timerCallback() override { content.tickUI(); }
    HellgateAudioProcessor& processorRef;
    HellgateMainContentView content;
    juce::TooltipWindow tooltipWindow { this, 420 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HellgateAudioProcessorEditor)
};
