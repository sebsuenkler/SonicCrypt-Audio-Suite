#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "../../Shared/SonicCryptSuiteUI.h"
#include <array>
#include <functional>
#include <memory>
#include <vector>

//==============================================================================
// Custom Studio LookAndFeel (Vector HiDPI-Aware Fonts & Crisp Controls)
//==============================================================================
class GlitchLookAndFeel : public juce::LookAndFeel_V4
{
public:
    GlitchLookAndFeel()
    {
        setColour (juce::Slider::textBoxTextColourId,            juce::Colour (0xfff2eef0));
        setColour (juce::Slider::textBoxOutlineColourId,         juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId,      juce::Colour (0xff170e11));
        setColour (juce::ComboBox::backgroundColourId,           juce::Colour (0xff1c1115));
        setColour (juce::ComboBox::textColourId,                 juce::Colour (0xfff7f6f6));
        setColour (juce::ComboBox::outlineColourId,              juce::Colour (0xff4f313c));
        setColour (juce::ComboBox::arrowColourId,                juce::Colour (0xffc0b1b7));
        setColour (juce::PopupMenu::backgroundColourId,          juce::Colour (0xff1c1115));
        setColour (juce::Slider::textBoxOutlineColourId,         SonicCrypt::Palette::border);
        setColour (juce::TextButton::buttonColourId,              juce::Colour (0xff1c1318));
        setColour (juce::PopupMenu::textColourId,                juce::Colour (0xfff7f6f6));
        setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff00b4d8));
    }

    void setUiScale (float newScale) noexcept
    {
        uiScale = juce::jlimit (0.65f, 2.5f, newScale);
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override
    {
        return juce::Font (juce::FontOptions (13.0f).withStyle ("Bold"));
    }

    juce::Font getPopupMenuFont() override
    {
        // Popup menus live outside the scaled child component, so scale their font explicitly
        return juce::Font (juce::FontOptions (13.5f * uiScale));
    }

    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override
    {
        return juce::Font (juce::FontOptions (juce::jlimit (11.5f, 13.5f, static_cast<float> (buttonHeight) * 0.46f)).withStyle ("Bold"));
    }

    juce::Font getLabelFont (juce::Label& label) override
    {
        return label.getFont();
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (6, 1, box.getWidth() - 20, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
        label.setMinimumHorizontalScale (0.78f);
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool,
                       int, int, int, int, juce::ComboBox& box) override
    {
        const auto r = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height));
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (r, 4.5f);
        g.setColour (box.findColour (juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle (r.reduced (0.5f), 4.5f, 1.1f);

        const float cx = static_cast<float> (width) - 10.0f;
        const float cy = static_cast<float> (height) * 0.5f;
        juce::Path arrow;
        arrow.startNewSubPath (cx - 4.0f, cy - 2.0f);
        arrow.lineTo (cx, cy + 2.5f);
        arrow.lineTo (cx + 4.0f, cy - 2.0f);
        g.setColour (box.findColour (juce::ComboBox::arrowColourId));
        g.strokePath (arrow, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button,
                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override
    {
        juce::ignoreUnused (shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);
        const float fontSize = 12.0f;
        const float tickWidth = 16.0f;

        drawTickBox (g, button, 3.0f, (static_cast<float> (button.getHeight()) - tickWidth) * 0.5f,
                     tickWidth, tickWidth, button.getToggleState(), button.isEnabled(),
                     shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);

        g.setColour (button.findColour (juce::ToggleButton::textColourId));
        g.setFont (juce::Font (juce::FontOptions (fontSize).withStyle ("Bold")));

        if (! button.isEnabled())
            g.setOpacity (0.5f);

        g.drawFittedText (button.getButtonText(),
                          button.getLocalBounds().withTrimmedLeft (static_cast<int> (tickWidth) + 7).withTrimmedRight (2),
                          juce::Justification::centredLeft, 1, 0.8f);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, const float rotaryStartAngle,
                           const float rotaryEndAngle, juce::Slider& slider) override
    {
        const float diameter = static_cast<float> (juce::jmin (width, height)) - 6.0f;
        if (diameter <= 8.0f)
            return;

        const float radius   = diameter * 0.5f;
        const float centreX  = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
        const float centreY  = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
        const float rx       = centreX - radius;
        const float ry       = centreY - radius;
        const float angle    = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        const juce::Colour accent = slider.findColour (juce::Slider::rotarySliderFillColourId);

        juce::Path bgArc;
        bgArc.addCentredArc (centreX, centreY, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (0xff342027));
        g.strokePath (bgArc, juce::PathStrokeType (3.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path valArc;
        valArc.addCentredArc (centreX, centreY, radius, radius, 0.0f, rotaryStartAngle, angle, true);
        g.setColour (accent);
        g.strokePath (valArc, juce::PathStrokeType (3.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float innerR = juce::jmax (4.0f, radius - 6.0f);
        juce::ColourGradient knobGrad (juce::Colour (0xff3e262f), centreX, centreY - innerR,
                                       juce::Colour (0xff190f13), centreX, centreY + innerR, false);
        g.setGradientFill (knobGrad);
        g.fillEllipse (centreX - innerR, centreY - innerR, innerR * 2.0f, innerR * 2.0f);

        g.setColour (juce::Colour (0xff5a3744));
        g.drawEllipse (rx + 6.0f, ry + 6.0f, innerR * 2.0f, innerR * 2.0f, 1.3f);

        juce::Path pointer;
        const float pLen = innerR * 0.78f;
        pointer.addRoundedRectangle (-1.8f, -innerR + 2.0f, 3.6f, pLen, 1.4f);
        g.setColour (accent.brighter (0.4f));
        g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centreX, centreY));
    }

private:
    float uiScale = 1.0f;
};

//==============================================================================
// Interactive 16-Step x 12-Lane Matrix with ON/OFF, SOLO, Select & RND
//==============================================================================
class StepMatrixComponent : public juce::Component
{
public:
    explicit StepMatrixComponent (AntigravityGlitchFXAudioProcessor& proc);

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;

    void setSelectedLane (int laneIdx) noexcept
    {
        selectedLane = juce::jlimit (0, Antigravity::kNumLanes - 1, laneIdx);
        repaint();
    }

    int getSelectedLane() const noexcept { return selectedLane; }

    std::function<void (int)> onLaneSelected;

private:
    struct LayoutMetrics
    {
        juce::Rectangle<float> grid;
        float leftColX  = 10.0f;
        float leftColW  = 270.0f;
        float headerH   = 24.0f;
        float gateBarH  = 70.0f;
        float lanesTopY = 0.0f;
        float laneH     = 28.0f;
        float stepW     = 58.0f;
    };

    LayoutMetrics computeMetrics() const noexcept;
    void handleMouseInteraction (juce::Point<float> pos, bool isInitialClick, bool isRightClick);

    AntigravityGlitchFXAudioProcessor& processor;
    int  selectedLane   = 0;
    bool dragPaintState = true;
    int  dragLaneIndex  = -1;
};

//==============================================================================
// ComboBox that also reports picking the item that is already selected (reload)
//==============================================================================
class ReselectComboBox : public juce::ComboBox
{
public:
    std::function<void()> onReselect;

    void showPopup() override
    {
        if (! isEnabled())
            return;

        auto menu = *getRootMenu();
        for (juce::PopupMenu::MenuItemIterator it (menu, true); it.next();)
        {
            auto& item = it.getItem();
            if (item.itemID != 0)
                item.isTicked = (item.itemID == getSelectedId());
        }

        menu.setLookAndFeel (&getLookAndFeel());
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this)
                                                      .withItemThatMustBeVisible (getSelectedId())
                                                      .withInitiallySelectedItem (getSelectedId())
                                                      .withMinimumWidth (getWidth())
                                                      .withMaximumNumColumns (1)
                                                      .withStandardItemHeight (getHeight() - 2),
                            [safe = juce::Component::SafePointer<ReselectComboBox> (this)] (int res)
        {
            if (safe == nullptr)
                return;
            safe->hidePopup();
            if (res == 0)
                return;
            if (res != safe->getSelectedId())
                safe->setSelectedId (res);
            else if (safe->onReselect)
                safe->onReselect();
        });
    }
};

//==============================================================================
// Scaled Vector Root Content Component (Fixed Logical 1320 x 860, Vector-Scaled)
//==============================================================================
class GlitchMainContentView : public juce::Component
{
public:
    static constexpr int kBaseWidth  = 1320;
    static constexpr int kBaseHeight = 860;

    GlitchMainContentView (AntigravityGlitchFXAudioProcessor& p, std::function<void (float)> onZoomRequested);

    void paint (juce::Graphics& g) override;
    void resized() override;
    void tickUI();
    void updateZoomComboFromScale (float scale);

private:
    void selectInspectorLane (int laneIndex);
    void updateInspectorVisibility();
    void layoutInspectorControls (juce::Rectangle<int> area);
    void refreshPresetList (const juce::String& selectPresetName = {});
    void openSavePresetDialog();
    void openLoadPresetDialog();

    struct LabeledKnob
    {
        juce::Slider slider;
        juce::Label  label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

        void setVisible (bool shouldBeVisible)
        {
            slider.setVisible (shouldBeVisible);
            label.setVisible (shouldBeVisible);
        }

        void setBounds (juce::Rectangle<int> r)
        {
            label.setBounds (r.removeFromTop (18));
            slider.setBounds (r);
        }
    };

    struct LabeledCombo
    {
        juce::ComboBox box;
        juce::Label    label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;

        void setVisible (bool shouldBeVisible)
        {
            box.setVisible (shouldBeVisible);
            label.setVisible (shouldBeVisible);
        }

        void setBounds (juce::Rectangle<int> r)
        {
            label.setBounds (r.removeFromTop (18));
            const int boxH = juce::jmin (30, r.getHeight() - 4);
            box.setBounds (r.withSizeKeepingCentre (r.getWidth() - 4, boxH));
        }
    };

    struct LabeledToggle
    {
        juce::ToggleButton button;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;

        void setVisible (bool shouldBeVisible) { button.setVisible (shouldBeVisible); }
        void setBounds (juce::Rectangle<int> r) { button.setBounds (r.reduced (4, juce::jmax (2, (r.getHeight() - 32) / 2))); }
    };

    void setupKnob   (LabeledKnob& k,   const juce::String& paramId, const juce::String& title, juce::Colour accent);
    void setupCombo  (LabeledCombo& c,  const juce::String& paramId, const juce::String& title, const juce::StringArray& items);
    void setupToggle (LabeledToggle& t, const juce::String& paramId, const juce::String& title, juce::Colour accent);

    AntigravityGlitchFXAudioProcessor& audioProcessor;
    std::function<void (float)> zoomCallback;
    StepMatrixComponent stepMatrix;

    int activeInspectorLane = 0;

    // Layout rects
    SonicCrypt::BrandHeader brand { "GLITCHFX", "12-LANE SEQUENCED MULTI-FX",
                                    "Twelve-lane sequenced multi effect with gate, stutter, granular and more.", SonicCrypt::Palette::cyan };
    juce::Rectangle<int> headerRect;
    juce::Rectangle<int> syncBadgeRect;
    juce::Rectangle<int> scopeRect;
    juce::Rectangle<int> masterRackRect;
    juce::Rectangle<int> inspectorRackRect;

    // Header Controls
    juce::ToggleButton seqEnableBtn  { "SEQ" };
    ReselectComboBox   presetBox;
    juce::TextButton   savePresetBtn { "SAVE" };
    juce::TextButton   loadPresetBtn { "LOAD" };
    juce::TextButton   randomBtn     { "RND ALL" };
    juce::TextButton   clearBtn      { "CLR" };
    juce::ToggleButton testLoopBtn   { "TEST" };
    juce::TextButton   guideBtn      { "GUIDE" };
    juce::ComboBox     zoomBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> seqEnableAttach;
    std::unique_ptr<juce::FileChooser> fileChooser;
    juce::Array<juce::File> userPresetFiles;
    std::unique_ptr<juce::Component> tutorialOverlay;
    void openTutorial();
    void closeTutorial();

    // Inspector Tabs (12 Lanes) & Per-Effect Parameter Randomizer
    std::array<juce::TextButton, Antigravity::kNumLanes> laneTabButtons;
    juce::TextButton rndParamsBtn { "RND PARAMS" };

    // Always-Visible Sequencer & Master Panel
    LabeledCombo stepRateCombo, triggerModeCombo;
    LabeledKnob  lengthKnob, swingKnob, fallbackBpmKnob;
    LabeledKnob  toneFilterKnob, dryWetKnob, outputGainKnob;

    // 1. Trance / Glitch Gate Controls
    juce::ComboBox trancePatternBox;
    juce::Label    trancePatternLabel;
    LabeledKnob    gateDepthKnob, gateWidthKnob, gateAttackKnob, gateReleaseKnob, gateFilterEnvKnob, gateStereoPanKnob;

    // 2. Stutter Controls
    LabeledCombo stutterSubdivCombo;
    LabeledKnob  stutterMixKnob, stutterPitchRampKnob, stutterDecayKnob, stutterWindowKnob;

    // 3. Tape Stop Controls
    LabeledCombo tapeDirectionCombo;
    LabeledKnob  tapeBrakeKnob, tapeMixKnob, tapeSpeedKnob;

    // 4. Reverse Controls
    LabeledCombo  reverseLengthCombo;
    LabeledKnob   reverseMixKnob, reverseSpeedKnob, reverseFadeKnob;
    LabeledToggle reverseStereoSwapToggle;

    // 5. Pitch Shift Controls
    LabeledKnob pitchSemitonesKnob, pitchFineKnob, pitchGrainKnob, pitchMixKnob, pitchGlideKnob;

    // 6. Ring Mod Controls
    LabeledCombo ringModWaveCombo;
    LabeledKnob  ringModFreqKnob, ringModSweepKnob, ringModMixKnob, ringModStereoKnob;

    // 7. Bitcrusher Controls
    LabeledKnob   crushBitsKnob, crushDownsampleKnob, crushMixKnob, crushJitterKnob;
    LabeledToggle crushGlobalToggle;

    // 8. Distortion Controls
    LabeledCombo  distModeCombo;
    LabeledKnob   distDriveKnob, distBoostKnob, distMixKnob, distAsymKnob;
    LabeledToggle distGlobalToggle;

    // 9. Filter Wobble Controls
    LabeledCombo wobbleFilterTypeCombo, wobbleRateCombo, wobbleShapeCombo;
    LabeledKnob  filterResoKnob, filterWobbleKnob;

    // 10. Comb / Delay Controls
    LabeledKnob combDelayKnob, combFeedbackKnob, combMixKnob, combStereoSpreadKnob, combDampKnob;

    // 11. Granular Synthesis Controls
    LabeledCombo granularModeCombo;
    LabeledKnob  granularDensityKnob, granularSizeKnob, granularSprayKnob, granularPitchKnob, granularMixKnob;

    // 12. Frequency Shifter Controls
    LabeledKnob freqShiftHzKnob, freqShiftStereoKnob, freqShiftFbKnob, freqShiftSweepKnob, freqShiftMixKnob;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GlitchMainContentView)
};

//==============================================================================
// Main Resizable Vector-Scaled Plugin Editor
//==============================================================================
class AntigravityGlitchFXAudioProcessorEditor : public juce::AudioProcessorEditor,
                                                private juce::Timer
{
public:
    explicit AntigravityGlitchFXAudioProcessorEditor (AntigravityGlitchFXAudioProcessor&);
    ~AntigravityGlitchFXAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    GlitchLookAndFeel customLookAndFeel;
    GlitchMainContentView contentView;
    juce::TooltipWindow tooltipWindow { this, 420 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AntigravityGlitchFXAudioProcessorEditor)
};
