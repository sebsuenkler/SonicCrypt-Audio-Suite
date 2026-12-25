#include "PluginEditor.h"
#include "../../Assets/SonicCryptLogo.h"
#include "SonicCryptTutorialOverlay.h"

//==============================================================================
// CrossoverSpectrumDisplay
//==============================================================================
CrossoverSpectrumDisplay::CrossoverSpectrumDisplay (OverpressureAudioProcessor& p) : processor (p)
{
    smoothedMag.fill (-90.0f);
}

float CrossoverSpectrumDisplay::freqToX (float hz, float w) const noexcept
{
    const float clamped = juce::jlimit (20.0f, 20000.0f, hz);
    const float norm = std::log (clamped / 20.0f) / std::log (1000.0f);
    return norm * w;
}

float CrossoverSpectrumDisplay::xToFreq (float x, float w) const noexcept
{
    const float norm = juce::jlimit (0.0f, 1.0f, x / std::max (1.0f, w));
    return 20.0f * std::pow (1000.0f, norm);
}

void CrossoverSpectrumDisplay::updateSpectrum()
{
    processor.copyFftSamples (timeBuf);
    fftData.fill (0.0f);
    for (int i = 0; i < OverpressureAudioProcessor::kFftSize; ++i)
        fftData[static_cast<size_t> (i)] = timeBuf[static_cast<size_t> (i)];
    window.multiplyWithWindowingTable (fftData.data(), OverpressureAudioProcessor::kFftSize);
    fft.performFrequencyOnlyForwardTransform (fftData.data());

    const float scale = 1.0f / static_cast<float> (OverpressureAudioProcessor::kFftSize / 2);
    for (int i = 1; i < OverpressureAudioProcessor::kFftSize / 2; ++i)
    {
        const float mag = fftData[static_cast<size_t> (i)] * scale;
        const float db  = juce::Decibels::gainToDecibels (std::max (1.0e-5f, mag));
        smoothedMag[static_cast<size_t> (i)] = smoothedMag[static_cast<size_t> (i)] * 0.72f + db * 0.28f;
    }
    repaint();
}

void CrossoverSpectrumDisplay::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const float w = bounds.getWidth();
    const float h = bounds.getHeight();

    g.setColour (juce::Colour (0xff0b080a));
    g.fillRoundedRectangle (bounds, 6.0f);

    const float x1Hz = processor.apvts.getRawParameterValue ("xover1")->load();
    const float x2Hz = processor.apvts.getRawParameterValue ("xover2")->load();
    const float x3Hz = processor.apvts.getRawParameterValue ("xover3")->load();

    const float px1 = freqToX (x1Hz, w);
    const float px2 = freqToX (x2Hz, w);
    const float px3 = freqToX (x3Hz, w);

    // Subtle colored band background tints
    const float edges[5] = { 0.0f, px1, px2, px3, w };
    for (int b = 0; b < 4; ++b)
    {
        const auto col = OverpressureLookAndFeel::bandColour (b);
        const float pk = juce::jlimit (0.0f, 1.0f, processor.getBandPeak (b));
        g.setColour (col.withAlpha (0.055f + pk * 0.08f));
        g.fillRect (edges[b], 0.0f, std::max (0.0f, edges[b + 1] - edges[b]), h);
    }

    // Frequency grid lines
    g.setColour (juce::Colour (0xff23141a));
    static constexpr float kGridHz[] = { 50.f, 100.f, 250.f, 500.f, 1000.f, 2500.f, 5000.f, 10000.f };
    for (float hz : kGridHz)
    {
        const float gx = freqToX (hz, w);
        g.drawVerticalLine (static_cast<int> (gx), 0.0f, h);
    }

    // FFT Spectrum Curve
    juce::Path specPath;
    specPath.startNewSubPath (0.0f, h);
    const double sr = std::max (22050.0, processor.getSampleRate());
    const float binHz = static_cast<float> (sr / static_cast<double> (OverpressureAudioProcessor::kFftSize));
    for (int i = 1; i < OverpressureAudioProcessor::kFftSize / 2; ++i)
    {
        const float hz = static_cast<float> (i) * binHz;
        if (hz < 20.0f || hz > 20000.0f) continue;
        const float sx = freqToX (hz, w);
        const float normY = juce::jlimit (0.0f, 1.0f, (smoothedMag[static_cast<size_t> (i)] + 78.0f) / 78.0f);
        specPath.lineTo (sx, h - normY * (h - 14.0f));
    }
    specPath.lineTo (w, h);
    specPath.closeSubPath();

    juce::ColourGradient grad (OverpressureLookAndFeel::kCrimsonGlow.withAlpha (0.35f), 0.0f, 0.0f,
                               OverpressureLookAndFeel::kCrimsonCore.withAlpha (0.04f), 0.0f, h, false);
    g.setGradientFill (grad);
    g.fillPath (specPath);
    g.setColour (OverpressureLookAndFeel::kCyberWhite.withAlpha (0.72f));
    g.strokePath (specPath, juce::PathStrokeType (1.4f));

    // Draggable Crossover Handles
    const float xPos[3] = { px1, px2, px3 };
    const float xHz[3]  = { x1Hz, x2Hz, x3Hz };
    g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
    for (int i = 0; i < 3; ++i)
    {
        const bool dragging = (dragIdx == i);
        g.setColour (dragging ? juce::Colours::white : OverpressureLookAndFeel::kCyberAmber);
        g.drawVerticalLine (static_cast<int> (xPos[i]), 0.0f, h);
        g.fillRoundedRectangle (xPos[i] - 4.0f, h * 0.5f - 10.0f, 8.0f, 20.0f, 3.0f);

        const auto lbl = xHz[i] >= 1000.0f ? (juce::String (xHz[i] / 1000.0f, 1) + "k")
                                           : (juce::String (static_cast<int> (std::lround (xHz[i]))) + "Hz");
        g.setColour (juce::Colour (0xd00a0709));
        g.fillRoundedRectangle (xPos[i] - 24.0f, 4.0f, 48.0f, 16.0f, 3.0f);
        g.setColour (OverpressureLookAndFeel::kCyberWhite);
        g.drawText (lbl, static_cast<int> (xPos[i] - 24.0f), 4, 48, 16, juce::Justification::centred);
    }

    // Band Labels along bottom
    for (int b = 0; b < 4; ++b)
    {
        const float cx = 0.5f * (edges[b] + edges[b + 1]);
        g.setColour (OverpressureLookAndFeel::bandColour (b).withAlpha (0.90f));
        g.drawText (Overpressure::getBandName (b), static_cast<int> (cx - 42.0f), static_cast<int> (h - 18.0f), 84, 16, juce::Justification::centred);
    }

    g.setColour (OverpressureLookAndFeel::kSteelBorder);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.2f);
}

void CrossoverSpectrumDisplay::mouseDown (const juce::MouseEvent& e)
{
    const float w = static_cast<float> (getWidth());
    const float xPos[3] = {
        freqToX (processor.apvts.getRawParameterValue ("xover1")->load(), w),
        freqToX (processor.apvts.getRawParameterValue ("xover2")->load(), w),
        freqToX (processor.apvts.getRawParameterValue ("xover3")->load(), w)
    };
    dragIdx = -1;
    float bestDist = 18.0f;
    for (int i = 0; i < 3; ++i)
    {
        const float d = std::abs (e.position.x - xPos[i]);
        if (d < bestDist) { bestDist = d; dragIdx = i; }
    }
    if (dragIdx >= 0)
        if (auto* p = processor.apvts.getParameter ("xover" + juce::String (dragIdx + 1)))
            p->beginChangeGesture();
}

void CrossoverSpectrumDisplay::mouseUp (const juce::MouseEvent&)
{
    if (dragIdx >= 0)
        if (auto* p = processor.apvts.getParameter ("xover" + juce::String (dragIdx + 1)))
            p->endChangeGesture();
    dragIdx = -1;
}

void CrossoverSpectrumDisplay::mouseDrag (const juce::MouseEvent& e)
{
    if (dragIdx < 0 || dragIdx > 2) return;
    const float hz = xToFreq (e.position.x, static_cast<float> (getWidth()));
    const auto pid = "xover" + juce::String (dragIdx + 1);
    if (auto* p = processor.apvts.getParameter (pid))
        p->setValueNotifyingHost (p->convertTo0to1 (hz));
    repaint();
}

//==============================================================================
// OvpPresetOverlay
//==============================================================================
OvpPresetOverlay::OvpPresetOverlay (OverpressureAudioProcessor& p, std::function<void()> onClosed)
    : processor (p), closeCb (std::move (onClosed))
{
    closeBtn.setColour (juce::TextButton::buttonColourId, OverpressureLookAndFeel::kCrimsonCore);
    closeBtn.onClick = [this]() { if (closeCb) closeCb(); };
    addAndMakeVisible (closeBtn);

    searchBox.setTextToShowWhenEmpty ("Search Overpressure presets... (Click star to favorite)", OverpressureLookAndFeel::kCyberDim);
    searchBox.onTextChange = [this]() { rebuild(); };
    addAndMakeVisible (searchBox);

    favBtn.setClickingTogglesState (true);
    favBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff181013));
    favBtn.setColour (juce::TextButton::buttonOnColourId, OverpressureLookAndFeel::kCrimsonCore);
    favBtn.onClick = [this]() { favOnly = favBtn.getToggleState(); rebuild(); };
    addAndMakeVisible (favBtn);

    for (const auto& c : Overpressure::getPresetCategories())
    {
        auto b = std::make_unique<juce::TextButton> (c);
        b->onClick = [this, c]() { selCat = c; rebuild(); };
        addAndMakeVisible (*b);
        catBtns.push_back (std::move (b));
    }

    listBox.setRowHeight (26);
    listBox.setColour (juce::ListBox::backgroundColourId, juce::Colour (0xff0b080a));
    addAndMakeVisible (listBox);

    saveNameBox.setTextToShowWhenEmpty ("New Preset Name", OverpressureLookAndFeel::kCyberDim);
    saveBtn.setColour (juce::TextButton::buttonColourId, OverpressureLookAndFeel::kCrimsonCore);
    saveBtn.onClick = [this]()
    {
        auto nm = saveNameBox.getText().trim();
        if (nm.isEmpty()) nm = "Custom Overpressure";
        if (processor.saveUserPreset (nm)) refreshEntries();
    };
    addAndMakeVisible (saveNameBox);
    addAndMakeVisible (saveBtn);
    refreshEntries();
}

void OvpPresetOverlay::refreshEntries() { all = processor.presetManager.scanAllPresets(); rebuild(); }

void OvpPresetOverlay::rebuild()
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
    for (auto& b : catBtns)
        b->setColour (juce::TextButton::buttonColourId, b->getButtonText() == selCat ? OverpressureLookAndFeel::kCrimsonCore : juce::Colour (0xff160f12));
    listBox.updateContent();
    repaint();
}

void OvpPresetOverlay::Model::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool sel)
{
    if (row < 0 || row >= static_cast<int> (owner.filtered.size())) return;
    const auto& e = owner.filtered[static_cast<size_t> (row)];
    g.fillAll (sel ? juce::Colour (0xff5a0c14) : (row % 2 == 0 ? juce::Colour (0xff110c0e) : juce::Colour (0xff171013)));
    g.setColour (e.isFavorite ? OverpressureLookAndFeel::kCyberAmber : OverpressureLookAndFeel::kCyberDim);
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.drawText (e.isFavorite ? "*" : "-", 4, 0, 22, h, juce::Justification::centred);
    g.setColour (e.isFactory ? OverpressureLookAndFeel::kCyberWhite : OverpressureLookAndFeel::kCyberAmber);
    g.drawText (e.name, 28, 0, w / 2 - 28, h, juce::Justification::centredLeft, true);
    g.setColour (OverpressureLookAndFeel::kCrimsonGlow);
    g.setFont (juce::Font (juce::FontOptions (11.5f)));
    g.drawText (e.category, w / 2, 0, w / 2 - 12, h, juce::Justification::centredRight, true);
}

void OvpPresetOverlay::Model::listBoxItemClicked (int row, const juce::MouseEvent& e)
{
    if (row < 0 || row >= static_cast<int> (owner.filtered.size())) return;
    const auto entry = owner.filtered[static_cast<size_t> (row)];
    if (e.x < 28)
    {
        owner.processor.presetManager.toggleFavorite (entry.name);
        owner.refreshEntries();
        return;
    }
    if (entry.isFactory) owner.processor.loadFactoryPreset (entry.factoryIdx);
    else                 owner.processor.loadUserPresetFile (entry.file);
    if (owner.closeCb) owner.closeCb();
}

void OvpPresetOverlay::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xe8060406));
    auto card = getLocalBounds().reduced (44, 34).toFloat();
    g.setColour (OverpressureLookAndFeel::kCarbonPanel);
    g.fillRoundedRectangle (card, 8.0f);
    g.setColour (OverpressureLookAndFeel::kCrimsonCore);
    g.drawRoundedRectangle (card, 8.0f, 1.8f);
}

void OvpPresetOverlay::resized()
{
    auto r = getLocalBounds().reduced (60, 48);
    auto top = r.removeFromTop (30);
    closeBtn.setBounds (top.removeFromRight (84));
    top.removeFromRight (8);
    favBtn.setBounds (top.removeFromRight (92));
    top.removeFromRight (8);
    searchBox.setBounds (top);

    r.removeFromTop (8);
    auto cats = r.removeFromTop (28);
    const int cw = std::max (80, cats.getWidth() / std::max (1, static_cast<int> (catBtns.size())));
    for (auto& b : catBtns)
    {
        b->setBounds (cats.removeFromLeft (cw).reduced (2, 0));
    }

    r.removeFromTop (8);
    auto bot = r.removeFromBottom (30);
    saveBtn.setBounds (bot.removeFromRight (126));
    bot.removeFromRight (8);
    saveNameBox.setBounds (bot);
    r.removeFromBottom (8);
    listBox.setBounds (r);
}

//==============================================================================
// OverpressureAudioProcessorEditor
//==============================================================================
OverpressureAudioProcessorEditor::KnobItem OverpressureAudioProcessorEditor::makeKnob (
    const juce::String& pid, const juce::String& title, juce::Colour accent, const juce::String& suffix)
{
    KnobItem k;
    k.slider = std::make_unique<OvpMidiSlider> (processor, pid);
    k.slider->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 58, 15);
    k.slider->setColour (juce::Slider::rotarySliderFillColourId, accent);
    if (suffix.isNotEmpty()) k.slider->setTextValueSuffix (suffix);
    addAndMakeVisible (*k.slider);

    k.label = std::make_unique<juce::Label> ("", title);
    k.label->setJustificationType (juce::Justification::centred);
    k.label->setColour (juce::Label::textColourId, OverpressureLookAndFeel::kCyberDim);
    k.label->setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
    addAndMakeVisible (*k.label);

    k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, pid, *k.slider);
    return k;
}

OverpressureAudioProcessorEditor::OverpressureAudioProcessorEditor (OverpressureAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p), spectrumDisplay (p)
{
    setLookAndFeel (&lnf);
    setResizable (true, true);
    setResizeLimits (1170, 620, 1800, 1100); // narrower, the gain knobs would cover the header buttons

    // Header buttons
    prevPresetBtn.onClick = [this]() { processor.stepPreset (-1); presetBtn.setButtonText (processor.getCurrentPresetName()); };
    nextPresetBtn.onClick = [this]() { processor.stepPreset ( 1); presetBtn.setButtonText (processor.getCurrentPresetName()); };
    presetBtn.onClick = [this]()
    {
        if (! presetOverlay)
        {
            presetOverlay = std::make_unique<OvpPresetOverlay> (processor, [this]()
            {
                presetBtn.setButtonText (processor.getCurrentPresetName());
                presetOverlay.reset();
            });
            addAndMakeVisible (*presetOverlay);
            presetOverlay->setBounds (getLocalBounds());
        }
    };
    abBtn.onClick = [this]() { processor.toggleABSlot(); abBtn.setButtonText (processor.isSlotBActive() ? "A/B: B" : "A/B: A"); };
    copyAbBtn.onClick = [this]() { processor.copyToOtherABSlot(); };

    autoGainBtn.setClickingTogglesState (true);
    autoGainBtn.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff136e42));
    autoGainAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "auto_gain", autoGainBtn);

    osBtn.setClickingTogglesState (true);
    osBtn.setColour (juce::TextButton::buttonColourId,   juce::Colour (0xff261218));
    osBtn.setColour (juce::TextButton::buttonOnColourId, OverpressureLookAndFeel::kCrimsonCore);
    osAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "os_8x", osBtn);

    randomBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff4d2108));
    randomBtn.setColour (juce::TextButton::textColourOffId, OverpressureLookAndFeel::kCyberAmber.brighter (0.25f));
    randomBtn.setTooltip ("Left-click: Randomize all 4 bands & rack for unexpected effects | Right-click: Choose mode");
    randomBtn.onClick = [this]()
    {
        processor.randomizeParameters (OverpressureAudioProcessor::RandomMode::AllAlchemy);
        presetBtn.setButtonText (processor.getCurrentPresetName());
        repaint();
    };
    randomBtn.onRightClick = [this]()
    {
        juce::PopupMenu m;
        m.addItem (1, "Randomize All (Alchemy)");
        m.addItem (2, "Randomize 4 Bands Only");
        m.addItem (3, "Randomize 5-Module Rack Only");
        m.addSeparator();
        m.addItem (4, "EXTREME CHAOS MODE");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&randomBtn), [this] (int r)
        {
            if (r == 1)      processor.randomizeParameters (OverpressureAudioProcessor::RandomMode::AllAlchemy);
            else if (r == 2) processor.randomizeParameters (OverpressureAudioProcessor::RandomMode::BandsOnly);
            else if (r == 3) processor.randomizeParameters (OverpressureAudioProcessor::RandomMode::RackOnly);
            else if (r == 4) processor.randomizeParameters (OverpressureAudioProcessor::RandomMode::ExtremeChaos);
            else return;
            presetBtn.setButtonText (processor.getCurrentPresetName());
            repaint();
        });
    };

    guideBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff142630));
    guideBtn.setColour (juce::TextButton::textColourOffId, OverpressureLookAndFeel::kCyberCyan);
    guideBtn.setTooltip ("Open Interactive Quick-Start Guide & Tutorial");
    guideBtn.onClick = [this]() { openTutorial(); };

    for (auto* b : { &prevPresetBtn, &presetBtn, &nextPresetBtn, &abBtn, &copyAbBtn, &autoGainBtn, &osBtn })
        addAndMakeVisible (*b);
    addAndMakeVisible (randomBtn);
    addAndMakeVisible (guideBtn);

    inKnob  = makeKnob ("in_gain",    "IN",  OverpressureLookAndFeel::kCyberAmber, " dB");
    mixKnob = makeKnob ("global_mix", "MIX", OverpressureLookAndFeel::kCyberCyan);
    outKnob = makeKnob ("out_gain",   "OUT", OverpressureLookAndFeel::kCrimsonGlow, " dB");

    addAndMakeVisible (spectrumDisplay);

    // 4 Band Strips
    const auto& algos = Overpressure::getAlgoNames();
    for (int b = 0; b < Overpressure::kNumBands; ++b)
    {
        auto& ui = bandUI[static_cast<size_t> (b)];
        const auto pre = "b" + juce::String (b) + "_";
        const auto col = OverpressureLookAndFeel::bandColour (b);

        ui.algoBox.addItemList (algos, 1);
        addAndMakeVisible (ui.algoBox);
        ui.algoAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, pre + "algo", ui.algoBox);

        ui.soloBtn.setClickingTogglesState (true);
        ui.soloBtn.setColour (juce::TextButton::buttonOnColourId, OverpressureLookAndFeel::kCyberAmber);
        ui.muteBtn.setClickingTogglesState (true);
        ui.muteBtn.setColour (juce::TextButton::buttonOnColourId, OverpressureLookAndFeel::kCrimsonCore);
        ui.bypBtn.setClickingTogglesState (true);
        ui.bypBtn.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff4a3a40));
        addAndMakeVisible (ui.soloBtn);
        addAndMakeVisible (ui.muteBtn);
        addAndMakeVisible (ui.bypBtn);
        ui.soloAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, pre + "solo",   ui.soloBtn);
        ui.muteAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, pre + "mute",   ui.muteBtn);
        ui.bypAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, pre + "bypass", ui.bypBtn);

        ui.drive = makeKnob (pre + "drive", "DRIVE", col);
        ui.crush = makeKnob (pre + "crush", "CRUSH", col);
        ui.tone  = makeKnob (pre + "tone",  "TONE",  col);
        ui.mix   = makeKnob (pre + "mix",   "MIX",   OverpressureLookAndFeel::kCyberWhite);
        ui.gain  = makeKnob (pre + "gain",  "GAIN",  col, " dB");
        ui.width = makeKnob (pre + "width", b == 0 ? "MONO/W" : "WIDTH", col);
    }

    // 5-Module Drum Rack Tabs
    static constexpr const char* kTabNames[5] = { "1. EXCITER", "2. 6-BAND EQ", "3. TRANSIENT", "4. GLUE COMP", "5. CLIP & LIMIT" };
    for (int t = 0; t < 5; ++t)
    {
        rackTabBtns[static_cast<size_t> (t)].setButtonText (kTabNames[t]);
        rackTabBtns[static_cast<size_t> (t)].onClick = [this, t]() { activeRackTab = t; updateRackVisibility(); repaint(); };
        addAndMakeVisible (rackTabBtns[static_cast<size_t> (t)]);
    }

    // Rack 1: Exciter
    excOnBtn.setClickingTogglesState (true);  excOnBtn.setColour (juce::TextButton::buttonOnColourId, OverpressureLookAndFeel::kCrimsonCore);
    excPreBtn.setClickingTogglesState (true); excPreBtn.setColour (juce::TextButton::buttonOnColourId, OverpressureLookAndFeel::kCyberAmber);
    addAndMakeVisible (excOnBtn); addAndMakeVisible (excPreBtn);
    excOnAtt  = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "exc_on",  excOnBtn);
    excPreAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "exc_pre", excPreBtn);
    excDrive  = makeKnob ("exc_drive", "DRIVE", OverpressureLookAndFeel::kCyberAmber);
    excFreq   = makeKnob ("exc_freq",  "FREQ",  OverpressureLookAndFeel::kCyberAmber, " Hz");
    excMix    = makeKnob ("exc_mix",   "MIX",   OverpressureLookAndFeel::kCyberCyan);

    // Rack 2: 6-Band EQ
    eqOnBtn.setClickingTogglesState (true); eqOnBtn.setColour (juce::TextButton::buttonOnColourId, OverpressureLookAndFeel::kCrimsonCore);
    addAndMakeVisible (eqOnBtn);
    eqOnAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "eq_on", eqOnBtn);
    eqHpf   = makeKnob ("eq_hpf",   "SUB HPF", OverpressureLookAndFeel::kCrimsonGlow, " Hz");
    eqLow   = makeKnob ("eq_low",   "LOW 85",  OverpressureLookAndFeel::kCrimsonGlow, " dB");
    eqLoMid = makeKnob ("eq_lomid", "LM 280",  OverpressureLookAndFeel::kCyberAmber,  " dB");
    eqMid   = makeKnob ("eq_mid",   "MID 1.2k",OverpressureLookAndFeel::kCyberCyan,   " dB");
    eqHiMid = makeKnob ("eq_himid", "HM 4.2k", OverpressureLookAndFeel::kCyberCyan,   " dB");
    eqHigh  = makeKnob ("eq_high",  "HI 10k",  OverpressureLookAndFeel::kCyberViolet, " dB");

    // Rack 3: Transient Shaper
    trOnBtn.setClickingTogglesState (true); trOnBtn.setColour (juce::TextButton::buttonOnColourId, OverpressureLookAndFeel::kCrimsonCore);
    addAndMakeVisible (trOnBtn);
    trOnAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "tr_on", trOnBtn);
    trAtt   = makeKnob ("tr_attack",  "ATTACK",  OverpressureLookAndFeel::kCyberAmber);
    trSus   = makeKnob ("tr_sustain", "SUSTAIN", OverpressureLookAndFeel::kCyberCyan);

    // Rack 4: Glue Compressor
    compOnBtn.setClickingTogglesState (true); compOnBtn.setColour (juce::TextButton::buttonOnColourId, OverpressureLookAndFeel::kCrimsonCore);
    addAndMakeVisible (compOnBtn);
    compOnAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "comp_on", compOnBtn);
    compThr   = makeKnob ("comp_thresh", "THRESH",  OverpressureLookAndFeel::kCrimsonGlow, " dB");
    compRat   = makeKnob ("comp_ratio",  "RATIO",   OverpressureLookAndFeel::kCyberAmber,  ":1");
    compAtt   = makeKnob ("comp_att",    "ATTACK",  OverpressureLookAndFeel::kCyberCyan,   " ms");
    compRel   = makeKnob ("comp_rel",    "RELEASE", OverpressureLookAndFeel::kCyberCyan,   " ms");
    compMix   = makeKnob ("comp_mix",    "MIX",     OverpressureLookAndFeel::kCyberWhite);

    // Rack 5: Clipper & Safety Limiter
    clipOnBtn.setClickingTogglesState (true);   clipOnBtn.setColour (juce::TextButton::buttonOnColourId, OverpressureLookAndFeel::kCrimsonCore);
    clipHardBtn.setClickingTogglesState (true); clipHardBtn.setColour (juce::TextButton::buttonOnColourId, OverpressureLookAndFeel::kCyberAmber);
    limOnBtn.setClickingTogglesState (true);    limOnBtn.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff136e42));
    addAndMakeVisible (clipOnBtn); addAndMakeVisible (clipHardBtn); addAndMakeVisible (limOnBtn);
    clipOnAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "clip_on",   clipOnBtn);
    clipHardAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "clip_hard", clipHardBtn);
    limOnAtt    = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "lim_on",    limOnBtn);
    clipDrv = makeKnob ("clip_drive", "CLIP DRV", OverpressureLookAndFeel::kCrimsonGlow, " dB");
    limCeil = makeKnob ("lim_ceil",   "CEILING",  OverpressureLookAndFeel::kCyberCyan,   " dB");

    updateRackVisibility();
    setSize (1180, 720);
    startTimerHz (30);
}

OverpressureAudioProcessorEditor::~OverpressureAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void OverpressureAudioProcessorEditor::openTutorial()
{
    presetOverlay.reset();
    std::vector<SonicCrypt::TutorialStep> steps = {
        {
            "1. 4-BAND SPLIT",
            "Phase-Coherent 4-Band Parallel Multiband Distortion",
            "Distort Lows, Low-Mids, Mids, and Highs with completely different algorithms and independent parallel Dry/Wet mixes - with flat LR4 summation.",
            "INPUT --> [4x/8x POLYPHASE OS] --> [LR4 4-BAND SPLIT] --> 4x (ALGO + PARALLEL MIX) --> [5-MOD RACK] --> AUTO-GAIN",
            {
                { "DRAG CROSSOVERS ON THE SPECTRUM",
                  "Click and drag the 3 glowing amber vertical handles directly on the live FFT spectrum to place your Low, Low-Mid, Mid, and High crossover splits." },
                { "20 ALGORITHMS PER BAND",
                  "Pick any of 20 distortion algorithms independently per band - e.g. Analog Tape on Lows, Schranz Grind on Low-Mids, Wavefolder on Mids, Exciter on Highs." },
                { "PARALLEL MIX PER BAND",
                  "Dial each band's MIX knob (0-100%) to blend crushed harmonic aggression underneath your clean punch without losing drum transient definition." },
                { "MONO-MAKER ON LOWS (BAND 1)",
                  "Keep MONO/W at 0.00 on LOWS to lock sub-bass dead-center in mono for club sound systems while widening Mids and Highs above 1.00." }
            }
        },
        {
            "2. OS & AUTO-GAIN",
            "Alias-Free 4x/8x Oversampling & Musical Auto-Gain",
            "Push extreme Wavefolder, Schranz, or Bitcrush algorithms hard without digital aliasing or volume jumps.",
            "FIXED 4x OS (Default) / 8x HQ   |   SILENCE-GATED DUAL-RMS AUTO-GAIN (Live AG dB Readout)",
            {
                { "FIXED 4x POLYPHASE OS (+ 8x HQ)",
                  "Runs 4x Polyphase IIR Oversampling by default around the full 4-band stage. Click '4x OS' to engage '8x HQ' for ultra-clean extreme folding/clipping." },
                { "TWO-STAGE STUDIO AUTO-GAIN",
                  "Combines analytical drive compensation with silence-gated Dual-RMS loudness matching (ON by default) so cranking Drive lets you judge tone, not volume." },
                { "LATENCY-COMPENSATED DRY PATH",
                  "Reports exact oversampling latency to your DAW and aligns the global MIX dry path so parallel blending stays 100% phase-coherent." },
                { "SOLO / MUTE / BYPASS PER BAND",
                  "Use S (Solo), M (Mute), and BYP on each band header to audition individual frequency bands while dialing your distortion." }
            }
        },
        {
            "3. 5-MODULE RACK",
            "Integrated Drum & Bus Finish Rack",
            "Switch between the 5 bottom tabs to sculpt, punch, glue, and safely ceiling-limit your distorted signal in one plugin.",
            "1. EXCITER (Pre/Post)  ->  2. 6-BAND EQ  ->  3. TRANSIENT SHAPER  ->  4. GLUE COMP  ->  5. CLIP & SAFETY LIMIT",
            {
                { "1. HARMONIC EXCITER & 2. 6-BAND EQ",
                  "Add sizzling top-end air either PRE or POST distortion with the Exciter, and shape tonal balance + Sub HPF with the 6-Band EQ." },
                { "3. TRANSIENT SHAPER",
                  "Boost ATTACK to restore snappy drum punch after heavy saturation, or pull down SUSTAIN to tighten booming warehouse kicks and loops." },
                { "4. GLUE COMPRESSOR",
                  "Bus-style compression with Threshold, Ratio, Attack, Release, and Parallel MIX (live COMP GR readout shown in the bottom-right corner)." },
                { "5. CLIPPER & TRUE-PEAK LIMITER",
                  "Choose Soft or Hard Clip for extra loudness density, backed by a transparent True-Peak Safety Limiter (live LIM GR readout)." }
            }
        },
        {
            "4. RANDOM & TIPS",
            "Unexpected Alchemy Randomizer, A/B & MIDI Learn",
            "Spark instant inspiration with smart multiband randomization, A/B slot comparison, and full MIDI CC control.",
            "LEFT-CLICK RANDOM = All Alchemy   |   RIGHT-CLICK RANDOM = Mode Menu   |   RIGHT-CLICK KNOB = MIDI Learn",
            {
                { "CREATIVE RANDOMIZER (LEFT & RIGHT CLICK)",
                  "Left-click RANDOM to assign 4 different algorithms across bands + surprise rack settings (Safety Limiter stays ON!). Right-click for Bands-Only, Rack-Only, or EXTREME CHAOS." },
                { "23 FACTORY PRESETS & .SCOVP LIBRARY",
                  "Click the Preset Name to search by category, star favorites, or save your favorite Random Alchemy rolls as .scovp User Presets." },
                { "A / B COMPARE",
                  "Toggle A/B to audition two completely different multiband chains side-by-side, and click A>B to copy your active slot to the other." },
                { "RIGHT-CLICK MIDI CC LEARN",
                  "Right-click any knob to map it to a MIDI hardware controller CC in real time or clear an existing CC assignment." }
            }
        }
    };

    tutorialOverlay = std::make_unique<SonicCrypt::TutorialOverlay> (
        "OVERPRESSURE", OverpressureLookAndFeel::kCrimsonGlow, std::move (steps), [this]() { closeTutorial(); });
    addAndMakeVisible (*tutorialOverlay);
    tutorialOverlay->setBounds (getLocalBounds());
    tutorialOverlay->toFront (true);
    tutorialOverlay->grabKeyboardFocus();
}

void OverpressureAudioProcessorEditor::closeTutorial()
{
    tutorialOverlay.reset();
}

void OverpressureAudioProcessorEditor::updateRackVisibility()
{
    auto setVis = [] (KnobItem& k, bool v) { k.slider->setVisible (v); k.label->setVisible (v); };

    const bool t0 = (activeRackTab == 0);
    excOnBtn.setVisible (t0); excPreBtn.setVisible (t0);
    setVis (excDrive, t0); setVis (excFreq, t0); setVis (excMix, t0);

    const bool t1 = (activeRackTab == 1);
    eqOnBtn.setVisible (t1);
    setVis (eqHpf, t1); setVis (eqLow, t1); setVis (eqLoMid, t1); setVis (eqMid, t1); setVis (eqHiMid, t1); setVis (eqHigh, t1);

    const bool t2 = (activeRackTab == 2);
    trOnBtn.setVisible (t2);
    setVis (trAtt, t2); setVis (trSus, t2);

    const bool t3 = (activeRackTab == 3);
    compOnBtn.setVisible (t3);
    setVis (compThr, t3); setVis (compRat, t3); setVis (compAtt, t3); setVis (compRel, t3); setVis (compMix, t3);

    const bool t4 = (activeRackTab == 4);
    clipOnBtn.setVisible (t4); clipHardBtn.setVisible (t4); limOnBtn.setVisible (t4);
    setVis (clipDrv, t4); setVis (limCeil, t4);

    for (int t = 0; t < 5; ++t)
        rackTabBtns[static_cast<size_t> (t)].setColour (
            juce::TextButton::buttonColourId,
            t == activeRackTab ? OverpressureLookAndFeel::kCrimsonCore : juce::Colour (0xff181014));
}

void OverpressureAudioProcessorEditor::timerCallback()
{
    spectrumDisplay.updateSpectrum();
    presetBtn.setButtonText (processor.getCurrentPresetName());
    abBtn.setButtonText (processor.isSlotBActive() ? "A/B: B" : "A/B: A");
    osBtn.setButtonText (osBtn.getToggleState() ? "8x HQ OS" : "4x OS");
    excPreBtn.setButtonText (excPreBtn.getToggleState() ? "PRE-DIST" : "POST-DIST");
    repaint (0, 0, getWidth(), 72);
    repaint (0, getHeight() - 170, getWidth(), 170);
}

void OverpressureAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (OverpressureLookAndFeel::kObsidianBg);

    // Top Header Bar
    auto hdr = juce::Rectangle<float> (8.0f, 6.0f, static_cast<float> (getWidth() - 16), 58.0f);
    g.setColour (OverpressureLookAndFeel::kCarbonPanel);
    g.fillRoundedRectangle (hdr, 6.0f);
    g.setColour (OverpressureLookAndFeel::kSteelBorder);
    g.drawRoundedRectangle (hdr, 6.0f, 1.2f);

    // Official SonicCrypt Vector Logo!
    SonicCrypt::drawLogo (g, juce::Rectangle<float> (14.0f, 11.0f, 174.0f, 22.0f), OverpressureLookAndFeel::kCrimsonGlow);

    g.setFont (juce::Font (juce::FontOptions (18.5f, juce::Font::bold)));
    g.setColour (OverpressureLookAndFeel::kCyberWhite);
    g.drawText ("OVERPRESSURE", 14, 36, 178, 22, juce::Justification::centredLeft);

    // Auto-Gain live dB indicator right below AUTO GAIN button
    const float agDb = processor.getAutoGainDb();
    const auto agStr = juce::String ("AG: ") + (agDb >= 0.0f ? "+" : "") + juce::String (agDb, 1) + " dB";
    g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    g.setColour (autoGainBtn.getToggleState() ? juce::Colour (0xff6ef0aa) : OverpressureLookAndFeel::kCyberDim);
    g.drawText (agStr, autoGainBtn.getX(), autoGainBtn.getBottom() + 1, autoGainBtn.getWidth(), 14, juce::Justification::centred);

    // Stereo Input & Output Meters on far right of Header
    auto drawMeter = [&] (float x, float y, float w, float h, float pkL, float pkR, const char* lbl, juce::Colour col)
    {
        g.setColour (juce::Colour (0xff090608));
        g.fillRoundedRectangle (x, y, w, h, 3.0f);
        const float nL = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (std::max (1.0e-5f, pkL)) + 60.0f) / 60.0f);
        const float nR = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (std::max (1.0e-5f, pkR)) + 60.0f) / 60.0f);
        g.setColour (pkL > 0.99f ? OverpressureLookAndFeel::kCrimsonGlow : col);
        g.fillRect (x + 2.0f, y + h * (1.0f - nL), w * 0.44f, h * nL);
        g.setColour (pkR > 0.99f ? OverpressureLookAndFeel::kCrimsonGlow : col);
        g.fillRect (x + w * 0.52f, y + h * (1.0f - nR), w * 0.44f, h * nR);
        g.setColour (OverpressureLookAndFeel::kCyberDim);
        g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
        g.drawText (lbl, static_cast<int> (x - 4), static_cast<int> (y + h), static_cast<int> (w + 8), 11, juce::Justification::centred);
    };
    const float mX = static_cast<float> (getWidth() - 58);
    drawMeter (mX,        11.0f, 18.0f, 38.0f, processor.getInputPeakL(),  processor.getInputPeakR(),  "IN",  OverpressureLookAndFeel::kCyberAmber);
    drawMeter (mX + 24.f, 11.0f, 18.0f, 38.0f, processor.getOutputPeakL(), processor.getOutputPeakR(), "OUT", OverpressureLookAndFeel::kCyberCyan);

    // 4 Band Strip Cards
    const int bandY = 206;
    const int bandH = getHeight() - bandY - 166;
    const int gap = 8;
    const int stripW = (getWidth() - 16 - gap * 3) / 4;
    for (int b = 0; b < Overpressure::kNumBands; ++b)
    {
        const auto col = OverpressureLookAndFeel::bandColour (b);
        const auto card = juce::Rectangle<float> (static_cast<float> (8 + b * (stripW + gap)),
                                                  static_cast<float> (bandY),
                                                  static_cast<float> (stripW),
                                                  static_cast<float> (bandH));
        g.setColour (OverpressureLookAndFeel::kCarbonPanel);
        g.fillRoundedRectangle (card, 6.0f);
        g.setColour (col.withAlpha (0.55f));
        g.drawRoundedRectangle (card, 6.0f, 1.3f);

        // Top colored band header bar
        g.setColour (col.withAlpha (0.16f));
        g.fillRoundedRectangle (card.getX() + 1, card.getY() + 1, card.getWidth() - 2, 26.0f, 5.0f);
        g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
        g.setColour (col);
        g.drawText (Overpressure::getBandName (b), static_cast<int> (card.getX() + 10), static_cast<int> (card.getY() + 4), 100, 20, juce::Justification::centredLeft);
    }

    // Bottom 5-Module Drum Finish Rack Frame
    const auto rackBox = juce::Rectangle<float> (8.0f, static_cast<float> (getHeight() - 158), static_cast<float> (getWidth() - 16), 150.0f);
    g.setColour (OverpressureLookAndFeel::kCarbonPanel);
    g.fillRoundedRectangle (rackBox, 6.0f);
    g.setColour (OverpressureLookAndFeel::kSteelBorder);
    g.drawRoundedRectangle (rackBox, 6.0f, 1.2f);

    // Live GR Readouts in Rack Footer (Right corner)
    const float cGr = std::abs (processor.getCompGrDb());
    const float lGr = std::abs (processor.getLimGrDb());
    g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
    g.setColour (OverpressureLookAndFeel::kCyberAmber);
    g.drawText ("COMP GR: -" + juce::String (cGr, 1) + " dB", getWidth() - 255, getHeight() - 32, 118, 18, juce::Justification::centredRight);
    g.setColour (OverpressureLookAndFeel::kCrimsonGlow);
    g.drawText ("LIM GR: -" + juce::String (lGr, 1) + " dB", getWidth() - 130, getHeight() - 32, 114, 18, juce::Justification::centredRight);
}

void OverpressureAudioProcessorEditor::resized()
{
    if (! inKnob.label || ! limCeil.label)
        return;

    const int W = getWidth();
    const int H = getHeight();

    // Header layout
    int hx = 196;
    prevPresetBtn.setBounds (hx, 16, 26, 28); hx += 30;
    presetBtn.setBounds     (hx, 16, 188, 28); hx += 192;
    nextPresetBtn.setBounds (hx, 16, 26, 28); hx += 36;
    abBtn.setBounds         (hx, 16, 58, 28); hx += 62;
    copyAbBtn.setBounds     (hx, 16, 44, 28); hx += 54;
    osBtn.setBounds         (hx, 16, 80, 28); hx += 86;
    autoGainBtn.setBounds   (hx, 11, 90, 26); hx += 96;
    randomBtn.setBounds     (hx, 16, 76, 28); hx += 80;
    guideBtn.setBounds      (hx, 16, 56, 28);

    auto placeMiniKnob = [] (KnobItem& k, int x, int y, int w, int h)
    {
        k.label->setBounds  (x, y, w, 12);
        k.slider->setBounds (x, y + 10, w, h - 10);
    };
    const int gkX = W - 270;
    placeMiniKnob (inKnob,  gkX,       8, 66, 54);
    placeMiniKnob (mixKnob, gkX + 68,  8, 66, 54);
    placeMiniKnob (outKnob, gkX + 136, 8, 66, 54);

    // Spectrum + Draggable Crossover Display
    spectrumDisplay.setBounds (8, 70, W - 16, 128);

    // 4 Band Strips (2x3 knob grid inside each strip)
    const int bandY = 206;
    const int bandH = H - bandY - 166;
    const int gap   = 8;
    const int stripW = (W - 16 - gap * 3) / 4;

    for (int b = 0; b < Overpressure::kNumBands; ++b)
    {
        auto& ui = bandUI[static_cast<size_t> (b)];
        const int sx = 8 + b * (stripW + gap);
        ui.bypBtn.setBounds  (sx + stripW - 42, bandY + 4, 36, 20);
        ui.muteBtn.setBounds (sx + stripW - 72, bandY + 4, 26, 20);
        ui.soloBtn.setBounds (sx + stripW - 102, bandY + 4, 26, 20);
        ui.algoBox.setBounds (sx + 10, bandY + 34, stripW - 20, 25);

        const int gridY = bandY + 66;
        const int gridH = std::max (120, bandH - 72);
        const int colW  = (stripW - 16) / 3;
        const int rowH  = gridH / 2;

        KnobItem* row0[3] = { &ui.drive, &ui.crush, &ui.tone };
        KnobItem* row1[3] = { &ui.mix,   &ui.gain,  &ui.width };
        for (int c = 0; c < 3; ++c)
        {
            const int kx = sx + 8 + c * colW;
            row0[c]->label->setBounds  (kx, gridY, colW, 14);
            row0[c]->slider->setBounds (kx, gridY + 13, colW, rowH - 16);
            row1[c]->label->setBounds  (kx, gridY + rowH, colW, 14);
            row1[c]->slider->setBounds (kx, gridY + rowH + 13, colW, rowH - 16);
        }
    }

    // Bottom 5-Module Drum Finish Rack
    const int rackY = H - 154;
    const int tabW  = (W - 32) / 5;
    for (int t = 0; t < 5; ++t)
        rackTabBtns[static_cast<size_t> (t)].setBounds (16 + t * tabW, rackY + 4, tabW - 6, 24);

    const int modY = rackY + 36;
    const int modH = 104;
    auto layoutRackRow = [&] (const std::vector<KnobItem*>& knobs, int startX)
    {
        const int kw = 94;
        for (size_t i = 0; i < knobs.size(); ++i)
        {
            const int kx = startX + static_cast<int> (i) * (kw + 10);
            knobs[i]->label->setBounds  (kx, modY, kw, 14);
            knobs[i]->slider->setBounds (kx, modY + 14, kw, modH - 18);
        }
    };

    excOnBtn.setBounds  (20, modY + 14, 118, 28);
    excPreBtn.setBounds (20, modY + 52, 118, 28);
    layoutRackRow ({ &excDrive, &excFreq, &excMix }, 162);

    eqOnBtn.setBounds (20, modY + 32, 118, 30);
    layoutRackRow ({ &eqHpf, &eqLow, &eqLoMid, &eqMid, &eqHiMid, &eqHigh }, 162);

    trOnBtn.setBounds (20, modY + 32, 118, 30);
    layoutRackRow ({ &trAtt, &trSus }, 162);

    compOnBtn.setBounds (20, modY + 32, 118, 30);
    layoutRackRow ({ &compThr, &compRat, &compAtt, &compRel, &compMix }, 162);

    clipOnBtn.setBounds   (20, modY + 6,  118, 26);
    clipHardBtn.setBounds (20, modY + 38, 118, 26);
    limOnBtn.setBounds    (20, modY + 70, 118, 26);
    layoutRackRow ({ &clipDrv, &limCeil }, 162);

    if (presetOverlay) presetOverlay->setBounds (getLocalBounds());
    if (tutorialOverlay) tutorialOverlay->setBounds (getLocalBounds());
}
