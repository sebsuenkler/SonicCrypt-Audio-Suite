#pragma once

#include "PluginProcessor.h"
#include "../../Shared/SonicCryptSuiteUI.h"
#include <JuceHeader.h>
#include <array>
#include <memory>
#include <vector>

//==============================================================================
// SonicCrypt Suite LookAndFeel (Obsidian / Crimson / Amber Industrial Theme)
//==============================================================================
class OverpressureLookAndFeel : public juce::LookAndFeel_V4
{
public:
    static inline const juce::Colour kObsidianBg  { 0xff070507 };
    static inline const juce::Colour kCarbonPanel { 0xff110c0f };
    static inline const juce::Colour kCrimsonCore { 0xffc81428 };
    static inline const juce::Colour kCrimsonGlow { 0xffff2e46 };
    static inline const juce::Colour kCyberAmber  { 0xffff8828 };
    static inline const juce::Colour kCyberCyan   { 0xff00d8ff };
    static inline const juce::Colour kCyberViolet { 0xffb85cff };
    static inline const juce::Colour kSteelBorder { 0xff3b1820 };
    static inline const juce::Colour kCyberWhite  { 0xffece6e8 };
    static inline const juce::Colour kCyberDim    { 0xff9a8288 };

    static juce::Colour bandColour (int b) noexcept
    {
        static const juce::Colour cols[4] = { kCrimsonGlow, kCyberAmber, kCyberCyan, kCyberViolet };
        return cols[juce::jlimit (0, 3, b)];
    }

    OverpressureLookAndFeel()
    {
        setColour (juce::ResizableWindow::backgroundColourId, kObsidianBg);
        setColour (juce::Slider::textBoxTextColourId,         kCyberWhite);
        setColour (juce::Slider::textBoxBackgroundColourId,   juce::Colour (0xff0b080a));
        setColour (juce::Slider::textBoxOutlineColourId,      kSteelBorder);
        setColour (juce::ComboBox::backgroundColourId,        juce::Colour (0xff0e0a0c));
        setColour (juce::ComboBox::textColourId,              kCyberWhite);
        setColour (juce::ComboBox::outlineColourId,           kSteelBorder);
        setColour (juce::ComboBox::arrowColourId,             kCrimsonGlow);
        setColour (juce::PopupMenu::backgroundColourId,       juce::Colour (0xff120c0f));
        setColour (juce::Slider::textBoxOutlineColourId,         SonicCrypt::Palette::border);
        setColour (juce::TextButton::buttonColourId,              juce::Colour (0xff1c1318));
        setColour (juce::PopupMenu::textColourId,             kCyberWhite);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, kCrimsonCore);
        setColour (juce::TextEditor::backgroundColourId,      juce::Colour (0xff0b080a));
        setColour (juce::TextEditor::textColourId,            kCyberWhite);
        setColour (juce::TextEditor::outlineColourId,         kSteelBorder);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float startA, float endA, juce::Slider& slider) override
    {
        const float cx = x + width * 0.5f, cy = y + height * 0.5f;
        const float r = juce::jmax (10.0f, juce::jmin (width, height) * 0.39f);
        const float a = startA + sliderPos * (endA - startA);
        auto acc = slider.findColour (juce::Slider::rotarySliderFillColourId);
        if (acc.isTransparent()) acc = kCrimsonCore;

        juce::Path bg; bg.addCentredArc (cx, cy, r + 2.6f, r + 2.6f, 0.0f, startA, endA, true);
        g.setColour (juce::Colour (0xff261016));
        g.strokePath (bg, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path va; va.addCentredArc (cx, cy, r + 2.6f, r + 2.6f, 0.0f, startA, a, true);
        g.setColour (acc.withAlpha (0.28f)); g.strokePath (va, juce::PathStrokeType (5.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (acc);                   g.strokePath (va, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::ColourGradient cg (juce::Colour (0xff261e22), cx - r * 0.4f, cy - r * 0.4f,
                                 juce::Colour (0xff080507), cx + r * 0.5f, cy + r * 0.5f, true);
        g.setGradientFill (cg);
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour (acc.withAlpha (0.45f));
        g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.2f);

        juce::Path ptr; ptr.startNewSubPath (0.0f, -r + 2.0f); ptr.lineTo (0.0f, -r * 0.25f);
        g.setColour (acc.brighter (0.45f));
        g.strokePath (ptr, juce::PathStrokeType (2.3f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded),
                      juce::AffineTransform::rotation (a).translated (cx, cy));
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& bg, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced (0.8f);
        auto c = down ? bg.brighter (0.18f) : (over ? bg.brighter (0.10f) : bg);
        const float ch = 4.0f;
        juce::Path p;
        p.startNewSubPath (r.getX() + ch, r.getY()); p.lineTo (r.getRight(), r.getY());
        p.lineTo (r.getRight(), r.getBottom() - ch); p.lineTo (r.getRight() - ch, r.getBottom());
        p.lineTo (r.getX(), r.getBottom()); p.lineTo (r.getX(), r.getY() + ch); p.closeSubPath();
        g.setColour (c); g.fillPath (p);
        g.setColour (over ? kCrimsonGlow : kSteelBorder); g.strokePath (p, juce::PathStrokeType (1.15f));
    }
};

//==============================================================================
// Right-Click MIDI-Learn Slider
//==============================================================================
class OvpMidiSlider : public juce::Slider
{
public:
    OvpMidiSlider (OverpressureAudioProcessor& p, juce::String pid) : processor (p), paramId (std::move (pid)) {}
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu())
        {
            juce::PopupMenu m;
            const int cc = processor.getMidiCcForParam (paramId);
            m.addItem (1, processor.isLearningParam (paramId) ? "Cancel MIDI Learn" : "MIDI Learn (Move CC)");
            if (cc >= 0) m.addItem (2, "Clear CC " + juce::String (cc));
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this] (int r)
            {
                if (r == 1) { if (processor.isLearningParam (paramId)) processor.cancelMidiLearn(); else processor.startMidiLearn (paramId); }
                else if (r == 2) processor.clearMidiLearnForParam (paramId);
            });
            return;
        }
        juce::Slider::mouseDown (e);
    }
private:
    OverpressureAudioProcessor& processor;
    juce::String paramId;
};

//==============================================================================
// Interactive Live FFT Spectrum + Draggable 4-Band Crossover Display
//==============================================================================
class CrossoverSpectrumDisplay : public juce::Component
{
public:
    explicit CrossoverSpectrumDisplay (OverpressureAudioProcessor& p);
    void updateSpectrum();
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp   (const juce::MouseEvent&) override;

private:
    float freqToX (float hz, float w) const noexcept;
    float xToFreq (float x, float w) const noexcept;

    OverpressureAudioProcessor& processor;
    juce::dsp::FFT fft { OverpressureAudioProcessor::kFftOrder };
    juce::dsp::WindowingFunction<float> window { OverpressureAudioProcessor::kFftSize, juce::dsp::WindowingFunction<float>::hann };
    std::array<float, OverpressureAudioProcessor::kFftSize> timeBuf {};
    std::array<float, OverpressureAudioProcessor::kFftSize * 2> fftData {};
    std::array<float, OverpressureAudioProcessor::kFftSize / 2> smoothedMag {};
    int dragIdx = -1;
};

//==============================================================================
// Preset Browser Overlay
//==============================================================================
class OvpPresetOverlay : public juce::Component
{
public:
    OvpPresetOverlay (OverpressureAudioProcessor& p, std::function<void()> onClosed);
    void refreshEntries();
    void paint (juce::Graphics& g) override;
    void resized() override;
private:
    struct Model : public juce::ListBoxModel
    {
        explicit Model (OvpPresetOverlay& o) : owner (o) {}
        int getNumRows() override { return static_cast<int> (owner.filtered.size()); }
        void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool sel) override;
        void listBoxItemClicked (int row, const juce::MouseEvent& e) override;
        OvpPresetOverlay& owner;
    };
    void rebuild();
    OverpressureAudioProcessor& processor;
    std::function<void()> closeCb;
    std::vector<Overpressure::PresetEntry> all, filtered;
    juce::String selCat { "All" };
    bool favOnly = false;
    juce::TextButton closeBtn { "CLOSE" }, favBtn { "FAV ONLY" }, saveBtn { "SAVE .SCOVP" };
    juce::TextEditor searchBox, saveNameBox;
    std::vector<std::unique_ptr<juce::TextButton>> catBtns;
    Model model { *this };
    juce::ListBox listBox { "OvpPresets", &model };
};

//==============================================================================
// Main Editor (1180 x 720, Resizable HiDPI, SonicCrypt Suite Identity)
//==============================================================================
class OverpressureContentView : public juce::Component, private juce::Timer
{
public:
    explicit OverpressureContentView (OverpressureAudioProcessor& p);
    ~OverpressureContentView() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void updateRackVisibility();
    void openTutorial();
    void closeTutorial();

    struct KnobItem
    {
        std::unique_ptr<OvpMidiSlider> slider;
        std::unique_ptr<juce::Label>   label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    };
    KnobItem makeKnob (const juce::String& pid, const juce::String& title, juce::Colour accent, const juce::String& suffix = {});

    OverpressureAudioProcessor& processor;
    OverpressureLookAndFeel lnf;

    // Header Controls
    class RandomButton : public juce::TextButton
    {
    public:
        explicit RandomButton (const juce::String& name) : juce::TextButton (name) {}
        std::function<void()> onRightClick;
        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu() && onRightClick) { onRightClick(); return; }
            juce::TextButton::mouseDown (e);
        }
    };

    juce::TextButton prevPresetBtn { "<" }, presetBtn { "Init Clean 4-Band" }, nextPresetBtn { ">" };
    juce::TextButton abBtn { "A/B: A" }, copyAbBtn { "A>B" };
    juce::TextButton autoGainBtn { "AUTO GAIN" }, osBtn { "4x OS" };
    RandomButton     randomBtn { "RANDOM" };
    juce::TextButton guideBtn  { "GUIDE" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoGainAtt, osAtt;
    KnobItem inKnob, mixKnob, outKnob;

    // Live Spectrum + Draggable Crossovers
    CrossoverSpectrumDisplay spectrumDisplay;

    // 4 Band Strips
    struct BandStripUI
    {
        juce::ComboBox algoBox;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> algoAtt;
        juce::TextButton soloBtn { "S" }, muteBtn { "M" }, bypBtn { "BYP" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> soloAtt, muteAtt, bypAtt;
        KnobItem drive, crush, tone, mix, gain, width;
    };
    std::array<BandStripUI, Overpressure::kNumBands> bandUI;

    // Bottom 5-Module Rack
    int activeRackTab = 0;
    std::array<juce::TextButton, 5> rackTabBtns;
    // Rack module controls
    juce::TextButton excOnBtn { "EXCITER ON" }, excPreBtn { "PRE / POST" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> excOnAtt, excPreAtt;
    KnobItem excDrive, excFreq, excMix;

    juce::TextButton eqOnBtn { "6-BAND EQ ON" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> eqOnAtt;
    KnobItem eqHpf, eqLow, eqLoMid, eqMid, eqHiMid, eqHigh;

    juce::TextButton trOnBtn { "TRANSIENT ON" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> trOnAtt;
    KnobItem trAtt, trSus;

    juce::TextButton compOnBtn { "GLUE COMP ON" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> compOnAtt;
    KnobItem compThr, compRat, compAtt, compRel, compMix;

    juce::TextButton clipOnBtn { "CLIPPER ON" }, clipHardBtn { "HARD CLIP" }, limOnBtn { "LIMITER ON" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> clipOnAtt, clipHardAtt, limOnAtt;
    KnobItem clipDrv, limCeil;

    SonicCrypt::BrandHeader brand { "OVERPRESSURE", "",
                                    "Four-band parallel distortion with 20 algorithms per band, auto gain and a five-module finishing rack." };
    std::unique_ptr<OvpPresetOverlay> presetOverlay;
    std::unique_ptr<juce::Component>  tutorialOverlay;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OverpressureContentView)
};

// Freely scalable plugin window around the content view.
class OverpressureAudioProcessorEditor : public SonicCrypt::ScaledEditor<OverpressureContentView, 1180, 720>
{
public:
    explicit OverpressureAudioProcessorEditor (OverpressureAudioProcessor& p)
        : ScaledEditor (p, static_cast<int> (p.apvts.state.getProperty ("uiWidth", 0)),
                        [&p] (int w, int) { p.apvts.state.setProperty ("uiWidth", w, nullptr); }) {}
};
