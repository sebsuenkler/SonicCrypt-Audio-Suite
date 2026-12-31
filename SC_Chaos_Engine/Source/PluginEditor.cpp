/*
  ==============================================================================

    SonicCrypt Chaos Engine
    Copyright (C) 2025-2026 Sebastian Sünkler

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU Affero General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU Affero General Public License for more details.

    You should have received a copy of the GNU Affero General Public License
    along with this program.  If not, see <https://www.gnu.org/licenses/>.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "SonicCryptTutorialOverlay.h"

ChaosContentView::ChaosContentView(SonicCryptChaosAudioProcessor& p)
    : audioProcessor(p)
{
    using namespace SonicCrypt;
    setLookAndFeel(&lnf);
    addAndMakeVisible(brand);

    guideBtn.setColour(juce::TextButton::textColourOffId, Palette::cyan);
    guideBtn.onClick = [this] { openTutorial(); };
    addAndMakeVisible(guideBtn);

    // Sidebar with the preset library
    addAndMakeVisible(presetListBox); presetListBox.setRowHeight(24);
    presetListModel = std::make_unique<PresetListComponent>(presetListBox, [this](juce::File file) {
        overlay.setVisible(true); overlay.toFront(true);
        juce::Component::SafePointer<ChaosContentView> self(this);
        juce::Timer::callAfterDelay(50, [self, file]() {
            if (self == nullptr) return;
            self->audioProcessor.loadPresetFile(file); self->overlay.setVisible(false);
            const juce::File f = self->audioProcessor.getCurrentSampleFolder();
            self->folderPathLabel.setText(f.isDirectory() ? f.getFileName() : "Preset Loaded", juce::dontSendNotification);
            });
        });
    presetListBox.setModel(presetListModel.get()); presetListModel->refresh(audioProcessor.getPresetFolder());
    addAndMakeVisible(savePresetButton); savePresetButton.addListener(this); savePresetButton.setColour(juce::TextButton::buttonColourId, Palette::crimson);
    addAndMakeVisible(refreshButton); refreshButton.addListener(this);

    // Header
    addAndMakeVisible(loadFolderButton); loadFolderButton.addListener(this); loadFolderButton.setColour(juce::TextButton::textColourOffId, Palette::amber);
    addAndMakeVisible(folderPathLabel); const juce::File f = audioProcessor.getCurrentSampleFolder();
    folderPathLabel.setText(f.isDirectory() ? f.getFileName() : "No Folder Loaded", juce::dontSendNotification);
    folderPathLabel.setColour(juce::Label::textColourId, Palette::dim); folderPathLabel.setFont(plainFont(13.0f));
    folderPathLabel.setJustificationType(juce::Justification::centredLeft);

    // Chaos orb
    addAndMakeVisible(chaosButton);
    chaosButton.onClick = [this]() {
        overlay.setVisible(true); overlay.toFront(true);
        juce::Component::SafePointer<ChaosContentView> self(this);
        juce::Timer::callAfterDelay(50, [self]() { if (self != nullptr) { self->audioProcessor.triggerRandomChaos(); self->overlay.setVisible(false); } });
        };

    auto setupLabel = [this](juce::Label& l, const juce::String& txt) {
        addAndMakeVisible(l); l.setText(txt, juce::dontSendNotification); l.setFont(boldFont(10.5f));
        l.setColour(juce::Label::textColourId, Palette::dim); l.setJustificationType(juce::Justification::centredLeft);
        };
    setupLabel(typeLabel, "TYPE"); setupLabel(rhythmRateLabel, "GRID"); setupLabel(lfoRateLabel, "RATE"); setupLabel(lfoDepthLabel, "DEPTH");
    lfoDepthLabel.setJustificationType(juce::Justification::centred);

    addAndMakeVisible(modeSelector); modeSelector.addItem("One Shot", 1); modeSelector.addItem("Rhythm", 2); modeSelector.addItem("Drone", 3);
    modeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audioProcessor.getAPVTS(), "mode", modeSelector);
    addAndMakeVisible(rhythmRateSelector); rhythmRateSelector.addItem("1/4", 1); rhythmRateSelector.addItem("1/8", 2); rhythmRateSelector.addItem("1/16", 3); rhythmRateSelector.addItem("1/32", 4);
    rhythmRateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audioProcessor.getAPVTS(), "rhythmRate", rhythmRateSelector);

    // Drift LFO
    addAndMakeVisible(lfoActiveButton); lfoActiveButton.setColour(juce::ToggleButton::tickColourId, Palette::cyan);
    lfoActiveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(audioProcessor.getAPVTS(), "lfoOn", lfoActiveButton);
    addAndMakeVisible(lfoRateSelector); lfoRateSelector.addItem("1/1", 1); lfoRateSelector.addItem("1/2", 2); lfoRateSelector.addItem("1/4", 3); lfoRateSelector.addItem("1/8", 4); lfoRateSelector.addItem("1/16", 5); lfoRateSelector.addItem("1/32", 6);
    lfoRateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audioProcessor.getAPVTS(), "lfoRate", lfoRateSelector);
    setupSlider(lfoDepthSlider, lfoDepthLabel, lfoDepthAttachment, "lfoDepth", "DEPTH", Palette::cyan);

    setupSlider(driveSlider, driveLabel, driveAttachment, "drive", "DIRT", Palette::crimsonGlow);
    setupSlider(filterSlider, filterLabel, filterAttachment, "cutoff", "CUTOFF", Palette::amber);
    setupSlider(resSlider, resLabel, resAttachment, "resonance", "RES", Palette::amber);
    setupSlider(reverbSlider, reverbLabel, reverbAttachment, "reverbMix", "SPACE", Palette::violet);
    setupSlider(delaySlider, delayLabel, delayAttachment, "delayTime", "ECHO", Palette::violet);

    addAndMakeVisible(overlay); overlay.setVisible(false);
    startTimerHz(30);
}

ChaosContentView::~ChaosContentView() { stopTimer(); setLookAndFeel(nullptr); }

void ChaosContentView::setupSlider(juce::Slider& s, juce::Label& l, std::unique_ptr<SliderAttachment>& att, juce::String id, juce::String txt, juce::Colour accent) {
    addAndMakeVisible(s); addAndMakeVisible(l); l.setText(txt, juce::dontSendNotification);
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 16);
    s.setColour(juce::Slider::rotarySliderFillColourId, accent);
    l.setColour(juce::Label::textColourId, SonicCrypt::Palette::dim); l.setJustificationType(juce::Justification::centred); l.setFont(SonicCrypt::boldFont(10.5f));
    att = std::make_unique<SliderAttachment>(audioProcessor.getAPVTS(), id, s);
}

void ChaosContentView::paint(juce::Graphics& g) {
    using namespace SonicCrypt;
    g.fillAll(Palette::obsidian);
    drawHeaderBar(g, getWidth());
    drawCard(g, presetCard, "PRESETS", Palette::crimsonGlow);
    drawCard(g, modeCard, "1. MODE", Palette::amber);
    drawCard(g, lfoCard, "2. DRIFT LFO", Palette::cyan);
    drawCard(g, orbCard, "CHAOS CORE", Palette::crimsonGlow);
    drawCard(g, fxCard, "3. DIRT, FILTER & SPACE", Palette::violet);
}

void ChaosContentView::resized() {
    brand.setBounds(14, 9, 262, 46);
    guideBtn.setBounds(getWidth() - 72, 18, 60, 28);
    loadFolderButton.setBounds(290, 18, 124, 28);
    folderPathLabel.setBounds(422, 18, getWidth() - 422 - 84, 28);

    presetCard = { 8, 72, 214, getHeight() - 80 };
    {
        auto r = presetCard.reduced(8); r.removeFromTop(24);
        auto btns = r.removeFromBottom(28); r.removeFromBottom(8);
        savePresetButton.setBounds(btns.removeFromLeft((btns.getWidth() - 6) / 2)); btns.removeFromLeft(6); refreshButton.setBounds(btns);
        presetListBox.setBounds(r);
    }

    const int mainX = presetCard.getRight() + 8, mainW = getWidth() - mainX - 8, upperH = 372;
    modeCard = { mainX, 72, 232, 150 };
    lfoCard = { mainX, modeCard.getBottom() + 8, 232, upperH - modeCard.getHeight() - 8 };
    orbCard = { modeCard.getRight() + 8, 72, mainW - 240, upperH };
    fxCard = { mainX, 72 + upperH + 8, mainW, getHeight() - 8 - (72 + upperH + 8) };

    auto m = modeCard.reduced(12); m.removeFromTop(22);
    typeLabel.setBounds(m.removeFromTop(16)); modeSelector.setBounds(m.removeFromTop(28)); m.removeFromTop(8);
    rhythmRateLabel.setBounds(m.removeFromTop(16)); rhythmRateSelector.setBounds(m.removeFromTop(28));

    lfoActiveButton.setBounds(lfoCard.getRight() - 78, lfoCard.getY() + 9, 68, 20);
    auto l = lfoCard.reduced(12); l.removeFromTop(26);
    lfoRateSelector.setBounds(l.removeFromBottom(28)); lfoRateLabel.setBounds(l.removeFromBottom(16));
    lfoDepthLabel.setBounds(l.removeFromTop(14)); lfoDepthSlider.setBounds(l.reduced(40, 0));

    chaosButton.setBounds(orbCard.withTrimmedTop(24).withSizeKeepingCentre(310, 310));

    auto fx = fxCard.reduced(12); fx.removeFromTop(24);
    juce::Slider* sl[] = { &driveSlider, &filterSlider, &resSlider, &reverbSlider, &delaySlider };
    juce::Label* lb[] = { &driveLabel, &filterLabel, &resLabel, &reverbLabel, &delayLabel };
    const int kw = fx.getWidth() / 5;
    for (int i = 0; i < 5; ++i) {
        auto k = fx.removeFromLeft(kw);
        lb[i]->setBounds(k.removeFromTop(16)); sl[i]->setBounds(k);
    }

    overlay.setBounds(getLocalBounds());
    if (tutorialOverlay != nullptr) tutorialOverlay->setBounds(getLocalBounds());
}

void ChaosContentView::openTutorial()
{
    std::vector<SonicCrypt::TutorialStep> steps = {
        {
            "1. QUICK START",
            "SC Chaos Engine - Industrial Noise & Texture Generator",
            "Turn any folder of audio samples into unpredictable industrial drones, rhythmic noise loops, and harsh percussion hits with a single click.",
            "[LOAD SAMPLE FOLDER]  -->  [PICK MODE]  -->  [HIT GENERATE CHAOS ORB]  -->  [SCULPT LFO & FX]",
            {
                { "STEP 1 - LOAD A SAMPLE FOLDER",
                  "Click LOAD FOLDER in the top bar and pick any directory containing WAV/AIFF/FLAC/MP3 audio files. Chaos Engine indexes your folder automatically." },
                { "STEP 2 - HIT THE GENERATE CHAOS ORB",
                  "Click the central glowing GENERATE CHAOS orb to slice, layer, pitch, and mutate random samples from your folder into a brand-new industrial patch." },
                { "STEP 3 - PLAY MIDI NOTES",
                  "Trigger your chaos engine via MIDI notes in your DAW (or use it as a rhythmic industrial texture generator synchronized to your song)." },
                { "STEP 4 - SAVE YOUR FAVORITE ROLLS",
                  "Found an insane sound? Click SAVE NEW in the left sidebar to store your preset permanently and recall it anytime from the PRESETS list." }
            }
        },
        {
            "2. MODES & RHYTHM",
            "Switch Between Chaos Synthesis Modes & Synced Rates",
            "Choose the generation style on the left of the central orb to match drones, glitchy industrial grooves, or brutal impacts.",
            "TYPE / MODE SELECTOR (Left of Orb)   +   SYNCED RHYTHM RATE (Active in Rhythmic Mode)",
            {
                { "MODE SELECTOR",
                  "Switches how the Chaos Engine slices, triggers, and loops your sample pool - from continuous ambient noise beds to locked rhythmic industrial patterns." },
                { "RHYTHM RATE SELECTOR",
                  "When Rhythmic Mode is active, sets the tempo-synced division for retriggering and slicing your chaos grains tightly against your DAW's BPM." },
                { "REACTIVE CHAOS PULSE ORB",
                  "The central orb pulses live with your audio output energy - click it anytime to roll a completely fresh mutation." },
                { "INSTANT LAYER MUTATION",
                  "Combine different sample folders (metal clanks, vocals, drum hits, field recordings) for endlessly unique industrial sound design." }
            }
        },
        {
            "3. DRIFT LFO & FX",
            "Animate & Crush Your Sound with LFO + 5 Master FX",
            "Dial in slow organic movement with the Drift LFO and push grit, tone, and space with the bottom 5-knob FX strip.",
            "[CHAOS CORE]  -->  [DRIFT LFO]  -->  [DIRT] -> [CUTOFF + RES] -> [SPACE] -> [ECHO]",
            {
                { "DRIFT LFO PANEL (LEFT OF ORB)",
                  "Toggle Active to modulate your patch continuously. Adjust DEPTH and RATE to create eerie breathing textures or frantic industrial wobbles." },
                { "DIRT, CUTOFF & RES",
                  "Crank DIRT for aggressive saturation and sculpt the frequency spectrum with resonant CUTOFF and RES sweeps." },
                { "SPACE & ECHO",
                  "Blend cavernous metallic SPACE (reverb) and rhythmic ECHO (delay) to turn dry noise hits into huge dark warehouse atmospheres." },
                { "REAL-TIME DAW AUTOMATION",
                  "All sliders and selectors are exposed to your DAW for full parameter automation across builds, drops, and transitions." }
            }
        },
        {
            "4. PRESETS & TIPS",
            "Preset Library, Resizable UI & Sound Design Tricks",
            "Keep your best chaotic discoveries organized in the left sidebar.",
            "SIDEBAR: PRESETS LIST | SAVE NEW | REFRESH   |   CORNER DRAG = RESIZABLE UI",
            {
                { "SAVE NEW & REFRESH",
                  "Click SAVE NEW at the bottom of the left sidebar to save the current state; click REFRESH if you add preset files manually on disk." },
                { "TRY NON-MUSICAL SAMPLE FOLDERS",
                  "Point LOAD FOLDER at foley, machinery recordings, distorted drums, or vocal chops for truly unexpected dark industrial textures." },
                { "PAIR WITH OVERPRESSURE OR GLITCHFX",
                  "Run SC Chaos Engine into Overpressure (4-band multiband distortion) or GlitchFX (12-lane glitch sequencer) for massive aggressive soundscapes." },
                { "RESIZABLE INTERFACE",
                  "Drag the bottom-right window corner to resize the plugin - your preferred window size is automatically saved with your project." }
            }
        }
    };

    tutorialOverlay = std::make_unique<SonicCrypt::TutorialOverlay> (
        "SC CHAOS ENGINE", SonicCrypt::Palette::crimsonGlow, std::move (steps), [this] { closeTutorial(); });
    addAndMakeVisible (*tutorialOverlay);
    tutorialOverlay->setBounds (getLocalBounds());
    tutorialOverlay->toFront (true);
    tutorialOverlay->grabKeyboardFocus();
}

void ChaosContentView::closeTutorial()
{
    tutorialOverlay.reset();
}

void ChaosContentView::timerCallback() {
    if (audioProcessor.isLoading) overlay.repaint();

    chaosButton.setLevel(audioProcessor.currentOutputLevel);

    int m = *audioProcessor.getAPVTS().getRawParameterValue("mode");
    rhythmRateSelector.setEnabled(m == 1); rhythmRateLabel.setAlpha(m == 1 ? 1.0f : 0.4f);
}

void ChaosContentView::buttonClicked(juce::Button* button) {
    if (button == &loadFolderButton) { fileChooser = std::make_shared<juce::FileChooser>("Select Samples", juce::File::getSpecialLocation(juce::File::userMusicDirectory)); fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this](const juce::FileChooser& fc) { auto f = fc.getResult(); if (f.exists()) { folderPathLabel.setText(f.getFileName(), juce::dontSendNotification); overlay.setVisible(true); overlay.toFront(true); juce::Component::SafePointer<ChaosContentView> self(this); juce::Timer::callAfterDelay(50, [self, f]() { if (self != nullptr) { self->audioProcessor.loadSamplesFromFolder(f); self->overlay.setVisible(false); } }); } }); }
    else if (button == &savePresetButton) { auto d = audioProcessor.getPresetFolder(); fileChooser = std::make_shared<juce::FileChooser>("Save Preset", d, "*.scp"); fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this](const juce::FileChooser& fc) { auto f = fc.getResult(); if (f != juce::File{}) { if (!f.hasFileExtension("scp")) f = f.getSiblingFile(f.getFileName() + ".scp"); audioProcessor.savePreset(f.getFileNameWithoutExtension()); presetListModel->refresh(audioProcessor.getPresetFolder()); } }); }
    else if (button == &refreshButton) { presetListModel->refresh(audioProcessor.getPresetFolder()); }
}