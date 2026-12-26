#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "../../Shared/SonicCryptSuiteUI.h"
#include <array>
#include <functional>
#include <memory>
#include <vector>

//==============================================================================
// Lovecraftian Bone-White, Obsidian-Black & Blood-Crimson LookAndFeel
//==============================================================================
class NoctilithLookAndFeel : public juce::LookAndFeel_V4
{
public:
    static inline const juce::Colour kObsidianBg   { 0xff09080c };
    static inline const juce::Colour kStonePanel   { 0xff131117 };
    static inline const juce::Colour kStoneBorder  { 0xff2b2530 };
    static inline const juce::Colour kBoneWhite    { 0xffe6e0d4 };
    static inline const juce::Colour kBoneDim      { 0xff9e9689 };
    static inline const juce::Colour kBloodCrimson { 0xffc81d32 };
    static inline const juce::Colour kBloodGlow    { 0xffff334e };
    static inline const juce::Colour kDarkCrimson  { 0xff5a101d };

    NoctilithLookAndFeel()
    {
        setColour (juce::Slider::textBoxTextColourId,             kBoneWhite);
        setColour (juce::Slider::textBoxOutlineColourId,          juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId,       juce::Colour (0xff0d0b10));
        setColour (juce::ComboBox::backgroundColourId,            juce::Colour (0xff17141c));
        setColour (juce::ComboBox::textColourId,                  kBoneWhite);
        setColour (juce::ComboBox::outlineColourId,               juce::Colour (0xff3a2f3a));
        setColour (juce::ComboBox::arrowColourId,                 kBloodGlow);
        setColour (juce::PopupMenu::backgroundColourId,           juce::Colour (0xff131018));
        setColour (juce::Slider::textBoxOutlineColourId,         SonicCrypt::Palette::border);
        setColour (juce::TextButton::buttonColourId,              juce::Colour (0xff1c1318));
        setColour (juce::PopupMenu::textColourId,                 kBoneWhite);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, kBloodCrimson);
        setColour (juce::TextEditor::backgroundColourId,          juce::Colour (0xff0e0c12));
        setColour (juce::TextEditor::textColourId,                kBoneWhite);
        setColour (juce::TextEditor::outlineColourId,             juce::Colour (0xff462730));
        setColour (juce::TextEditor::focusedOutlineColourId,      kBloodGlow);
        setColour (juce::TooltipWindow::backgroundColourId,       juce::Colour (0xf2110e16));
        setColour (juce::TooltipWindow::textColourId,             kBoneWhite);
        setColour (juce::TooltipWindow::outlineColourId,          kBloodCrimson);
    }

    void setUiScale (float s) noexcept { uiScale = juce::jlimit (0.65f, 2.5f, s); }

    juce::Rectangle<int> getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos, juce::Rectangle<int> parentArea) override
    {
        juce::TextLayout tl;
        juce::AttributedString s;
        s.setJustification (juce::Justification::centredLeft);
        s.append (tipText, juce::Font (juce::FontOptions (13.0f)), kBoneWhite);
        tl.createLayout (s, 360.0f);
        const int w = static_cast<int> (std::ceil (tl.getWidth())) + 18;
        const int h = static_cast<int> (std::ceil (tl.getHeight())) + 14;
        return juce::Rectangle<int> (screenPos.x > parentArea.getCentreX() ? screenPos.x - (w + 12) : screenPos.x + 14,
                                     screenPos.y > parentArea.getCentreY() ? screenPos.y - (h + 12) : screenPos.y + 18,
                                     w, h).constrainedWithin (parentArea);
    }

    void drawTooltip (juce::Graphics& g, const juce::String& text, int width, int height) override
    {
        const auto b = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height));
        g.setColour (juce::Colour (0xf4120e18));
        g.fillRoundedRectangle (b, 5.0f);
        g.setColour (kBloodCrimson);
        g.drawRoundedRectangle (b.reduced (0.7f), 5.0f, 1.3f);

        juce::TextLayout tl;
        juce::AttributedString s;
        s.setJustification (juce::Justification::centredLeft);
        s.append (text, juce::Font (juce::FontOptions (13.0f)), kBoneWhite);
        tl.createLayout (s, static_cast<float> (width - 18));
        tl.draw (g, b.reduced (9.0f, 7.0f));
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override
    {
        return juce::Font (juce::FontOptions (12.5f).withStyle ("Bold"));
    }

    juce::Font getPopupMenuFont() override
    {
        return juce::Font (juce::FontOptions (13.5f * uiScale));
    }

    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override
    {
        return juce::Font (juce::FontOptions (juce::jlimit (11.0f, 13.5f, static_cast<float> (buttonHeight) * 0.46f)).withStyle ("Bold"));
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (6, 1, box.getWidth() - 20, box.getHeight() - 2);
        label.setFont (getComboBoxFont (box));
        label.setMinimumHorizontalScale (0.76f);
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool,
                       int, int, int, int, juce::ComboBox& box) override
    {
        const auto r = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height));
        g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (box.findColour (juce::ComboBox::outlineColourId));
        g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.1f);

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
                           bool isHover, bool isDown) override
    {
        juce::ignoreUnused (isHover, isDown);
        const float tickW = 15.0f;
        const float ty = (static_cast<float> (button.getHeight()) - tickW) * 0.5f;
        juce::Rectangle<float> box (3.0f, ty, tickW, tickW);
        g.setColour (juce::Colour (0xff0e0c12));
        g.fillRoundedRectangle (box, 3.0f);
        g.setColour (button.getToggleState() ? kBloodGlow : juce::Colour (0xff483b46));
        g.drawRoundedRectangle (box, 3.0f, 1.3f);

        if (button.getToggleState())
        {
            g.setColour (kBloodGlow);
            g.fillRoundedRectangle (box.reduced (3.5f), 1.8f);
        }

        g.setColour (button.getToggleState() ? kBoneWhite : kBoneDim);
        g.setFont (juce::Font (juce::FontOptions (12.0f).withStyle ("Bold")));
        g.drawFittedText (button.getButtonText(),
                          button.getLocalBounds().withTrimmedLeft (22).withTrimmedRight (2),
                          juce::Justification::centredLeft, 1, 0.78f);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, const float startAngle,
                           const float endAngle, juce::Slider& slider) override
    {
        const float diam = static_cast<float> (juce::jmin (width, height)) - 6.0f;
        if (diam <= 8.0f) return;

        const float r  = diam * 0.5f;
        const float cx = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
        const float cy = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
        const float angle = startAngle + sliderPos * (endAngle - startAngle);
        const juce::Colour accent = slider.findColour (juce::Slider::rotarySliderFillColourId);

        juce::Path bgArc;
        bgArc.addCentredArc (cx, cy, r, r, 0.0f, startAngle, endAngle, true);
        g.setColour (juce::Colour (0xff26202b));
        g.strokePath (bgArc, juce::PathStrokeType (3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path valArc;
        valArc.addCentredArc (cx, cy, r, r, 0.0f, startAngle, angle, true);
        g.setColour (accent);
        g.strokePath (valArc, juce::PathStrokeType (3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float innerR = juce::jmax (4.0f, r - 5.8f);
        juce::ColourGradient grad (juce::Colour (0xff221d26), cx, cy - innerR,
                                   juce::Colour (0xff0b090e), cx, cy + innerR, false);
        g.setGradientFill (grad);
        g.fillEllipse (cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);

        g.setColour (juce::Colour (0xff423845));
        g.drawEllipse (cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f, 1.2f);

        juce::Path ptr;
        ptr.addRoundedRectangle (-1.8f, -innerR + 2.0f, 3.6f, innerR * 0.78f, 1.4f);
        g.setColour (kBoneWhite);
        g.fillPath (ptr, juce::AffineTransform::rotation (angle).translated (cx, cy));
    }

private:
    float uiScale = 1.0f;
};

//==============================================================================
// Right-Click MIDI Learn Rotary / Linear Slider with Live CC Badge
//==============================================================================
class MidiLearnSlider : public juce::Slider
{
public:
    void configureMidiLearn (NoctilithAudioProcessor* proc, const juce::String& pid, const juce::String& title)
    {
        processor = proc;
        paramId   = pid;
        paramTitle = title;
    }

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;

private:
    NoctilithAudioProcessor* processor = nullptr;
    juce::String paramId;
    juce::String paramTitle;
};

//==============================================================================
// Clickable Lovecraftian 3-Octave Mini-Keyboard (Bone White / Obsidian / Blood)
//==============================================================================
class EldritchMiniKeyboard : public juce::Component,
                             public juce::SettableTooltipClient
{
public:
    explicit EldritchMiniKeyboard (NoctilithAudioProcessor& p);
    ~EldritchMiniKeyboard() override;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;

private:
    int noteFromPoint (juce::Point<float> pt, float& outVel) const noexcept;
    void releaseCurrentMouseNote();

    NoctilithAudioProcessor& processor;
    int baseOctave = 2; // C2..B4 (MIDI 36..71)
    int currentMouseNote = -1;
    juce::Rectangle<int> keysRect;

    juce::TextButton octDownBtn { "OCT -" };
    juce::TextButton octUpBtn   { "OCT +" };
    juce::TextButton panicBtn   { "PANIC" };
};

//==============================================================================
// Eldritch X/Y Ritual Morph Orb + 4 HG-Fortune "Magic Eyes" (+ MIDI Learn)
//==============================================================================
class RitualOrbComponent : public juce::Component,
                           public juce::SettableTooltipClient
{
public:
    explicit RitualOrbComponent (NoctilithAudioProcessor& p) : processor (p) {}

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! e.mods.isPopupMenu() && ! e.mods.isRightButtonDown())
            setFromPos (e.position);
    }
    void mouseUp (const juce::MouseEvent& e) override;

private:
    void setFromPos (juce::Point<float> pos);
    bool gestureActive = false;
    void showMidiLearnMenu();
    NoctilithAudioProcessor& processor;
};

//==============================================================================
// Drag-and-Drop Sample / Custom WT Waveform Strip + Visual Start/End Trim Handles
//==============================================================================
class LayerDropZone : public juce::Component,
                      public juce::FileDragAndDropTarget,
                      public juce::SettableTooltipClient
{
public:
    LayerDropZone (NoctilithAudioProcessor& p, int idx) : processor (p), layerIdx (idx) {}

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { isHovering = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override            { isHovering = false; repaint(); }
    void filesDropped (const juce::StringArray& files, int, int) override;

    std::function<void()> onSampleDropped;

private:
    NoctilithAudioProcessor& processor;
    int layerIdx = 0;
    bool isHovering = false;
    int dragHandle = 0; // 0=none, 1=start, 2=end
};

//==============================================================================
// Interactive 16-Step Ritual Dark Sequencer Matrix
//==============================================================================
class RitualSeqMatrix : public juce::Component,
                        public juce::SettableTooltipClient
{
public:
    explicit RitualSeqMatrix (NoctilithAudioProcessor& p) : processor (p) {}

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override
    {
        interact (e.position, true, e.mods.isRightButtonDown() || e.mods.isPopupMenu(), e.mods.isShiftDown() || e.mods.isMiddleButtonDown());
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        interact (e.position, false, e.mods.isRightButtonDown() || e.mods.isPopupMenu(), false);
    }

private:
    void interact (juce::Point<float> pos, bool isClick, bool isRight, bool isRatchetClick);
    NoctilithAudioProcessor& processor;
    int dragMode = 0;
};

//==============================================================================
// Integrated Preset Grimoire Overlay (Categories, Tags, Search, Save)
//==============================================================================
class PresetGrimoireOverlay : public juce::Component
{
public:
    PresetGrimoireOverlay (NoctilithAudioProcessor& p, std::function<void()> onClosed);

    void paint (juce::Graphics& g) override;
    void resized() override;
    void refreshEntries();

private:
    void rebuildFilteredList();
    void loadEntry (const Noctilith::PresetEntry& entry);
    void showUserPresetEditMenu (const Noctilith::PresetEntry& entry);

    NoctilithAudioProcessor& processor;
    std::function<void()> closeCallback;

    std::vector<Noctilith::PresetEntry> allEntries;
    std::vector<Noctilith::PresetEntry> filteredEntries;

    juce::String selectedCategory { "All" };
    juce::StringArray activeFilterTags;
    bool favoritesOnly = false;
    bool userOnly = false;

    juce::TextButton   closeBtn    { "CLOSE [X]" };
    juce::TextEditor   searchBox;
    juce::ToggleButton userOnlyBtn { "USER ONLY" };
    juce::ToggleButton favOnlyBtn  { "FAVORITES ONLY" };

    std::vector<std::unique_ptr<juce::TextButton>> catButtons;
    std::vector<std::unique_ptr<juce::TextButton>> tagFilterButtons;

    // Preset List Viewport
    struct PresetListContent : public juce::Component
    {
        std::vector<Noctilith::PresetEntry>* entries = nullptr;
        std::function<void (const Noctilith::PresetEntry&)> onLoad;
        std::function<void (const Noctilith::PresetEntry&)> onToggleFav;
        std::function<void (const Noctilith::PresetEntry&)> onEditMeta;
        std::function<void (const Noctilith::PresetEntry&)> onDelete;

        void paint (juce::Graphics& g) override;
        void mouseDown (const juce::MouseEvent& e) override;
    };

    juce::Viewport    listViewport;
    PresetListContent listContent;

    // Save Section at bottom of Grimoire
    juce::TextEditor   saveNameBox;
    juce::TextButton   genNameBtn  { "GEN NAME" };
    juce::ComboBox     saveCatBox;
    juce::TextButton   saveBtn     { "SAVE TO GRIMOIRE" };
    std::vector<std::unique_ptr<juce::TextButton>> saveTagButtons;
    juce::StringArray  saveSelectedTags { "Lovecraft", "Evolving" };
};

//==============================================================================
// Integrated In-Plugin Help & Quick-Reference Grimoire Overlay
//==============================================================================
class HelpGrimoireOverlay : public juce::Component
{
public:
    explicit HelpGrimoireOverlay (std::function<void()> onClosed);

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void selectPage (int pageIdx);

    std::function<void()> closeCallback;
    int activePage = 0;
    juce::TextButton closeBtn { "CLOSE [X]" };
    std::array<juce::TextButton, 5> pageButtons;
};

//==============================================================================
// Vector-Scaled Main Content View (1360 x 934 logical canvas with Mini-Keyboard)
//==============================================================================
class NoctilithMainContentView : public juce::Component
{
public:
    static constexpr int kBaseWidth  = 1360;
    static constexpr int kBaseHeight = 934;

    NoctilithMainContentView (NoctilithAudioProcessor& p, std::function<void (float)> onZoom);

    void paint (juce::Graphics& g) override;
    void resized() override;
    void tickUI();
    void updateZoomBox (float scale);
    void refreshHeaderLabels();

private:
    void selectTab (int tabIdx);
    void updateTabVisibility();
    void pickSampleFolder();
    void pickSampleForLayer (int layerIdx);
    void pickCustomWavetableForLayer (int layerIdx);
    void updateCustomWtButtons();
    void refreshStateButtons();

    struct LabeledKnob
    {
        MidiLearnSlider slider;
        juce::Label     label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;

        void setVisible (bool v) { slider.setVisible (v); label.setVisible (v); }
        void setBounds (juce::Rectangle<int> r)
        {
            label.setBounds (r.removeFromTop (17));
            slider.setBounds (r);
        }
    };

    struct LabeledCombo
    {
        juce::ComboBox box;
        juce::Label    label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attach;

        void setVisible (bool v) { box.setVisible (v); label.setVisible (v); }
        void setBounds (juce::Rectangle<int> r)
        {
            label.setBounds (r.removeFromTop (17));
            box.setBounds (r.withSizeKeepingCentre (r.getWidth() - 4, juce::jmin (28, r.getHeight() - 4)));
        }
    };

    struct LabeledToggle
    {
        juce::ToggleButton btn;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attach;
        void setVisible (bool v) { btn.setVisible (v); }
        void setBounds (juce::Rectangle<int> r) { btn.setBounds (r); }
    };

    void setupKnob   (LabeledKnob& k,   const juce::String& id, const juce::String& title, juce::Colour accent);
    void setupCombo  (LabeledCombo& c,  const juce::String& id, const juce::String& title, const juce::StringArray& items);
    void setupToggle (LabeledToggle& t, const juce::String& id, const juce::String& title);

    NoctilithAudioProcessor& processor;
    std::function<void (float)> zoomCallback;

    int activeTab = 0;

    // Layout rects
    SonicCrypt::BrandHeader brand { "NOCTILITH", "DARK AMBIENT SYNTHESIZER",
                                    "Dark ambient synthesizer with four morphing sources, ritual sequencer and endless spaces.", SonicCrypt::Palette::crimsonGlow };
    juce::Rectangle<int> headerRect, meterRect, cockpitRect, scopeRect, tabAreaRect, keyboardRect;
    juce::Rectangle<int> macroCardRect, orbCardRect, lazyCardRect;
    std::array<juce::Rectangle<int>, 5> subCardRects;

    // Header Controls
    juce::TextButton   prevPresetBtn { "<" };
    juce::TextButton   presetBarBtn  { "GRIMOIRE // Sunken Cathedral" };
    juce::TextButton   nextPresetBtn { ">" };
    juce::TextButton   quickSaveBtn  { "SAVE" };
    int                quickSaveFlashTicks = 0;
    juce::TextButton   midiLearnBannerBtn { "MIDI LEARN ACTIVE (CLICK TO CANCEL)" };
    juce::TextButton   abToggleBtn  { "A/B: A" };
    juce::TextButton   abCopyBtn    { "A>B" };
    juce::ToggleButton droneBtn     { "DRONE" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> droneAttach;
    LabeledCombo       droneIntervalCombo;
    juce::Slider       droneRootSlider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> droneRootAttach;
    juce::ComboBox     zoomBox;
    juce::TextButton   helpBtn      { "?" };

    // Cockpit Controls (Always Visible)
    RitualOrbComponent ritualOrb;
    LabeledKnob macroDarkKnob, macroCorruptKnob, macroDriftKnob, macroAbyssKnob;
    juce::TextButton lazySrcBtn     { "LAZY SOURCES" };
    juce::TextButton lazySmpBtn     { "LAZY SAMPLES" };
    juce::TextButton lazyDarkBtn    { "LAZY CORRUPT" };
    juce::TextButton lazyMotionBtn  { "LAZY MOTION" };
    juce::TextButton lazySpaceBtn   { "LAZY SPACE" };
    juce::TextButton undoBtn        { "UNDO" };
    juce::TextButton lazyAllBtn     { "LAZY ALL // SUMMON" };
    juce::TextButton samplePoolBtn  { "SAMPLE FOLDER..." };
    juce::TextButton clearPoolBtn   { "CLR" };

    // 5 Main Workspace Tab Buttons
    std::array<juce::TextButton, 5> tabButtons;

    // --- Tab 0: 4 Sound Layers (A-D) ---
    struct LayerUI
    {
        LabeledToggle onToggle, revToggle, keyToggle;
        juce::TextButton soloBtn { "S" };
        juce::TextButton lockBtn { "LOCK" };
        LabeledCombo  engineCombo, wtCombo, noiseCombo, smpModeCombo;
        LabeledKnob   levelKnob, morphKnob, semiKnob, detuneKnob, panKnob;
        juce::TextButton loadSmpBtn  { "SMP" };
        juce::TextButton importWtBtn { "WT+" };
        juce::TextButton rndSmpBtn   { "RND" };
        juce::TextButton prevSmpBtn  { "<" };
        juce::TextButton nextSmpBtn  { ">" };
        std::unique_ptr<LayerDropZone> dropZone;
    };
    std::array<LayerUI, Noctilith::kNumLayers> layerUIs;

    // --- Tab 1: Corrupt & Filter ---
    LabeledToggle filterOnTog, resOnTog, dissOnTog, tapeOnTog, driveOnTog;
    LabeledCombo  filterModeCombo, driveModeCombo;
    LabeledKnob   filterCutKnob, filterResoKnob, filterFmKnob, filterFmHzKnob;
    LabeledKnob   resHzKnob, resDecayKnob, resDissKnob, resMixKnob;
    LabeledKnob   dissHzKnob, dissMixKnob;
    LabeledKnob   tapeWowKnob, tapeDegKnob, tapeDropKnob;
    LabeledKnob   driveDbKnob, driveMixKnob;

    // --- Tab 2: Chaos & Modulation + ADSR + 6-Slot Mod Matrix ---
    LabeledKnob envAtkKnob, envDecKnob, envSusKnob, envRelKnob;
    LabeledKnob orbitRateKnob, orbitDepthKnob, xyDepthKnob;
    LabeledKnob lfo1RateKnob, lfo1FiltKnob, lfo2RateKnob, lfo2MorphKnob, chaosKnob, uncannyKnob;

    struct ModSlotUI
    {
        juce::ComboBox srcBox, dstBox;
        juce::Slider   amtSlider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> srcAttach, dstAttach;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>   amtAttach;

        void setVisible (bool v) { srcBox.setVisible (v); dstBox.setVisible (v); amtSlider.setVisible (v); }
    };
    std::array<ModSlotUI, 6> modSlotUIs;

    // --- Tab 3: Ritual Seq / Arp ---
    LabeledToggle   seqOnTog;
    LabeledCombo    seqArpModeCombo, seqRateCombo, seqScaleCombo;
    LabeledKnob     seqLenKnob, seqBpmKnob, seqDetuneKnob;
    juce::TextButton lazySeqBtn { "LAZY SEQ" };
    RitualSeqMatrix seqMatrix;

    // --- Tab 4: Abyss Space ---
    LabeledToggle revFreezeTog;
    LabeledCombo  shimmerModeCombo;
    LabeledKnob revSizeKnob, revDampKnob, revMixKnob, subShimKnob;
    LabeledKnob rotRateKnob, rotDepthKnob;
    LabeledKnob delTimeKnob, delFbKnob, delMixKnob;
    LabeledKnob subBoostKnob, masterGainKnob;

    // On-Screen Lovecraftian Mini-Keyboard
    EldritchMiniKeyboard miniKeyboard;

    // Preset Grimoire Overlay + Help Manual Overlay + FileChooser
    std::unique_ptr<PresetGrimoireOverlay> grimoireOverlay;
    std::unique_ptr<HelpGrimoireOverlay>   helpOverlay;
    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NoctilithMainContentView)
};

//==============================================================================
// Vector-Scaled Resizable Editor
//==============================================================================
class NoctilithAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit NoctilithAudioProcessorEditor (NoctilithAudioProcessor&);
    ~NoctilithAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    NoctilithLookAndFeel lookAndFeel;
    NoctilithMainContentView contentView;
    juce::TooltipWindow tooltipWindow { this, 420 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NoctilithAudioProcessorEditor)
};
