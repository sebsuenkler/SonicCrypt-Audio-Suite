/*
  ==============================================================================

    SonicCrypt Flux Gate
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

FluxGateContentView::FluxGateContentView(SonicCryptFluxGateAudioProcessor& p)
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
    presetListModel = std::make_unique<PresetListComponent>(presetListBox, [this](juce::File file) { audioProcessor.loadPresetFile(file); });
    presetListBox.setModel(presetListModel.get()); presetListModel->refresh(audioProcessor.getPresetFolder());
    addAndMakeVisible(savePresetButton); savePresetButton.addListener(this); savePresetButton.setColour(juce::TextButton::buttonColourId, Palette::crimson);
    addAndMakeVisible(refreshButton); refreshButton.addListener(this);

    // Pattern
    addAndMakeVisible(visualizer);
    visualizer.pattern = audioProcessor.getPatternForDisplay();
    visualizer.onStepLevelChanged = [this](int stepIndex, float level) {
        audioProcessor.setPatternStepLevel(stepIndex, level);
        visualizer.pattern = audioProcessor.getPatternForDisplay();
        visualizer.repaint();
        };

    setupKnob(stepsS, stepsL, stepsAtt, "steps", "STEPS", Palette::amber);
    setupKnob(pulsesS, pulsesL, pulsesAtt, "pulses", "DENSITY", Palette::amber);
    setupKnob(rotS, rotL, rotAtt, "rotation", "OFFSET", Palette::amber);
    setupKnob(swingS, swingL, swingAtt, "swing", "SWING", Palette::cyan);
    setupKnob(glitchS, glitchL, glitchAtt, "glitch", "CHAOS", Palette::cyan);
    setupKnob(rateS, rateL, rateAtt, "rate", "RATE", Palette::cyan);
    rateS.textFromValueFunction = [](double value) -> juce::String {
        const int v = juce::roundToInt(value);
        return v == 0 ? "1/4" : v == 1 ? "1/8" : v == 2 ? "1/16" : "1/32";
        };
    rateS.valueFromTextFunction = [](const juce::String& text) -> double {
        const int v = text.fromLastOccurrenceOf("/", false, false).getIntValue();
        return v >= 32 ? 3.0 : v >= 16 ? 2.0 : v >= 8 ? 1.0 : 0.0;
        };
    rateS.setNumDecimalPlacesToDisplay(0);
    rateS.updateText();
    setupKnob(smoothS, smoothL, smoothAtt, "smooth", "SMOOTH", Palette::violet);
    setupKnob(mixS, mixL, mixAtt, "mix", "MIX", Palette::violet);
    setupKnob(widthS, widthL, widthAtt, "width", "STEREO", Palette::violet);

    addAndMakeVisible(fluxButton);
    fluxButton.setColour(juce::TextButton::buttonColourId, Palette::crimson);
    fluxButton.onClick = [this] {
        audioProcessor.triggerFluxRandomization();
        visualizer.pattern = audioProcessor.getPatternForDisplay();
        visualizer.repaint();
        };

    startTimerHz(60);
}

FluxGateContentView::~FluxGateContentView() { stopTimer(); setLookAndFeel(nullptr); }

void FluxGateContentView::setupKnob(juce::Slider& s, juce::Label& l, std::unique_ptr<SliderAtt>& att, juce::String paramId, juce::String name, juce::Colour accent) {
    addAndMakeVisible(s); addAndMakeVisible(l); l.setText(name, juce::dontSendNotification);
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 16);
    s.setColour(juce::Slider::rotarySliderFillColourId, accent);
    l.setColour(juce::Label::textColourId, SonicCrypt::Palette::dim); l.setJustificationType(juce::Justification::centred); l.setFont(SonicCrypt::boldFont(10.5f));
    att = std::make_unique<SliderAtt>(audioProcessor.getAPVTS(), paramId, s);
}

void FluxGateContentView::paint(juce::Graphics& g)
{
    using namespace SonicCrypt;
    g.fillAll(Palette::obsidian);
    drawHeaderBar(g, getWidth());
    drawCard(g, presetCard, "PRESETS", Palette::crimsonGlow);
    drawCard(g, patternCard, "EUCLIDEAN PATTERN", Palette::crimsonGlow);
    drawCard(g, geometryCard, "1. GEOMETRY", Palette::amber);
    drawCard(g, grooveCard, "2. GROOVE", Palette::cyan);
    drawCard(g, outputCard, "3. OUTPUT", Palette::violet);
}

void FluxGateContentView::resized()
{
    brand.setBounds(14, 9, 262, 46);
    guideBtn.setBounds(getWidth() - 72, 18, 60, 28);

    presetCard = { 8, 72, 214, getHeight() - 80 };
    {
        auto r = presetCard.reduced(8); r.removeFromTop(24);
        auto btns = r.removeFromBottom(28); r.removeFromBottom(8);
        savePresetButton.setBounds(btns.removeFromLeft((btns.getWidth() - 6) / 2)); btns.removeFromLeft(6); refreshButton.setBounds(btns);
        presetListBox.setBounds(r);
    }

    const int mainX = presetCard.getRight() + 8, mainW = getWidth() - mainX - 8;
    fluxButton.setBounds(mainX + mainW / 2 - 90, 14, 180, 36);
    patternCard = { mainX, 72, mainW, 388 };
    visualizer.setBounds(patternCard.reduced(10).withTrimmedTop(24));

    const int y = patternCard.getBottom() + 8, h = getHeight() - 8 - y, cw = (mainW - 16) / 3;
    geometryCard = { mainX, y, cw, h };
    grooveCard = { geometryCard.getRight() + 8, y, cw, h };
    outputCard = { grooveCard.getRight() + 8, y, mainX + mainW - grooveCard.getRight() - 8, h };

    auto place = [](juce::Rectangle<int> card, std::initializer_list<std::pair<juce::Slider*, juce::Label*>> knobs) {
        auto r = card.reduced(8).withTrimmedTop(30);
        r = r.withSizeKeepingCentre(r.getWidth(), juce::jmin(r.getHeight(), 128));
        const int kw = r.getWidth() / (int)knobs.size();
        for (auto& k : knobs) {
            auto c = r.removeFromLeft(kw);
            k.second->setBounds(c.removeFromTop(16)); k.first->setBounds(c);
        }
        };
    place(geometryCard, { { &stepsS, &stepsL }, { &pulsesS, &pulsesL }, { &rotS, &rotL } });
    place(grooveCard, { { &swingS, &swingL }, { &glitchS, &glitchL }, { &rateS, &rateL } });
    place(outputCard, { { &smoothS, &smoothL }, { &mixS, &mixL }, { &widthS, &widthL } });

    if (tutorialOverlay != nullptr) tutorialOverlay->setBounds(getLocalBounds());
}

void FluxGateContentView::openTutorial()
{
    std::vector<SonicCrypt::TutorialStep> steps = {
        {
            "1. QUICK START",
            "SC Flux Gate - Audio-Triggered Euclidean Rhythm Gate",
            "Slice any pad, drone, synth, or vocal into hypnotic mathematically balanced Euclidean rhythms - or click FLUX to mutate patterns instantly!",
            "AUDIO IN  -->  [EUCLIDEAN PATTERN ENGINE (STEPS / PULSES / ROTATION)]  -->  [GLITCH / SMOOTH / WIDTH]  -->  OUT",
            {
                { "STEP 1 - FEED AUDIO INTO SC FLUX GATE",
                  "Insert SC Flux Gate on a pad, drone, bass, or synth bus and play audio through it. MIDI notes sent to it restart the pattern." },
                { "STEP 2 - HIT THE FLUX BUTTON",
                  "Click the glowing FLUX button at the top center to instantly generate a fresh, musical Euclidean rhythm pattern." },
                { "STEP 3 - WATCH THE EUCLIDEAN VISUALIZER",
                  "The live step visualizer shows every active Euclidean pulse and the moving playhead synced directly to your DAW tempo." },
                { "STEP 4 - SAVE YOUR FAVORITE GROOVES",
                  "Use SAVE and REFRESH in the left sidebar to build your own library of .scp rhythmic gate presets." }
            }
        },
        {
            "2. EUCLIDEAN GEOMETRY",
            "Steps, Density & Offset (Panel 1: Geometry)",
            "Euclidean rhythms distribute active hits (Density) as evenly as possible across Steps - the secret behind Techno, EBM, and poly-rhythmic grooves.",
            "STEPS (Pattern Length)   +   DENSITY (Active Pulses)   +   OFFSET (Phase Rotation)",
            {
                { "STEPS",
                  "Sets the total number of steps in the loop. Try odd step counts like 7, 11, or 13 for evolving poly-rhythms against a 4/4 kick!" },
                { "DENSITY",
                  "Sets how many active gate pulses are evenly spaced across your Steps (e.g. 5 pulses in 16 steps = classic dark techno syncopation)." },
                { "OFFSET",
                  "Rotates the entire Euclidean pattern forward or backward step-by-step so accents land right on the offbeat or snare pocket." },
                { "LIVE BAR VISUALIZER",
                  "Every change to Steps, Density, or Offset updates the Euclidean bar visualizer and audio gating instantaneously." }
            }
        },
        {
            "3. GROOVE & FEEL",
            "Swing, Chaos, Rate, Smooth, Mix & Stereo",
            "Transform rigid trance gates into human, chaotic, or wide cinematic stereo movement.",
            "GROOVE: SWING | CHAOS | RATE     --     OUTPUT: SMOOTH | MIX | STEREO",
            {
                { "RATE & SWING",
                  "RATE picks the tempo-synced step speed (1/4, 1/8, 1/16, 1/32); SWING pushes offbeat steps back for rolling club groove." },
                { "CHAOS",
                  "Introduces rhythmic micro-stutters and probabilistic gate variations so repeating loops stay alive and unpredictable." },
                { "SMOOTH (ATTACK / RELEASE)",
                  "Keep SMOOTH low for razor-sharp trance chops, or raise it for soft, pulsing breathing pads without clicks." },
                { "MIX & STEREO",
                  "Blend parallel dry/wet gating with MIX (0-100%) and widen the gated rhythm across the stereo field with STEREO." }
            }
        },
        {
            "4. PRO TIPS",
            "Creative Routing & Suite Pairing",
            "Combine SC Flux Gate with other SonicCrypt plugins for instant dark electronic grooves.",
            "NOCTILITH / CHAOS ENGINE  -->  SC FLUX GATE  -->  OVERPRESSURE",
            {
                { "TURN DRONES INTO ARPS",
                  "Feed a sustained Noctilith dark ambient drone or SC Chaos Engine noise bed into SC Flux Gate to turn it into a tight rhythmic sequence." },
                { "PARALLEL RHYTHM LAYER",
                  "Set MIX around 40-60% on synth chords so the original pad stays warm underneath while rhythmic Euclidean pulses dance on top." },
                { "ODD-STEP POLYRHYTHMS",
                  "Try 12 Steps / 5 Pulses or 14 Steps / 5 Pulses against a straight 4-on-the-floor KickForge beat for hypnotic underground techno." },
                { "RESIZABLE INTERFACE",
                  "Drag the window corner to scale SC Flux Gate cleanly to your screen - your preferred window size is stored automatically." }
            }
        }
    };

    tutorialOverlay = std::make_unique<SonicCrypt::TutorialOverlay> (
        "SC FLUX GATE", SonicCrypt::Palette::crimsonGlow, std::move (steps), [this] { closeTutorial(); });
    addAndMakeVisible (*tutorialOverlay);
    tutorialOverlay->setBounds (getLocalBounds());
    tutorialOverlay->toFront (true);
    tutorialOverlay->grabKeyboardFocus();
}

void FluxGateContentView::closeTutorial()
{
    tutorialOverlay.reset();
}

void FluxGateContentView::timerCallback() {
    visualizer.pattern = audioProcessor.getPatternForDisplay();
    visualizer.currentStep = audioProcessor.currentStepIndex;
    visualizer.repaint();
}

void FluxGateContentView::buttonClicked(juce::Button* button) {
    if (button == &savePresetButton) {
        auto d = audioProcessor.getPresetFolder();
        fileChooser = std::make_shared<juce::FileChooser>("Save Preset", d, "*.scp");
        fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
            [this](const juce::FileChooser& fc) {
                auto f = fc.getResult();
                if (f != juce::File{}) {
                    if (!f.hasFileExtension("scp")) f = f.getSiblingFile(f.getFileName() + ".scp");
                    audioProcessor.savePreset(f.getFileNameWithoutExtension());
                    presetListModel->refresh(audioProcessor.getPresetFolder());
                }
            });
    }
    else if (button == &refreshButton) {
        presetListModel->refresh(audioProcessor.getPresetFolder());
    }
}