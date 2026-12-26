#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "../../Shared/SonicCryptSuiteUI.h"

class DuckerLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DuckerLookAndFeel();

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

class DuckerKnob : public juce::Component
{
public:
    DuckerKnob (KickForgeDuckerAudioProcessor& proc, const juce::String& paramID,
                const juce::String& title, juce::Colour accent);

    void resized() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override;

private:
    KickForgeDuckerAudioProcessor& processor;
    juce::String paramID;
    juce::String labelText;
    juce::Colour accentColour;

    juce::Slider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

class DuckerSpectrumDisplay : public juce::Component
{
public:
    explicit DuckerSpectrumDisplay (KickForgeDuckerAudioProcessor& proc);

    void paint (juce::Graphics& g) override;
    void updateData();

private:
    static float freqToX (float hz, const juce::Rectangle<float>& r) noexcept;

    KickForgeDuckerAudioProcessor& processor;
    juce::dsp::FFT fft;
    juce::dsp::WindowingFunction<float> window;
    std::array<float, KickForgeDuckerAudioProcessor::kFftSize * 2> fftBuf {};
    std::array<float, KickForgeDuckerAudioProcessor::kFftSize / 2> smoothedMag {};
    KickForgeDuckerAudioProcessor::UiSnapshot snap;
};

class DuckerPresetOverlay : public juce::Component
{
public:
    DuckerPresetOverlay (KickForgeDuckerAudioProcessor& proc, std::function<void()> onCloseCb);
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

    KickForgeDuckerAudioProcessor& processor;
    std::function<void()> onClose;
    juce::ComboBox   categoryBox;
    juce::TextEditor saveNameEdit;
    juce::TextButton saveBtn  { "SAVE USER" };
    juce::TextButton closeBtn { "CLOSE" };
    juce::Viewport   viewport;
    juce::Component  listContainer;
    std::vector<Entry> allEntries;
    std::vector<std::unique_ptr<juce::Component>> rows;
};

class KickForgeDuckerContentView : public juce::Component, private juce::Timer
{
public:
    explicit KickForgeDuckerContentView (KickForgeDuckerAudioProcessor&);
    ~KickForgeDuckerContentView() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void openPresetBrowser();
    void closePresetBrowser();
    void openTutorial();
    void closeTutorial();

    KickForgeDuckerAudioProcessor& processor;
    DuckerLookAndFeel lnf;

    // Header
    juce::TextButton   prevPresetBtn { "<" };
    juce::TextButton   presetBtn     { "Surgical Sweep Carve" };
    juce::TextButton   nextPresetBtn { ">" };
    juce::TextButton   slotABtn      { "A" };
    juce::TextButton   slotBBtn      { "B" };
    juce::TextButton   copyABBtn     { "A>B" };
    juce::TextButton   guideBtn      { "GUIDE" };
    juce::ComboBox     sourceModeBox;
    juce::ComboBox     linkChBox;
    juce::ToggleButton deltaBtn      { "LISTEN DELTA" };
    juce::ToggleButton activeBtn     { "ACTIVE" };

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> sourceModeAtt, linkChAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   deltaAtt, activeAtt;

    DuckerSpectrumDisplay spectrumDisplay;

    // Controls organized into 4 clean cards
    std::vector<std::unique_ptr<DuckerKnob>> coreKnobs;
    std::vector<std::unique_ptr<DuckerKnob>> subKnobs;
    std::vector<std::unique_ptr<DuckerKnob>> clickKnobs;
    std::vector<std::unique_ptr<DuckerKnob>> masterKnobs;

    SonicCrypt::BrandHeader brand { "KICKFORGE DUCKER", "FREQUENCY-TRACKING BASS DUCKER",
                                    "Ducks exactly the frequencies of your KickForge kick out of the bass. Works together with KickForge or an external sidechain." };
    std::unique_ptr<DuckerPresetOverlay> presetOverlay;
    std::unique_ptr<juce::Component>     tutorialOverlay;
    juce::Rectangle<int> cardBoxes[4], meterBox;
    float smoothedGr = 0.0f;
    float smoothedIn = 0.0f;
    float smoothedOut = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KickForgeDuckerContentView)
};

// Freely scalable plugin window around the content view.
class KickForgeDuckerAudioProcessorEditor : public SonicCrypt::ScaledEditor<KickForgeDuckerContentView, 1140, 620>
{
public:
    explicit KickForgeDuckerAudioProcessorEditor (KickForgeDuckerAudioProcessor& p)
        : ScaledEditor (p, static_cast<int> (p.apvts.state.getProperty ("uiWidth", 0)),
                        [&p] (int w, int) { p.apvts.state.setProperty ("uiWidth", w, nullptr); }) {}
};
