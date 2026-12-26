#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "../../Shared/SonicCryptSuiteUI.h"

class KickForgeLookAndFeel : public juce::LookAndFeel_V4
{
public:
    KickForgeLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool isHighlighted, bool isDown) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override
    {
        return juce::Font (juce::FontOptions (juce::jlimit (10.5f, 12.5f, static_cast<float> (buttonHeight) * 0.48f), juce::Font::bold));
    }
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool isHighlighted, bool isDown) override;
    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
};

class KickForgeKnob : public juce::Component
{
public:
    KickForgeKnob (KickForgeAudioProcessor& proc, const juce::String& paramID,
                   const juce::String& title, juce::Colour accent, bool showMusicalNote = false);

    void resized() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override;

private:
    KickForgeAudioProcessor& processor;
    juce::String paramID;
    juce::String labelText;
    juce::Colour accentColour;
    bool musicalNoteMode = false;

    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

class KickForgeScopeDisplay : public juce::Component
{
public:
    explicit KickForgeScopeDisplay (KickForgeAudioProcessor& proc) : processor (proc) {}

    void paint (juce::Graphics& g) override;
    void updateData();

private:
    KickForgeAudioProcessor& processor;
    KickForgeAudioProcessor::UiSnapshot snap;
    std::array<float, SonicCrypt::KickForgeEngine::kWaveCaptureLen>  wave {};
    std::array<float, SonicCrypt::KickForgeEngine::kPitchCaptureLen> pitch {};
};

class KickForgePresetOverlay : public juce::Component
{
public:
    KickForgePresetOverlay (KickForgeAudioProcessor& proc, std::function<void()> onCloseCb);
    void resized() override;
    void paint (juce::Graphics& g) override;
    void refresh();

private:
    struct Entry
    {
        juce::String name;
        juce::String category;
        juce::String desc;
        bool isFactory = true;
        int  factoryIndex = -1;
        juce::File userFile;
    };

    KickForgeAudioProcessor& processor;
    std::function<void()> onClose;

    juce::ComboBox categoryBox;
    juce::TextEditor saveNameEdit;
    juce::TextButton saveBtn { "SAVE USER" };
    juce::TextButton closeBtn { "CLOSE" };
    juce::Viewport viewport;
    juce::Component listContainer;
    std::vector<Entry> allEntries;
    std::vector<std::unique_ptr<juce::Component>> rows;
};

class KickForgeContentView : public juce::Component, private juce::Timer
{
public:
    explicit KickForgeContentView (KickForgeAudioProcessor&);
    ~KickForgeContentView() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress& key) override;

private:
    void timerCallback() override;
    void openPresetBrowser();
    void closePresetBrowser();
    void openTutorial();
    void closeTutorial();

    KickForgeAudioProcessor& processor;
    KickForgeLookAndFeel lnf;

    // Header Controls
    class RandomKickButton : public juce::TextButton
    {
    public:
        explicit RandomKickButton (const juce::String& name) : juce::TextButton (name) {}
        std::function<void()> onRightClick;
        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu() && onRightClick) { onRightClick(); return; }
            juce::TextButton::mouseDown (e);
        }
    };

    juce::TextButton prevPresetBtn { "<" };
    juce::TextButton presetBtn     { "Warehouse Rumble G1" };
    juce::TextButton nextPresetBtn { ">" };
    juce::TextButton slotABtn      { "A" };
    juce::TextButton slotBBtn      { "B" };
    juce::TextButton copyABBtn     { "A>B" };
    juce::TextButton triggerBtn    { "HIT KICK [SPACE]" };
    RandomKickButton randomBtn     { "RANDOM" };
    juce::TextButton guideBtn      { "GUIDE" };
    juce::ComboBox   linkChBox;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> linkChAtt;

    // Scope Visualizer
    KickForgeScopeDisplay scopeDisplay;

    // Layer 1 (Core) Controls
    juce::ComboBox     coreShapeBox;
    juce::ToggleButton keytrackBtn  { "KEYTRACK" };
    juce::ToggleButton coreSoloBtn  { "S" };
    juce::ToggleButton coreMuteBtn  { "M" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> coreShapeAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   keytrackAtt, coreSoloAtt, coreMuteAtt;
    std::vector<std::unique_ptr<KickForgeKnob>> coreKnobs;

    // Layer 2 (Punch) Controls
    juce::ToggleButton punchSoloBtn { "S" };
    juce::ToggleButton punchMuteBtn { "M" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> punchSoloAtt, punchMuteAtt;
    std::vector<std::unique_ptr<KickForgeKnob>> punchKnobs;

    // Layer 3 (Click) Controls
    juce::ComboBox     clickModeBox;
    juce::ToggleButton clickSoloBtn { "S" };
    juce::ToggleButton clickMuteBtn { "M" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> clickModeAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   clickSoloAtt, clickMuteAtt;
    std::vector<std::unique_ptr<KickForgeKnob>> clickKnobs;

    // Layer 4 (Rumble) Controls
    juce::ComboBox     rumbleSyncBox;
    juce::ToggleButton rumbleSoloBtn { "S" };
    juce::ToggleButton rumbleMuteBtn { "M" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> rumbleSyncAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   rumbleSoloAtt, rumbleMuteAtt;
    std::vector<std::unique_ptr<KickForgeKnob>> rumbleKnobs;

    // Master 4x OS Drive + Inline Bass Duck Controls
    juce::ComboBox     driveModeBox;
    juce::ToggleButton inlineDuckBtn { "INLINE DUCK" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> driveModeAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   inlineDuckAtt;
    std::vector<std::unique_ptr<KickForgeKnob>> masterKnobs;
    std::vector<std::unique_ptr<KickForgeKnob>> inlineDuckKnobs;

    // Preset Browser & Tutorial Overlays
    SonicCrypt::BrandHeader brand { "KICKFORGE", "MODULAR KICK SYNTH  |  4x OS",
                                    "Modular kick drum synthesizer with four layers, 4x oversampling and a frequency link to the KickForge Ducker." };
    std::unique_ptr<KickForgePresetOverlay> presetOverlay;
    std::unique_ptr<juce::Component>        tutorialOverlay;

    // Layout cache rectangles for paint()
    juce::Rectangle<int> masterBox, inlineBox, layerBoxes[4];
    float smoothedPeak = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KickForgeContentView)
};

// Freely scalable plugin window around the content view.
class KickForgeAudioProcessorEditor : public SonicCrypt::ScaledEditor<KickForgeContentView, 1140, 720>
{
public:
    explicit KickForgeAudioProcessorEditor (KickForgeAudioProcessor& p)
        : ScaledEditor (p, static_cast<int> (p.apvts.state.getProperty ("uiWidth", 0)),
                        [&p] (int w, int) { p.apvts.state.setProperty ("uiWidth", w, nullptr); }) {}
};
