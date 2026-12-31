#include "PluginEditor.h"
#include "../../Assets/SonicCryptLogo.h"

//==============================================================================
// HgVoxPresetOverlay
//==============================================================================
HgVoxPresetOverlay::HgVoxPresetOverlay (HellgateVoxAudioProcessor& p, std::function<void()> onClosed)
    : processor (p), closeCb (std::move (onClosed))
{
    closeBtn.setColour (juce::TextButton::buttonColourId, HellgateVoxLookAndFeel::kCrimsonCore);
    closeBtn.onClick = [this]() { if (closeCb) closeCb(); };
    addAndMakeVisible (closeBtn);

    searchBox.setTextToShowWhenEmpty ("Search 150+ Aggrotech Vocal presets... (Click star to favorite)", HellgateVoxLookAndFeel::kCyberDim);
    searchBox.onTextChange = [this]() { rebuild(); };
    addAndMakeVisible (searchBox);

    favBtn.setClickingTogglesState (true);
    favBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff181013));
    favBtn.setColour (juce::TextButton::buttonOnColourId, HellgateVoxLookAndFeel::kCrimsonCore);
    favBtn.onClick = [this]() { favOnly = favBtn.getToggleState(); rebuild(); };
    addAndMakeVisible (favBtn);

    for (const auto& c : HellgateVox::getPresetCategories())
    {
        auto b = std::make_unique<juce::TextButton> (c);
        b->onClick = [this, c]() { selCat = c; rebuild(); };
        addAndMakeVisible (*b); catBtns.push_back (std::move (b));
    }

    listBox.setRowHeight (26);
    listBox.setColour (juce::ListBox::backgroundColourId, juce::Colour (0xff0b080a));
    addAndMakeVisible (listBox);

    saveNameBox.setTextToShowWhenEmpty ("New Vocal Preset Name", HellgateVoxLookAndFeel::kCyberDim);
    for (const auto& c : HellgateVox::getPresetCategories()) if (c != "All") saveCatBox.addItem (c, saveCatBox.getNumItems() + 1);
    saveCatBox.setSelectedId (1);
    saveBtn.setColour (juce::TextButton::buttonColourId, HellgateVoxLookAndFeel::kCrimsonCore);
    saveBtn.onClick = [this]()
    {
        auto nm = saveNameBox.getText().trim();
        if (nm.isEmpty()) // never replace an earlier unnamed preset
        {
            nm = "Aggro Vocal";
            for (int i = 2; HellgateVox::PresetManager::getPresetsDir().getChildFile (nm + ".hgvox").exists(); ++i)
                nm = "Aggro Vocal " + juce::String (i);
        }
        if (processor.saveUserPreset (nm, saveCatBox.getText())) refreshEntries();
    };
    addAndMakeVisible (saveNameBox); addAndMakeVisible (saveCatBox); addAndMakeVisible (saveBtn);
    refreshEntries();
}

void HgVoxPresetOverlay::refreshEntries() { all = processor.presetManager.scanAllPresets(); rebuild(); }

void HgVoxPresetOverlay::rebuild()
{
    filtered.clear();
    const auto q = searchBox.getText().trim().toLowerCase();
    for (const auto& e : all)
    {
        if (selCat != "All" && e.category != selCat) continue;
        if (favOnly && ! e.isFavorite) continue;
        if (q.isNotEmpty() && ! e.name.toLowerCase().contains (q) && ! e.category.toLowerCase().contains (q)) continue;
        filtered.push_back (e);
    }
    for (auto& b : catBtns) b->setColour (juce::TextButton::buttonColourId, b->getButtonText() == selCat ? HellgateVoxLookAndFeel::kCrimsonCore : juce::Colour (0xff160f12));
    listBox.updateContent();
    repaint();
}

void HgVoxPresetOverlay::Model::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool sel)
{
    if (row < 0 || row >= static_cast<int> (owner.filtered.size())) return;
    const auto& e = owner.filtered[static_cast<size_t> (row)];
    g.fillAll (sel ? HellgateVoxLookAndFeel::kDarkCrimson : (row % 2 == 0 ? juce::Colour (0xff110c0e) : juce::Colour (0xff171013)));

    juce::Path star; const float cx = 14.0f, cy = static_cast<float> (h) * 0.5f;
    for (int i = 0; i < 10; ++i)
    {
        const float a = -juce::MathConstants<float>::halfPi + static_cast<float> (i) * juce::MathConstants<float>::pi / 5.0f;
        const float r = (i % 2 == 0) ? 6.0f : 2.6f;
        if (i == 0) star.startNewSubPath (cx + std::cos (a) * r, cy + std::sin (a) * r); else star.lineTo (cx + std::cos (a) * r, cy + std::sin (a) * r);
    }
    star.closeSubPath();
    if (e.isFavorite) { g.setColour (HellgateVoxLookAndFeel::kCrimsonGlow); g.fillPath (star); }
    else              { g.setColour (HellgateVoxLookAndFeel::kCyberDim.withAlpha (0.55f)); g.strokePath (star, juce::PathStrokeType (1.0f)); }

    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    g.setColour (e.isFactory ? HellgateVoxLookAndFeel::kCyberWhite : HellgateVoxLookAndFeel::kCyberAmber);
    g.drawText (e.name, 30, 0, w / 2 - 30, h, juce::Justification::centredLeft, true);
    g.setColour (HellgateVoxLookAndFeel::kCrimsonGlow);
    g.setFont (juce::Font (juce::FontOptions (11.0f)));
    g.drawText (e.category, w / 2, 0, w / 2 - 12, h, juce::Justification::centredLeft, true);
}

void HgVoxPresetOverlay::Model::listBoxItemClicked (int row, const juce::MouseEvent& e)
{
    if (row < 0 || row >= static_cast<int> (owner.filtered.size())) return;
    const auto entry = owner.filtered[static_cast<size_t> (row)];
    if (! e.mods.isPopupMenu() && e.x < 28)
    {
        if (entry.isFactory) HellgateVox::PresetManager::toggleFactoryFavorite (entry.factoryIdx);
        else                 HellgateVox::PresetManager::toggleUserPresetFavorite (entry.file);
        owner.refreshEntries();
        return;
    }
    if (entry.isFactory) owner.processor.loadFactoryPreset (entry.factoryIdx);
    else                 owner.processor.loadUserPresetFile (entry.file);
    if (owner.closeCb) owner.closeCb();
}

void HgVoxPresetOverlay::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xe6060405));
    auto p = getLocalBounds().reduced (36, 28).toFloat();
    g.setColour (HellgateVoxLookAndFeel::kCarbonPanel); g.fillRoundedRectangle (p, 6.0f);
    g.setColour (HellgateVoxLookAndFeel::kCrimsonCore); g.drawRoundedRectangle (p, 6.0f, 1.5f);
    int nF = 0, nU = 0; for (const auto& e : all) if (e.isFactory) ++nF; else ++nU;
    g.setColour (HellgateVoxLookAndFeel::kCrimsonGlow);
    g.setFont (juce::Font (juce::FontOptions (15.0f, juce::Font::bold)));
    g.drawText ("HELLGATE VOX // PRESET MANAGER (" + juce::String (nF) + " FACTORY + " + juce::String (nU) + " .HGVOX USER) - CLICK STAR TO FAVORITE",
                static_cast<int> (p.getX() + 14), static_cast<int> (p.getY() + 10), 820, 24, juce::Justification::centredLeft);
}

void HgVoxPresetOverlay::resized()
{
    auto b = getLocalBounds().reduced (52, 42);
    auto top = b.removeFromTop (28); closeBtn.setBounds (top.removeFromRight (90));
    b.removeFromTop (8);
    auto sRow = b.removeFromTop (26); searchBox.setBounds (sRow.removeFromLeft (460)); sRow.removeFromLeft (8); favBtn.setBounds (sRow.removeFromLeft (95));
    b.removeFromTop (8);
    auto cRow = b.removeFromTop (24); const int cw = cRow.getWidth() / juce::jmax (1, static_cast<int> (catBtns.size()));
    for (auto& cb : catBtns) cb->setBounds (cRow.removeFromLeft (cw).reduced (2, 0));
    b.removeFromTop (8);
    auto sv = b.removeFromBottom (28); b.removeFromBottom (8);
    saveNameBox.setBounds (sv.removeFromLeft (300)); sv.removeFromLeft (6); saveCatBox.setBounds (sv.removeFromLeft (200)); sv.removeFromLeft (6); saveBtn.setBounds (sv.removeFromLeft (120));
    listBox.setBounds (b);
}

//==============================================================================
// HgVoxHelpOverlay
//==============================================================================
HgVoxHelpOverlay::HgVoxHelpOverlay (std::function<void()> onClosed) : closeCb (std::move (onClosed))
{
    closeBtn.setColour (juce::TextButton::buttonColourId, HellgateVoxLookAndFeel::kCrimsonCore);
    closeBtn.onClick = [this]() { if (closeCb) closeCb(); };
    addAndMakeVisible (closeBtn);

    helpText.setMultiLine (true); helpText.setReadOnly (true); helpText.setScrollbarsShown (true); helpText.setCaretVisible (false);
    helpText.setFont (juce::Font (juce::FontOptions (13.0f)));
    helpText.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff0c080a));
    helpText.setColour (juce::TextEditor::textColourId, HellgateVoxLookAndFeel::kCyberWhite);
    helpText.setText (
        "HELLGATE VOX // AGGROTECH & HELLECTRO VOCAL FX + 16-BAND VOCODER - QUICK REFERENCE\n"
        "=====================================================================================\n\n"
        "TIP FOR AUTHENTIC AGGROTECH & HELLECTRO VOCALS:\n"
        "Whisper or speak aggressively close to the mic! HELLGATE VOX crushes even quiet whispers\n"
        "into a razor-sharp, demonic industrial scream without hurting your voice.\n\n"
        "1. PRE-STAGE (WHISPER-TO-SCREAM FOUNDATION)\n"
        "   - INPUT dB, NOISE GATE, HPF (cuts mud below 100Hz), PRESENCE BITE (2.2kHz harsh boost)\n"
        "     and SMASH COMP (locks vocal loudness at the top of a heavy club mix).\n\n"
        "2. 16-BAND CYBER VOCODER & HARSH RING MOD\n"
        "   - VOCODER MIX: Blends in a 16-band channel vocoder driven by an internal Hypersaw,\n"
        "     Cyber Pulse or Noise+Saw carrier. Set CARRIER MIDI manually OR route MIDI notes\n"
        "     into HELLGATE VOX to play vocoder melodies (one note at a time)!\n"
        "   - RING MOD: Metallic robotic frequency modulation (great for cyber/radio screams).\n\n"
        "3. DEMON PITCH-SHIFTER & STEREO DOUBLER\n"
        "   - DEMON PITCH (-12 to +12 ST) + LAYER %: Adds a deep sub-octave demon voice underneath.\n"
        "   - STEREO DOUBLER: Micro-detuned wide stereo spread for huge club vocals.\n\n"
        "4. CASCADED AGGRO DISTORTION\n"
        "   - TUBE DRIVE -> HARSH STAGE (Hard Clip / Wavefolder / Rectifier) -> BITCRUSH/SRR -> POST TONE.\n\n"
        "5. SPACE & OUTPUT\n"
        "   - Metallic Slapback Stereo Delay, Dark Filtered Industrial Hall, Dry/Wet & Brickwall Limiter.\n"
        "   - Right-click any knob for MIDI Learn; double-click to reset. Click STAR in Presets to favorite.\n"
    );
    addAndMakeVisible (helpText);
}

void HgVoxHelpOverlay::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xe6060405));
    auto p = getLocalBounds().reduced (56, 40).toFloat();
    g.setColour (HellgateVoxLookAndFeel::kCarbonPanel); g.fillRoundedRectangle (p, 6.0f);
    g.setColour (HellgateVoxLookAndFeel::kCrimsonCore); g.drawRoundedRectangle (p, 6.0f, 1.5f);
    g.setColour (HellgateVoxLookAndFeel::kCrimsonGlow); g.setFont (juce::Font (juce::FontOptions (15.5f, juce::Font::bold)));
    g.drawText ("H E L L G A T E   V O X // HELP & QUICK REFERENCE", static_cast<int> (p.getX() + 16), static_cast<int> (p.getY() + 12), 620, 24, juce::Justification::centredLeft);
}

void HgVoxHelpOverlay::resized()
{
    auto b = getLocalBounds().reduced (72, 54);
    auto top = b.removeFromTop (28); closeBtn.setBounds (top.removeFromRight (90));
    b.removeFromTop (10); helpText.setBounds (b);
}

//==============================================================================
// HellgateVoxContentView
//==============================================================================
HellgateVoxContentView::HellgateVoxContentView (HellgateVoxAudioProcessor& p, std::function<void (float)> onZoom)
    : processor (p), zoomCb (std::move (onZoom))
{
    addAndMakeVisible (brand);
    setLookAndFeel (&lnf);

    auto sBtn = [this] (juce::TextButton& b, juce::Colour c, std::function<void()> fn) { b.setColour (juce::TextButton::buttonColourId, c); b.onClick = std::move (fn); addAndMakeVisible (b); };
    sBtn (prevBtn, juce::Colour (0xff1a1014), [this]() { processor.stepPreset (-1); refreshHeader(); });
    sBtn (nextBtn, juce::Colour (0xff1a1014), [this]() { processor.stepPreset ( 1); refreshHeader(); });
    sBtn (presetBtn, juce::Colour (0xff120b0e), [this]() { presetOverlay->refreshEntries(); presetOverlay->setVisible (true); presetOverlay->toFront (true); });
    sBtn (rndBtn, LNF::kCrimsonCore, [this]() { processor.rndVox(); refreshHeader(); });
    sBtn (mutBtn, LNF::kDarkCrimson, [this]() { processor.mutatePatch(); });
    sBtn (undoBtn, juce::Colour (0xff1a1215), [this]() { if (processor.undoLastChange()) refreshHeader(); });
    sBtn (abBtn, juce::Colour (0xff1a1014), [this]() { processor.toggleABSlot(); abBtn.setButtonText (processor.isSlotBActive() ? "A/B: B" : "A/B: A"); });
    sBtn (abCopyBtn, juce::Colour (0xff1a1014), [this]() { processor.copyToOtherABSlot(); });
    sBtn (helpBtn, LNF::kDarkCrimson, [this]() { helpOverlay->setVisible (! helpOverlay->isVisible()); if (helpOverlay->isVisible()) helpOverlay->toFront (true); });
    helpBtn.setColour (juce::TextButton::textColourOffId, LNF::kCrimsonGlow);

    for (int z : { 75, 90, 100, 125, 150, 175, 200 }) zoomBox.addItem (juce::String (z) + "%", z);
    zoomBox.setSelectedId (100, juce::dontSendNotification);
    zoomBox.onChange = [this]() { if (zoomCb && zoomBox.getSelectedId() > 0) zoomCb (static_cast<float> (zoomBox.getSelectedId()) * 0.01f); };
    addAndMakeVisible (zoomBox);

    // Stage 1: Pre-Stage
    setupKnob (inDbK,  "inputDb",    "INPUT dB", LNF::kCrimsonGlow);
    setupKnob (gateK,  "gateThresh", "GATE dB",  LNF::kCyberDim);
    setupKnob (hpfK,   "hpfHz",      "HPF Hz",   LNF::kCyberWhite);
    setupKnob (biteK,  "biteDb",     "2.2k BITE", LNF::kCyberAmber);
    setupKnob (smashK, "smashComp",  "SMASH %",  LNF::kCrimsonCore);

    // Stage 2: 16-Band Vocoder & RingMod
    setupCombo (vocCarCmb, "vocCarrier", "CARRIER", { "Hypersaw", "Cyber Pulse", "Noise + Saw" });
    setupKnob  (vocMixK,   "vocoderMix", "VOCODER %", LNF::kCrimsonGlow);
    setupKnob  (vocPitchK, "vocPitch",   "CARR MIDI", LNF::kCyberAmber);
    setupKnob  (ringHzK,   "ringModHz",  "RING Hz",   LNF::kCyberWhite);
    setupKnob  (ringMixK,  "ringModMix", "RING MIX",  LNF::kCrimsonCore);

    // Stage 3: Demon Pitch & Stereo Doubler
    setupKnob (pitchSemiK, "pitchSemi",  "PITCH ST", LNF::kCrimsonGlow);
    setupKnob (pitchMixK,  "pitchMix",   "DEMON %",  LNF::kCrimsonCore);
    setupKnob (doublerK,   "doublerMix", "DOUBLER %", LNF::kCyberAmber);

    // Stage 4: Cascaded Aggro Distortion
    setupCombo (harshModeCmb, "harshMode", "HARSH STAGE", { "Hard Clip", "Wavefolder", "Rectifier" });
    setupKnob  (tubeDrvK,     "tubeDrive",   "TUBE dB",   LNF::kCyberAmber);
    setupKnob  (harshAmtK,    "harshAmt",    "CRUNCH %",  LNF::kCrimsonGlow);
    setupKnob  (bitcrushK,    "bitcrushAmt", "BITCRUSH",  LNF::kCrimsonCore);
    setupKnob  (postToneK,    "postToneHz",  "POST TONE", LNF::kCyberWhite);

    // Stage 5: Space & Output
    setupKnob (slapMsK,  "slapMs",  "SLAP ms",  LNF::kCyberWhite);
    setupKnob (slapFbK,  "slapFb",  "SLAP FB",  LNF::kCrimsonGlow);
    setupKnob (slapMixK, "slapMix", "SLAP MIX", LNF::kCrimsonCore);
    setupKnob (revSizeK, "revSize", "HALL SZ",  LNF::kCyberAmber);
    setupKnob (revMixK,  "revMix",  "HALL MIX", LNF::kCrimsonCore);
    setupKnob (dryWetK,  "dryWet",  "DRY/WET",  LNF::kCyberWhite);
    setupKnob (outDbK,   "outDb",   "OUT dB",   LNF::kCrimsonGlow);

    presetOverlay = std::make_unique<HgVoxPresetOverlay> (processor, [this]() { presetOverlay->setVisible (false); refreshHeader(); });
    addChildComponent (*presetOverlay);
    helpOverlay = std::make_unique<HgVoxHelpOverlay> ([this]() { helpOverlay->setVisible (false); });
    addChildComponent (*helpOverlay);

    buildCyberTex();
    applyTooltips();
    refreshHeader();
}

void HellgateVoxContentView::buildCyberTex()
{
    carbonTex = juce::Image (juce::Image::RGB, 64, 64, true);
    juce::Graphics g (carbonTex);
    g.fillAll (juce::Colour (0xff070507));
    for (int y = 0; y < 64; y += 8)
        for (int x = 0; x < 64; x += 8)
        {
            g.setColour (((x + y) / 8) % 2 == 0 ? juce::Colour (0xff0d090b) : juce::Colour (0xff090608));
            g.fillRect (x, y, 7, 7);
        }
    g.setColour (juce::Colour (0x14c81428));
    g.drawLine (0.0f, 32.0f, 64.0f, 32.0f, 0.8f); g.drawLine (32.0f, 0.0f, 32.0f, 64.0f, 0.8f);
}

void HellgateVoxContentView::applyTooltips()
{
    presetBtn.setTooltip ("Open Vocal Preset Manager (150 Factory Presets + 1-Click Favorites & .hgvox User Presets)");
    rndBtn.setTooltip ("Randomize an Aggrotech Vocal FX / Vocoder preset");
    mutBtn.setTooltip ("Subtly mutate current vocal chain (+/-14%)");
    undoBtn.setTooltip ("Undo last change");
    helpBtn.setTooltip ("Open HELLGATE VOX Help & Aggrotech Vocal Tips");
    auto tk = [] (LKnob& k, const juce::String& t) { if (k.slider != nullptr) k.slider->setTooltip (t + "  (Double-click: Reset | Right-click: MIDI Learn)"); };
    tk (inDbK, "Input preamp gain (-12 to +24 dB) to drive whispers into saturation");
    tk (gateK, "Noise gate threshold to silence room hiss between vocal lines");
    tk (hpfK, "High-pass filter to remove low-end mud below 80-150 Hz");
    tk (biteK, "2.2 kHz harsh presence boost so vocals cut through heavy synths");
    tk (smashK, "Heavy aggrotech vocal compressor with auto makeup gain");
    vocCarCmb.box.setTooltip ("Internal 16-band Vocoder carrier waveform");
    tk (vocMixK, "16-Band Cyber Vocoder mix (route MIDI notes to play melodies!)");
    tk (vocPitchK, "Internal Vocoder carrier pitch (MIDI note number)");
    tk (ringHzK, "Ring Modulator carrier frequency in Hz");
    tk (ringMixK, "Harsh metallic Ring Modulator blend");
    tk (pitchSemiK, "Demon Pitch-Shifter interval (-12 to +12 semitones)");
    tk (pitchMixK, "Blend of the pitch-shifted demon sub-layer");
    tk (doublerK, "Micro-detuned chaotic stereo vocal doubler");
    harshModeCmb.box.setTooltip ("Second distortion stage mode (Hard Clip, Wavefolder, Rectifier)");
    tk (tubeDrvK, "First-stage tube overdrive saturation in dB");
    tk (harshAmtK, "Second-stage harsh digital crunch / wavefold amount");
    tk (bitcrushK, "Bitcrusher & sample-rate reducer for cyber artifacts");
    tk (postToneK, "Post-distortion low-pass tone filter");
    tk (slapMsK, "Metallic slapback stereo delay time in ms");
    tk (slapFbK, "Slapback delay feedback");
    tk (slapMixK, "Slapback delay mix");
    tk (revSizeK, "Dark filtered industrial hall size");
    tk (revMixK, "Dark hall reverb mix");
    tk (dryWetK, "Global parallel Dry/Wet blend");
    tk (outDbK, "Output limiter gain in dB");
}

void HellgateVoxContentView::setupKnob (LKnob& k, const juce::String& pid, const juce::String& lbl, juce::Colour acc)
{
    k.slider = std::make_unique<HgVoxMidiSlider> (processor, pid);
    k.slider->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 54, 15);
    k.slider->setColour (juce::Slider::rotarySliderFillColourId, acc);
    addAndMakeVisible (*k.slider);
    k.label.setText (lbl, juce::dontSendNotification); k.label.setJustificationType (juce::Justification::centred);
    k.label.setColour (juce::Label::textColourId, LNF::kCyberDim); k.label.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
    addAndMakeVisible (k.label);
    k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, pid, *k.slider);
}

void HellgateVoxContentView::setupCombo (LCombo& c, const juce::String& pid, const juce::String& lbl, const juce::StringArray& items)
{
    c.box.addItemList (items, 1); addAndMakeVisible (c.box);
    c.label.setText (lbl, juce::dontSendNotification); c.label.setJustificationType (juce::Justification::centredLeft);
    c.label.setColour (juce::Label::textColourId, LNF::kCyberDim); c.label.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
    addAndMakeVisible (c.label);
    c.att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, pid, c.box);
}

void HellgateVoxContentView::refreshHeader()
{
    presetBtn.setButtonText ("PRESETS // " + processor.getCurrentPresetName() + " [" + processor.getCurrentPresetCategory() + "]");
    undoBtn.setEnabled (processor.canUndo());
    abBtn.setButtonText (processor.isSlotBActive() ? "A/B: B" : "A/B: A");
}

void HellgateVoxContentView::updateZoomBox (float s)
{
    const int pct = juce::roundToInt (s * 100.0f);
    if (zoomBox.indexOfItemId (pct) >= 0) zoomBox.setSelectedId (pct, juce::dontSendNotification);
    else                                  zoomBox.setText (juce::String (pct) + "%", juce::dontSendNotification);
}
void HellgateVoxContentView::tickUI() { refreshHeader(); repaint (scopeRect); repaint (meterRect); }

void HellgateVoxContentView::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    if (carbonTex.isValid()) { g.setTiledImageFill (carbonTex, 0, 0, 1.0f); g.fillRect (b); }
    else g.fillAll (LNF::kObsidianBg);
    g.setColour (LNF::kDarkCrimson); g.drawRect (b.reduced (2.0f), 1.8f);

    // Header
    auto hr = headerRect.toFloat();
    g.setColour (LNF::kCarbonPanel); g.fillRoundedRectangle (hr, 4.0f);
    g.setColour (LNF::kCrimsonCore); g.drawRoundedRectangle (hr.reduced (0.5f), 4.0f, 1.3f);

    // Scope & GR/Peak Meter
    g.setColour (juce::Colour (0xff090608)); g.fillRoundedRectangle (scopeRect.toFloat(), 3.0f);
    g.setColour (LNF::kCrimsonCore.withAlpha (0.55f)); g.drawRoundedRectangle (scopeRect.toFloat(), 3.0f, 1.0f);
    std::array<float, HellgateVoxAudioProcessor::kScopeSize> sc {}; processor.copyScope (sc);
    juce::Path wv; const float sx = static_cast<float> (scopeRect.getX() + 4), sy = static_cast<float> (scopeRect.getCentreY());
    const float sw = static_cast<float> (scopeRect.getWidth() - 8), sh = static_cast<float> (scopeRect.getHeight() * 0.42f);
    for (int i = 0; i < HellgateVoxAudioProcessor::kScopeSize; ++i)
    {
        const float px = sx + (static_cast<float> (i) / static_cast<float> (HellgateVoxAudioProcessor::kScopeSize - 1)) * sw;
        const float py = sy - juce::jlimit (-1.0f, 1.0f, sc[static_cast<size_t> (i)]) * sh;
        if (i == 0) wv.startNewSubPath (px, py); else wv.lineTo (px, py);
    }
    g.setColour (LNF::kCrimsonGlow); g.strokePath (wv, juce::PathStrokeType (1.5f));

    g.setColour (juce::Colour (0xff090608)); g.fillRoundedRectangle (meterRect.toFloat(), 3.0f);
    g.setColour (LNF::kSteelBorder); g.drawRoundedRectangle (meterRect.toFloat(), 3.0f, 1.0f);
    g.setColour (LNF::kCrimsonGlow);
    g.fillRect (static_cast<float> (meterRect.getX() + 4), static_cast<float> (meterRect.getY() + 6), (meterRect.getWidth() - 8) * juce::jlimit (0.0f, 1.0f, processor.getOutputPeakL()), 5.0f);
    g.setColour (LNF::kCyberAmber);
    g.fillRect (static_cast<float> (meterRect.getX() + 4), static_cast<float> (meterRect.getY() + 14), (meterRect.getWidth() - 8) * juce::jlimit (0.0f, 1.0f, processor.getGainReduction()), 5.0f);
    g.setColour (LNF::kCyberDim); g.setFont (juce::Font (juce::FontOptions (8.5f, juce::Font::bold)));
    g.drawText ("OUT / GR", meterRect.withTrimmedTop (20), juce::Justification::centred);

    static const char* kTitles[5] = {
        "1 // PRE-STAGE: GATE, HPF, 2.2k BITE & SMASH COMP",
        "2 // 16-BAND CYBER VOCODER & HARSH RING MOD",
        "3 // DEMON PITCH-SHIFTER & STEREO DOUBLER",
        "4 // CASCADED AGGRO DISTORTION & BITCRUSHER",
        "5 // METALLIC SLAPBACK, DARK HALL & OUTPUT"
    };
    static const juce::Colour kAcc[5] = { LNF::kCyberAmber, LNF::kCrimsonGlow, LNF::kCrimsonCore, LNF::kCrimsonGlow, LNF::kCyberWhite };

    for (int i = 0; i < 5; ++i)
    {
        auto rf = cards[static_cast<size_t> (i)].toFloat();
        g.setColour (juce::Colour (0xe8130d10)); g.fillRoundedRectangle (rf, 4.0f);
        g.setColour (LNF::kSteelBorder); g.drawRoundedRectangle (rf.reduced (0.5f), 4.0f, 1.1f);
        g.setColour (kAcc[i]); g.fillRect (rf.getX() + 9.0f, rf.getY() + 8.0f, 4.0f, 10.0f);
        g.setColour (LNF::kCyberWhite); g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
        g.drawText (kTitles[i], cards[static_cast<size_t> (i)].getX() + 18, cards[static_cast<size_t> (i)].getY() + 4, cards[static_cast<size_t> (i)].getWidth() - 24, 18, juce::Justification::centredLeft);
        g.setColour (kAcc[i].withAlpha (0.30f)); g.drawLine (rf.getX() + 8.0f, rf.getY() + 23.0f, rf.getRight() - 8.0f, rf.getY() + 23.0f, 1.0f);
    }
}

void HellgateVoxContentView::resized()
{
    auto b = getLocalBounds().reduced (10);
    headerRect = b.removeFromTop (52); b.removeFromTop (8);
    brand.setBounds (headerRect.getX() + 10, headerRect.getY() + 4, 240, 44);
    auto hr = headerRect.reduced (10, 9);
    hr.removeFromLeft (255);
    zoomBox.setBounds (hr.removeFromRight (78)); hr.removeFromRight (4);
    helpBtn.setBounds (hr.removeFromRight (28)); hr.removeFromRight (6);
    meterRect = hr.removeFromRight (68).expanded (0, 2); hr.removeFromRight (6);
    scopeRect = hr.removeFromRight (110).expanded (0, 2); hr.removeFromRight (8);
    abCopyBtn.setBounds (hr.removeFromRight (48)); hr.removeFromRight (4);
    abBtn.setBounds (hr.removeFromRight (58)); hr.removeFromRight (8);
    undoBtn.setBounds (hr.removeFromRight (52)); hr.removeFromRight (4);
    mutBtn.setBounds (hr.removeFromRight (64)); hr.removeFromRight (4);
    rndBtn.setBounds (hr.removeFromRight (74)); hr.removeFromRight (8);
    nextBtn.setBounds (hr.removeFromRight (24)); hr.removeFromRight (3);
    prevBtn.setBounds (hr.removeFromLeft (24)); hr.removeFromLeft (3);
    presetBtn.setBounds (hr);

    // 2 Rows of Cards: Top Row (Cards 0, 1, 2), Bottom Row (Cards 3, 4)
    auto topRow = b.removeFromTop (b.getHeight() / 2 - 4); b.removeFromTop (8);
    auto botRow = b;

    const int wTop = (topRow.getWidth() - 16) / 3;
    cards[0] = topRow.removeFromLeft (wTop); topRow.removeFromLeft (8);
    cards[1] = topRow.removeFromLeft (wTop); topRow.removeFromLeft (8);
    cards[2] = topRow;

    const int wBot = (botRow.getWidth() - 8) / 2;
    cards[3] = botRow.removeFromLeft (wBot); botRow.removeFromLeft (8);
    cards[4] = botRow;

    // Card 0: Pre-Stage (5 knobs)
    {
        auto c = cards[0].reduced (10, 8); c.removeFromTop (28);
        auto r1 = c.removeFromTop (115); const int k3 = r1.getWidth() / 3;
        inDbK.setBounds (r1.removeFromLeft (k3).reduced (4)); gateK.setBounds (r1.removeFromLeft (k3).reduced (4)); hpfK.setBounds (r1.reduced (4));
        auto r2 = c.removeFromTop (115); biteK.setBounds (r2.removeFromLeft (r2.getWidth() / 2).reduced (26, 4)); smashK.setBounds (r2.reduced (26, 4));
    }
    // Card 1: 16-Band Vocoder & RingMod
    {
        auto c = cards[1].reduced (10, 8); c.removeFromTop (28);
        vocCarCmb.setBounds (c.removeFromTop (38)); c.removeFromTop (6);
        auto r1 = c.removeFromTop (95); vocMixK.setBounds (r1.removeFromLeft (r1.getWidth() / 2).reduced (16, 2)); vocPitchK.setBounds (r1.reduced (16, 2));
        auto r2 = c.removeFromTop (95); ringHzK.setBounds (r2.removeFromLeft (r2.getWidth() / 2).reduced (16, 2)); ringMixK.setBounds (r2.reduced (16, 2));
    }
    // Card 2: Demon Pitch & Doubler
    {
        auto c = cards[2].reduced (10, 8); c.removeFromTop (36);
        auto r1 = c.removeFromTop (120); pitchSemiK.setBounds (r1.removeFromLeft (r1.getWidth() / 2).reduced (16, 4)); pitchMixK.setBounds (r1.reduced (16, 4));
        c.removeFromTop (8); doublerK.setBounds (c.removeFromTop (115).reduced (90, 4));
    }
    // Card 3: Cascaded Distortion
    {
        auto c = cards[3].reduced (10, 8); c.removeFromTop (28);
        harshModeCmb.setBounds (c.removeFromTop (40).withTrimmedRight (220)); c.removeFromTop (14);
        auto r1 = c.removeFromTop (150); const int k4 = r1.getWidth() / 4;
        tubeDrvK.setBounds (r1.removeFromLeft (k4).reduced (8, 4)); harshAmtK.setBounds (r1.removeFromLeft (k4).reduced (8, 4));
        bitcrushK.setBounds (r1.removeFromLeft (k4).reduced (8, 4)); postToneK.setBounds (r1.reduced (8, 4));
    }
    // Card 4: Space & Output
    {
        auto c = cards[4].reduced (10, 8); c.removeFromTop (28);
        auto r1 = c.removeFromTop (115); const int k4 = r1.getWidth() / 4;
        slapMsK.setBounds (r1.removeFromLeft (k4).reduced (6, 2)); slapFbK.setBounds (r1.removeFromLeft (k4).reduced (6, 2));
        slapMixK.setBounds (r1.removeFromLeft (k4).reduced (6, 2)); revSizeK.setBounds (r1.reduced (6, 2));
        auto r2 = c.removeFromTop (115); const int k3 = r2.getWidth() / 3;
        revMixK.setBounds (r2.removeFromLeft (k3).reduced (24, 2)); dryWetK.setBounds (r2.removeFromLeft (k3).reduced (24, 2)); outDbK.setBounds (r2.reduced (24, 2));
    }

    if (presetOverlay != nullptr) presetOverlay->setBounds (getLocalBounds());
    if (helpOverlay   != nullptr) helpOverlay->setBounds   (getLocalBounds());
}

HellgateVoxAudioProcessorEditor::HellgateVoxAudioProcessorEditor (HellgateVoxAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p), content (p, [this] (float s) { applyZoomScale (s); })
{
    const int lastWidth = p.apvts.state.getProperty ("uiWidth", HellgateVoxContentView::kBaseW); // read first: resizing below stores the size
    addAndMakeVisible (content);
    content.setBounds (0, 0, HellgateVoxContentView::kBaseW, HellgateVoxContentView::kBaseH);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio (static_cast<double> (HellgateVoxContentView::kBaseW) / static_cast<double> (HellgateVoxContentView::kBaseH));
    setResizeLimits (860, 458, 2480, 1320);
    setSize (lastWidth, juce::roundToInt (static_cast<double> (lastWidth) * HellgateVoxContentView::kBaseH / HellgateVoxContentView::kBaseW));
    sendLookAndFeelChange(); // value boxes pick up the suite colours
    startTimerHz (30);
}

void HellgateVoxAudioProcessorEditor::applyZoomScale (float scale)
{
    const float s = juce::jlimit (0.75f, 2.0f, scale);
    setSize (juce::roundToInt (HellgateVoxContentView::kBaseW * s), juce::roundToInt (HellgateVoxContentView::kBaseH * s));
}

HellgateVoxAudioProcessorEditor::~HellgateVoxAudioProcessorEditor()
{
    static_cast<HellgateVoxAudioProcessor&> (processor).apvts.state.setProperty ("uiWidth", getWidth(), nullptr); // loading a preset may have replaced it
}

void HellgateVoxAudioProcessorEditor::resized()
{
    if (getWidth() > 100)
        static_cast<HellgateVoxAudioProcessor&> (processor).apvts.state.setProperty ("uiWidth", getWidth(), nullptr);

    const float sc = juce::jmin (static_cast<float> (getWidth()) / static_cast<float> (HellgateVoxContentView::kBaseW),
                                 static_cast<float> (getHeight()) / static_cast<float> (HellgateVoxContentView::kBaseH));
    content.setTransform (juce::AffineTransform::scale (sc));
    content.updateZoomBox (sc);
}
