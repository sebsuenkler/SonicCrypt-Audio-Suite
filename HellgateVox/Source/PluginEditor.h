#pragma once

#include "PluginProcessor.h"
#include "../../Shared/SonicCryptSuiteUI.h"
#include <JuceHeader.h>
#include <array>
#include <memory>
#include <vector>

class HellgateVoxLookAndFeel : public juce::LookAndFeel_V4
{
public:
    static inline const juce::Colour kObsidianBg  { 0xff070507 };
    static inline const juce::Colour kCarbonPanel { 0xff100b0d };
    static inline const juce::Colour kDarkCrimson { 0xff5a0c14 };
    static inline const juce::Colour kCrimsonCore { 0xffc81428 };
    static inline const juce::Colour kCrimsonGlow { 0xffff2e46 };
    static inline const juce::Colour kCyberAmber  { 0xffff6a28 };
    static inline const juce::Colour kSteelBorder { 0xff3a161c };
    static inline const juce::Colour kCyberWhite  { 0xffece6e8 };
    static inline const juce::Colour kCyberDim    { 0xff9a8288 };

    HellgateVoxLookAndFeel()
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
        setColour (juce::TextEditor::backgroundColourId,      juce::Colour (0xff0b080a));
        setColour (juce::TextEditor::textColourId,            kCyberWhite);
        setColour (juce::TextEditor::outlineColourId,         kSteelBorder);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float startA, float endA, juce::Slider& slider) override
    {
        const float cx = x + width * 0.5f, cy = y + height * 0.5f;
        const float r = juce::jmax (10.0f, juce::jmin (width, height) * 0.40f);
        const float a = startA + sliderPos * (endA - startA);
        auto acc = slider.findColour (juce::Slider::rotarySliderFillColourId);
        if (acc.isTransparent()) acc = kCrimsonCore;

        juce::Path bg; bg.addCentredArc (cx, cy, r + 2.6f, r + 2.6f, 0.0f, startA, endA, true);
        g.setColour (juce::Colour (0xff260e12));
        g.strokePath (bg, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path va; va.addCentredArc (cx, cy, r + 2.6f, r + 2.6f, 0.0f, startA, a, true);
        g.setColour (acc.withAlpha (0.30f)); g.strokePath (va, juce::PathStrokeType (5.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (acc); g.strokePath (va, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::ColourGradient cg (juce::Colour (0xff241c20), cx - r * 0.4f, cy - r * 0.4f, juce::Colour (0xff070506), cx + r * 0.5f, cy + r * 0.5f, true);
        g.setGradientFill (cg); g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour (juce::Colour (0xff561c26)); g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.3f);

        juce::Path ptr; ptr.startNewSubPath (0.0f, -r + 2.0f); ptr.lineTo (0.0f, -r * 0.25f);
        g.setColour (acc.brighter (0.4f));
        g.strokePath (ptr, juce::PathStrokeType (2.4f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded),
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

class HgVoxMidiSlider : public juce::Slider
{
public:
    HgVoxMidiSlider (HellgateVoxAudioProcessor& p, juce::String pid) : processor (p), paramId (std::move (pid)) {}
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
    HellgateVoxAudioProcessor& processor;
    juce::String paramId;
};

class HgVoxPresetOverlay : public juce::Component
{
public:
    HgVoxPresetOverlay (HellgateVoxAudioProcessor& p, std::function<void()> onClosed);
    void refreshEntries();
    void paint (juce::Graphics& g) override;
    void resized() override;
private:
    struct Model : public juce::ListBoxModel
    {
        explicit Model (HgVoxPresetOverlay& o) : owner (o) {}
        int getNumRows() override { return static_cast<int> (owner.filtered.size()); }
        void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool sel) override;
        void listBoxItemClicked (int row, const juce::MouseEvent& e) override;
        HgVoxPresetOverlay& owner;
    };
    void rebuild();
    HellgateVoxAudioProcessor& processor;
    std::function<void()> closeCb;
    std::vector<HellgateVox::PresetEntry> all, filtered;
    juce::String selCat { "All" };
    bool favOnly = false;
    juce::TextButton closeBtn { "CLOSE" }, favBtn { "FAV ONLY" }, saveBtn { "SAVE .HGVOX" };
    juce::TextEditor searchBox, saveNameBox;
    juce::ComboBox saveCatBox;
    std::vector<std::unique_ptr<juce::TextButton>> catBtns;
    Model model { *this };
    juce::ListBox listBox { "VoxPresets", &model };
};

class HgVoxHelpOverlay : public juce::Component
{
public:
    explicit HgVoxHelpOverlay (std::function<void()> onClosed);
    void paint (juce::Graphics& g) override;
    void resized() override;
private:
    std::function<void()> closeCb;
    juce::TextButton closeBtn { "CLOSE" };
    juce::TextEditor helpText;
};

class HellgateVoxContentView : public juce::Component
{
public:
    static constexpr int kBaseW = 1240;
    static constexpr int kBaseH = 660;

    HellgateVoxContentView (HellgateVoxAudioProcessor& p, std::function<void (float)> onZoom);
    ~HellgateVoxContentView() override { setLookAndFeel (nullptr); }
    void paint (juce::Graphics& g) override;
    void resized() override;
    void tickUI();
    void updateZoomBox (float scale);

private:
    using LNF = HellgateVoxLookAndFeel;
    struct LKnob
    {
        std::unique_ptr<HgVoxMidiSlider> slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
        void setBounds (juce::Rectangle<int> r) { label.setBounds (r.removeFromTop (14)); if (slider != nullptr) slider->setBounds (r); }
    };
    struct LCombo
    {
        juce::ComboBox box; juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> att;
        void setBounds (juce::Rectangle<int> r) { label.setBounds (r.removeFromTop (14)); box.setBounds (r); }
    };

    void setupKnob  (LKnob& k, const juce::String& pid, const juce::String& lbl, juce::Colour acc);
    void setupCombo (LCombo& c, const juce::String& pid, const juce::String& lbl, const juce::StringArray& items);
    void buildCyberTex();
    void applyTooltips();
    void refreshHeader();

    HellgateVoxAudioProcessor& processor;
    std::function<void (float)> zoomCb;
    HellgateVoxLookAndFeel lnf;
    juce::Image carbonTex;

    SonicCrypt::BrandHeader brand { "HELLGATE VOX", "",
                                    "Vocal effects and 16-band vocoder for harsh, dark and robotic voices.", SonicCrypt::Palette::crimsonGlow };
    juce::Rectangle<int> headerRect, scopeRect, meterRect;
    std::array<juce::Rectangle<int>, 5> cards;

    juce::TextButton prevBtn { "<" }, presetBtn { "PRESETS" }, nextBtn { ">" };
    juce::TextButton rndBtn { "RND VOX" }, mutBtn { "MUTATE" }, undoBtn { "UNDO" };
    juce::TextButton abBtn { "A/B: A" }, abCopyBtn { "A>B" }, helpBtn { "?" };
    juce::ComboBox zoomBox;

    // 5 Stages
    LKnob inDbK, gateK, hpfK, biteK, smashK;
    LKnob vocMixK, vocPitchK, ringHzK, ringMixK; LCombo vocCarCmb;
    LKnob pitchSemiK, pitchMixK, doublerK;
    LKnob tubeDrvK, harshAmtK, bitcrushK, postToneK; LCombo harshModeCmb;
    LKnob slapMsK, slapFbK, slapMixK, revSizeK, revMixK, dryWetK, outDbK;

    std::unique_ptr<HgVoxPresetOverlay> presetOverlay;
    std::unique_ptr<HgVoxHelpOverlay>   helpOverlay;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HellgateVoxContentView)
};

class HellgateVoxAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit HellgateVoxAudioProcessorEditor (HellgateVoxAudioProcessor&);
    ~HellgateVoxAudioProcessorEditor() override;
    void paint (juce::Graphics&) override {}
    void resized() override;
    void applyZoomScale (float scale);
private:
    void timerCallback() override { content.tickUI(); }
    HellgateVoxAudioProcessor& processorRef;
    HellgateVoxContentView content;
    juce::TooltipWindow tooltipWindow { this, 420 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HellgateVoxAudioProcessorEditor)
};
