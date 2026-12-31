/*
  ==============================================================================

    SonicCrypt Seq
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


SeqContentView::SeqContentView(NewProjectAudioProcessor& p)
    : audioProcessor(p)
{
    using namespace SonicCrypt;
    setLookAndFeel(&lnf);
    addAndMakeVisible(brand);

    // Sidebar with the preset library
    addAndMakeVisible(presetListBox); presetListBox.setRowHeight(24);

    presetListModel = std::make_unique<PresetListComponent>(presetListBox, [this](juce::File file) {
        audioProcessor.loadPresetFile(file);
        updateUIFromData();
        audioProcessor.notifyStateChanged();
        repaint();
        });
    presetListBox.setModel(presetListModel.get());
    presetListModel->refresh(audioProcessor.getPresetFolder());

    addAndMakeVisible(savePresetButton);
    savePresetButton.setColour(juce::TextButton::buttonColourId, Palette::crimson);
    savePresetButton.onClick = [this] { openSavePresetDialog(); };

    addAndMakeVisible(refreshButton);
    refreshButton.onClick = [this] { presetListModel->refresh(audioProcessor.getPresetFolder()); };

    auto setupLabel = [this](juce::Label& l) {
        l.setJustificationType(juce::Justification::centredLeft);
        l.setColour(juce::Label::textColourId, Palette::dim); l.setFont(boldFont(11.0f));
        };

    auto setupTab = [this](juce::TextButton& b, int idx) {
        b.setClickingTogglesState(true); b.setRadioGroupId(1001);
        b.onClick = [this, idx] { selectLayer(idx); };
        addAndMakeVisible(b);
        };
    setupTab(layerBtnA, 0); layerBtnA.setToggleState(true, juce::dontSendNotification);
    setupTab(layerBtnB, 1); setupTab(layerBtnC, 2);

    // Mute Solo Init
    addAndMakeVisible(muteBtn);
    muteBtn.onClick = [this] { audioProcessor.getSequencerData().layers[currentLayerIndex].settings.isMuted = muteBtn.getToggleState(); audioProcessor.notifyStateChanged(); };
    addAndMakeVisible(soloBtn);
    soloBtn.onClick = [this] { audioProcessor.getSequencerData().layers[currentLayerIndex].settings.isSoloed = soloBtn.getToggleState(); audioProcessor.notifyStateChanged(); };

    addAndMakeVisible(layerActiveToggle);
    layerActiveToggle.onClick = [this] { audioProcessor.getSequencerData().layers[currentLayerIndex].settings.isActive = layerActiveToggle.getToggleState(); audioProcessor.notifyStateChanged(); };

    addAndMakeVisible(genAllBtn); genAllBtn.setColour(juce::TextButton::buttonColourId, Palette::crimson); genAllBtn.onClick = [this] { randomizePattern(true); };
    addAndMakeVisible(genCurrBtn); genCurrBtn.onClick = [this] { randomizePattern(false); };
    addAndMakeVisible(chaosToggle); chaosToggle.setColour(juce::ToggleButton::tickColourId, Palette::amber);

    addAndMakeVisible(midiDragBtn);
    midiDragBtn.onDragStartCallback = [this]() {
        if (juce::DragAndDropContainer::isDragAndDropActive()) return;
        juce::File midiFile = audioProcessor.createMidiFileForExport(4);
        juce::StringArray files;
        files.add(midiFile.getFullPathName());
        performExternalDragDropOfFiles(files, true);
        };

    addAndMakeVisible(rateLabel); setupLabel(rateLabel); addAndMakeVisible(rateCombo); addAndMakeVisible(rateLock);
    rateCombo.addItem("1/4", 1); rateCombo.addItem("1/8", 2); rateCombo.addItem("1/16", 3); rateCombo.addItem("1/32", 4); rateCombo.addItem("1/8 T", 5); rateCombo.addItem("1/16 T", 6);
    rateCombo.onChange = [this] { audioProcessor.getSequencerData().layers[currentLayerIndex].settings.rateIndex = rateCombo.getSelectedId() - 1; audioProcessor.notifyStateChanged(); };
    rateLock.onClick = [this] { audioProcessor.getSequencerData().layers[currentLayerIndex].settings.rateLocked = rateLock.getToggleState(); audioProcessor.notifyStateChanged(); };

    addAndMakeVisible(rootLabel); setupLabel(rootLabel); addAndMakeVisible(rootCombo); addAndMakeVisible(rootLock);
    const char* noteNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    for (int i = 0; i < 12; ++i) rootCombo.addItem(noteNames[i], i + 1);
    rootCombo.onChange = [this] { audioProcessor.getSequencerData().layers[currentLayerIndex].settings.rootNote = rootCombo.getSelectedId() - 1; audioProcessor.notifyStateChanged(); };
    rootLock.onClick = [this] { audioProcessor.getSequencerData().layers[currentLayerIndex].settings.rootLocked = rootLock.getToggleState(); audioProcessor.notifyStateChanged(); };

    addAndMakeVisible(transLabel); setupLabel(transLabel); addAndMakeVisible(transSlider); addAndMakeVisible(transLock);
    transSlider.setSliderStyle(juce::Slider::IncDecButtons); transSlider.setRange(-24.0, 24.0, 1.0);
    transSlider.setColour(juce::Slider::textBoxBackgroundColourId, Palette::field); transSlider.setColour(juce::Slider::textBoxOutlineColourId, Palette::border); transSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 64, 22);
    transSlider.onValueChange = [this] { audioProcessor.getSequencerData().layers[currentLayerIndex].settings.transpose = (int)transSlider.getValue(); audioProcessor.notifyStateChanged(); };
    transLock.onClick = [this] { audioProcessor.getSequencerData().layers[currentLayerIndex].settings.transLocked = transLock.getToggleState(); audioProcessor.notifyStateChanged(); };

    addAndMakeVisible(scaleLabel); setupLabel(scaleLabel); addAndMakeVisible(scaleCombo); addAndMakeVisible(scaleLock);
    scaleCombo.addItem("Chromatic", 1); scaleCombo.addItem("Minor", 2); scaleCombo.addItem("Major", 3); scaleCombo.addItem("Pentatonic", 4); scaleCombo.addItem("Chord", 5);
    scaleCombo.onChange = [this] { audioProcessor.getSequencerData().layers[currentLayerIndex].settings.scaleType = scaleCombo.getSelectedId() - 1; audioProcessor.notifyStateChanged(); };
    scaleLock.onClick = [this] { audioProcessor.getSequencerData().layers[currentLayerIndex].settings.scaleLocked = scaleLock.getToggleState(); audioProcessor.notifyStateChanged(); };

    addAndMakeVisible(stepsLabel); setupLabel(stepsLabel); addAndMakeVisible(stepsSlider); addAndMakeVisible(stepsLock);
    stepsSlider.setSliderStyle(juce::Slider::IncDecButtons); stepsSlider.setRange(1.0, 32.0, 1.0);
    stepsSlider.setColour(juce::Slider::textBoxBackgroundColourId, Palette::field); stepsSlider.setColour(juce::Slider::textBoxOutlineColourId, Palette::border); stepsSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 64, 22);
    stepsSlider.onValueChange = [this] { audioProcessor.getSequencerData().layers[currentLayerIndex].settings.numSteps = (int)stepsSlider.getValue(); repaint(); audioProcessor.notifyStateChanged(); };
    stepsLock.onClick = [this] { audioProcessor.getSequencerData().layers[currentLayerIndex].settings.stepsLocked = stepsLock.getToggleState(); audioProcessor.notifyStateChanged(); };

    addAndMakeVisible(dirLabel); setupLabel(dirLabel); addAndMakeVisible(dirCombo); addAndMakeVisible(dirLock);
    dirCombo.addItem("Forward", 1); dirCombo.addItem("Backward", 2); dirCombo.addItem("Ping-Pong", 3); dirCombo.addItem("Random", 4);
    dirCombo.onChange = [this] { audioProcessor.getSequencerData().layers[currentLayerIndex].settings.direction = dirCombo.getSelectedId() - 1; audioProcessor.notifyStateChanged(); };
    dirLock.onClick = [this] { audioProcessor.getSequencerData().layers[currentLayerIndex].settings.dirLocked = dirLock.getToggleState(); audioProcessor.notifyStateChanged(); };

    addAndMakeVisible(octLabel); setupLabel(octLabel); addAndMakeVisible(octSlider); addAndMakeVisible(octLock);
    octSlider.setSliderStyle(juce::Slider::IncDecButtons); octSlider.setRange(1.0, 4.0, 1.0);
    octSlider.setColour(juce::Slider::textBoxBackgroundColourId, Palette::field); octSlider.setColour(juce::Slider::textBoxOutlineColourId, Palette::border); octSlider.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 64, 22);
    octSlider.onValueChange = [this] { audioProcessor.getSequencerData().layers[currentLayerIndex].settings.octaveRange = (int)octSlider.getValue(); audioProcessor.notifyStateChanged(); };
    octLock.onClick = [this] { audioProcessor.getSequencerData().layers[currentLayerIndex].settings.octLocked = octLock.getToggleState(); audioProcessor.notifyStateChanged(); };

    addAndMakeVisible(gateLabel); setupLabel(gateLabel); gateLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(gateSlider); addAndMakeVisible(gateLock);
    gateSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); gateSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 16); gateSlider.setRange(0.1, 2.0, 0.01);
    gateSlider.setColour(juce::Slider::rotarySliderFillColourId, Palette::amber);
    gateSlider.onValueChange = [this] { audioProcessor.getSequencerData().layers[currentLayerIndex].settings.gateLength = (float)gateSlider.getValue(); audioProcessor.notifyStateChanged(); };
    gateLock.onClick = [this] { audioProcessor.getSequencerData().layers[currentLayerIndex].settings.gateLocked = gateLock.getToggleState(); audioProcessor.notifyStateChanged(); };

    addAndMakeVisible(swingLabel); setupLabel(swingLabel); swingLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(swingSlider); addAndMakeVisible(swingLock);
    swingSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag); swingSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 16); swingSlider.setRange(0.0, 0.5, 0.01);
    swingSlider.setColour(juce::Slider::rotarySliderFillColourId, Palette::amber);
    swingSlider.onValueChange = [this] { audioProcessor.getSequencerData().layers[currentLayerIndex].settings.swing = (float)swingSlider.getValue(); audioProcessor.notifyStateChanged(); };
    swingLock.onClick = [this] { audioProcessor.getSequencerData().layers[currentLayerIndex].settings.swingLocked = swingLock.getToggleState(); audioProcessor.notifyStateChanged(); };

    guideBtn.setColour(juce::TextButton::textColourOffId, Palette::cyan);
    guideBtn.onClick = [this] { openTutorial(); };
    addAndMakeVisible(guideBtn);
        updateUIFromData(); 
    startTimerHz(30);
}

SeqContentView::~SeqContentView() { stopTimer(); setLookAndFeel(nullptr); }

void SeqContentView::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    auto scrollCombo = [&](juce::ComboBox& combo) {
        if (combo.getBounds().contains(e.getPosition())) {
            int id = combo.getSelectedId();
            if (wheel.deltaY > 0) id++; else if (wheel.deltaY < 0) id--;
            if (id < 1) id = 1;
            if (id > combo.getNumItems()) id = combo.getNumItems();
            combo.setSelectedId(id, juce::sendNotification);
        }
        };
    scrollCombo(rateCombo);
    scrollCombo(scaleCombo);
    scrollCombo(dirCombo);
    scrollCombo(rootCombo);
}

void SeqContentView::paint(juce::Graphics& g)
{
    using namespace SonicCrypt;
    g.fillAll(Palette::obsidian);
    drawHeaderBar(g, getWidth());
    drawCard(g, presetCard, "PRESETS", Palette::crimsonGlow);
    drawCard(g, layerCard, "1. PATTERN SETTINGS", Palette::crimsonGlow);
    drawCard(g, grooveCard, "2. GROOVE", Palette::amber);
    drawCard(g, genCard, "3. GENERATE & EXPORT", Palette::cyan);
    drawCard(g, seqCard, "STEP SEQUENCER   |   CLICK = ON / OFF   |   DRAG = PITCH", Palette::crimsonGlow);

    auto& layer = audioProcessor.getSequencerData().layers[currentLayerIndex];
    const int numSteps = juce::jmax(1, layer.settings.numSteps);
    const auto area = seqRect.toFloat();
    const float stepWidth = area.getWidth() / (float)numSteps;
    const int playStep = audioProcessor.getCurrentStepForLayer(currentLayerIndex);

    g.setColour(juce::Colour(0xff0b0709)); g.fillRoundedRectangle(area.expanded(3.0f), 4.0f);
    for (int i = 0; i < numSteps; ++i) {
        const juce::Rectangle<float> slot(area.getX() + (float)i * stepWidth + 1.0f, area.getY(), stepWidth - 2.0f, area.getHeight());
        const bool on = layer.steps[i].active;
        const bool now = i == playStep;
        g.setColour(on ? Palette::crimson.withAlpha(0.16f) : juce::Colour((i / 4) % 2 == 0 ? 0xff1a1216 : 0xff140e12));
        g.fillRoundedRectangle(slot, 2.5f);

        const float pitch = juce::jlimit(0.0f, 1.0f, juce::jmap((float)layer.steps[i].noteOffset, -24.0f, 24.0f, 0.0f, 1.0f));
        const float barH = juce::jmax(4.0f, slot.getHeight() * pitch);
        const auto bar = slot.withTop(slot.getBottom() - barH);
        if (on) g.setGradientFill(juce::ColourGradient(now ? juce::Colours::white : Palette::crimsonGlow, 0.0f, bar.getY(), Palette::crimson.darker(0.6f), 0.0f, area.getBottom(), false));
        else    g.setColour(now ? Palette::dim.withAlpha(0.55f) : juce::Colour(0xff2c2026));
        g.fillRoundedRectangle(bar, 2.5f);
        if (now) { g.setColour(juce::Colours::white.withAlpha(0.7f)); g.drawRoundedRectangle(slot, 2.5f, 1.2f); }
    }
    g.setColour(Palette::text.withAlpha(0.14f)); // root line
    g.fillRect(area.getX(), area.getCentreY(), area.getWidth(), 1.0f);
}

void SeqContentView::resized()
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
    int hx = mainX + 60;
    for (auto* b : { &layerBtnA, &layerBtnB, &layerBtnC }) { b->setBounds(hx, 18, 92, 28); hx += 96; }
    hx += 8;
    muteBtn.setBounds(hx, 18, 30, 28); soloBtn.setBounds(hx + 32, 18, 30, 28); layerActiveToggle.setBounds(hx + 70, 18, 74, 28);

    layerCard = { mainX, 72, 474, 280 };
    const int rightX = layerCard.getRight() + 8, rightW = mainX + mainW - rightX;
    grooveCard = { rightX, 72, rightW, 158 };
    genCard = { rightX, grooveCard.getBottom() + 8, rightW, layerCard.getBottom() - grooveCard.getBottom() - 8 };
    seqCard = { mainX, layerCard.getBottom() + 8, mainW, getHeight() - 8 - layerCard.getBottom() - 8 };
    seqRect = seqCard.reduced(12).withTrimmedTop(22);

    auto rows = layerCard.reduced(12); rows.removeFromTop(20);
    const int rowH = rows.getHeight() / 7;
    auto row = [&](juce::Label& lbl, juce::Component& ctrl, juce::Button& lck) {
        auto r = rows.removeFromTop(rowH);
        lbl.setBounds(r.removeFromLeft(58));
        lck.setBounds(r.removeFromRight(28).withSizeKeepingCentre(20, 20));
        ctrl.setBounds(r.reduced(2, 3));
        };
    row(rateLabel, rateCombo, rateLock); row(rootLabel, rootCombo, rootLock); row(transLabel, transSlider, transLock);
    row(scaleLabel, scaleCombo, scaleLock); row(stepsLabel, stepsSlider, stepsLock); row(dirLabel, dirCombo, dirLock); row(octLabel, octSlider, octLock);

    auto knobs = grooveCard.reduced(12); knobs.removeFromTop(16);
    auto knob = [](juce::Rectangle<int> r, juce::Label& lbl, juce::Slider& sld, juce::Button& lck) {
        lbl.setBounds(r.removeFromTop(16));
        lck.setBounds(r.getCentreX() + 58, r.getCentreY() - 18, 20, 20);
        sld.setBounds(r.withSizeKeepingCentre(110, r.getHeight()));
        };
    knob(knobs.removeFromLeft(knobs.getWidth() / 2), gateLabel, gateSlider, gateLock); knob(knobs, swingLabel, swingSlider, swingLock);

    auto gen = genCard.reduced(12); gen.removeFromTop(20);
    auto top = gen.removeFromTop(26); gen.removeFromTop(6);
    chaosToggle.setBounds(top.removeFromLeft(130)); top.removeFromLeft(8); midiDragBtn.setBounds(top);
    auto btns = gen.removeFromTop(28);
    genAllBtn.setBounds(btns.removeFromLeft((btns.getWidth() - 8) / 2)); btns.removeFromLeft(8); genCurrBtn.setBounds(btns);

    if (tutorialOverlay != nullptr) tutorialOverlay->setBounds(getLocalBounds());
}

void SeqContentView::openTutorial()
{
    std::vector<SonicCrypt::TutorialStep> steps = {
        {
            "1. QUICK START",
            "SC Seq - 3-Layer Poly-Rhythmic MIDI Sequencer",
            "Create evolving poly-rhythmic arps, basslines, and industrial sequences across 3 independent layers (A, B, C) and drag MIDI straight into your DAW!",
            "[LAYER A + LAYER B + LAYER C]  -->  [LIVE MIDI OUT TO ANY SYNTH]  OR  [DRAG & DROP MIDI CLIP TO DAW]",
            {
                { "STEP 1 - ROUTE MIDI TO A SYNTH",
                  "Place SC Seq on a MIDI track and route its MIDI output to Hellgate, Noctilith, KickForge, or any synth - or use the DRAG MIDI field to export clips." },
                { "STEP 2 - GENERATE INSTANT PATTERNS",
                  "Click GEN ALL to generate fresh synchronized patterns across all 3 layers, or GEN A / B / C to randomize only the currently selected layer." },
                { "STEP 3 - SWITCH BETWEEN LAYERS A / B / C",
                  "Click LAYER A, LAYER B, or LAYER C in the top control area to edit each independent poly-rhythmic lane with its own steps, rate, and scale." },
                { "STEP 4 - DRAG MIDI INTO YOUR DAW",
                  "Grab the DRAG MIDI field in the GENERATE & EXPORT panel and drop the generated multi-layer MIDI sequence directly onto any DAW timeline track!" }
            }
        },
        {
            "2. POLY-RHYTHMS",
            "Independent Step Lengths, Rates, Scales & Modes per Layer",
            "Give Layer A 16 steps, Layer B 11 steps, and Layer C 7 steps to create hypnotic, never-repeating poly-rhythmic grooves.",
            "RATE | ROOT | TRANS | SCALE | STEPS | MODE (Direction) | OCTS | GATE | SWING",
            {
                { "STEPS & RATE PER LAYER",
                  "Set odd step counts (e.g. 5, 7, 11, 13) and different clock divisions (RATE) per layer so patterns shift organically against each other." },
                { "ROOT, SCALE & TRANSPOSE",
                  "Lock your melodies tightly in key using ROOT and SCALE, and shift entire layers up or down in semitones with TRANS and OCTS." },
                { "DIRECTION MODE, GATE & SWING",
                  "Pick playback direction (Forward, Backward, Ping-Pong, Random), adjust note length with GATE, and add human groove with SWING." },
                { "MUTE, SOLO & ACTIVE TOGGLES",
                  "Use each layer's Active toggle plus Mute (M) and Solo (S) buttons to jam live or audition individual poly-rhythmic parts." }
            }
        },
        {
            "3. LOCKS & CHAOS",
            "Smart Parameter Locks & Chaos Mode",
            "Protect the settings you love while randomizing everything else.",
            "LOCK ICONS (Next to Controls)   +   CHAOS MODE TOGGLE   +   GEN ALL / GEN A, B, C",
            {
                { "PARAMETER LOCK BUTTONS",
                  "Click the lock icon next to RATE, ROOT, SCALE, STEPS, MODE, OCTS, GATE, or SWING to freeze that parameter before hitting GEN ALL or GEN A/B/C." },
                { "CHAOS MODE",
                  "Enable CHAOS MODE for wilder interval jumps, denser accents, and unexpected experimental rhythmic variations when generating patterns." },
                { "INTERACTIVE STEP GRID",
                  "Click steps in the main grid to toggle notes on/off, or drag vertically to set their pitch." },
                { "LIVE PLAYHEAD TRACKING",
                  "Watch the highlighted playhead move independently across each layer's custom step length in sync with your DAW transport." }
            }
        },
        {
            "4. PRESETS & TIPS",
            "Preset Management & Creative Routing Ideas",
            "Save complete 3-layer poly-rhythmic setups and recall them in any session.",
            "SIDEBAR: PRESETS LIST | SAVE NEW | REFRESH   |   RESIZABLE WINDOW",
            {
                { "SAVE & RECALL MULTI-LAYER BANKS",
                  "Use SAVE NEW in the left sidebar to save all 3 layers (steps, locks, scales, rates, and settings) as a reusable preset." },
                { "THREE-ROLE LAYERING TRICK",
                  "Try Layer A as a 16-step rolling bassline, Layer B as a 7-step hypnotic mid arp, and Layer C as a 5-step high accent melody in the same scale." },
                { "PAIR WITH KICKFORGE OR HELLGATE",
                  "Feed SC Seq into Hellgate for instant Dark Electro/EBM sequences, or drive hardware synths via your DAW's MIDI routing." },
                { "RESIZABLE UI",
                  "Drag the window corner to scale SC Seq cleanly to any monitor size - your layout size is remembered automatically." }
            }
        }
    };

    tutorialOverlay = std::make_unique<SonicCrypt::TutorialOverlay> (
        "SC SEQ", SonicCrypt::Palette::crimsonGlow, std::move (steps), [this] { closeTutorial(); });
    addAndMakeVisible (*tutorialOverlay);
    tutorialOverlay->setBounds (getLocalBounds());
    tutorialOverlay->toFront (true);
    tutorialOverlay->grabKeyboardFocus();
}

void SeqContentView::closeTutorial()
{
    tutorialOverlay.reset();
}

void SeqContentView::selectLayer(int index) { currentLayerIndex = index; layerBtnA.setToggleState(index == 0, juce::dontSendNotification); layerBtnB.setToggleState(index == 1, juce::dontSendNotification); layerBtnC.setToggleState(index == 2, juce::dontSendNotification); updateUIFromData(); repaint(); }

void SeqContentView::updateUIFromData() {
    auto& s = audioProcessor.getSequencerData().layers[currentLayerIndex].settings;
    layerActiveToggle.setToggleState(s.isActive, juce::dontSendNotification);
    muteBtn.setToggleState(s.isMuted, juce::dontSendNotification);
    soloBtn.setToggleState(s.isSoloed, juce::dontSendNotification);

    rateCombo.setSelectedId(s.rateIndex + 1, juce::dontSendNotification);
    rootCombo.setSelectedId(s.rootNote + 1, juce::dontSendNotification);
    transSlider.setValue(s.transpose, juce::dontSendNotification);
    scaleCombo.setSelectedId(s.scaleType + 1, juce::dontSendNotification);
    stepsSlider.setValue(s.numSteps, juce::dontSendNotification);
    dirCombo.setSelectedId(s.direction + 1, juce::dontSendNotification);
    octSlider.setValue(s.octaveRange, juce::dontSendNotification);
    swingSlider.setValue(s.swing, juce::dontSendNotification);
    gateSlider.setValue(s.gateLength, juce::dontSendNotification);

    rateLock.setToggleState(s.rateLocked, juce::dontSendNotification);
    rootLock.setToggleState(s.rootLocked, juce::dontSendNotification);
    transLock.setToggleState(s.transLocked, juce::dontSendNotification);
    scaleLock.setToggleState(s.scaleLocked, juce::dontSendNotification);
    stepsLock.setToggleState(s.stepsLocked, juce::dontSendNotification);
    dirLock.setToggleState(s.dirLocked, juce::dontSendNotification);
    octLock.setToggleState(s.octLocked, juce::dontSendNotification);
    gateLock.setToggleState(s.gateLocked, juce::dontSendNotification);
    swingLock.setToggleState(s.swingLocked, juce::dontSendNotification);
}

void SeqContentView::randomizePattern(bool allLayers) {
    juce::Random r;
    bool isChaos = chaosToggle.getToggleState();
    int startIdx = allLayers ? 0 : currentLayerIndex;
    int endIdx = allLayers ? 3 : currentLayerIndex + 1;

    for (int i = startIdx; i < endIdx; ++i) {
        auto& layer = audioProcessor.getSequencerData().layers[i];
        auto& s = layer.settings;

        if (i == currentLayerIndex) {
            s.rateLocked = rateLock.getToggleState(); s.scaleLocked = scaleLock.getToggleState();
            s.rootLocked = rootLock.getToggleState();
            s.transLocked = transLock.getToggleState();
            s.stepsLocked = stepsLock.getToggleState(); s.dirLocked = dirLock.getToggleState();
            s.octLocked = octLock.getToggleState(); s.gateLocked = gateLock.getToggleState();
            s.swingLocked = swingLock.getToggleState();
        }

        float oGate = s.gateLength; float oSwing = s.swing;
        int oRate = s.rateIndex; int oScale = s.scaleType; int oRoot = s.rootNote;
        int oTrans = s.transpose;
        int oSteps = s.numSteps; int oDir = s.direction; int oOct = s.octaveRange;

        for (auto& step : layer.steps) { step.active = false; step.noteOffset = 0; step.velocity = 0.8f; }

        if (!s.gateLocked) s.gateLength = r.nextFloat() * 0.4f + 0.3f; else s.gateLength = oGate;
        if (!s.swingLocked) s.swing = (r.nextFloat() > 0.5f) ? r.nextFloat() * 0.25f : 0.0f; else s.swing = oSwing;
        if (!s.rateLocked) s.rateIndex = r.nextInt(4); else s.rateIndex = oRate;
        if (!s.stepsLocked) s.numSteps = r.nextInt({ 8, 33 }); else s.numSteps = oSteps;
        if (!s.dirLocked) s.direction = (r.nextFloat() > 0.8f) ? r.nextInt(4) : 0; else s.direction = oDir;
        if (!s.octLocked) s.octaveRange = (r.nextFloat() > 0.7f) ? 2 : 1; else s.octaveRange = oOct;
        if (!s.scaleLocked) s.scaleType = r.nextInt(5); else s.scaleType = oScale;
        if (!s.rootLocked) s.rootNote = r.nextInt(12); else s.rootNote = oRoot;
        if (!s.transLocked) s.transpose = (r.nextFloat() > 0.8f) ? (r.nextInt(3) - 1) * 12 : 0; else s.transpose = oTrans;

        if (isChaos) {
            for (int k = 0; k < 32; ++k) {
                float prob = (k % 4 == 0) ? 0.9f : 0.4f;
                if (r.nextFloat() < prob) {
                    layer.steps[k].active = true;
                    layer.steps[k].noteOffset = r.nextInt({ -24, 25 });
                    layer.steps[k].velocity = juce::jlimit(0.1f, 1.0f, r.nextFloat() * 0.4f + 0.6f);
                }
            }
        }
        else {
            // Euclidean Generator
            int steps = s.numSteps;
            int hits = r.nextInt(juce::Range<int>(steps / 4, steps));
            int shift = r.nextInt(steps);
            auto scaleNotes = SequencerData::getScaleIntervals(s.scaleType);

            for (int k = 0; k < steps; ++k) {
                int bucket = ((k + shift) * hits) % steps;
                bool isHit = bucket < hits;

                if (isHit) {
                    layer.steps[k].active = true;
                    int nIdx = r.nextInt(scaleNotes.size());
                    int noteVal = scaleNotes[nIdx];
                    if (k == 0) noteVal = scaleNotes[0];
                    layer.steps[k].noteOffset = noteVal;

                    float baseVel = (k % 4 == 0) ? 1.0f : 0.75f;
                    float humanJitter = (r.nextFloat() - 0.5f) * 0.2f;
                    layer.steps[k].velocity = juce::jlimit(0.1f, 1.0f, baseVel + humanJitter);
                }
            }
        }
    }
    updateUIFromData();
    audioProcessor.notifyStateChanged();
    repaint();
}

void SeqContentView::openSavePresetDialog() {
    fileChooser = std::make_shared<juce::FileChooser>("Save Multi-Layer Preset", audioProcessor.getPresetFolder(), "*.xml");
    fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting, [this](const juce::FileChooser& fc) {
        auto file = fc.getResult();
        if (file != juce::File{}) {
            if (!file.hasFileExtension("xml")) file = file.getSiblingFile(file.getFileName() + ".xml");
            audioProcessor.savePreset(file.getFileNameWithoutExtension());
            presetListModel->refresh(audioProcessor.getPresetFolder());
        }
        });
}

void SeqContentView::mouseDown(const juce::MouseEvent& e) {
    stepDragActive = false;
    if (!seqRect.contains(e.getPosition())) return;
    auto& layer = audioProcessor.getSequencerData().layers[currentLayerIndex];
    const int numSteps = juce::jmax(1, layer.settings.numSteps);
    const int idx = juce::jlimit(0, numSteps - 1, (int)((float)(e.x - seqRect.getX()) / ((float)seqRect.getWidth() / (float)numSteps)));
    layer.steps[idx].active = !layer.steps[idx].active; audioProcessor.notifyStateChanged(); repaint();
}
void SeqContentView::mouseDrag(const juce::MouseEvent& e) {
    if (!seqRect.contains(e.getMouseDownPosition())) return;
    // A small movement while clicking is not a drag, otherwise the click would undo itself
    if (!stepDragActive && e.getDistanceFromDragStart() < 4) return;
    stepDragActive = true;
    auto& layer = audioProcessor.getSequencerData().layers[currentLayerIndex];
    const int numSteps = juce::jmax(1, layer.settings.numSteps);
    const int idx = (int)std::floor((float)(e.x - seqRect.getX()) / ((float)seqRect.getWidth() / (float)numSteps));
    if (idx >= 0 && idx < numSteps) {
        const float nY = 1.0f - (float)(e.y - seqRect.getY()) / (float)seqRect.getHeight();
        layer.steps[idx].noteOffset = juce::jlimit(-24, 24, juce::roundToInt(juce::jmap(nY, 0.0f, 1.0f, -24.0f, 24.0f)));
        layer.steps[idx].active = true;
        audioProcessor.notifyStateChanged();
        repaint();
    }
}
void SeqContentView::timerCallback() { if (audioProcessor.consumeStateLoadedFlag()) updateUIFromData(); bool c = chaosToggle.getToggleState(); juce::String s = c ? " (CHAOS)" : ""; genAllBtn.setButtonText("GEN ALL" + s); juce::String ln = (currentLayerIndex == 0 ? "A" : (currentLayerIndex == 1 ? "B" : "C")); genCurrBtn.setButtonText("GEN " + ln + s); repaint(); }