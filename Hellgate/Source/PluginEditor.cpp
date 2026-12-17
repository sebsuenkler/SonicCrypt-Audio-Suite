#include "PluginEditor.h"

//==============================================================================
// HgMiniKeyboard
//==============================================================================
void HgMiniKeyboard::resized()
{
    auto b = getLocalBounds().reduced (6, 4);
    auto left = b.removeFromLeft (180);
    auto r1 = left.removeFromTop (22);
    octDownBtn.setBounds (r1.removeFromLeft (56).reduced (1));
    octUpBtn.setBounds   (r1.removeFromLeft (56).reduced (1));
    panicBtn.setBounds   (r1.reduced (1));
    b.removeFromLeft (6);
    keysRect = b.toFloat();
}

int HgMiniKeyboard::noteAtPoint (juce::Point<float> p) const
{
    if (! keysRect.contains (p)) return -1;
    static constexpr int kW = 21;
    static constexpr int kOff[7] = { 0, 2, 4, 5, 7, 9, 11 };
    const float kw = keysRect.getWidth() / static_cast<float> (kW);
    const float rx = p.x - keysRect.getX();
    if (p.y - keysRect.getY() < keysRect.getHeight() * 0.60f)
    {
        for (int w = 0; w < kW; ++w)
        {
            const int deg = w % 7; if (deg == 2 || deg == 6) continue;
            const float bx = (static_cast<float> (w) + 0.68f) * kw;
            if (rx >= bx && rx <= bx + kw * 0.64f) return (baseOctave + 1 + w / 7) * 12 + kOff[deg] + 1;
        }
    }
    const int wi = juce::jlimit (0, kW - 1, static_cast<int> (rx / kw));
    return (baseOctave + 1 + wi / 7) * 12 + kOff[wi % 7];
}

void HgMiniKeyboard::paint (juce::Graphics& g)
{
    g.setColour (HellgateLookAndFeel::kCarbonPanel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 4.0f);
    g.setColour (HellgateLookAndFeel::kSteelBorder);
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 4.0f, 1.0f);

    g.setColour (HellgateLookAndFeel::kCyberDim);
    g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    g.drawText ("KEYS: C" + juce::String (baseOctave) + " - B" + juce::String (baseOctave + 2), 8, 28, 170, 18, juce::Justification::centredLeft);

    static constexpr int kW = 21;
    static constexpr int kOff[7] = { 0, 2, 4, 5, 7, 9, 11 };
    const float kw = keysRect.getWidth() / static_cast<float> (kW);
    for (int w = 0; w < kW; ++w)
    {
        const int note = (baseOctave + 1 + w / 7) * 12 + kOff[w % 7];
        const bool act = processor.isMidiNoteActive (note) || note == mouseNote;
        auto kr = juce::Rectangle<float> (keysRect.getX() + static_cast<float> (w) * kw, keysRect.getY(), kw - 1.0f, keysRect.getHeight());
        g.setColour (act ? HellgateLookAndFeel::kCrimsonGlow : juce::Colour (0xffd2ccd0));
        g.fillRoundedRectangle (kr, 2.0f);
        g.setColour (juce::Colour (0xff261216));
        g.drawRoundedRectangle (kr, 2.0f, 0.8f);
        if (w % 7 == 0)
        {
            g.setColour (act ? HellgateLookAndFeel::kObsidianBg : juce::Colour (0xff564448));
            g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
            g.drawText ("C" + juce::String (baseOctave + w / 7), kr.removeFromBottom (13.0f), juce::Justification::centred);
        }
    }
    for (int w = 0; w < kW; ++w)
    {
        const int deg = w % 7; if (deg == 2 || deg == 6) continue;
        const int note = (baseOctave + 1 + w / 7) * 12 + kOff[deg] + 1;
        const bool act = processor.isMidiNoteActive (note) || note == mouseNote;
        auto br = juce::Rectangle<float> (keysRect.getX() + (static_cast<float> (w) + 0.68f) * kw, keysRect.getY(), kw * 0.64f, keysRect.getHeight() * 0.60f);
        g.setColour (act ? HellgateLookAndFeel::kCyberAmber : juce::Colour (0xff100a0c));
        g.fillRoundedRectangle (br, 2.0f);
    }
}

void HgMiniKeyboard::mouseDown (const juce::MouseEvent& e) { const int n = noteAtPoint (e.position); if (n >= 0) { mouseNote = n; processor.pushUiMidiNote (n, true, 0.92f); repaint(); } }
void HgMiniKeyboard::mouseDrag (const juce::MouseEvent& e)
{
    const int n = noteAtPoint (e.position);
    if (n != mouseNote) { if (mouseNote >= 0) processor.pushUiMidiNote (mouseNote, false); mouseNote = n; if (mouseNote >= 0) processor.pushUiMidiNote (mouseNote, true, 0.92f); repaint(); }
}
void HgMiniKeyboard::mouseUp (const juce::MouseEvent&) { if (mouseNote >= 0) { processor.pushUiMidiNote (mouseNote, false); mouseNote = -1; repaint(); } }

//==============================================================================
// HgTranceGateGrid (Adjustable 2..16 Step Vanguard Trance Gate)
//==============================================================================
void HgTranceGateGrid::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0b080a));
    g.fillRoundedRectangle (b, 4.0f);
    g.setColour (HellgateLookAndFeel::kSteelBorder);
    g.drawRoundedRectangle (b.reduced (0.5f), 4.0f, 1.0f);

    const auto inner = b.reduced (6.0f, 6.0f);
    const float cw = inner.getWidth() / 16.0f;
    const int live = processor.getLiveGateStep();
    const int numSteps = juce::jlimit (2, 16, static_cast<int> (std::lround (processor.apvts.getRawParameterValue ("gateSteps")->load())));

    for (int s = 0; s < 16; ++s)
    {
        auto cell = juce::Rectangle<float> (inner.getX() + static_cast<float> (s) * cw, inner.getY(), cw, inner.getHeight()).reduced (2.5f, 2.0f);
        const int v = processor.tranceGate.getStep (s); // 0=off, 1=norm, 2=accent
        const bool activeStep = (s < numSteps);
        const bool play = activeStep && (s == live);

        g.setColour (s % 4 == 0 ? juce::Colour (0xff1a0f12) : juce::Colour (0xff130c0e));
        g.fillRoundedRectangle (cell, 3.0f);

        if (v > 0)
        {
            const float h = cell.getHeight() * (v == 2 ? 0.92f : 0.56f);
            auto bar = cell.withTrimmedTop (cell.getHeight() - h);
            g.setColour (play ? HellgateLookAndFeel::kCyberAmber : (v == 2 ? HellgateLookAndFeel::kCrimsonGlow : HellgateLookAndFeel::kCrimsonCore));
            g.fillRoundedRectangle (bar, 2.5f);
        }

        g.setColour (play ? HellgateLookAndFeel::kCyberWhite : HellgateLookAndFeel::kSteelBorder);
        g.drawRoundedRectangle (cell, 3.0f, play ? 1.6f : 0.9f);
        auto numRect = cell;
        g.setColour (HellgateLookAndFeel::kCyberDim);
        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        g.drawText (juce::String (s + 1), numRect.removeFromBottom (14.0f), juce::Justification::centred);

        if (! activeStep)
        {
            g.setColour (juce::Colour (0xbc060405));
            g.fillRoundedRectangle (cell, 3.0f);
        }
    }

    if (numSteps < 16)
    {
        const float lx = inner.getX() + static_cast<float> (numSteps) * cw;
        g.setColour (HellgateLookAndFeel::kCyberAmber);
        g.drawLine (lx, inner.getY() + 1.0f, lx, inner.getBottom() - 1.0f, 2.2f);
    }
}

void HgTranceGateGrid::mouseDown (const juce::MouseEvent& e)
{
    const auto inner = getLocalBounds().toFloat().reduced (6.0f, 6.0f);
    if (! inner.contains (e.position)) return;
    const int st = juce::jlimit (0, 15, static_cast<int> ((e.position.x - inner.getX()) / (inner.getWidth() / 16.0f)));
    const int cur = processor.tranceGate.getStep (st);
    const int next = (e.mods.isRightButtonDown() || e.mods.isPopupMenu()) ? 0 : ((cur + 1) % 3);
    processor.tranceGate.setStep (st, next);
    repaint();
}

//==============================================================================
// HgSynthSeqGrid (Adjustable 2..16 Step Note-Triggered Pitch Sequencer)
//==============================================================================
void HgSynthSeqGrid::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0b080a));
    g.fillRoundedRectangle (b, 4.0f);
    g.setColour (HellgateLookAndFeel::kSteelBorder);
    g.drawRoundedRectangle (b.reduced (0.5f), 4.0f, 1.0f);

    const auto inner = b.reduced (6.0f, 6.0f);
    const float cw = inner.getWidth() / 16.0f;
    const int live = processor.getLiveSeqStep();
    const int numSteps = juce::jlimit (2, 16, static_cast<int> (std::lround (processor.apvts.getRawParameterValue ("seqSteps")->load())));

    for (int s = 0; s < 16; ++s)
    {
        auto cell = juce::Rectangle<float> (inner.getX() + static_cast<float> (s) * cw, inner.getY(), cw, inner.getHeight()).reduced (2.5f, 2.0f);
        const bool on = processor.synthSeq.getGate (s);
        const int semi = processor.synthSeq.getPitch (s);
        const bool acc = processor.synthSeq.getAccent (s);
        const bool activeStep = (s < numSteps);
        const bool play = activeStep && (s == live);

        g.setColour (s % 4 == 0 ? juce::Colour (0xff190f12) : juce::Colour (0xff120b0d));
        g.fillRoundedRectangle (cell, 3.0f);

        if (on)
        {
            const float norm = juce::jlimit (0.05f, 1.0f, static_cast<float> (semi + 12) / 36.0f);
            auto bar = cell.withTrimmedBottom (16.0f);
            bar = bar.withTrimmedTop (bar.getHeight() * (1.0f - norm));
            g.setColour (play ? HellgateLookAndFeel::kCyberAmber : (acc ? HellgateLookAndFeel::kCrimsonGlow : HellgateLookAndFeel::kCrimsonCore));
            g.fillRoundedRectangle (bar, 2.5f);
        }

        g.setColour (play ? HellgateLookAndFeel::kCyberWhite : HellgateLookAndFeel::kSteelBorder);
        g.drawRoundedRectangle (cell, 3.0f, play ? 1.5f : 0.9f);
        auto txtRect = cell;
        g.setColour (on ? HellgateLookAndFeel::kCyberWhite : HellgateLookAndFeel::kCyberDim);
        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        g.drawText (on ? ((semi >= 0 ? "+" : "") + juce::String (semi)) : "-", txtRect.removeFromBottom (15.0f), juce::Justification::centred);

        if (! activeStep)
        {
            g.setColour (juce::Colour (0xbc060405));
            g.fillRoundedRectangle (cell, 3.0f);
        }
    }

    if (numSteps < 16)
    {
        const float lx = inner.getX() + static_cast<float> (numSteps) * cw;
        g.setColour (HellgateLookAndFeel::kCyberAmber);
        g.drawLine (lx, inner.getY() + 1.0f, lx, inner.getBottom() - 1.0f, 2.2f);
    }
}

void HgSynthSeqGrid::handleMouse (const juce::MouseEvent& e)
{
    const auto inner = getLocalBounds().toFloat().reduced (6.0f, 6.0f);
    if (! inner.contains (e.position)) return;
    const int st = juce::jlimit (0, 15, static_cast<int> ((e.position.x - inner.getX()) / (inner.getWidth() / 16.0f)));
    if (e.mods.isRightButtonDown() || e.mods.isPopupMenu())
    {
        processor.synthSeq.setStep (st, ! processor.synthSeq.getGate (st), processor.synthSeq.getPitch (st), processor.synthSeq.getAccent (st));
    }
    else
    {
        const float relY = 1.0f - juce::jlimit (0.0f, 1.0f, (e.position.y - inner.getY()) / juce::jmax (1.0f, inner.getHeight() - 16.0f));
        const int semi = juce::roundToInt (relY * 36.0f) - 12;
        processor.synthSeq.setStep (st, true, semi, processor.synthSeq.getAccent (st));
    }
    repaint();
}

void HgSynthSeqGrid::mouseDown (const juce::MouseEvent& e) { handleMouse (e); }
void HgSynthSeqGrid::mouseDrag (const juce::MouseEvent& e) { if (! e.mods.isRightButtonDown()) handleMouse (e); }

//==============================================================================
// HgGlitchGrid (Adjustable 2..16 Step Rhythmic Glitch Sequencer)
//==============================================================================
void HgGlitchGrid::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0b080a));
    g.fillRoundedRectangle (b, 4.0f);
    g.setColour (HellgateLookAndFeel::kSteelBorder);
    g.drawRoundedRectangle (b.reduced (0.5f), 4.0f, 1.0f);

    const auto inner = b.reduced (6.0f, 5.0f);
    const float cw = inner.getWidth() / 16.0f;
    const int live = processor.getLiveGlitchStep();
    const int numSteps = juce::jlimit (2, 16, static_cast<int> (std::lround (processor.apvts.getRawParameterValue ("glitchSteps")->load())));
    const auto& labels = Hellgate::getGlitchStepShortNames();

    static const juce::Colour kModeCols[8] = {
        juce::Colour (0xff140d10), // 0: Off
        juce::Colour (0xffa81424), // 1: R16
        juce::Colour (0xffd81a30), // 2: R32
        juce::Colour (0xffff2e46), // 3: R64
        juce::Colour (0xff2c92b8), // 4: REV (Icy Blue)
        juce::Colour (0xffd97818), // 5: CRS (Amber)
        juce::Colour (0xffb838a8), // 6: TAP (Cyber Magenta)
        juce::Colour (0xff481822)  // 7: GAT (Dark Cut)
    };

    for (int s = 0; s < 16; ++s)
    {
        auto cell = juce::Rectangle<float> (inner.getX() + static_cast<float> (s) * cw, inner.getY(), cw, inner.getHeight()).reduced (2.0f, 2.0f);
        const int mode = processor.glitchSeq.getStep (s);
        const bool activeStep = (s < numSteps);
        const bool play = activeStep && (s == live);

        g.setColour (mode == 0 ? (s % 4 == 0 ? juce::Colour (0xff1a0f12) : juce::Colour (0xff120b0d)) : kModeCols[mode]);
        g.fillRoundedRectangle (cell, 3.0f);
        g.setColour (play ? HellgateLookAndFeel::kCyberWhite : (mode > 0 ? HellgateLookAndFeel::kCyberWhite.withAlpha (0.35f) : HellgateLookAndFeel::kSteelBorder));
        g.drawRoundedRectangle (cell, 3.0f, play ? 1.8f : 0.9f);

        g.setColour (mode > 0 ? HellgateLookAndFeel::kCyberWhite : HellgateLookAndFeel::kCyberDim);
        g.setFont (juce::Font (juce::FontOptions (mode > 0 ? 11.0f : 9.5f, juce::Font::bold)));
        g.drawText (labels[mode], cell.withTrimmedBottom (13.0f), juce::Justification::centred);

        auto numRect = cell;
        g.setColour (HellgateLookAndFeel::kCyberDim);
        g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
        g.drawText (juce::String (s + 1), numRect.removeFromBottom (13.0f), juce::Justification::centred);

        if (! activeStep)
        {
            g.setColour (juce::Colour (0xbc060405));
            g.fillRoundedRectangle (cell, 3.0f);
        }
    }

    if (numSteps < 16)
    {
        const float lx = inner.getX() + static_cast<float> (numSteps) * cw;
        g.setColour (HellgateLookAndFeel::kCyberAmber);
        g.drawLine (lx, inner.getY() + 1.0f, lx, inner.getBottom() - 1.0f, 2.2f);
    }
}

void HgGlitchGrid::mouseDown (const juce::MouseEvent& e)
{
    const auto inner = getLocalBounds().toFloat().reduced (6.0f, 5.0f);
    if (! inner.contains (e.position)) return;
    const int st = juce::jlimit (0, 15, static_cast<int> ((e.position.x - inner.getX()) / (inner.getWidth() / 16.0f)));
    const int cur = processor.glitchSeq.getStep (st);
    const int next = (e.mods.isRightButtonDown() || e.mods.isPopupMenu()) ? 0 : ((cur + 1) % 8);
    processor.glitchSeq.setStep (st, next);
    repaint();
}

//==============================================================================
// HgDrumMatrix (8x16 Aggrotech Drum Sequencer)
//==============================================================================
void HgDrumMatrix::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0b080a));
    g.fillRoundedRectangle (b, 4.0f);
    g.setColour (HellgateLookAndFeel::kSteelBorder);
    g.drawRoundedRectangle (b.reduced (0.5f), 4.0f, 1.0f);

    const auto inner = b.reduced (6.0f, 4.0f);
    constexpr float kLblW = 92.0f;
    const auto grid = inner.withTrimmedLeft (kLblW);
    const float cw = grid.getWidth() / 16.0f;
    const float rh = grid.getHeight() / 8.0f;
    const int live = processor.getLiveDrumStep();
    const auto& names = Hellgate::getDrumPadNames();

    for (int d = 0; d < 8; ++d)
    {
        const float y = grid.getY() + static_cast<float> (d) * rh;
        g.setColour (d == 1 ? HellgateLookAndFeel::kCrimsonGlow : HellgateLookAndFeel::kCyberWhite);
        g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        g.drawText (names[d], juce::Rectangle<float> (inner.getX(), y, kLblW - 4.0f, rh), juce::Justification::centredLeft);

        for (int s = 0; s < 16; ++s)
        {
            auto cell = juce::Rectangle<float> (grid.getX() + static_cast<float> (s) * cw, y, cw, rh).reduced (1.8f, 2.0f);
            const bool on = processor.drumSeq.getHit (d, s);
            const bool play = (s == live);
            if (on) g.setColour (play ? HellgateLookAndFeel::kCyberAmber : (s % 4 == 0 ? HellgateLookAndFeel::kCrimsonGlow : HellgateLookAndFeel::kCrimsonCore));
            else    g.setColour (play ? juce::Colour (0xff3a181e) : (s % 4 == 0 ? juce::Colour (0xff1d1215) : juce::Colour (0xff130c0e)));
            g.fillRoundedRectangle (cell, 2.5f);
            if (play) { g.setColour (HellgateLookAndFeel::kCyberWhite); g.drawRoundedRectangle (cell, 2.5f, 1.2f); }
        }
    }
}

void HgDrumMatrix::handleCell (juce::Point<float> pos, bool isDown)
{
    const auto grid = getLocalBounds().toFloat().reduced (6.0f, 4.0f).withTrimmedLeft (92.0f);
    if (! grid.contains (pos)) return;
    const int s = juce::jlimit (0, 15, static_cast<int> ((pos.x - grid.getX()) / (grid.getWidth() / 16.0f)));
    const int d = juce::jlimit (0, 7,  static_cast<int> ((pos.y - grid.getY()) / (grid.getHeight() / 8.0f)));
    if (isDown) { paintVal = ! processor.drumSeq.getHit (d, s); processor.drumSeq.setHit (d, s, paintVal); lastPad = d; lastStep = s; repaint(); }
    else if (d != lastPad || s != lastStep) { processor.drumSeq.setHit (d, s, paintVal); lastPad = d; lastStep = s; repaint(); }
}

//==============================================================================
// HgPresetOverlay (Dynamic Factory + User Counter & 1-Click Favorites)
//==============================================================================
HgPresetOverlay::HgPresetOverlay (HellgateAudioProcessor& p, std::function<void()> onClosed)
    : processor (p), closeCallback (std::move (onClosed))
{
    closeBtn.setColour (juce::TextButton::buttonColourId, HellgateLookAndFeel::kCrimsonCore);
    closeBtn.setTooltip ("Close Preset Manager");
    closeBtn.onClick = [this]() { if (closeCallback) closeCallback(); };
    addAndMakeVisible (closeBtn);

    searchBox.setTextToShowWhenEmpty ("Search by name, category or tag (e.g. Brutal, Mystical, Acid, Frost, Shimmer)...", HellgateLookAndFeel::kCyberDim);
    searchBox.onTextChange = [this]() { rebuildFilteredList(); };
    addAndMakeVisible (searchBox);

    auto styleF = [] (juce::TextButton& b) { b.setClickingTogglesState (true); b.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff181013)); b.setColour (juce::TextButton::buttonOnColourId, HellgateLookAndFeel::kCrimsonCore); };
    styleF (favFilterBtn); styleF (userFilterBtn);
    favFilterBtn.setTooltip ("Show only starred Favorite presets");
    userFilterBtn.setTooltip ("Show only your saved .hgate User presets");
    favFilterBtn.onClick  = [this]() { favoritesOnly = favFilterBtn.getToggleState(); rebuildFilteredList(); };
    userFilterBtn.onClick = [this]() { userOnly = userFilterBtn.getToggleState(); rebuildFilteredList(); };
    addAndMakeVisible (favFilterBtn); addAndMakeVisible (userFilterBtn);

    for (const auto& c : Hellgate::getPresetCategories())
    {
        auto b = std::make_unique<juce::TextButton> (c);
        b->onClick = [this, c]() { selectedCategory = c; processor.setBrowseCategory (c); rebuildFilteredList(); };
        addAndMakeVisible (*b); catButtons.push_back (std::move (b));
    }

    listBox.setRowHeight (28);
    listBox.setColour (juce::ListBox::backgroundColourId, juce::Colour (0xff0b080a));
    addAndMakeVisible (listBox);

    saveNameBox.setTextToShowWhenEmpty ("New User Preset Name...", HellgateLookAndFeel::kCyberDim);
    for (const auto& c : Hellgate::getPresetCategories()) if (c != "All") saveCatBox.addItem (c, saveCatBox.getNumItems() + 1);
    saveCatBox.setSelectedId (1);
    saveBtn.setColour (juce::TextButton::buttonColourId, HellgateLookAndFeel::kCrimsonCore);
    saveBtn.setTooltip ("Save current sound as a .hgate User Preset");
    saveBtn.onClick = [this]()
    {
        auto nm = saveNameBox.getText().trim(); if (nm.isEmpty()) nm = Hellgate::PresetManager::generateCyberName();
        if (processor.saveHellgatePreset (nm, saveCatBox.getText(), { "Hellectro", "User" }, false))
        {
            statusLabel.setText ("Saved: " + nm + ".hgate", juce::dontSendNotification);
            saveNameBox.clear();
            refreshEntries();
        }
    };
    addAndMakeVisible (saveNameBox); addAndMakeVisible (saveCatBox); addAndMakeVisible (saveBtn);
    statusLabel.setColour (juce::Label::textColourId, HellgateLookAndFeel::kCrimsonGlow);
    statusLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (statusLabel);
    refreshEntries();
}

void HgPresetOverlay::refreshEntries()
{
    allEntries = processor.presetManager.scanAllPresets();
    selectedCategory = processor.getBrowseCategory();
    rebuildFilteredList();
}

void HgPresetOverlay::rebuildFilteredList()
{
    filteredEntries.clear();
    const auto q = searchBox.getText().trim().toLowerCase();
    for (const auto& e : allEntries)
    {
        if (selectedCategory != "All" && e.category != selectedCategory) continue;
        if (favoritesOnly && ! e.isFavorite) continue;
        if (userOnly && e.isFactory) continue;
        if (q.isNotEmpty())
        {
            const bool matchName = e.name.toLowerCase().contains (q);
            const bool matchCat  = e.category.toLowerCase().contains (q);
            const bool matchTag  = e.tags.joinIntoString (" ").toLowerCase().contains (q);
            if (! matchName && ! matchCat && ! matchTag) continue;
        }
        filteredEntries.push_back (e);
    }

    const auto& cats = Hellgate::getPresetCategories();
    for (size_t i = 0; i < catButtons.size() && i < static_cast<size_t> (cats.size()); ++i)
    {
        const auto& c = cats[static_cast<int> (i)];
        int cnt = 0;
        for (const auto& e : allEntries) if (c == "All" || e.category == c) ++cnt;
        const bool sel = (c == selectedCategory);
        catButtons[i]->setButtonText (c + "  (" + juce::String (cnt) + ")");
        catButtons[i]->setColour (juce::TextButton::buttonColourId, sel ? HellgateLookAndFeel::kCrimsonCore : juce::Colour (0xff150e11));
        catButtons[i]->setColour (juce::TextButton::textColourOffId, sel ? HellgateLookAndFeel::kCyberWhite : HellgateLookAndFeel::kCyberDim);
    }
    listBox.updateContent();
    statusLabel.setText ("Showing " + juce::String (filteredEntries.size()) + " of " + juce::String (allEntries.size()) + " presets", juce::dontSendNotification);
    repaint();
}

void HgPresetOverlay::loadEntry (const Hellgate::PresetEntry& e)
{
    if (e.isFactory) processor.loadFactoryPreset (e.factoryIdx); else processor.loadHellgatePresetFile (e.file);
    if (closeCallback) closeCallback();
}

void HgPresetOverlay::showUserMenu (const Hellgate::PresetEntry& e)
{
    if (e.isFactory) return;
    juce::PopupMenu m;
    m.addItem (1, e.isFavorite ? "Remove Favorite" : "Mark Favorite");
    m.addItem (2, "Delete User Preset");
    m.showMenuAsync (juce::PopupMenu::Options(), [this, e] (int r)
    {
        if (r == 1) { Hellgate::PresetManager::toggleUserPresetFavorite (e.file); refreshEntries(); }
        else if (r == 2) { e.file.deleteFile(); refreshEntries(); }
    });
}

void HgPresetOverlay::Model::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool sel)
{
    if (row < 0 || row >= static_cast<int> (owner.filteredEntries.size())) return;
    const auto& e = owner.filteredEntries[static_cast<size_t> (row)];
    g.fillAll (sel ? HellgateLookAndFeel::kDarkCrimson : (row % 2 == 0 ? juce::Colour (0xff110c0e) : juce::Colour (0xff171013)));

    // Clickable 5-pointed Favorite Star
    juce::Path star;
    const float cx = 14.0f, cy = static_cast<float> (h) * 0.5f;
    for (int i = 0; i < 10; ++i)
    {
        const float a = -juce::MathConstants<float>::halfPi + static_cast<float> (i) * juce::MathConstants<float>::pi / 5.0f;
        const float r = (i % 2 == 0) ? 6.2f : 2.7f;
        if (i == 0) star.startNewSubPath (cx + std::cos (a) * r, cy + std::sin (a) * r);
        else        star.lineTo (cx + std::cos (a) * r, cy + std::sin (a) * r);
    }
    star.closeSubPath();
    if (e.isFavorite) { g.setColour (HellgateLookAndFeel::kCrimsonGlow); g.fillPath (star); }
    else              { g.setColour (HellgateLookAndFeel::kCyberDim.withAlpha (0.55f)); g.strokePath (star, juce::PathStrokeType (1.0f)); }

    g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    g.setColour (e.isFactory ? HellgateLookAndFeel::kCyberWhite : HellgateLookAndFeel::kCyberAmber);
    g.drawText (e.name, 30, 0, w / 2 - 30, h, juce::Justification::centredLeft, true);
    g.setColour (HellgateLookAndFeel::kCrimsonGlow);
    g.setFont (juce::Font (juce::FontOptions (11.0f)));
    g.drawText (e.category, w / 2, 0, 190, h, juce::Justification::centredLeft, true);
    g.setColour (HellgateLookAndFeel::kCyberDim);
    g.drawText (e.tags.joinIntoString ("  #"), w / 2 + 195, 0, w - (w / 2 + 205), h, juce::Justification::centredLeft, true);
}

void HgPresetOverlay::Model::listBoxItemClicked (int row, const juce::MouseEvent& e)
{
    if (row < 0 || row >= static_cast<int> (owner.filteredEntries.size())) return;
    const auto entry = owner.filteredEntries[static_cast<size_t> (row)];
    if (! e.mods.isPopupMenu() && e.x < 28)
    {
        if (entry.isFactory) Hellgate::PresetManager::toggleFactoryFavorite (entry.factoryIdx);
        else                 Hellgate::PresetManager::toggleUserPresetFavorite (entry.file);
        owner.refreshEntries();
        return;
    }
    if (e.mods.isPopupMenu() && ! entry.isFactory) owner.showUserMenu (entry);
    else                                           owner.loadEntry (entry);
}

void HgPresetOverlay::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xe6060405));
    auto panel = getLocalBounds().reduced (40, 30).toFloat();
    g.setColour (HellgateLookAndFeel::kCarbonPanel);
    g.fillRoundedRectangle (panel, 6.0f);
    g.setColour (HellgateLookAndFeel::kCrimsonCore);
    g.drawRoundedRectangle (panel, 6.0f, 1.5f);

    int nF = 0, nU = 0; for (const auto& e : allEntries) if (e.isFactory) ++nF; else ++nU;
    g.setColour (HellgateLookAndFeel::kCrimsonGlow);
    g.setFont (juce::Font (juce::FontOptions (15.5f, juce::Font::bold)));
    g.drawText ("HELLGATE // PRESET MANAGER (" + juce::String (nF) + " FACTORY + " + juce::String (nU) + " .HGATE USER) - CLICK STAR TO FAVORITE",
                static_cast<int> (panel.getX() + 16), static_cast<int> (panel.getY() + 12), 860, 24, juce::Justification::centredLeft);
}

void HgPresetOverlay::resized()
{
    auto b = getLocalBounds().reduced (56, 44);
    auto top = b.removeFromTop (30);
    closeBtn.setBounds (top.removeFromRight (96));
    b.removeFromTop (12);

    // Clean 2-Column Preset Browser: Left Sidebar (Categories + Filters), Right Main Area (Search + List + Save)
    auto sidebar = b.removeFromLeft (245);
    b.removeFromLeft (14);

    auto filterRow = sidebar.removeFromBottom (30);
    sidebar.removeFromBottom (8);
    favFilterBtn.setBounds  (filterRow.removeFromLeft (filterRow.getWidth() / 2).reduced (1, 0));
    userFilterBtn.setBounds (filterRow.reduced (1, 0));

    const int catH = juce::jmin (34, sidebar.getHeight() / juce::jmax (1, static_cast<int> (catButtons.size())));
    for (auto& cb : catButtons)
        cb->setBounds (sidebar.removeFromTop (catH).reduced (0, 2));

    auto searchRow = b.removeFromTop (30);
    statusLabel.setBounds (searchRow.removeFromRight (240));
    searchRow.removeFromRight (8);
    searchBox.setBounds (searchRow);
    b.removeFromTop (10);

    auto saveRow = b.removeFromBottom (30);
    b.removeFromBottom (10);
    saveBtn.setBounds     (saveRow.removeFromRight (120)); saveRow.removeFromRight (6);
    saveCatBox.setBounds  (saveRow.removeFromRight (230)); saveRow.removeFromRight (6);
    saveNameBox.setBounds (saveRow);
    listBox.setBounds (b);
}

//==============================================================================
// HgHelpOverlay (Pure 7-Bit ASCII English Quick Reference)
//==============================================================================
HgHelpOverlay::HgHelpOverlay (std::function<void()> onClosed) : closeCallback (std::move (onClosed))
{
    closeBtn.setColour (juce::TextButton::buttonColourId, HellgateLookAndFeel::kCrimsonCore);
    closeBtn.onClick = [this]() { if (closeCallback) closeCallback(); };
    addAndMakeVisible (closeBtn);

    helpText.setMultiLine (true); helpText.setReadOnly (true); helpText.setScrollbarsShown (true); helpText.setCaretVisible (false);
    helpText.setFont (juce::Font (juce::FontOptions (13.2f)));
    helpText.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff0c080a));
    helpText.setColour (juce::TextEditor::textColourId, HellgateLookAndFeel::kCyberWhite);
    helpText.setText (
        "HELLGATE 2.0 // DARK ELECTRO & AGGROTECH HYBRID VA + WAVETABLE SYNTH - QUICK REFERENCE\n"
        "=======================================================================================\n\n"
        "1. TAB 1 - HYBRID [VA] POLYBLEP + [WT] WAVETABLE OSCILLATORS & 8-MODE FILTER\n"
        "   - OSC 1 & OSC 2: 10 Pure Virtual-Analog PolyBLEP waveforms ([VA] Hypersaws, Sync, PWM,\n"
        "     Acid 303) + 14 Bandlimited Mipmapped Wavetables ([WT] Choirs, Organ, Strings, Saw-Fold,\n"
        "     Digital Cold Buzz, Industrial Iron), plus Sub-Octave Sine/Square beefy Sub-Oscillator!\n"
        "   - UNISON & WARP: Asymmetric Stereo Unison (up to 14x Hypersaw!), Real-Time Warp Modes\n"
        "     (Sync, Bend +/-, Mirror, Asym/PWM, FM) & Analog Pitch Drift.\n"
        "   - 8-MODE FILTER BANK: Warm Analog LP 24dB, Crisp Silk LP 12dB, 4x OS TB-303 Diode 18dB,\n"
        "     Clean HP 12dB, Smooth Bandpass, K35 Scream LP (2x OS nonlinear Sallen-Key), 3-Band\n"
        "     Gothic Formant & Cold Comb Resonator.\n\n"
        "2. TAB 2 - DUAL LFOs, 12-TARGET MOD MATRIX, GLIDE & PITCH BEND\n"
        "   - LFO 1 & LFO 2: 6 waveforms, DAW Sync or Free Hz, Key Retrigger & 2 Destinations each.\n"
        "   - MOD ENVELOPE & 4 MACROS: Dark/Cold, Aggro, Motion & Space performance macros.\n"
        "   - SEQ GLIDE: Global header switch gates portamento during Seq/Arp while normal MIDI\n"
        "     playing always respects Glide ms.\n\n"
        "3. TAB 3 - ADJUSTABLE 2..16 STEP TRANCE GATE, DARK ARP/SEQ & GLITCH SEQ\n"
        "   - STEP COUNT (2..16): Independently set active steps (2 to 16) on Trance Gate, Pitch Seq\n"
        "     & Glitch Seq for tight 2-note/4-note EBM bass hooks, 8-step loops or 12-step polyrhythms!\n"
        "   - DARK SCALES, GATE % & SWING: Randomize sequences in Dark Phrygian, Harmonic Minor,\n"
        "     EBM Octave/5th, Locrian Tritone or Natural Minor; dial tight staccato Gate % & Swing,\n"
        "     and drag-and-drop any Synth Pitch Sequence directly to your DAW via DRAG MIDI!\n\n"
        "4. TAB 4 - 8-PART AGGROTECH DRUMS (400 MODELS) & 8x16 SEQUENCER\n"
        "   - Enable 'DRUM KIT MODE' in the header to play all 8 Aggrotech drums via MIDI (C2-G2).\n"
        "   - DRAG MIDI exports the 8x16 Aggrotech drum pattern directly onto a DAW MIDI track.\n\n"
        "5. TAB 5 - 4x OS SATURATION, 6-STAGE DARK PHASER, HYPER-CHORUS, TAPE DELAY & DATTORRO REVERB\n"
        "   - 4x Oversampled 6-Mode Saturation, 6-Stage Dark Stereo Phaser, 3-Phase Hyper-Chorus,\n"
        "     Beat-Locked Modulated Tape Ping-Pong Delay (with transient ducking), Dattorro Modulated\n"
        "     Figure-8 Cathedral Reverb (+12 ST Shimmer + Pre-Delay), 3-Band EQ, Ducker & LR4 OTT.\n\n"
        "6. FACTORY PRESETS, FAVORITES, RANDOMIZERS & MIDI LEARN\n"
        "   - SEQ / ARP, TRANCE GATE, GLITCH SEQ & SEQ GLIDE stay locked when browsing presets.\n"
        "   - Right-click any rotary knob for MIDI Learn; double-click to reset to default.\n"
    );
    addAndMakeVisible (helpText);
}

void HgHelpOverlay::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xe6060405));
    auto panel = getLocalBounds().reduced (64, 44).toFloat();
    g.setColour (HellgateLookAndFeel::kCarbonPanel); g.fillRoundedRectangle (panel, 6.0f);
    g.setColour (HellgateLookAndFeel::kCrimsonCore); g.drawRoundedRectangle (panel, 6.0f, 1.5f);
    g.setColour (HellgateLookAndFeel::kCrimsonGlow);
    g.setFont (juce::Font (juce::FontOptions (16.0f, juce::Font::bold)));
    g.drawText ("H E L L G A T E // HELP & QUICK REFERENCE",
                static_cast<int> (panel.getX() + 18), static_cast<int> (panel.getY() + 14), 600, 24, juce::Justification::centredLeft);
}

void HgHelpOverlay::resized()
{
    auto b = getLocalBounds().reduced (82, 58);
    auto top = b.removeFromTop (30); closeBtn.setBounds (top.removeFromRight (96));
    b.removeFromTop (12); helpText.setBounds (b);
}

//==============================================================================
// HellgateMainContentView
//==============================================================================
HellgateMainContentView::HellgateMainContentView (HellgateAudioProcessor& p, std::function<void (float)> onZoom)
    : processor (p), zoomCallback (std::move (onZoom)), gateGrid (p), synthSeqGrid (p), glitchGrid (p), drumMatrix (p), miniKeyboard (p)
{
    setLookAndFeel (&lnf);

    // Header
    auto styleArr = [this] (juce::TextButton& b, int d) { b.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1a1014)); b.onClick = [this, d]() { processor.stepPreset (d); refreshHeaderLabels(); repaint(); }; addAndMakeVisible (b); };
    styleArr (prevPresetBtn, -1); styleArr (nextPresetBtn, 1);

    presetBarBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff120b0e));
    presetBarBtn.onClick = [this]() { presetOverlay->refreshEntries(); presetOverlay->setVisible (true); presetOverlay->toFront (true); };
    addAndMakeVisible (presetBarBtn);

    quickSaveBtn.setColour (juce::TextButton::buttonColourId, LNF::kDarkCrimson);
    quickSaveBtn.onClick = [this]() { if (processor.quickSaveCurrentPreset()) { quickSaveFlash = 34; quickSaveBtn.setButtonText ("SAVED!"); refreshHeaderLabels(); } };
    addAndMakeVisible (quickSaveBtn);

    midiLearnBannerBtn.setColour (juce::TextButton::buttonColourId, LNF::kCrimsonCore);
    midiLearnBannerBtn.onClick = [this]() { processor.cancelMidiLearn(); midiLearnBannerBtn.setVisible (false); };
    addChildComponent (midiLearnBannerBtn);

    abToggleBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1a1014));
    abToggleBtn.onClick = [this]() { processor.toggleABSlot(); abToggleBtn.setButtonText (processor.isSlotBActive() ? "A/B: B" : "A/B: A"); };
    abCopyBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1a1014));
    abCopyBtn.onClick = [this]() { processor.copyToOtherABSlot(); };
    addAndMakeVisible (abToggleBtn); addAndMakeVisible (abCopyBtn);

    setupToggle (kitModeTog,     "kitMode", "DRUM KIT MODE");
    setupToggle (glideOnTog,     "glideOn", "SEQ GLIDE");
    setupToggle (headerSeqOnTog, "seqOn",   "SEQ ON");

    helpBtn.setColour (juce::TextButton::buttonColourId, LNF::kDarkCrimson);
    helpBtn.setColour (juce::TextButton::textColourOffId, LNF::kCrimsonGlow);
    helpBtn.onClick = [this]() { if (helpOverlay != nullptr) { helpOverlay->setVisible (! helpOverlay->isVisible()); if (helpOverlay->isVisible()) helpOverlay->toFront (true); } };
    addAndMakeVisible (helpBtn);

    for (int z : { 75, 90, 100, 125, 150, 175, 200 }) zoomBox.addItem (juce::String (z) + "%", z);
    zoomBox.setSelectedId (100, juce::dontSendNotification);
    zoomBox.onChange = [this]() { if (zoomCallback) zoomCallback (static_cast<float> (zoomBox.getSelectedId()) * 0.01f); };
    addAndMakeVisible (zoomBox);

    // Direct 2-Row 1-Click Randomizer Strip (Instant Access + Musical MUTATE + UNDO)
    auto sRnd = [this] (juce::TextButton& b, juce::Colour c, std::function<void()> fn)
    {
        b.setColour (juce::TextButton::buttonColourId, c);
        b.onClick = [this, f = std::move (fn)]() { f(); refreshHeaderLabels(); repaint(); };
        addAndMakeVisible (b);
    };
    const juce::Colour cRnd (LNF::kDarkCrimson);
    sRnd (rndBrutalBtn, cRnd,              [this]() { processor.rndLead();         selectTab (0); });
    sRnd (rndMysticBtn, cRnd,              [this]() { processor.rndMysticalLead(); selectTab (0); });
    sRnd (rndBassBtn,   cRnd,              [this]() { processor.rndBass();         selectTab (0); });
    sRnd (rndRevBtn,    cRnd,              [this]() { processor.rndReverseBass();  selectTab (0); gateGrid.repaint(); });
    sRnd (rndAcidBtn,   cRnd,              [this]() { processor.rndAcid();         selectTab (0); });
    sRnd (rndPadBtn,    cRnd,              [this]() { processor.rndCyberPad();     selectTab (0); });

    sRnd (rndGateBtn,   cRnd,              [this]() { processor.rndGatePad();      selectTab (2); gateGrid.repaint(); });
    sRnd (rndChoirBtn,  cRnd,              [this]() { processor.rndDarkPad();      selectTab (0); });
    sRnd (rndArpBtn,    cRnd,              [this]() { processor.rndArpSeq();       selectTab (2); synthSeqGrid.repaint(); });
    sRnd (rndFxBtn,     cRnd,              [this]() { processor.rndCyberFx();      selectTab (0); });
    sRnd (rndKitBtn,    cRnd,              [this]() { processor.rndDrumKit();      selectTab (3); });
    sRnd (rndBeatBtn,   cRnd,              [this]() { processor.rndDrumSeq();      selectTab (3); drumMatrix.repaint(); });
    sRnd (mutateBtn,    LNF::kCrimsonCore, [this]() { processor.mutatePatch(); });
    sRnd (undoBtn,      juce::Colour (0xff1a1418), [this]() { processor.undoLastChange(); });

    // 5 Clean Tabs (incl. LFO/Macros & DS Thorn Glitch Sequencer!)
    static const char* kTabs[5] = { "1 // SYNTH & FILTER", "2 // LFO & MACROS", "3 // GATE, ARP & GLITCH", "4 // AGGRO DRUMS (8x16)", "5 // EQ, DUCKER & FX" };
    for (int i = 0; i < 5; ++i)
    {
        tabButtons[static_cast<size_t> (i)].setButtonText (kTabs[i]);
        tabButtons[static_cast<size_t> (i)].onClick = [this, i]() { selectTab (i); };
        addAndMakeVisible (tabButtons[static_cast<size_t> (i)]);
    }

    const juce::StringArray syncDivs { "1/32", "1/16", "1/8T", "1/8", "1/8D", "1/4", "1/2", "1/1" };

    // Tab 0: Dual Wavetable + Unison + Warp + 8-Mode Studio Filter
    setupCombo (osc1WaveCmb,     "osc1Wave",     "OSC 1 WAVETABLE", Hellgate::getOscWaveNames());
    setupCombo (osc1WarpModeCmb, "osc1WarpMode", "WARP MODE",       Hellgate::getWarpModeNames());
    setupKnob  (osc1WtPosKnob,   "osc1WtPos",    "WT POS",          LNF::kCyberAmber);
    setupKnob  (osc1WarpKnob,    "osc1WarpAmt",  "WARP",            LNF::kCrimsonGlow);
    setupKnob  (osc1UniKnob,     "osc1Unison",   "UNISON",          LNF::kCyberWhite);
    setupKnob  (osc1DetKnob,     "osc1Detune",   "DETUNE",          LNF::kCrimsonGlow);
    setupKnob  (osc1SprKnob,     "osc1Spread",   "SPREAD",          LNF::kCyberAmber);
    setupKnob  (osc1MixKnob,     "osc1Mix",      "OSC 1 LVL",       LNF::kCrimsonCore);

    setupCombo (osc2WaveCmb,     "osc2Wave",     "OSC 2 WAVETABLE", Hellgate::getOscWaveNames());
    setupKnob  (osc2WtPosKnob,   "osc2WtPos",    "WT POS",          LNF::kCyberAmber);
    setupKnob  (osc2SemiKnob,    "osc2Semi",     "SEMI",            LNF::kCyberWhite);
    setupKnob  (osc2FineKnob,    "osc2Fine",     "FINE",            LNF::kCyberDim);
    setupKnob  (osc2UniKnob,     "osc2Unison",   "UNISON",          LNF::kCyberWhite);
    setupKnob  (osc2DetKnob,     "osc2Detune",   "DETUNE",          LNF::kCrimsonGlow);
    setupKnob  (osc2MixKnob,     "osc2Mix",      "OSC 2 LVL",       LNF::kCrimsonCore);
    setupKnob  (driftKnob,       "analogDrift",  "DRIFT",           LNF::kCyberAmber);
    setupKnob  (fmKnob,          "fmAmt",        "FM",              LNF::kCyberAmber);
    setupKnob  (ringModKnob,     "ringModAmt",   "RING",            LNF::kCrimsonGlow);
    setupKnob  (subMixKnob,      "subMix",       "SUB",             LNF::kCrimsonCore);
    setupKnob  (noiseMixKnob,    "noiseMix",     "NOISE",           LNF::kCyberDim);

    setupCombo  (fltModeCmb,      "fltMode",     "FILTER MODE",  Hellgate::getFilterModeNames());
    setupCombo  (chordModeCmb,    "chordMode",   "DARK CHORD",   Hellgate::getChordModeNames());
    setupToggle (oscRetrigTog,    "oscRetrig",   "PHASE RETRIG");
    setupKnob   (fltCutKnob,      "fltCut",      "CUTOFF",       LNF::kCrimsonGlow);
    setupKnob   (fltResKnob,      "fltRes",      "RESO",         LNF::kCyberAmber);
    setupKnob   (fltDrvKnob,      "fltDrive",    "DRIVE",        LNF::kCrimsonCore);
    setupKnob   (fltEnvKnob,      "fltEnvAmt",   "FLT ENV",      LNF::kCyberWhite);
    setupKnob   (fltKeyTrackKnob, "fltKeyTrack", "KEYTRK",       LNF::kCrimsonGlow);
    setupKnob   (pitchEnvKnob,    "pitchEnvAmt", "PITCH ENV",    LNF::kCyberAmber);

    setupKnob (ampAKnob, "ampA", "AMP A", LNF::kCyberWhite); setupKnob (ampDKnob, "ampD", "AMP D", LNF::kCyberWhite);
    setupKnob (ampSKnob, "ampS", "AMP S", LNF::kCyberWhite); setupKnob (ampRKnob, "ampR", "AMP R", LNF::kCrimsonGlow);
    setupKnob (fltAKnob, "fltA", "FLT A", LNF::kCyberAmber); setupKnob (fltDKnob, "fltD", "FLT D", LNF::kCyberAmber);
    setupKnob (fltSKnob, "fltS", "FLT S", LNF::kCyberAmber); setupKnob (fltRKnob, "fltR", "FLT R", LNF::kCyberAmber);

    // Tab 1: Sylenth1 / Vanguard Dual LFOs, Mod Envelope, Glide & Pitch Bend
    setupCombo  (lfo1WaveCmb,   "lfo1Wave",    "LFO 1 WAVE",  Hellgate::getLfoWaveNames());
    setupToggle (lfoSyncTog,    "lfoSync",     "SYNC");
    setupToggle (lfo1RetrigTog, "lfo1Retrig",  "RETRIG");
    setupCombo  (lfoDivCmb,     "lfoDiv",      "LFO 1 DIV",   syncDivs);
    setupKnob   (lfoRateKnob,   "lfoRate",     "LFO 1 Hz",    LNF::kCyberWhite);
    setupCombo  (lfo1Dest1Cmb,  "lfo1Dest1",   "DEST A",      Hellgate::getModDestNames());
    setupKnob   (lfoAmtKnob,    "lfoAmt",      "AMT A",       LNF::kCrimsonGlow);
    setupCombo  (lfo1Dest2Cmb,  "lfo1Dest2",   "DEST B",      Hellgate::getModDestNames());
    setupKnob   (lfoPitchKnob,  "lfoPitchAmt", "AMT B",       LNF::kCyberAmber);

    setupCombo  (lfo2WaveCmb,   "lfo2Wave",    "LFO 2 WAVE",  Hellgate::getLfoWaveNames());
    setupToggle (lfo2SyncTog,   "lfo2Sync",    "SYNC");
    setupToggle (lfo2RetrigTog, "lfo2Retrig",  "RETRIG");
    setupCombo  (lfo2DivCmb,    "lfo2Div",     "LFO 2 DIV",   syncDivs);
    setupKnob   (lfo2RateKnob,  "lfo2Rate",    "LFO 2 Hz",    LNF::kCyberWhite);
    setupCombo  (lfo2Dest1Cmb,  "lfo2Dest1",   "DEST A",      Hellgate::getModDestNames());
    setupKnob   (lfo2Amt1Knob,  "lfo2Amt1",    "AMT A",       LNF::kCyberAmber);
    setupCombo  (lfo2Dest2Cmb,  "lfo2Dest2",   "DEST B",      Hellgate::getModDestNames());
    setupKnob   (lfo2Amt2Knob,  "lfo2Amt2",    "AMT B",       LNF::kCrimsonGlow);

    setupCombo  (modEnvDestCmb,   "modEnvDest",    "MOD ENV DEST", Hellgate::getModDestNames());
    setupKnob   (modEnvAKnob,     "modEnvA",       "MOD ATK",      LNF::kCyberWhite);
    setupKnob   (modEnvDKnob,     "modEnvD",       "MOD DEC",      LNF::kCyberAmber);
    setupKnob   (modEnvAmtKnob,   "modEnvAmt",     "MOD AMT",      LNF::kCrimsonGlow);
    setupKnob   (macDarkColdKnob, "macroDarkCold", "DARK/COLD",    LNF::kCyberWhite);
    setupKnob   (macAggroKnob,    "macroAggro",    "AGGRO",        LNF::kCrimsonGlow);
    setupKnob   (macMotionKnob,   "macroMotion",   "MOTION",       LNF::kCyberAmber);
    setupKnob   (macSpaceKnob,    "macroSpace",    "SPACE",        LNF::kCrimsonCore);

    setupToggle (monoLegatoTog, "monoLegato",  "MONO / LEGATO");
    setupKnob   (glideKnob,     "glideMs",     "GLIDE ms",     LNF::kCrimsonGlow);
    setupKnob   (pbRangeKnob,   "pbRange",     "PB RANGE",     LNF::kCyberAmber);
    setupCombo  (mwDestCmb,     "mwDest",      "MOD WHEEL ->", Hellgate::getModWheelDestNames());
    setupKnob   (mwAmtKnob,     "mwAmt",       "MW DEPTH",     LNF::kCyberWhite);
    setupKnob   (velToFltKnob,  "velToFlt",    "VEL -> FLT",   LNF::kCrimsonCore);

    // Tab 2: Trance Gate, Arp/Seq & Glitch Sequencer (Adjustable 2..16 Steps)
    setupToggle (gateOnTog,      "gateOn",     "TRANCE GATE ON");
    setupKnob   (gateStepsKnob,  "gateSteps",  "STEPS",      LNF::kCyberWhite);
    setupCombo  (gateDivCmb,     "gateDiv",    "GATE DIV",   syncDivs);
    setupKnob   (gateDepthKnob,  "gateDepth",  "DEPTH",      LNF::kCrimsonGlow);
    setupKnob   (gateLenKnob,    "gateLen",    "LENGTH",     LNF::kCyberAmber);
    setupKnob   (gateSmoothKnob, "gateSmooth", "SMOOTH",     LNF::kCyberWhite);
    setupKnob   (gatePanKnob,    "gatePan",    "PAN",        LNF::kCrimsonCore);
    auto wireGP = [this] (juce::TextButton& b, int idx) { b.setColour (juce::TextButton::buttonColourId, idx < 0 ? LNF::kDarkCrimson : juce::Colour (0xff1c1014)); b.onClick = [this, idx]() { if (idx < 0) processor.tranceGate.randomize(); else processor.tranceGate.loadPreset (idx); gateGrid.repaint(); }; addAndMakeVisible (b); };
    wireGP (gPre1, 0); wireGP (gPre2, 1); wireGP (gPre3, 2); wireGP (gPre4, 3); wireGP (gPreRnd, -1);
    addAndMakeVisible (gateGrid);

    setupToggle (arpOnTog,      "arpOn",      "ARPEGGIATOR");
    setupToggle (seqOnTog,      "seqOn",      "PITCH SEQ");
    setupToggle (dawSyncTog,    "dawSync",    "DAW SYNC");
    setupCombo  (seqScaleCmb,   "seqScale",   "DARK SCALE", Hellgate::getSeqScaleNames());
    setupCombo  (arpModeCmb,    "arpMode",    "ARP MODE",   { "Up", "Down", "Up/Down", "Random" });
    setupCombo  (seqDivCmb,     "seqDiv",     "SEQ DIV",    syncDivs);
    setupKnob   (seqStepsKnob,  "seqSteps",   "STEPS",      LNF::kCyberWhite);
    setupKnob   (seqGateKnob,   "seqGateLen", "GATE %",     LNF::kCrimsonGlow);
    setupKnob   (seqSwingKnob,  "seqSwing",   "SWING",      LNF::kCyberAmber);
    setupKnob   (arpOctKnob,    "arpOct",     "OCTAVES",    LNF::kCrimsonCore);
    setupKnob   (manualBpmKnob, "manualBpm",  "BPM",        LNF::kCyberAmber);
    auto wireSP = [this] (juce::TextButton& b, int idx)
    {
        b.setColour (juce::TextButton::buttonColourId, idx < 0 ? LNF::kDarkCrimson : juce::Colour (0xff1c1014));
        b.onClick = [this, idx]()
        {
            if (idx < 0)
            {
                const int sc  = static_cast<int> (processor.apvts.getRawParameterValue ("seqScale")->load());
                const int nSt = juce::jlimit (2, 16, static_cast<int> (std::lround (processor.apvts.getRawParameterValue ("seqSteps")->load())));
                processor.synthSeq.randomize (sc, nSt);
            }
            else
            {
                processor.synthSeq.loadPreset (idx);
            }
            synthSeqGrid.repaint();
        };
        addAndMakeVisible (b);
    };
    wireSP (sPre1, 0); wireSP (sPre2, 1); wireSP (sPre3, 2); wireSP (sPre4, 3); wireSP (sPreRnd, -1);

    seqDragMidiBtn.setColour (juce::TextButton::buttonColourId, LNF::kCrimsonCore);
    seqDragMidiBtn.onClick = [this]()
    {
        auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Hellgate_Dark_Sequence.mid");
        tmp.deleteFile();
        const double bpm = processor.getLiveDawBpm() > 20.0
            ? processor.getLiveDawBpm()
            : static_cast<double> (processor.apvts.getRawParameterValue ("manualBpm")->load());
        const int nSt = juce::jlimit (2, 16, static_cast<int> (std::lround (processor.apvts.getRawParameterValue ("seqSteps")->load())));
        const double divBeats = Hellgate::divisionToBeats (static_cast<int> (processor.apvts.getRawParameterValue ("seqDiv")->load()));
        const float gLen = processor.apvts.getRawParameterValue ("seqGateLen")->load() * 0.01f;
        if (processor.synthSeq.exportMidiFile (tmp, bpm, 36, nSt, divBeats, gLen))
            performExternalDragDropOfFiles ({ tmp.getFullPathName() }, false);
    };
    addAndMakeVisible (seqDragMidiBtn);
    addAndMakeVisible (synthSeqGrid);

    // DS Thorn-Style Glitch Sequencer (Adjustable 2..16 Steps)
    setupToggle (glitchOnTog,     "glitchOn",    "GLITCH SEQ ON");
    setupKnob   (glitchStepsKnob, "glitchSteps", "STEPS",      LNF::kCyberWhite);
    setupCombo  (glitchDivCmb,    "glitchDiv",   "GLITCH DIV", syncDivs);
    setupKnob   (glitchMixKnob,    "glitchMix",   "GLITCH MIX", LNF::kCrimsonGlow);
    auto wireGL = [this] (juce::TextButton& b, int idx) { b.setColour (juce::TextButton::buttonColourId, idx < 0 ? LNF::kDarkCrimson : juce::Colour (0xff1c1014)); b.onClick = [this, idx]() { if (idx < 0) processor.glitchSeq.randomize(); else processor.glitchSeq.loadPreset (idx); glitchGrid.repaint(); }; addAndMakeVisible (b); };
    wireGL (glPre1, 0); wireGL (glPre2, 1); wireGL (glPre3, 2); wireGL (glPre4, 3); wireGL (glPreRnd, -1);
    addAndMakeVisible (glitchGrid);

    // Tab 3: 8 Aggrotech Drum Pads + 8x16 Matrix
    setupToggle (drumSeqOnTog,   "drumSeqOn",    "DRUM SEQ ON");
    setupToggle (drumKeyTrigTog, "drumKeyTrig",  "KEY TRIG (NOTE GATE)");
    setupToggle (drumLockTog,    "drumBeatLock", "LOCK BEAT");
    auto wireDP = [this] (juce::TextButton& b, int idx) { b.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1c1014)); b.onClick = [this, idx]() { processor.drumSeq.loadPattern (idx); drumMatrix.repaint(); }; addAndMakeVisible (b); };
    wireDP (dPat1, 0); wireDP (dPat2, 1); wireDP (dPat3, 2); wireDP (dPat4, 3);
    dPatRnd.setColour (juce::TextButton::buttonColourId, LNF::kDarkCrimson);
    dPatRnd.onClick = [this]() { processor.rndDrumSeq(); drumMatrix.repaint(); };
    addAndMakeVisible (dPatRnd);

    dKitRnd.setColour (juce::TextButton::buttonColourId, LNF::kDarkCrimson);
    dKitRnd.onClick = [this]() { processor.rndDrumKitSoundsOnly(); repaint(); };
    addAndMakeVisible (dKitRnd);

    dragMidiBtn.setColour (juce::TextButton::buttonColourId, LNF::kCrimsonCore);
    dragMidiBtn.onClick = [this]()
    {
        auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Hellgate_Aggrotech_Beat.mid");
        tmp.deleteFile();
        const double bpm = processor.getLiveDawBpm() > 20.0 ? processor.getLiveDawBpm() : static_cast<double> (processor.apvts.getRawParameterValue ("manualBpm")->load());
        if (processor.drumSeq.exportMidiFile (tmp, bpm))
            performExternalDragDropOfFiles ({ tmp.getFullPathName() }, false);
    };
    addAndMakeVisible (dragMidiBtn);
    addAndMakeVisible (drumMatrix);

    const auto& pNames = Hellgate::getDrumPadNames();
    const auto& pNotes = Hellgate::getDrumNoteLabels();
    for (int d = 0; d < Hellgate::kNumDrumPads; ++d)
    {
        auto& ui = drumPadUIs[static_cast<size_t> (d)];
        const juce::String dp = "D" + juce::String (d) + "_";
        ui.trigBtn.setButtonText (pNames[d] + " [" + pNotes[d] + "]");
        ui.trigBtn.setColour (juce::TextButton::buttonColourId, d == 1 ? LNF::kDarkCrimson : juce::Colour (0xff1c1215));
        ui.trigBtn.onClick = [this, d]() { processor.triggerDrumPadFromUi (d, 0.96f); };
        addAndMakeVisible (ui.trigBtn);

        ui.rndBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff281016));
        ui.rndBtn.onClick = [this, d]() { processor.rndDrumPad (d); };
        addAndMakeVisible (ui.rndBtn);

        ui.muteBtn.setClickingTogglesState (true); ui.muteBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff160f12)); ui.muteBtn.setColour (juce::TextButton::buttonOnColourId, LNF::kCrimsonCore);
        ui.muteAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, dp + "mute", ui.muteBtn);
        addAndMakeVisible (ui.muteBtn);

        ui.soloBtn.setClickingTogglesState (true); ui.soloBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff160f12)); ui.soloBtn.setColour (juce::TextButton::buttonOnColourId, LNF::kCyberAmber);
        ui.soloAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, dp + "solo", ui.soloBtn);
        addAndMakeVisible (ui.soloBtn);

        ui.modelBox.addItemList (Hellgate::getDrumModelNames (d), 1);
        ui.modelAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, dp + "model", ui.modelBox);
        addAndMakeVisible (ui.modelBox);

        setupKnob (ui.pitchK, dp + "pitch", "PITCH", LNF::kCyberWhite);
        setupKnob (ui.decayK, dp + "decay", "DECAY", LNF::kCrimsonGlow);
        setupKnob (ui.toneK,  dp + "tone",  "TONE",  LNF::kCyberAmber);
        setupKnob (ui.driveK, dp + "drive", "DRIVE", LNF::kCrimsonCore);
        setupKnob (ui.levelK, dp + "level", "LVL",   LNF::kCyberWhite);
    }

    // Tab 4: Saturation, 6-Stage Dark Phaser, Hyper-Chorus, Delay, Cathedral Shimmer & Character
    setupToggle (distOnTog,     "distOn",    "SATURATION ON");
    setupCombo  (distModeCmb,   "distMode",  "SAT MODE",     Hellgate::getDistModeNames());
    setupKnob   (distDriveKnob, "distDrive", "DRIVE dB",     LNF::kCrimsonGlow);
    setupKnob   (distMixKnob,   "distMix",   "SAT MIX",      LNF::kCrimsonCore);
    setupKnob   (phaserMixKnob, "phaserMix", "DARK PHASER",  LNF::kCrimsonGlow);
    setupKnob   (chorusMixKnob, "chorusMix", "HYPER-CHORUS", LNF::kCyberAmber);

    setupToggle (delaySyncTog, "delaySync", "DELAY SYNC");
    setupCombo  (delayDivCmb,  "delayDiv",  "DELAY DIV", syncDivs);
    setupKnob   (delayMsKnob,  "delayMs",  "TIME ms", LNF::kCyberWhite);
    setupKnob   (delayFbKnob,  "delayFb",  "FEEDBACK", LNF::kCrimsonGlow);
    setupKnob   (delayMixKnob, "delayMix", "DLY MIX",  LNF::kCrimsonCore);

    setupKnob   (revSizeKnob,      "revSize",      "REV SIZE",  LNF::kCrimsonGlow);
    setupKnob   (revDampKnob,      "revDamp",      "REV DAMP",  LNF::kCyberDim);
    setupKnob   (revShimmerKnob,   "revShimmer",   "SHIMMER",   LNF::kCyberAmber);
    setupKnob   (revMixKnob,       "revMix",       "REV MIX",   LNF::kCrimsonCore);
    setupKnob   (lowCutKnob,       "lowCutHz",     "LOW CUT",   LNF::kCrimsonGlow);
    setupKnob   (eqLowKnob,        "eqLowDb",      "EQ LOW",    LNF::kCyberAmber);
    setupKnob   (eqMidKnob,        "eqMidDb",      "EQ MID",    LNF::kCyberWhite);
    setupKnob   (eqHighKnob,       "eqHighDb",     "EQ HIGH",   LNF::kCrimsonGlow);
    setupKnob   (analogWarmthKnob, "analogWarmth", "WARMTH",    LNF::kCyberAmber);
    setupKnob   (coldAirKnob,      "coldAir",      "COLD AIR",  LNF::kCyberWhite);
    setupToggle (bassMonoTog,      "bassMono",     "BASS MONO <120Hz");
    setupKnob   (duckAmtKnob,      "duckAmt",      "4/4 DUCK",  LNF::kCrimsonGlow);
    setupKnob   (pumpKnob,         "pumpAmt",      "CLUB PUMP", LNF::kCyberAmber);
    setupKnob   (masterGainKnob,   "masterGain",   "MASTER dB", LNF::kCyberWhite);

    addAndMakeVisible (miniKeyboard);

    presetOverlay = std::make_unique<HgPresetOverlay> (processor, [this]() { presetOverlay->setVisible (false); refreshHeaderLabels(); repaint(); });
    addChildComponent (*presetOverlay);
    helpOverlay = std::make_unique<HgHelpOverlay> ([this]() { helpOverlay->setVisible (false); });
    addChildComponent (*helpOverlay);

    buildCyberTexture();
    applyAllTooltips();
    refreshHeaderLabels();
    selectTab (0);
}

void HellgateMainContentView::buildCyberTexture()
{
    carbonBgTex = juce::Image (juce::Image::RGB, 64, 64, true);
    juce::Graphics g (carbonBgTex);
    g.fillAll (juce::Colour (0xff070507));
    // Diagonal dark carbon weave + subtle crimson micro-grid
    for (int y = 0; y < 64; y += 8)
    {
        for (int x = 0; x < 64; x += 8)
        {
            const bool alt = ((x + y) / 8) % 2 == 0;
            g.setColour (alt ? juce::Colour (0xff0d090b) : juce::Colour (0xff090608));
            g.fillRect (x, y, 7, 7);
        }
    }
    g.setColour (juce::Colour (0x14c81428));
    g.drawLine (0.0f, 32.0f, 64.0f, 32.0f, 0.8f);
    g.drawLine (32.0f, 0.0f, 32.0f, 64.0f, 0.8f);
}

void HellgateMainContentView::applyAllTooltips()
{
    prevPresetBtn.setTooltip ("Load previous preset in active category");
    nextPresetBtn.setTooltip ("Load next preset in active category");
    presetBarBtn.setTooltip ("Open Preset Manager (3,000 Factory Presets, Search, Tags, 1-Click Favorites & User Presets)");
    quickSaveBtn.setTooltip ("Quick-save current patch as a User Preset (.hgate)");
    abToggleBtn.setTooltip ("Toggle between A and B slots for direct comparison");
    abCopyBtn.setTooltip ("Copy active slot into the other A/B slot");
    kitModeTog.btn.setTooltip ("ON: 8-Part Aggrotech Drum Kit (C2-G2) & 8x16 Sequencer | OFF: Polyphonic Synth");
    glideOnTog.btn.setTooltip ("Global Seq/Arp Glide On/Off (preserved across preset changes - normal MIDI playing always uses Glide ms)");
    headerSeqOnTog.btn.setTooltip ("Global Pitch Sequencer On/Off (synced with Tab 3 PITCH SEQ - stays active when browsing presets!)");
    helpBtn.setTooltip ("Open HELLGATE Help & Quick Reference");
    zoomBox.setTooltip ("UI Zoom Scale (75% to 200% HiDPI)");

    rndBrutalBtn.setTooltip ("1-Click Randomize: Brutal Lead / Hypersaw / Sync Saw");
    rndMysticBtn.setTooltip ("1-Click Randomize: Dark & Mystical Lead (Organ, Strings, Choir, Shimmer)");
    rndBassBtn.setTooltip   ("1-Click Randomize: Industrial & EBM Bass");
    rndRevBtn.setTooltip    ("1-Click Randomize: Reverse & Sub Bass");
    rndAcidBtn.setTooltip   ("1-Click Randomize: Authentic TB-303 Diode Acid & Slide");
    rndPadBtn.setTooltip    ("1-Click Randomize: Normal Sustained Dark & Mystical Pad (No Trance Gate)");
    rndGateBtn.setTooltip   ("1-Click Randomize: Fresh Trance Gate pattern on your current sound (enables GATE ON)");
    rndChoirBtn.setTooltip  ("1-Click Randomize: Gothic Choir, Formant Wash & Cold Comb Drone");
    rndArpBtn.setTooltip    ("1-Click Randomize: Fresh Dark Pitch Sequence on your current sound (enables SEQ ON)");
    rndFxBtn.setTooltip     ("1-Click Randomize: Cyber & Dark FX (Siren, Riser, Downlifter, Sub Bomb)");
    rndKitBtn.setTooltip    ("1-Click Randomize: Full 8-Part Aggrotech Drum Kit (400 Models)");
    rndBeatBtn.setTooltip   ("1-Click Randomize: Fresh 8x16 Aggrotech Drum Beat (enables KIT MODE & DRUM SEQ)");
    mutateBtn.setTooltip    ("Musically mutate current timbre, filter, wavetable & FX (+/-8%, never detunes pitch!)");
    undoBtn.setTooltip      ("Undo the last Randomize or Mutate action");

    tabButtons[0].setTooltip ("Tab 1: Hybrid [VA] PolyBLEP + [WT] Wavetable Oscillators (Unison + Warp), 8-Mode Filter & Envelopes");
    tabButtons[1].setTooltip ("Tab 2: Dual Multi-Wave LFOs, 12-Target Mod Matrix, Mod Envelope, Glide/Slide, Pitch Bend & Mod Wheel");
    tabButtons[2].setTooltip ("Tab 3: Adjustable 2..16 Step Trance Gate, Dark Arp / Pitch Sequencer (MIDI Drag) & Glitch Sequencer");
    tabButtons[3].setTooltip ("Tab 4: 8-Part Aggrotech Drum Synthesizer (50 models/pad = 400 sounds) + 8x16 Sequencer & MIDI Drag");
    tabButtons[4].setTooltip ("Tab 5: 4x OS Saturation, 6-Stage Dark Phaser, 3-Phase Hyper-Chorus, Delay, Shimmer Reverb & OTT");

    auto tk = [] (LabeledKnob& k, const juce::String& t) { if (k.slider != nullptr) k.slider->setTooltip (t + "  (Double-click: Reset | Right-click: MIDI Learn)"); };
    osc1WaveCmb.box.setTooltip ("OSC 1 Hybrid Bank (10 [VA] Pure PolyBLEP waveforms + 14 [WT] Bandlimited Wavetables)");
    osc1WarpModeCmb.box.setTooltip ("OSC 1 Real-Time Phase Warp Mode (Clean, Sync, Bend +, Bend -, Mirror, Asym/PWM, FM)");
    tk (osc1WtPosKnob, "Morph smoothly through the 8 spectral frames of OSC 1's wavetable");
    tk (osc1WarpKnob, "Real-time phase warp intensity for OSC 1");
    tk (osc1UniKnob, "Number of stereo Unison voices for OSC 1 (up to 14x Hypersaw)");
    tk (osc1DetKnob, "Asymmetric Unison detune spread for OSC 1"); tk (osc1SprKnob, "Stereo panning width of Unison voices");
    tk (osc1MixKnob, "OSC 1 output level");

    osc2WaveCmb.box.setTooltip ("OSC 2 Hybrid Bank (10 [VA] Pure PolyBLEP waveforms + 14 [WT] Bandlimited Wavetables)");
    tk (osc2WtPosKnob, "Morph smoothly through the 8 spectral frames of OSC 2's wavetable");
    tk (osc2SemiKnob, "OSC 2 pitch offset in semitones (-24 to +24)"); tk (osc2FineKnob, "OSC 2 fine detune in cents");
    tk (osc2UniKnob, "Number of stereo Unison voices for OSC 2 (up to 14x Hypersaw)");
    tk (osc2DetKnob, "OSC 2 Unison detune"); tk (osc2MixKnob, "OSC 2 output level");
    tk (driftKnob, "Organic slow analog pitch drift per voice for hardware warmth & lush beating");
    tk (fmKnob, "Linear FM from OSC 2 into OSC 1 for cold metallic grit"); tk (ringModKnob, "Ring modulation between OSC 1 & OSC 2");
    tk (subMixKnob, "Beefy Sub-Octave (-12 ST) Sine + PolyBLEP Sub-Square foundation level"); tk (noiseMixKnob, "Crisp air/white noise generator level");

    fltModeCmb.box.setTooltip ("8-Mode Studio Filter (Warm Analog LP 24dB, Crisp Silk LP 12dB, 4x OS TB-303 Diode, HP, BP, K35 Scream LP, Gothic Formant, Cold Comb)");
    chordModeCmb.box.setTooltip ("1-Finger Dark Chord Generator (Off, Power 5th, Dark Minor, Gothic m7, Octave Stack, Dark Sus2)");
    tk (fltCutKnob, "Filter cutoff frequency in Hz"); tk (fltResKnob, "Filter resonance / acid scream");
    tk (fltDrvKnob, "Pre-filter saturation drive"); tk (fltEnvKnob, "Filter envelope depth on cutoff");
    tk (fltKeyTrackKnob, "Filter Keyboard Tracking (0% fixed cutoff to 100% 1:1 pitch-following cutoff, anchored at C4)");
    oscRetrigTog.btn.setTooltip ("ON: Phase-locked oscillator/sub attack for punchy basses, plucks & stabs | OFF: Free-running JP-8000 / Virus stereo shimmer");
    tk (pitchEnvKnob, "Oscillator Pitch Envelope depth in semitones (-24 to +24 ST)");

    lfo1WaveCmb.box.setTooltip ("LFO 1 Waveform (Sine, Triangle, Saw Down, Saw Up, Square, S&H Random)");
    lfoSyncTog.btn.setTooltip ("Sync LFO 1 speed to DAW host BPM"); lfo1RetrigTog.btn.setTooltip ("Reset LFO 1 phase on every MIDI Note-On");
    lfoDivCmb.box.setTooltip ("LFO 1 synced rhythmic note division"); tk (lfoRateKnob, "Free LFO 1 rate in Hz (0.05 to 25 Hz)");
    lfo1Dest1Cmb.box.setTooltip ("LFO 1 primary modulation destination"); tk (lfoAmtKnob, "LFO 1 depth for Destination A");
    lfo1Dest2Cmb.box.setTooltip ("LFO 1 secondary modulation destination"); tk (lfoPitchKnob, "LFO 1 depth for Destination B");

    lfo2WaveCmb.box.setTooltip ("LFO 2 Waveform (Sine, Triangle, Saw Down, Saw Up, Square, S&H Random)");
    lfo2SyncTog.btn.setTooltip ("Sync LFO 2 speed to DAW host BPM"); lfo2RetrigTog.btn.setTooltip ("Reset LFO 2 phase on every MIDI Note-On");
    lfo2DivCmb.box.setTooltip ("LFO 2 synced rhythmic note division"); tk (lfo2RateKnob, "Free LFO 2 rate in Hz (0.05 to 25 Hz)");
    lfo2Dest1Cmb.box.setTooltip ("LFO 2 primary modulation destination"); tk (lfo2Amt1Knob, "LFO 2 depth for Destination A");
    lfo2Dest2Cmb.box.setTooltip ("LFO 2 secondary modulation destination"); tk (lfo2Amt2Knob, "LFO 2 depth for Destination B");

    modEnvDestCmb.box.setTooltip ("Dedicated Modulation Envelope destination (Pitch, OSC 2 Pitch, Filter, PWM, Pan, FM)");
    tk (modEnvAKnob, "Modulation Envelope Attack time"); tk (modEnvDKnob, "Modulation Envelope Decay time");
    tk (modEnvAmtKnob, "Bipolar Modulation Envelope depth (-100% to +100%)");
    tk (macDarkColdKnob, "Performance Macro: Negative = Warm Dark Analog | Positive = Icy Bright Cold Digital");
    tk (macAggroKnob, "Performance Macro: Simultaneously drives Filter Grit, Warp, FM & Master Saturation");
    tk (macMotionKnob, "Performance Macro: Scales LFO filter & wavetable movement for evolving dynamics");
    tk (macSpaceKnob, "Performance Macro: Swells Hyper-Chorus, Dark Ping-Pong Delay, Cathedral Reverb & Shimmer");

    monoLegatoTog.btn.setTooltip ("Enable Monophonic Legato mode (essential for TB-303 Acid Slides & Sylenth1 Leads!)");
    tk (glideKnob, "Portamento / Glide slide time in milliseconds (0 to 500 ms)");
    tk (pbRangeKnob, "MIDI Pitch Bend Wheel range in semitones (+/-1 to +/-24 ST)");
    mwDestCmb.box.setTooltip ("MIDI Mod Wheel (CC1) target (Filter Cutoff, Pitch Vibrato, LFO 1 Depth, FM/Grit, Stereo Pan)");
    tk (mwAmtKnob, "MIDI Mod Wheel (CC1) modulation depth");
    tk (velToFltKnob, "MIDI note velocity sensitivity to Filter Cutoff");

    tk (ampAKnob, "Amp Envelope Attack time"); tk (ampDKnob, "Amp Envelope Decay time");
    tk (ampSKnob, "Amp Envelope Sustain level"); tk (ampRKnob, "Amp Envelope Release tail");
    tk (fltAKnob, "Filter Envelope Attack time"); tk (fltDKnob, "Filter Envelope Decay time");
    tk (fltSKnob, "Filter Envelope Sustain level"); tk (fltRKnob, "Filter Envelope Release time");

    gateOnTog.btn.setTooltip ("Enable the rhythmic Trance Gate (stays locked when browsing presets!)");
    tk (gateStepsKnob, "Active step count for the Trance Gate loop (2 to 16 steps)");
    gateDivCmb.box.setTooltip ("Step speed of the Trance Gate (1/16 is classic dark-electro stutter)");
    gPre1.setTooltip ("Load Classic 16-step rhythmic gate pattern");
    gPre2.setTooltip ("Load 16th Stutter gate pattern");
    gPre3.setTooltip ("Load Offbeat Club Pump gate pattern");
    gPre4.setTooltip ("Load Syncopated rhythmic gate pattern");
    gPreRnd.setTooltip ("Randomize the Trance Gate pattern");
    gateGrid.setTooltip ("Left-click step: Cycle Off / Normal / Accent | Right-click: Clear step | Dimmed steps are beyond STEPS length");
    tk (gateDepthKnob, "Trance Gate modulation depth (0-100%)"); tk (gateLenKnob, "Step gate length (choppy to sustained)");
    tk (gateSmoothKnob, "Attack/Release smoothing for the Trance Gate"); tk (gatePanKnob, "Alternating Left/Right stereo panning per gate step");

    arpOnTog.btn.setTooltip ("Enable note-triggered Arpeggiator (respects active step count, step gates & accents!)");
    arpModeCmb.box.setTooltip ("Arpeggiator direction (Up, Down, Up/Down, Random)");
    tk (arpOctKnob, "Arpeggiator octave range (1 to 4 octaves)");
    seqOnTog.btn.setTooltip ("Enable note-triggered Pitch Sequencer (pitched to played MIDI note)");
    seqDivCmb.box.setTooltip ("Step division for Arpeggiator and Pitch Sequencer");
    seqScaleCmb.box.setTooltip ("Musical scale used when randomizing Pitch Sequences (Dark Phrygian, Harmonic Minor, EBM Octave/5th, Locrian Tritone, Natural Minor)");
    tk (seqStepsKnob, "Active step count for the Pitch Sequencer & Arpeggiator (2 to 16 steps - ideal for 2/4/8-note basslines!)");
    tk (seqGateKnob, "Note gate duration per step (15% tight staccato EBM pluck to 98% legato)");
    tk (seqSwingKnob, "16th-note groove swing amount (0% straight machine timing to 65% shuffle)");
    dawSyncTog.btn.setTooltip ("Sync all sequencers & Trance Gate to DAW host BPM");
    tk (manualBpmKnob, "Manual BPM (active when DAW Sync is off or running Standalone)");
    sPre1.setTooltip ("Load Dark Phrygian (+1 flat-2nd) pitch sequence");
    sPre2.setTooltip ("Load Gothic Harmonic Minor (+11 leading-tone) pitch sequence");
    sPre3.setTooltip ("Load EBM Octave Hammer bass sequence");
    sPre4.setTooltip ("Load Acid 303 rhythmic pitch sequence");
    sPreRnd.setTooltip ("Randomize Pitch Sequence using the selected DARK SCALE & STEPS count");
    seqDragMidiBtn.setTooltip ("Click & drag onto a DAW MIDI track to export the Synth Pitch Sequence (.mid)");
    synthSeqGrid.setTooltip ("Left-click/drag: Set step pitch (-12 to +24 st) | Right-click: Toggle step gate on/off | Dimmed steps are beyond STEPS length");

    glitchOnTog.btn.setTooltip ("Enable Rhythmic Glitch Sequencer (works on Synth & Drums, stays locked across preset changes!)");
    tk (glitchStepsKnob, "Active step count for the Glitch Sequencer loop (2 to 16 steps)");
    glitchDivCmb.box.setTooltip ("Step division for the Glitch Sequencer (1/16 or 1/8)");
    tk (glitchMixKnob, "Glitch Sequencer Dry/Wet mix (0-100%)");
    glPre1.setTooltip ("Load Cyber Stutter glitch pattern"); glPre2.setTooltip ("Load Brutal Glitch pattern");
    glPre3.setTooltip ("Load Reverse & Tape-Stop glitch pattern"); glPre4.setTooltip ("Load Industrial Chop glitch pattern");
    glPreRnd.setTooltip ("Randomize the Glitch Sequencer pattern");
    glitchGrid.setTooltip ("Left-click step: Cycle Off / R16 / R32 / R64 / REV / CRUSH / TAPE / GATE | Right-click: Clear | Dimmed steps are beyond STEPS length");

    drumSeqOnTog.btn.setTooltip ("Enable 8x16 Aggrotech Drum Sequencer (stays active automatically when clicking RND KIT or switching Drum Kits!)");
    drumKeyTrigTog.btn.setTooltip ("ON: Drum sequencer runs only while a MIDI note is held | OFF: Free-running beat (preserved across RND KIT!)");
    drumLockTog.btn.setTooltip ("Lock your 8x16 Drum Beat across ALL preset changes (even when browsing Aggrotech Drum Beats presets!)");
    dPat1.setTooltip ("Load Classic 4/4 Club Stomp (Kick + White-Noise Snare + Offbeat Hat)");
    dPat2.setTooltip ("Load Dark EBM 4/4 Drive (Kick + Snare + Clap + 8th/Offbeat Hats)");
    dPat3.setTooltip ("Load Industrial 4/4 + 16th Kick Turnaround");
    dPat4.setTooltip ("Load Hard 4/4 Club Assault (Heavy Kick + Double Snare Fill)");
    dPatRnd.setTooltip ("Randomize ONLY the 8x16 Aggrotech drum sequence (keeps your current drum kit sounds untouched!)");
    dKitRnd.setTooltip ("Randomize ONLY the 8 Aggrotech drum kit sounds across all 50 models per pad (keeps your beat untouched!)");
    dragMidiBtn.setTooltip ("Click & drag onto a DAW MIDI track to export the 8x16 Aggrotech drum pattern");
    drumMatrix.setTooltip ("Left-click or drag to paint Aggrotech drum hits");
    for (int d = 0; d < Hellgate::kNumDrumPads; ++d)
    {
        auto& u = drumPadUIs[static_cast<size_t> (d)];
        u.trigBtn.setTooltip  ("Audition this Aggrotech drum pad (MIDI note shown in brackets)");
        u.rndBtn.setTooltip   ("Randomize this single drum pad across all 50 sound models");
        u.muteBtn.setTooltip  ("Mute this drum pad");
        u.soloBtn.setTooltip  ("Solo this drum pad");
        u.modelBox.setTooltip ("Choose from 50 distinct Aggrotech / Hardstyle / Industrial drum synthesis models");
        tk (u.pitchK, "Drum pad pitch tuning"); tk (u.decayK, "Drum pad decay length");
        tk (u.toneK, "Drum pad brightness / filter tone"); tk (u.driveK, "Drum pad saturation drive");
        tk (u.levelK, "Drum pad output volume");
    }
    distOnTog.btn.setTooltip ("Enable 4x Oversampled Pre-HPF Multi-Mode Saturation unit");
    distModeCmb.box.setTooltip ("Saturation algorithm (Tube Warm, Analog Overdrive, Hard Clip, Linear Wavefolder, Cold Bitcrush, Diode Fuzz)");
    tk (distDriveKnob, "Saturation drive gain in dB (4x OS + pre-HPF keeps sub tight & alias-free)"); tk (distMixKnob, "Saturation Dry/Wet blend");
    tk (phaserMixKnob, "6-Stage Dark Stereo Phaser with resonant feedback for swirling dark-electro leads & pads");
    tk (chorusMixKnob, "True 3-Phase Interpolated Hyper-Chorus / Ensemble width");
    delaySyncTog.btn.setTooltip ("Sync Beat-Locked Tape Ping-Pong Delay time to DAW host BPM");
    delayDivCmb.box.setTooltip ("Exact 4/4 beat-locked note division for Stereo Ping-Pong Delay");
    tk (delayMsKnob, "Smoothly interpolated Tape Ping-Pong Delay time in milliseconds");
    tk (delayFbKnob, "Filtered & soft-saturated Tape Ping-Pong Delay feedback"); tk (delayMixKnob, "Ping-Pong Delay mix (with automatic transient ducking)");
    tk (revSizeKnob, "Dattorro Modulated Figure-8 Cathedral Reverb size & decay"); tk (revDampKnob, "Cathedral Reverb tank high-frequency damping");
    tk (revShimmerKnob, "Silk-filtered +12 semitone octave Shimmer fed into the Cathedral Reverb tank");
    tk (revMixKnob, "Dattorro Cathedral Reverb Dry/Wet mix (with musical Pre-Delay)");
    bassMonoTog.btn.setTooltip ("Sum frequencies below 120 Hz to mono for tight club bass");
    tk (analogWarmthKnob, "Warm analog low-body & subtle transformer saturation");
    tk (coldAirKnob, "Crystalline cold digital high-air sheen (>6.2 kHz)");
    tk (lowCutKnob, "Surgical 12dB/oct Low-Cut filter (20-300 Hz) to clean sub mud on leads, pads & choirs");
    tk (eqLowKnob, "3-Band Club EQ Low shelf (<240 Hz, -12 to +12 dB)");
    tk (eqMidKnob, "3-Band Club EQ Mid band (-12 to +12 dB)");
    tk (eqHighKnob, "3-Band Club EQ High shelf (>3.4 kHz, -12 to +12 dB)");
    tk (duckAmtKnob, "DAW-Synced 4/4 Sidechain Club Ducker (Kickstart-style pumping around the 4/4 kick!)");
    tk (pumpKnob, "Master bus club compression / glue pump"); tk (masterGainKnob, "Master output volume in dB");
}

void HellgateMainContentView::setupKnob (LabeledKnob& k, const juce::String& pid, const juce::String& lbl, juce::Colour accent)
{
    k.slider = std::make_unique<HgMidiLearnSlider> (processor, pid);
    k.slider->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 16);
    k.slider->setColour (juce::Slider::rotarySliderFillColourId, accent);
    addAndMakeVisible (*k.slider);
    k.label.setText (lbl, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setColour (juce::Label::textColourId, LNF::kCyberDim);
    k.label.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    k.label.setBorderSize (juce::BorderSize<int> (0));
    k.label.setMinimumHorizontalScale (0.68f);
    addAndMakeVisible (k.label);
    k.att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, pid, *k.slider);
}

void HellgateMainContentView::setupCombo (LabeledCombo& c, const juce::String& pid, const juce::String& lbl, const juce::StringArray& items)
{
    c.box.addItemList (items, 1); addAndMakeVisible (c.box);
    c.label.setText (lbl, juce::dontSendNotification); c.label.setJustificationType (juce::Justification::centredLeft);
    c.label.setColour (juce::Label::textColourId, LNF::kCyberDim);
    c.label.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
    c.label.setBorderSize (juce::BorderSize<int> (0));
    c.label.setMinimumHorizontalScale (0.68f);
    addAndMakeVisible (c.label);
    c.att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, pid, c.box);
}

void HellgateMainContentView::setupToggle (LabeledToggle& t, const juce::String& pid, const juce::String& lbl)
{
    t.btn.setButtonText (lbl); addAndMakeVisible (t.btn);
    t.att = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, pid, t.btn);
}

void HellgateMainContentView::refreshHeaderLabels()
{
    presetBarBtn.setButtonText ("PRESETS // " + processor.getCurrentPresetName() + "  [" + processor.getCurrentPresetCategory() + "]");
    undoBtn.setEnabled (processor.canUndo());
}

void HellgateMainContentView::selectTab (int idx)
{
    activeTab = juce::jlimit (0, 4, idx);
    for (int i = 0; i < 5; ++i)
    {
        const bool sel = (i == activeTab);
        tabButtons[static_cast<size_t> (i)].setColour (juce::TextButton::buttonColourId, sel ? LNF::kCrimsonCore : juce::Colour (0xff140d10));
        tabButtons[static_cast<size_t> (i)].setColour (juce::TextButton::textColourOffId, sel ? LNF::kCyberWhite : LNF::kCyberDim);
    }
    updateTabVisibility();
    resized();
    repaint();
}

void HellgateMainContentView::updateTabVisibility()
{
    const auto isT = [this] (int t) { return activeTab == t; };
    const bool lfo1S = processor.apvts.getRawParameterValue ("lfoSync")->load() > 0.5f;
    const bool lfo2S = processor.apvts.getRawParameterValue ("lfo2Sync")->load() > 0.5f;
    const bool dlyS  = processor.apvts.getRawParameterValue ("delaySync")->load() > 0.5f;
    const bool dawS  = processor.apvts.getRawParameterValue ("dawSync")->load() > 0.5f && processor.getLiveDawBpm() > 20.0;

    // Tab 0: Dual Wavetable + Unison + Warp + 8-Mode Studio Filter
    osc1WaveCmb.setVisible (isT (0)); osc1WarpModeCmb.setVisible (isT (0));
    osc1WtPosKnob.setVisible (isT (0)); osc1WarpKnob.setVisible (isT (0)); osc1UniKnob.setVisible (isT (0));
    osc1DetKnob.setVisible (isT (0)); osc1SprKnob.setVisible (isT (0)); osc1MixKnob.setVisible (isT (0));
    osc2WaveCmb.setVisible (isT (0)); osc2WtPosKnob.setVisible (isT (0)); osc2SemiKnob.setVisible (isT (0)); osc2FineKnob.setVisible (isT (0));
    osc2UniKnob.setVisible (isT (0)); osc2DetKnob.setVisible (isT (0)); osc2MixKnob.setVisible (isT (0)); driftKnob.setVisible (isT (0));
    fmKnob.setVisible (isT (0)); ringModKnob.setVisible (isT (0)); subMixKnob.setVisible (isT (0)); noiseMixKnob.setVisible (isT (0));
    fltModeCmb.setVisible (isT (0)); chordModeCmb.setVisible (isT (0)); oscRetrigTog.setVisible (isT (0));
    fltCutKnob.setVisible (isT (0)); fltResKnob.setVisible (isT (0)); fltDrvKnob.setVisible (isT (0));
    fltEnvKnob.setVisible (isT (0)); fltKeyTrackKnob.setVisible (isT (0)); pitchEnvKnob.setVisible (isT (0));
    ampAKnob.setVisible (isT (0)); ampDKnob.setVisible (isT (0)); ampSKnob.setVisible (isT (0)); ampRKnob.setVisible (isT (0));
    fltAKnob.setVisible (isT (0)); fltDKnob.setVisible (isT (0)); fltSKnob.setVisible (isT (0)); fltRKnob.setVisible (isT (0));

    // Tab 1: Dual LFOs, Mod Envelope, 4 Performance Macros, Glide & Pitch Bend
    lfo1WaveCmb.setVisible (isT (1)); lfoSyncTog.setVisible (isT (1)); lfo1RetrigTog.setVisible (isT (1));
    lfoDivCmb.setVisible (isT (1) && lfo1S); lfoRateKnob.setVisible (isT (1) && ! lfo1S);
    lfo1Dest1Cmb.setVisible (isT (1)); lfoAmtKnob.setVisible (isT (1)); lfo1Dest2Cmb.setVisible (isT (1)); lfoPitchKnob.setVisible (isT (1));

    lfo2WaveCmb.setVisible (isT (1)); lfo2SyncTog.setVisible (isT (1)); lfo2RetrigTog.setVisible (isT (1));
    lfo2DivCmb.setVisible (isT (1) && lfo2S); lfo2RateKnob.setVisible (isT (1) && ! lfo2S);
    lfo2Dest1Cmb.setVisible (isT (1)); lfo2Amt1Knob.setVisible (isT (1)); lfo2Dest2Cmb.setVisible (isT (1)); lfo2Amt2Knob.setVisible (isT (1));

    modEnvDestCmb.setVisible (isT (1)); modEnvAKnob.setVisible (isT (1)); modEnvDKnob.setVisible (isT (1)); modEnvAmtKnob.setVisible (isT (1));
    macDarkColdKnob.setVisible (isT (1)); macAggroKnob.setVisible (isT (1)); macMotionKnob.setVisible (isT (1)); macSpaceKnob.setVisible (isT (1));
    monoLegatoTog.setVisible (isT (1)); glideKnob.setVisible (isT (1)); pbRangeKnob.setVisible (isT (1));
    mwDestCmb.setVisible (isT (1)); mwAmtKnob.setVisible (isT (1)); velToFltKnob.setVisible (isT (1));

    // Tab 2: Trance Gate, Arp/Seq & DS Thorn Glitch Sequencer
    gateOnTog.setVisible (isT (2)); gateStepsKnob.setVisible (isT (2)); gateDivCmb.setVisible (isT (2));
    gateDepthKnob.setVisible (isT (2)); gateLenKnob.setVisible (isT (2));
    gateSmoothKnob.setVisible (isT (2)); gatePanKnob.setVisible (isT (2));
    gPre1.setVisible (isT (2)); gPre2.setVisible (isT (2)); gPre3.setVisible (isT (2)); gPre4.setVisible (isT (2)); gPreRnd.setVisible (isT (2));
    gateGrid.setVisible (isT (2));
    arpOnTog.setVisible (isT (2)); arpModeCmb.setVisible (isT (2)); arpOctKnob.setVisible (isT (2));
    seqOnTog.setVisible (isT (2)); seqDivCmb.setVisible (isT (2)); seqScaleCmb.setVisible (isT (2));
    seqStepsKnob.setVisible (isT (2)); seqGateKnob.setVisible (isT (2)); seqSwingKnob.setVisible (isT (2));
    dawSyncTog.setVisible (isT (2)); manualBpmKnob.setVisible (isT (2));
    if (manualBpmKnob.slider != nullptr) manualBpmKnob.slider->setEnabled (! dawS);
    sPre1.setVisible (isT (2)); sPre2.setVisible (isT (2)); sPre3.setVisible (isT (2)); sPre4.setVisible (isT (2)); sPreRnd.setVisible (isT (2));
    seqDragMidiBtn.setVisible (isT (2));
    synthSeqGrid.setVisible (isT (2));
    glitchOnTog.setVisible (isT (2)); glitchStepsKnob.setVisible (isT (2)); glitchDivCmb.setVisible (isT (2)); glitchMixKnob.setVisible (isT (2));
    glPre1.setVisible (isT (2)); glPre2.setVisible (isT (2)); glPre3.setVisible (isT (2)); glPre4.setVisible (isT (2)); glPreRnd.setVisible (isT (2));
    glitchGrid.setVisible (isT (2));

    // Tab 3: Aggrotech Drums
    drumSeqOnTog.setVisible (isT (3)); drumKeyTrigTog.setVisible (isT (3)); drumLockTog.setVisible (isT (3));
    dPat1.setVisible (isT (3)); dPat2.setVisible (isT (3)); dPat3.setVisible (isT (3)); dPat4.setVisible (isT (3)); dPatRnd.setVisible (isT (3)); dKitRnd.setVisible (isT (3)); dragMidiBtn.setVisible (isT (3));
    drumMatrix.setVisible (isT (3));
    for (auto& u : drumPadUIs) u.setVisible (isT (3));

    // Tab 4: Distortion, Phaser, EQ, Ducker & FX
    distOnTog.setVisible (isT (4)); distModeCmb.setVisible (isT (4)); distDriveKnob.setVisible (isT (4)); distMixKnob.setVisible (isT (4));
    phaserMixKnob.setVisible (isT (4)); chorusMixKnob.setVisible (isT (4));
    delaySyncTog.setVisible (isT (4)); delayDivCmb.setVisible (isT (4) && dlyS); delayMsKnob.setVisible (isT (4) && ! dlyS);
    delayFbKnob.setVisible (isT (4)); delayMixKnob.setVisible (isT (4));
    revSizeKnob.setVisible (isT (4)); revDampKnob.setVisible (isT (4)); revShimmerKnob.setVisible (isT (4)); revMixKnob.setVisible (isT (4));
    lowCutKnob.setVisible (isT (4)); eqLowKnob.setVisible (isT (4)); eqMidKnob.setVisible (isT (4)); eqHighKnob.setVisible (isT (4));
    analogWarmthKnob.setVisible (isT (4)); coldAirKnob.setVisible (isT (4));
    bassMonoTog.setVisible (isT (4)); duckAmtKnob.setVisible (isT (4)); pumpKnob.setVisible (isT (4)); masterGainKnob.setVisible (isT (4));
}

void HellgateMainContentView::updateZoomBox (float scale) { zoomBox.setSelectedId (juce::roundToInt (scale * 100.0f), juce::dontSendNotification); }

void HellgateMainContentView::tickUI()
{
    if (quickSaveFlash > 0 && --quickSaveFlash == 0) quickSaveBtn.setButtonText ("SAVE");
    const bool ml = processor.isMidiLearnActive();
    midiLearnBannerBtn.setVisible (ml);
    if (ml) midiLearnBannerBtn.setButtonText ("MIDI LEARN: MOVE CC FOR " + processor.getMidiLearnParamName().toUpperCase() + " (CLICK TO CANCEL)");

    const bool km = processor.apvts.getRawParameterValue ("kitMode")->load() > 0.5f;
    if (km != prevKitMode) { prevKitMode = km; if (km && activeTab < 3) selectTab (3); else if (! km && activeTab == 3) selectTab (0); }

    if (activeTab == 0)
    {
        repaint (wt1WaveRect);
        repaint (wt2WaveRect);
    }
    else if (activeTab == 1)
    {
        const bool ls1 = processor.apvts.getRawParameterValue ("lfoSync")->load() > 0.5f;
        if (lfoDivCmb.box.isVisible() != ls1) { lfoDivCmb.setVisible (ls1); lfoRateKnob.setVisible (! ls1); }
        const bool ls2 = processor.apvts.getRawParameterValue ("lfo2Sync")->load() > 0.5f;
        if (lfo2DivCmb.box.isVisible() != ls2) { lfo2DivCmb.setVisible (ls2); lfo2RateKnob.setVisible (! ls2); }
        repaint (lfo1MeterRect);
        repaint (lfo2MeterRect);
    }
    else if (activeTab == 2)
    {
        const bool dawS = processor.apvts.getRawParameterValue ("dawSync")->load() > 0.5f && processor.getLiveDawBpm() > 20.0;
        if (manualBpmKnob.slider != nullptr) manualBpmKnob.slider->setEnabled (! dawS);
        gateGrid.repaint(); synthSeqGrid.repaint(); glitchGrid.repaint();
    }
    else if (activeTab == 3)
    {
        drumMatrix.repaint();
        for (int d = 0; d < Hellgate::kNumDrumPads; ++d)
            drumPadUIs[static_cast<size_t> (d)].trigBtn.setColour (juce::TextButton::buttonColourId,
                processor.isDrumPadActive (d) ? LNF::kCrimsonGlow : (d == 1 ? LNF::kDarkCrimson : juce::Colour (0xff1c1215)));
    }
    else if (activeTab == 4)
    {
        const bool ds = processor.apvts.getRawParameterValue ("delaySync")->load() > 0.5f;
        if (delayDivCmb.box.isVisible() != ds) { delayDivCmb.setVisible (ds); delayMsKnob.setVisible (! ds); }
    }

    // Update Cybergoth Dancer & Club Strobe LEDs (reacts live to notes, drums & sequences!)
    bool anyPad = false;
    for (int d = 0; d < Hellgate::kNumDrumPads; ++d) if (processor.isDrumPadActive (d)) { anyPad = true; break; }
    const float pk = juce::jmax (processor.getOutputPeakL(), processor.getOutputPeakR());
    const bool dancing = (processor.getActiveVoiceCount() > 0) || anyPad || (pk > 0.035f);
    const float tgtE = dancing ? juce::jlimit (0.55f, 1.0f, 0.55f + pk * 0.65f) : 0.0f;
    danceEnergy += (tgtE > danceEnergy ? 0.28f : 0.08f) * (tgtE - danceEnergy);

    const double bpm = (processor.getLiveDawBpm() > 20.0)
        ? processor.getLiveDawBpm()
        : static_cast<double> (processor.apvts.getRawParameterValue ("manualBpm")->load());
    const float beatsPerTick = static_cast<float> ((bpm / 60.0) / 30.0); // 30 Hz timer
    dancePhase = std::fmod (dancePhase + beatsPerTick * (0.25f + danceEnergy * 0.75f) * juce::MathConstants<float>::twoPi,
                            juce::MathConstants<float>::twoPi * 4.0f);

    miniKeyboard.repaint();
    repaint (scopeRect);
    repaint (dancerRect);
    repaint (ledBarRect);
    repaint (meterRect);
}

void HellgateMainContentView::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    if (carbonBgTex.isValid()) { g.setTiledImageFill (carbonBgTex, 0, 0, 1.0f); g.fillRect (bounds); }
    else g.fillAll (LNF::kObsidianBg);

    // Helper: Crisp Vector Radioactive Trefoil Symbol
    auto drawRadioactive = [&] (float cx, float cy, float rad, juce::Colour col, float alpha)
    {
        g.setColour (col.withAlpha (alpha));
        g.drawEllipse (cx - rad, cy - rad, rad * 2.0f, rad * 2.0f, juce::jmax (1.2f, rad * 0.09f));
        for (int i = 0; i < 3; ++i)
        {
            const float a0 = static_cast<float> (i) * juce::MathConstants<float>::twoPi / 3.0f - juce::MathConstants<float>::pi / 6.0f;
            const float a1 = a0 + juce::MathConstants<float>::pi / 3.0f;
            juce::Path blade;
            blade.addPieSegment (cx - rad * 0.86f, cy - rad * 0.86f, rad * 1.72f, rad * 1.72f, a0, a1, 0.34f);
            g.fillPath (blade);
        }
        g.fillEllipse (cx - rad * 0.21f, cy - rad * 0.21f, rad * 0.42f, rad * 0.42f);
    };

    // Subtle Dark Crimson Cyber Ambient Glow + Faint Giant Radioactive Watermark
    juce::ColourGradient glowTop (LNF::kCrimsonCore.withAlpha (0.12f), bounds.getCentreX(), 0.0f, juce::Colours::transparentBlack, bounds.getCentreX(), 280.0f, true);
    g.setGradientFill (glowTop); g.fillRect (bounds.withHeight (300.0f));
    drawRadioactive (bounds.getCentreX(), bounds.getCentreY() + 30.0f, 195.0f, LNF::kCrimsonCore, 0.045f);
    g.setColour (LNF::kDarkCrimson); g.drawRect (bounds.reduced (2.0f), 1.8f);

    // Header
    {
        auto hr = headerRect.toFloat();
        juce::ColourGradient hg (juce::Colour (0xff170d11), hr.getX(), hr.getY(), juce::Colour (0xff0a0608), hr.getX(), hr.getBottom(), false);
        g.setGradientFill (hg); g.fillRoundedRectangle (hr, 4.0f);
        g.setColour (LNF::kCrimsonCore.withAlpha (0.85f)); g.drawRoundedRectangle (hr.reduced (0.5f), 4.0f, 1.3f);

        // Glowing Radioactive Trefoil Emblem (pulses slightly with music!)
        const float cx = hr.getX() + 26.0f, cy = hr.getCentreY();
        drawRadioactive (cx, cy, 15.0f, LNF::kCrimsonGlow, 0.22f + danceEnergy * 0.25f);
        drawRadioactive (cx, cy, 13.5f, danceEnergy > 0.35f ? LNF::kCyberAmber : LNF::kCrimsonGlow, 0.95f);

        g.setColour (LNF::kCrimsonGlow);
        g.setFont (juce::Font (juce::FontOptions (20.0f, juce::Font::bold)));
        g.drawText ("H E L L G A T E", headerRect.getX() + 48, headerRect.getY() + 6, 175, 22, juce::Justification::centredLeft);
        g.setColour (LNF::kCyberDim);
        g.setFont (juce::Font (juce::FontOptions (9.5f, juce::Font::bold)));
        g.drawText ("DARK ELECTRO // AGGROTECH", headerRect.getX() + 48, headerRect.getY() + 30, 175, 14, juce::Justification::centredLeft);

        static const auto scLogo = juce::ImageCache::getFromMemory (BinaryData::logo_png, BinaryData::logo_pngSize);
        if (scLogo.isValid())
        {
            g.setColour (juce::Colour (0xff090507));
            g.fillRoundedRectangle (static_cast<float> (headerRect.getX() + 228), static_cast<float> (headerRect.getY() + 6), 174.0f, 42.0f, 4.0f);
            g.setColour (LNF::kSteelBorder.withAlpha (0.7f));
            g.drawRoundedRectangle (static_cast<float> (headerRect.getX() + 228), static_cast<float> (headerRect.getY() + 6), 174.0f, 42.0f, 4.0f, 1.0f);
            g.setOpacity (1.0f);
            g.drawImageWithin (scLogo, headerRect.getX() + 234, headerRect.getY() + 8, 162, 38, juce::RectanglePlacement::centred);
        }
    }

    // Meter
    g.setColour (juce::Colour (0xff090608)); g.fillRoundedRectangle (meterRect.toFloat(), 3.0f);
    g.setColour (LNF::kSteelBorder); g.drawRoundedRectangle (meterRect.toFloat(), 3.0f, 1.0f);
    const float pkL = juce::jlimit (0.0f, 1.0f, processor.getOutputPeakL()), pkR = juce::jlimit (0.0f, 1.0f, processor.getOutputPeakR());
    g.setColour (pkL > 0.90f ? LNF::kCyberAmber : LNF::kCrimsonGlow);
    g.fillRoundedRectangle (static_cast<float> (meterRect.getX() + 4), static_cast<float> (meterRect.getY() + 6), (meterRect.getWidth() - 8) * pkL, 6.0f, 1.5f);
    g.setColour (pkR > 0.90f ? LNF::kCyberAmber : LNF::kCrimsonCore);
    g.fillRoundedRectangle (static_cast<float> (meterRect.getX() + 4), static_cast<float> (meterRect.getY() + 15), (meterRect.getWidth() - 8) * pkR, 6.0f, 1.5f);
    g.setColour (LNF::kCyberDim); g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    g.drawText ("VOX: " + juce::String (processor.getActiveVoiceCount()), meterRect.withTrimmedTop (22), juce::Justification::centred);

    // Randomizer Strip, Scope & LIVE DANCING FEMALE CYBERGOTH!
    g.setColour (LNF::kCarbonPanel); g.fillRoundedRectangle (rndStripRect.toFloat(), 4.0f);
    g.setColour (LNF::kSteelBorder); g.drawRoundedRectangle (rndStripRect.toFloat().reduced (0.5f), 4.0f, 1.0f);

    g.setColour (juce::Colour (0xff080507)); g.fillRoundedRectangle (scopeRect.toFloat(), 3.0f);
    g.setColour (LNF::kCrimsonCore.withAlpha (0.55f)); g.drawRoundedRectangle (scopeRect.toFloat().reduced (0.5f), 3.0f, 1.0f);
    std::array<float, HellgateAudioProcessor::kScopeSize> sc {}; processor.copyScope (sc);
    juce::Path wv;
    const float sx = static_cast<float> (scopeRect.getX() + 4), sy = static_cast<float> (scopeRect.getCentreY());
    const float sw = static_cast<float> (scopeRect.getWidth() - 8), sh = static_cast<float> (scopeRect.getHeight() * 0.42f);
    for (int i = 0; i < HellgateAudioProcessor::kScopeSize; ++i)
    {
        const float px = sx + (static_cast<float> (i) / static_cast<float> (HellgateAudioProcessor::kScopeSize - 1)) * sw;
        const float py = sy - juce::jlimit (-1.0f, 1.0f, sc[static_cast<size_t> (i)]) * sh;
        if (i == 0) wv.startNewSubPath (px, py); else wv.lineTo (px, py);
    }
    g.setColour (LNF::kCrimsonCore.withAlpha (0.35f)); g.strokePath (wv, juce::PathStrokeType (4.0f));
    g.setColour (LNF::kCrimsonGlow); g.strokePath (wv, juce::PathStrokeType (1.5f));

    // --- LIVE DANCING FEMALE CYBERGOTH STAGE MONITOR ---
    if (! dancerRect.isEmpty())
    {
        auto dr = dancerRect.toFloat();
        g.saveState();
        juce::Path clip; clip.addRoundedRectangle (dr, 3.0f);
        g.reduceClipRegion (clip);

        g.setColour (juce::Colour (0xff070406));
        g.fillRect (dr);

        // Pulsing Club Laser Beams behind the Cybergoth Dancer
        if (danceEnergy > 0.05f)
        {
            const float beamSway = std::sin (dancePhase * 0.5f) * 28.0f * danceEnergy;
            g.setColour (LNF::kCrimsonGlow.withAlpha (0.16f * danceEnergy));
            juce::Path b1; b1.startNewSubPath (dr.getX() + 10.0f, dr.getY());
            b1.lineTo (dr.getCentreX() + beamSway - 14.0f, dr.getBottom());
            b1.lineTo (dr.getCentreX() + beamSway + 10.0f, dr.getBottom()); b1.closeSubPath();
            g.fillPath (b1);

            g.setColour (LNF::kCyberAmber.withAlpha (0.12f * danceEnergy));
            juce::Path b2; b2.startNewSubPath (dr.getRight() - 10.0f, dr.getY());
            b2.lineTo (dr.getCentreX() - beamSway - 10.0f, dr.getBottom());
            b2.lineTo (dr.getCentreX() - beamSway + 14.0f, dr.getBottom()); b2.closeSubPath();
            g.fillPath (b2);
        }

        // Glowing Dancefloor LED tiles at bottom
        const int numFloor = 6;
        const float fw = dr.getWidth() / static_cast<float> (numFloor);
        for (int f = 0; f < numFloor; ++f)
        {
            const float pulse = 0.25f + 0.75f * danceEnergy * (0.5f + 0.5f * std::sin (dancePhase * 2.0f + static_cast<float> (f) * 1.1f));
            g.setColour ((f % 2 == 0 ? LNF::kCrimsonGlow : LNF::kCrimsonCore).withAlpha (pulse * 0.75f));
            g.fillRect (dr.getX() + static_cast<float> (f) * fw + 1.0f, dr.getBottom() - 4.0f, fw - 2.0f, 3.0f);
        }

        // Female Cybergoth Industrial Dance (4 authentic switching moves every 4 beats!)
        const float E = danceEnergy;
        const int move = static_cast<int> (dancePhase / (juce::MathConstants<float>::twoPi * 2.0f)) & 3;
        const float beatSnappy = std::tanh (std::sin (dancePhase) * 2.6f); // Sharp, jerky Cybergoth industrial timing!
        const float halfBeat   = std::tanh (std::sin (dancePhase * 2.0f) * 2.2f);
        const float bounce     = std::abs (std::sin (dancePhase)) * 6.5f * E;
        const float swayX      = beatSnappy * 5.5f * E;
        const float headNod    = halfBeat * 2.6f * E;

        const float cx = dr.getCentreX() + swayX;
        const float footY = dr.getBottom() - 5.0f;
        const float hipY  = footY - 21.0f - bounce * 0.45f;
        const float shY   = hipY - 15.5f - bounce * 0.35f;
        const float headY = shY - 8.5f + headNod * 0.55f;

        // Swinging Cyberlox / Dreadfalls Hair (4 flowing crimson/black strands!)
        for (int h = -2; h <= 2; ++h)
        {
            if (h == 0) continue;
            const float side = (h < 0) ? -1.0f : 1.0f;
            const float whip = beatSnappy * (6.0f + E * 9.0f) + std::sin (dancePhase * 2.0f - static_cast<float> (h)) * 3.0f * E;
            juce::Path lox;
            lox.startNewSubPath (cx + static_cast<float> (h) * 2.2f, headY - 3.0f);
            lox.quadraticTo (cx + side * 9.5f + whip * 0.55f, headY + 6.0f,
                             cx + side * (12.0f + std::abs (static_cast<float> (h)) * 2.6f) + whip, shY + 14.0f);
            g.setColour ((std::abs (h) == 2) ? LNF::kCrimsonGlow : juce::Colour (0xff2c1016));
            g.strokePath (lox, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Legs with REAL 2-SEGMENT KNEE JOINTS (Hip -> Knee -> Chunky Platform Boot!)
        // 4 authentic Cybergoth Industrial / Shuffle Footwork Moves!
        const float hipLX = cx - 3.5f, hipLY = hipY + 2.0f;
        const float hipRX = cx + 3.5f, hipRY = hipY + 2.0f;
        float kneeLX = cx - 7.0f, kneeLY = hipY + 13.0f, footLX = cx - 9.0f, footLY = footY - 3.0f;
        float kneeRX = cx + 7.0f, kneeRY = hipY + 13.0f, footRX = cx + 9.0f, footRY = footY - 3.0f;

        if (move == 0) // Move 1: High-Knee Industrial Stomp & Front/Side Kick!
        {
            const float liftL = std::max (0.0f,  beatSnappy) * E;
            const float liftR = std::max (0.0f, -beatSnappy) * E;
            kneeLX = cx - 6.0f - liftL * 8.0f;  kneeLY = hipY + 12.0f - liftL * 11.0f;
            footLX = cx - 8.0f - liftL * 14.0f; footLY = footY - 3.0f - liftL * 13.0f;
            kneeRX = cx + 6.0f + liftR * 8.0f;  kneeRY = hipY + 12.0f - liftR * 11.0f;
            footRX = cx + 8.0f + liftR * 14.0f; footRY = footY - 3.0f - liftR * 13.0f;
        }
        else if (move == 1) // Move 2: Cybergoth T-Step / Side-Shuffle!
        {
            const float shf = beatSnappy * E;
            const float tap = std::abs (halfBeat) * E;
            kneeLX = cx - 6.0f + shf * 5.0f;  kneeLY = hipY + 12.0f - tap * 5.0f;
            footLX = cx - 7.0f + shf * 8.0f;  footLY = footY - 3.0f;
            kneeRX = cx + 10.0f + shf * 6.0f; kneeRY = hipY + 10.0f - tap * 9.0f;
            footRX = cx + 16.0f + shf * 9.0f; footRY = footY - 3.0f - tap * 10.0f;
        }
        else if (move == 2) // Move 3: Industrial Running Man Footwork!
        {
            const float run = beatSnappy * E;
            const float upL = std::max (0.0f,  run), bkL = std::max (0.0f, -run);
            const float upR = std::max (0.0f, -run), bkR = std::max (0.0f,  run);
            kneeLX = cx - 4.0f - upL * 9.0f + bkL * 5.0f;  kneeLY = hipY + 11.0f - upL * 10.0f;
            footLX = cx - 6.0f - upL * 4.0f + bkL * 11.0f; footLY = footY - 3.0f - upL * 11.0f - bkL * 3.0f;
            kneeRX = cx + 4.0f + upR * 9.0f - bkR * 5.0f;  kneeRY = hipY + 11.0f - upR * 10.0f;
            footRX = cx + 6.0f + upR * 4.0f - bkR * 11.0f; footRY = footY - 3.0f - upR * 11.0f - bkR * 3.0f;
        }
        else // Move 4: Cross-Over Kick & Wide Stomp!
        {
            const float xKick = beatSnappy * E;
            const float lift = std::abs (xKick);
            kneeLX = cx - 5.0f + xKick * 12.0f; kneeLY = hipY + 12.0f - lift * 7.0f;
            footLX = cx - 7.0f + xKick * 19.0f; footLY = footY - 3.0f - lift * 9.0f;
            kneeRX = cx + 7.0f - xKick * 5.0f;  kneeRY = hipY + 13.0f;
            footRX = cx + 10.0f - xKick * 7.0f; footRY = footY - 3.0f;
        }

        // Draw Thighs & Shins + Chunky Platform Boots with Glowing Crimson Straps!
        g.setColour (juce::Colour (0xff2b141a));
        g.drawLine (hipLX, hipLY, kneeLX, kneeLY, 3.2f);
        g.drawLine (kneeLX, kneeLY, footLX, footLY, 3.0f);
        g.drawLine (hipRX, hipRY, kneeRX, kneeRY, 3.2f);
        g.drawLine (kneeRX, kneeRY, footRX, footRY, 3.0f);

        // Glowing Cyber Boot Warmers / Fluffies on Lower Legs!
        g.setColour (LNF::kCrimsonCore.withAlpha (0.85f));
        g.drawLine ((kneeLX + footLX) * 0.5f, (kneeLY + footLY) * 0.5f, footLX, footLY, 4.4f);
        g.drawLine ((kneeRX + footRX) * 0.5f, (kneeRY + footRY) * 0.5f, footRX, footRY, 4.4f);

        g.setColour (juce::Colour (0xff10080a));
        g.fillRoundedRectangle (footLX - 3.5f, footLY - 2.5f, 7.0f, 5.5f, 1.5f);
        g.fillRoundedRectangle (footRX - 3.5f, footRY - 2.5f, 7.0f, 5.5f, 1.5f);
        g.setColour (LNF::kCrimsonGlow);
        g.fillRect (footLX - 2.5f, footLY - 0.5f, 5.0f, 1.4f);
        g.fillRect (footRX - 2.5f, footRY - 0.5f, 5.0f, 1.4f);

        // Female Cybergoth Skirt & Fitted Cyber Corset Torso
        juce::Path skirt;
        skirt.startNewSubPath (cx - 4.5f, hipY - 3.0f); skirt.lineTo (cx + 4.5f, hipY - 3.0f);
        skirt.lineTo (cx + 9.8f, hipY + 6.5f); skirt.lineTo (cx - 9.8f, hipY + 6.5f); skirt.closeSubPath();
        g.setColour (LNF::kDarkCrimson); g.fillPath (skirt);
        g.setColour (LNF::kCrimsonGlow); g.strokePath (skirt, juce::PathStrokeType (1.0f));

        juce::Path torso;
        torso.startNewSubPath (cx - 5.5f, shY); torso.lineTo (cx + 5.5f, shY);
        torso.lineTo (cx + 3.8f, hipY - 2.0f); torso.lineTo (cx - 3.8f, hipY - 2.0f); torso.closeSubPath();
        g.setColour (juce::Colour (0xff1c0c10)); g.fillPath (torso);
        g.setColour (LNF::kCrimsonCore); g.strokePath (torso, juce::PathStrokeType (1.0f));

        // Authentic 4-Move Cybergoth Industrial Arm Choreography!
        float elLX = cx - 10.0f, elLY = shY + 5.0f, hdLX = cx - 14.0f, hdLY = shY - 2.0f;
        float elRX = cx + 10.0f, elRY = shY + 5.0f, hdRX = cx + 14.0f, hdRY = shY - 2.0f;

        if (move == 0) // Move 1: Cross-Arm X-Guard -> Sharp Diagonal Rip Out!
        {
            const float rip = (0.5f + 0.5f * beatSnappy) * E;
            elLX = cx - 9.0f - rip * 7.0f;  elLY = shY + 4.0f - rip * 4.0f;
            hdLX = cx + 6.0f - rip * 26.0f; hdLY = shY + 2.0f - rip * 14.0f;
            elRX = cx + 9.0f + rip * 7.0f;  elRY = shY + 4.0f - rip * 4.0f;
            hdRX = cx - 6.0f + rip * 26.0f; hdRY = shY + 2.0f - rip * 14.0f;
        }
        else if (move == 1) // Move 2: Alternating Sharp Elbow-Jabs (classic Under-the-Bridge move!)
        {
            const float jL = std::max (0.0f,  beatSnappy) * E;
            const float jR = std::max (0.0f, -beatSnappy) * E;
            elLX = cx - 12.0f - jL * 8.0f; elLY = shY + 1.0f - jL * 7.0f;
            hdLX = cx - 4.0f  - jL * 6.0f; hdLY = shY - 5.0f - jL * 8.0f;
            elRX = cx + 12.0f + jR * 8.0f; elRY = shY + 1.0f - jR * 7.0f;
            hdRX = cx + 4.0f  + jR * 6.0f; hdRY = shY - 5.0f - jR * 8.0f;
        }
        else if (move == 2) // Move 3: Synchronized Double-Hand Cyber-Shove (Left-Up <-> Right-Down!)
        {
            const float shv = beatSnappy * E;
            elLX = cx - 9.0f + shv * 7.0f;  elLY = shY + 3.0f - shv * 6.0f;
            hdLX = cx - 12.0f + shv * 16.0f; hdLY = shY - 2.0f - shv * 13.0f;
            elRX = cx + 9.0f + shv * 7.0f;  elRY = shY + 3.0f + shv * 6.0f;
            hdRX = cx + 12.0f + shv * 16.0f; hdRY = shY - 2.0f + shv * 10.0f;
        }
        else // Move 4: Low Stomp + High Reach (One arm stabs skyward, other locks across waist!)
        {
            const bool leftUp = (beatSnappy >= 0.0f);
            const float reach = std::abs (beatSnappy) * E;
            elLX = leftUp ? (cx - 10.0f) : (cx - 9.0f);
            elLY = leftUp ? (shY - 6.0f * reach) : (shY + 6.0f);
            hdLX = leftUp ? (cx - 14.0f) : (cx + 4.0f * reach);
            hdLY = leftUp ? (shY - 17.0f * reach) : (shY + 5.0f);
            elRX = ! leftUp ? (cx + 10.0f) : (cx + 9.0f);
            elRY = ! leftUp ? (shY - 6.0f * reach) : (shY + 6.0f);
            hdRX = ! leftUp ? (cx + 14.0f) : (cx - 4.0f * reach);
            hdRY = ! leftUp ? (shY - 17.0f * reach) : (shY + 5.0f);
        }

        g.setColour (juce::Colour (0xffd2b8be));
        g.drawLine (cx - 5.0f, shY + 1.0f, elLX, elLY, 2.2f);
        g.drawLine (elLX, elLY, hdLX, hdLY, 2.2f);
        g.drawLine (cx + 5.0f, shY + 1.0f, elRX, elRY, 2.2f);
        g.drawLine (elRX, elRY, hdRX, hdRY, 2.2f);

        // Glowing Cybergoth Neon Arm Warmers / Glowsticks!
        g.setColour (LNF::kCrimsonGlow.withAlpha (0.45f + E * 0.55f));
        g.drawLine (elLX, elLY, hdLX, hdLY, 4.2f);
        g.drawLine (elRX, elRY, hdRX, hdRY, 4.2f);
        g.setColour (E > 0.3f ? LNF::kCyberAmber : LNF::kCrimsonGlow);
        g.fillEllipse (hdLX - 2.4f, hdLY - 2.4f, 4.8f, 4.8f);
        g.fillEllipse (hdRX - 2.4f, hdRY - 2.4f, 4.8f, 4.8f);

        // Head + Glowing Cyber Goggles!
        g.setColour (juce::Colour (0xffd8c2c8));
        g.fillEllipse (cx - 4.8f, headY - 4.8f, 9.6f, 9.6f);
        g.setColour (juce::Colour (0xff14090c));
        g.fillRect (cx - 5.0f, headY - 2.2f, 10.0f, 3.0f);
        g.setColour (LNF::kCrimsonGlow);
        g.fillEllipse (cx - 3.6f, headY - 1.8f, 2.6f, 2.2f);
        g.fillEllipse (cx + 1.0f, headY - 1.8f, 2.6f, 2.2f);

        g.restoreState();
        g.setColour (LNF::kCrimsonCore.withAlpha (0.65f + E * 0.35f));
        g.drawRoundedRectangle (dr.reduced (0.5f), 3.0f, 1.1f);
    }

    // --- CYBERGOTH CLUB DANCE LED STRIP (32 Reactive Strobe LEDs) ---
    if (! ledBarRect.isEmpty())
    {
        auto lr = ledBarRect.toFloat();
        constexpr int kNumLeds = 32;
        const float lw = lr.getWidth() / static_cast<float> (kNumLeds);
        const float pk = juce::jmax (pkL, pkR);
        for (int i = 0; i < kNumLeds; ++i)
        {
            const float distFromCenter = std::abs (static_cast<float> (i) - 15.5f) / 15.5f;
            const float wave = 0.5f + 0.5f * std::sin (dancePhase * 2.0f - distFromCenter * 5.0f);
            const bool lit = (danceEnergy > 0.08f) && (distFromCenter <= pk * 1.15f + wave * 0.35f * danceEnergy);
            auto led = juce::Rectangle<float> (lr.getX() + static_cast<float> (i) * lw + 1.5f, lr.getY() + 1.0f, lw - 3.0f, lr.getHeight() - 2.0f);
            if (lit)
            {
                const auto col = (i % 4 == 0 && danceEnergy > 0.5f) ? LNF::kCyberAmber : LNF::kCrimsonGlow;
                g.setColour (col.withAlpha (0.30f)); g.fillRoundedRectangle (led.expanded (1.2f), 2.0f);
                g.setColour (col); g.fillRoundedRectangle (led, 1.5f);
            }
            else
            {
                g.setColour (juce::Colour (0xff220c10)); g.fillRoundedRectangle (led, 1.5f);
            }
        }
    }

    // Cyber Card Drawer
    auto drawCard = [&] (juce::Rectangle<int> r, const juce::String& title, juce::Colour accent = LNF::kCrimsonCore)
    {
        if (r.isEmpty()) return;
        auto rf = r.toFloat();
        juce::ColourGradient cg (juce::Colour (0xff150e11).withAlpha (0.94f), rf.getX(), rf.getY(),
                                 juce::Colour (0xff0c080a).withAlpha (0.97f), rf.getX(), rf.getBottom(), false);
        g.setGradientFill (cg); g.fillRoundedRectangle (rf, 4.0f);
        g.setColour (LNF::kSteelBorder); g.drawRoundedRectangle (rf.reduced (0.5f), 4.0f, 1.1f);
        // Glowing Cyber Corner Brackets
        const float bk = 10.0f;
        g.setColour (accent);
        g.drawLine (rf.getX() + 1, rf.getY() + 1, rf.getX() + bk, rf.getY() + 1, 1.8f);
        g.drawLine (rf.getX() + 1, rf.getY() + 1, rf.getX() + 1, rf.getY() + bk, 1.8f);
        g.drawLine (rf.getRight() - bk, rf.getBottom() - 1, rf.getRight() - 1, rf.getBottom() - 1, 1.8f);
        g.drawLine (rf.getRight() - 1, rf.getBottom() - bk, rf.getRight() - 1, rf.getBottom() - 1, 1.8f);

        g.setColour (accent); g.fillRect (rf.getX() + 9.0f, rf.getY() + 8.0f, 4.0f, 10.0f);
        g.setColour (LNF::kCyberWhite); g.setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
        g.drawText (title, r.getX() + 18, r.getY() + 4, r.getWidth() - 26, 18, juce::Justification::centredLeft);
        g.setColour (accent.withAlpha (0.30f));
        g.drawLine (rf.getX() + 8.0f, rf.getY() + 23.0f, rf.getRight() - 8.0f, rf.getY() + 23.0f, 1.0f);
    };

    if (activeTab == 0)
    {
        drawCard (subCardRects[0], "OSC 1 // 24 WAVETABLES, WARP & UNISON", LNF::kCrimsonGlow);
        drawCard (subCardRects[1], "OSC 2 // WAVETABLE, FM, SUB & DRIFT", LNF::kCyberAmber);
        drawCard (subCardRects[2], "8-MODE STUDIO FILTER & DARK CHORDS", LNF::kCrimsonCore);
        drawCard (subCardRects[3], "AMP & FILTER ENVELOPES", LNF::kCyberDim);

        // Live Serum-Style Wavetable Waveform Displays for OSC 1 & OSC 2!
        auto drawWtScope = [&] (juce::Rectangle<int> r, int wtIdx, float wtPos, int warpMode, float warpAmt, juce::Colour col)
        {
            if (r.isEmpty()) return;
            auto rf = r.toFloat();
            g.setColour (juce::Colour (0xff090507)); g.fillRoundedRectangle (rf, 3.0f);
            g.setColour (col.withAlpha (0.45f)); g.drawRoundedRectangle (rf.reduced (0.5f), 3.0f, 1.0f);
            g.setColour (LNF::kSteelBorder.withAlpha (0.45f));
            g.drawLine (rf.getX() + 4.0f, rf.getCentreY(), rf.getRight() - 4.0f, rf.getCentreY(), 0.8f);

            std::array<float, 96> wave {};
            Hellgate::HellgateWtOscillator::renderPreviewWave (wtIdx, wtPos, warpMode, warpAmt, wave);
            juce::Path p;
            const float x0 = rf.getX() + 4.0f, w = rf.getWidth() - 8.0f;
            const float cy = rf.getCentreY(), amp = rf.getHeight() * 0.40f;
            for (int i = 0; i < 96; ++i)
            {
                const float px = x0 + (static_cast<float> (i) / 95.0f) * w;
                const float py = cy - juce::jlimit (-1.0f, 1.0f, wave[static_cast<size_t> (i)]) * amp;
                if (i == 0) p.startNewSubPath (px, py); else p.lineTo (px, py);
            }
            g.setColour (col.withAlpha (0.28f)); g.strokePath (p, juce::PathStrokeType (3.8f));
            g.setColour (col); g.strokePath (p, juce::PathStrokeType (1.6f));
        };

        drawWtScope (wt1WaveRect,
            static_cast<int> (processor.apvts.getRawParameterValue ("osc1Wave")->load()),
            processor.apvts.getRawParameterValue ("osc1WtPos")->load() * 0.01f,
            static_cast<int> (processor.apvts.getRawParameterValue ("osc1WarpMode")->load()),
            processor.apvts.getRawParameterValue ("osc1WarpAmt")->load() * 0.01f,
            LNF::kCrimsonGlow);

        drawWtScope (wt2WaveRect,
            static_cast<int> (processor.apvts.getRawParameterValue ("osc2Wave")->load()),
            processor.apvts.getRawParameterValue ("osc2WtPos")->load() * 0.01f,
            0, 0.0f, LNF::kCyberAmber);
    }
    else if (activeTab == 1)
    {
        drawCard (subCardRects[0], "LFO 1 // MULTI-WAVE & DUAL ROUTING", LNF::kCrimsonGlow);
        drawCard (subCardRects[1], "LFO 2 // MULTI-WAVE & DUAL ROUTING", LNF::kCyberAmber);
        drawCard (subCardRects[2], "MOD ENVELOPE & 4 PERFORMANCE MACROS", LNF::kCrimsonCore);
        drawCard (subCardRects[3], "GLIDE, MONO/LEGATO, PITCH BEND & MOD WHEEL", LNF::kCyberWhite);

        auto drawLfoMeter = [&] (juce::Rectangle<int> r, float val, juce::Colour col)
        {
            if (r.isEmpty()) return;
            auto rf = r.toFloat();
            g.setColour (juce::Colour (0xff0a0608)); g.fillRoundedRectangle (rf, 3.0f);
            g.setColour (LNF::kSteelBorder); g.drawRoundedRectangle (rf, 3.0f, 1.0f);
            const float cx = rf.getCentreX();
            const float bw = (rf.getWidth() * 0.46f) * juce::jlimit (-1.0f, 1.0f, val);
            g.setColour (col);
            if (bw >= 0.0f) g.fillRoundedRectangle (cx, rf.getY() + 2.0f, bw, rf.getHeight() - 4.0f, 1.5f);
            else            g.fillRoundedRectangle (cx + bw, rf.getY() + 2.0f, -bw, rf.getHeight() - 4.0f, 1.5f);
            g.setColour (LNF::kCyberWhite.withAlpha (0.5f));
            g.drawLine (cx, rf.getY() + 1.0f, cx, rf.getBottom() - 1.0f, 1.0f);
        };
        drawLfoMeter (lfo1MeterRect, processor.getLiveLfo1(), LNF::kCrimsonGlow);
        drawLfoMeter (lfo2MeterRect, processor.getLiveLfo2(), LNF::kCyberAmber);
    }
    else if (activeTab == 2)
    {
        drawCard (subCardRects[0], "TRANCE GATE (2..16 STEPS | L-CLICK: OFF/NORM/ACCENT | R-CLICK: CLEAR)", LNF::kCrimsonGlow);
        drawCard (subCardRects[1], "DARK ARPEGGIATOR & PITCH SEQUENCER (2..16 STEPS, GATE %, SWING, SCALES & MIDI DRAG)", LNF::kCyberAmber);
        drawCard (subCardRects[2], "GLITCH SEQUENCER (2..16 STEPS | R16/R32/R64/REV/CRUSH/TAPE/GATE - L-CLICK CYCLE)", LNF::kCrimsonCore);
    }
    else if (activeTab == 3)
    {
        drawCard (subCardRects[0], "8-PART AGGROTECH DRUM SYNTHESIZER (50 MODELS / PAD = 400 SOUNDS)", LNF::kCrimsonGlow);
        drawCard (subCardRects[1], "8x16 AGGROTECH DRUM SEQUENCER & MIDI DRAG", LNF::kCyberAmber);
    }
    else if (activeTab == 4)
    {
        drawCard (subCardRects[0], "4x OS SATURATION, 6-STAGE PHASER & HYPER-CHORUS", LNF::kCrimsonGlow);
        drawCard (subCardRects[1], "DARK DELAY & CATHEDRAL SHIMMER REVERB", LNF::kCyberAmber);
        drawCard (subCardRects[2], "3-BAND CLUB EQ, LOW-CUT & CHARACTER", LNF::kCrimsonCore);
        drawCard (subCardRects[3], "4/4 SIDECHAIN DUCKER & MASTER BUS", LNF::kCyberWhite);
    }
}

void HellgateMainContentView::resized()
{
    auto b = getLocalBounds().reduced (10);

    // 1. Header
    headerRect = b.removeFromTop (54); b.removeFromTop (6);
    auto hr = headerRect.reduced (10, 10);
    hr.removeFromLeft (402);
    zoomBox.setBounds (hr.removeFromRight (66)); hr.removeFromRight (4);
    helpBtn.setBounds (hr.removeFromRight (28)); hr.removeFromRight (6);
    meterRect = hr.removeFromRight (68).expanded (0, 3); hr.removeFromRight (6);
    kitModeTog.setBounds (hr.removeFromRight (126)); hr.removeFromRight (6);
    glideOnTog.setBounds (hr.removeFromRight (88)); hr.removeFromRight (6);
    headerSeqOnTog.setBounds (hr.removeFromRight (74)); hr.removeFromRight (6);
    abCopyBtn.setBounds (hr.removeFromRight (40)); hr.removeFromRight (4);
    abToggleBtn.setBounds (hr.removeFromRight (58)); hr.removeFromRight (6);
    quickSaveBtn.setBounds (hr.removeFromRight (54)); hr.removeFromRight (6);
    nextPresetBtn.setBounds (hr.removeFromRight (26)); hr.removeFromRight (4);
    prevPresetBtn.setBounds (hr.removeFromLeft (26)); hr.removeFromLeft (4);
    presetBarBtn.setBounds (hr);
    midiLearnBannerBtn.setBounds (headerRect.reduced (250, 10));

    // 2. Direct 2-Row 1-Click Randomizer Strip + Scope + Live Dancing Female Cybergoth Stage
    rndStripRect = b.removeFromTop (76); b.removeFromTop (4);
    auto rs = rndStripRect.reduced (10, 6);
    dancerRect = rs.removeFromRight (112); rs.removeFromRight (10);
    scopeRect  = rs.removeFromRight (195); rs.removeFromRight (12);
    auto row1 = rs.removeFromTop (30);
    rs.removeFromTop (4);
    auto row2 = rs.removeFromTop (30);
    {
        juce::TextButton* r1[7] = { &rndBrutalBtn, &rndMysticBtn, &rndBassBtn, &rndRevBtn, &rndAcidBtn, &rndPadBtn, &rndGateBtn };
        const int w1 = row1.getWidth() / 7;
        for (int i = 0; i < 7; ++i) r1[i]->setBounds ((i == 6 ? row1 : row1.removeFromLeft (w1)).reduced (2, 1));
    }
    {
        juce::TextButton* r2[7] = { &rndChoirBtn, &rndArpBtn, &rndFxBtn, &rndKitBtn, &rndBeatBtn, &mutateBtn, &undoBtn };
        const int w2 = row2.getWidth() / 7;
        for (int i = 0; i < 7; ++i) r2[i]->setBounds ((i == 6 ? row2 : row2.removeFromLeft (w2)).reduced (2, 1));
    }

    // Cybergoth Club Strobe LED Bar
    ledBarRect = b.removeFromTop (9); b.removeFromTop (4);

    keyboardRect = b.removeFromBottom (50); b.removeFromBottom (6);
    miniKeyboard.setBounds (keyboardRect);

    auto tabRow = b.removeFromTop (32); b.removeFromTop (6);
    const int tw = tabRow.getWidth() / 5;
    for (int i = 0; i < 5; ++i) tabButtons[static_cast<size_t> (i)].setBounds ((i == 4 ? tabRow : tabRow.removeFromLeft (tw)).reduced (2, 0));

    tabAreaRect = b;
    for (auto& r : subCardRects) r = {};
    lfo1MeterRect = {}; lfo2MeterRect = {};
    wt1WaveRect = {}; wt2WaveRect = {};

    if (activeTab == 0)
    {
        auto row = tabAreaRect;
        const int w4 = (row.getWidth() - 24) / 4;
        for (int i = 0; i < 4; ++i) { subCardRects[static_cast<size_t> (i)] = (i == 3) ? row : row.removeFromLeft (w4); if (i < 3) row.removeFromLeft (8); }
        {
            auto c = subCardRects[0].reduced (10, 8); c.removeFromTop (26);
            auto top = c.removeFromTop (38);
            osc1WaveCmb.setBounds (top.removeFromLeft (185)); top.removeFromLeft (6);
            osc1WarpModeCmb.setBounds (top);
            c.removeFromTop (6);
            wt1WaveRect = c.removeFromTop (52);
            c.removeFromTop (6);
            auto r1 = c.removeFromTop (122); const int k3a = r1.getWidth() / 3;
            osc1WtPosKnob.setBounds (r1.removeFromLeft (k3a).reduced (2, 2));
            osc1WarpKnob.setBounds  (r1.removeFromLeft (k3a).reduced (2, 2));
            osc1UniKnob.setBounds   (r1.reduced (2, 2));
            c.removeFromTop (6);
            auto r2 = c.removeFromTop (122); const int k3b = r2.getWidth() / 3;
            osc1DetKnob.setBounds (r2.removeFromLeft (k3b).reduced (2, 2));
            osc1SprKnob.setBounds (r2.removeFromLeft (k3b).reduced (2, 2));
            osc1MixKnob.setBounds (r2.reduced (2, 2));
        }
        {
            auto c = subCardRects[1].reduced (10, 8); c.removeFromTop (26);
            osc2WaveCmb.setBounds (c.removeFromTop (38));
            c.removeFromTop (6);
            wt2WaveRect = c.removeFromTop (52);
            c.removeFromTop (4);
            auto r1 = c.removeFromTop (96); const int k3 = r1.getWidth() / 3;
            osc2WtPosKnob.setBounds (r1.removeFromLeft (k3).reduced (2, 1));
            osc2SemiKnob.setBounds  (r1.removeFromLeft (k3).reduced (2, 1));
            osc2FineKnob.setBounds  (r1.reduced (2, 1));
            auto r2 = c.removeFromTop (96); const int k4a = r2.getWidth() / 4;
            osc2UniKnob.setBounds (r2.removeFromLeft (k4a).reduced (1, 1));
            osc2DetKnob.setBounds (r2.removeFromLeft (k4a).reduced (1, 1));
            osc2MixKnob.setBounds (r2.removeFromLeft (k4a).reduced (1, 1));
            driftKnob.setBounds   (r2.reduced (1, 1));
            auto r3 = c.removeFromTop (96); const int k4b = r3.getWidth() / 4;
            fmKnob.setBounds       (r3.removeFromLeft (k4b).reduced (1, 1));
            ringModKnob.setBounds  (r3.removeFromLeft (k4b).reduced (1, 1));
            subMixKnob.setBounds   (r3.removeFromLeft (k4b).reduced (1, 1));
            noiseMixKnob.setBounds (r3.reduced (1, 1));
        }
        {
            auto c = subCardRects[2].reduced (10, 8); c.removeFromTop (26);
            auto topF = c.removeFromTop (40);
            fltModeCmb.setBounds (topF.removeFromLeft (168)); topF.removeFromLeft (6);
            chordModeCmb.setBounds (topF);
            c.removeFromTop (6);
            oscRetrigTog.setBounds (c.removeFromTop (22));
            c.removeFromTop (8);
            auto r1 = c.removeFromTop (135); fltCutKnob.setBounds (r1.removeFromLeft (r1.getWidth() / 2).reduced (8, 4)); fltResKnob.setBounds (r1.reduced (8, 4));
            c.removeFromTop (10);
            auto r2 = c.removeFromTop (130); const int k4f = r2.getWidth() / 4;
            fltDrvKnob.setBounds (r2.removeFromLeft (k4f).reduced (1, 4));
            fltEnvKnob.setBounds (r2.removeFromLeft (k4f).reduced (1, 4));
            fltKeyTrackKnob.setBounds (r2.removeFromLeft (k4f).reduced (1, 4));
            pitchEnvKnob.setBounds (r2.reduced (1, 4));
        }
        {
            auto c = subCardRects[3].reduced (10, 8); c.removeFromTop (26);
            auto r1 = c.removeFromTop (135); ampAKnob.setBounds (r1.removeFromLeft (r1.getWidth() / 2).reduced (8, 4)); ampDKnob.setBounds (r1.reduced (8, 4));
            auto r2 = c.removeFromTop (135); ampSKnob.setBounds (r2.removeFromLeft (r2.getWidth() / 2).reduced (8, 4)); ampRKnob.setBounds (r2.reduced (8, 4));
            c.removeFromTop (8);
            auto r3 = c.removeFromTop (130); const int k4 = r3.getWidth() / 4;
            fltAKnob.setBounds (r3.removeFromLeft (k4).reduced (1, 4)); fltDKnob.setBounds (r3.removeFromLeft (k4).reduced (1, 4));
            fltSKnob.setBounds (r3.removeFromLeft (k4).reduced (1, 4)); fltRKnob.setBounds (r3.reduced (1, 4));
        }
    }
    else if (activeTab == 1)
    {
        auto row = tabAreaRect;
        const int w4 = (row.getWidth() - 24) / 4;
        for (int i = 0; i < 4; ++i) { subCardRects[static_cast<size_t> (i)] = (i == 3) ? row : row.removeFromLeft (w4); if (i < 3) row.removeFromLeft (8); }

        // Card 0: LFO 1
        {
            auto c = subCardRects[0].reduced (10, 8); c.removeFromTop (26);
            lfo1MeterRect = c.removeFromTop (12); c.removeFromTop (8);
            auto top = c.removeFromTop (40);
            lfo1WaveCmb.setBounds (top.removeFromLeft (155)); top.removeFromLeft (6);
            lfoSyncTog.setBounds (top.removeFromLeft (64).withTrimmedTop (14));
            lfo1RetrigTog.setBounds (top.withTrimmedTop (14));
            c.removeFromTop (8);
            auto rRate = c.removeFromTop (105);
            lfoDivCmb.setBounds (rRate.reduced (40, 26));
            lfoRateKnob.setBounds (rRate.reduced (70, 2));
            c.removeFromTop (8);
            auto rA = c.removeFromTop (105);
            lfo1Dest1Cmb.setBounds (rA.removeFromLeft (165).reduced (2, 26));
            lfoAmtKnob.setBounds (rA.reduced (6, 2));
            auto rB = c.removeFromTop (105);
            lfo1Dest2Cmb.setBounds (rB.removeFromLeft (165).reduced (2, 26));
            lfoPitchKnob.setBounds (rB.reduced (6, 2));
        }
        // Card 1: LFO 2
        {
            auto c = subCardRects[1].reduced (10, 8); c.removeFromTop (26);
            lfo2MeterRect = c.removeFromTop (12); c.removeFromTop (8);
            auto top = c.removeFromTop (40);
            lfo2WaveCmb.setBounds (top.removeFromLeft (155)); top.removeFromLeft (6);
            lfo2SyncTog.setBounds (top.removeFromLeft (64).withTrimmedTop (14));
            lfo2RetrigTog.setBounds (top.withTrimmedTop (14));
            c.removeFromTop (8);
            auto rRate = c.removeFromTop (105);
            lfo2DivCmb.setBounds (rRate.reduced (40, 26));
            lfo2RateKnob.setBounds (rRate.reduced (70, 2));
            c.removeFromTop (8);
            auto rA = c.removeFromTop (105);
            lfo2Dest1Cmb.setBounds (rA.removeFromLeft (165).reduced (2, 26));
            lfo2Amt1Knob.setBounds (rA.reduced (6, 2));
            auto rB = c.removeFromTop (105);
            lfo2Dest2Cmb.setBounds (rB.removeFromLeft (165).reduced (2, 26));
            lfo2Amt2Knob.setBounds (rB.reduced (6, 2));
        }
        // Card 2: Mod Envelope + 4 Automatable Performance Macros
        {
            auto c = subCardRects[2].reduced (10, 8); c.removeFromTop (26);
            modEnvDestCmb.setBounds (c.removeFromTop (40)); c.removeFromTop (6);
            auto r1 = c.removeFromTop (108); const int k3 = r1.getWidth() / 3;
            modEnvAKnob.setBounds   (r1.removeFromLeft (k3).reduced (2, 2));
            modEnvDKnob.setBounds   (r1.removeFromLeft (k3).reduced (2, 2));
            modEnvAmtKnob.setBounds (r1.reduced (2, 2));
            c.removeFromTop (10);
            auto rM1 = c.removeFromTop (115);
            macDarkColdKnob.setBounds (rM1.removeFromLeft (rM1.getWidth() / 2).reduced (8, 2));
            macAggroKnob.setBounds    (rM1.reduced (8, 2));
            auto rM2 = c.removeFromTop (115);
            macMotionKnob.setBounds   (rM2.removeFromLeft (rM2.getWidth() / 2).reduced (8, 2));
            macSpaceKnob.setBounds    (rM2.reduced (8, 2));
        }
        // Card 3: Glide, Mono/Legato, Pitch Bend & Mod Wheel
        {
            auto c = subCardRects[3].reduced (10, 8); c.removeFromTop (26);
            monoLegatoTog.setBounds (c.removeFromTop (26)); c.removeFromTop (8);
            auto r1 = c.removeFromTop (135);
            glideKnob.setBounds   (r1.removeFromLeft (r1.getWidth() / 2).reduced (8, 4));
            pbRangeKnob.setBounds (r1.reduced (8, 4));
            c.removeFromTop (10);
            mwDestCmb.setBounds (c.removeFromTop (40)); c.removeFromTop (8);
            auto r2 = c.removeFromTop (135);
            mwAmtKnob.setBounds    (r2.removeFromLeft (r2.getWidth() / 2).reduced (8, 4));
            velToFltKnob.setBounds (r2.reduced (8, 4));
        }
    }
    else if (activeTab == 2)
    {
        auto area = tabAreaRect;
        const int h3 = (area.getHeight() - 16) / 3;
        subCardRects[0] = area.removeFromTop (h3); area.removeFromTop (8);
        subCardRects[1] = area.removeFromTop (h3); area.removeFromTop (8);
        subCardRects[2] = area;

        // Strip 0: Adjustable 2..16 Step Trance Gate
        {
            auto c = subCardRects[0].reduced (10, 6); c.removeFromTop (22);
            auto left = c.removeFromLeft (560);
            auto rTop = left.removeFromTop (24);
            gateOnTog.setBounds (rTop.removeFromLeft (148));
            rTop.removeFromLeft (6);
            auto pRow = rTop; const int pw = pRow.getWidth() / 5;
            gPre1.setBounds (pRow.removeFromLeft (pw).reduced (1)); gPre2.setBounds (pRow.removeFromLeft (pw).reduced (1));
            gPre3.setBounds (pRow.removeFromLeft (pw).reduced (1)); gPre4.setBounds (pRow.removeFromLeft (pw).reduced (1)); gPreRnd.setBounds (pRow.reduced (1));
            left.removeFromTop (4);
            const int k6 = left.getWidth() / 6;
            gateStepsKnob.setBounds  (left.removeFromLeft (k6).reduced (2, 0));
            gateDivCmb.setBounds     (left.removeFromLeft (k6).reduced (2, 26));
            gateDepthKnob.setBounds  (left.removeFromLeft (k6).reduced (2, 0));
            gateLenKnob.setBounds    (left.removeFromLeft (k6).reduced (2, 0));
            gateSmoothKnob.setBounds (left.removeFromLeft (k6).reduced (2, 0));
            gatePanKnob.setBounds    (left.reduced (2, 0));
            c.removeFromLeft (8);
            gateGrid.setBounds (c);
        }
        // Strip 1: Arp & Adjustable 2..16 Step Pitch Seq
        {
            auto c = subCardRects[1].reduced (10, 6); c.removeFromTop (22);
            auto left = c.removeFromLeft (560);
            auto r1 = left.removeFromTop (22);
            arpOnTog.setBounds      (r1.removeFromLeft (118));
            seqOnTog.setBounds      (r1.removeFromLeft (108));
            dawSyncTog.setBounds    (r1.removeFromLeft (104));
            seqDragMidiBtn.setBounds (r1.removeFromRight (102).reduced (0, 1));
            left.removeFromTop (3);
            auto pRow = left.removeFromBottom (21); const int pw = pRow.getWidth() / 5;
            sPre1.setBounds (pRow.removeFromLeft (pw).reduced (1, 0)); sPre2.setBounds (pRow.removeFromLeft (pw).reduced (1, 0));
            sPre3.setBounds (pRow.removeFromLeft (pw).reduced (1, 0)); sPre4.setBounds (pRow.removeFromLeft (pw).reduced (1, 0)); sPreRnd.setBounds (pRow.reduced (1, 0));
            left.removeFromBottom (2);

            auto cmbCol = left.removeFromLeft (215);
            seqScaleCmb.setBounds (cmbCol.removeFromTop (42));
            cmbCol.removeFromTop (6);
            arpModeCmb.setBounds  (cmbCol.removeFromLeft (105));
            cmbCol.removeFromLeft (5);
            seqDivCmb.setBounds   (cmbCol);

            left.removeFromLeft (5);
            const int k5 = left.getWidth() / 5;
            seqStepsKnob.setBounds  (left.removeFromLeft (k5).reduced (1, 0));
            seqGateKnob.setBounds   (left.removeFromLeft (k5).reduced (1, 0));
            seqSwingKnob.setBounds  (left.removeFromLeft (k5).reduced (1, 0));
            arpOctKnob.setBounds    (left.removeFromLeft (k5).reduced (1, 0));
            manualBpmKnob.setBounds (left.reduced (1, 0));
            c.removeFromLeft (8);
            synthSeqGrid.setBounds (c);
        }
        // Strip 2: Adjustable 2..16 Step Glitch Sequencer
        {
            auto c = subCardRects[2].reduced (10, 6); c.removeFromTop (22);
            auto left = c.removeFromLeft (560);
            auto rTop = left.removeFromTop (24);
            glitchOnTog.setBounds (rTop.removeFromLeft (148));
            rTop.removeFromLeft (6);
            auto pRow = rTop; const int pw = pRow.getWidth() / 5;
            glPre1.setBounds (pRow.removeFromLeft (pw).reduced (1)); glPre2.setBounds (pRow.removeFromLeft (pw).reduced (1));
            glPre3.setBounds (pRow.removeFromLeft (pw).reduced (1)); glPre4.setBounds (pRow.removeFromLeft (pw).reduced (1)); glPreRnd.setBounds (pRow.reduced (1));
            left.removeFromTop (4);
            glitchStepsKnob.setBounds (left.removeFromLeft (110).reduced (4, 0));
            glitchDivCmb.setBounds    (left.removeFromLeft (130).reduced (4, 26));
            glitchMixKnob.setBounds   (left.removeFromLeft (110).reduced (4, 0));
            c.removeFromLeft (8);
            glitchGrid.setBounds (c);
        }
    }
    else if (activeTab == 3)
    {
        auto area = tabAreaRect;
        subCardRects[0] = area.removeFromTop (275);
        area.removeFromTop (8);
        subCardRects[1] = area;

        // 8 Drum Pads in 2x4 grid
        {
            auto c = subCardRects[0].reduced (8, 6); c.removeFromTop (22);
            const int rh = c.getHeight() / 2;
            for (int r = 0; r < 2; ++r)
            {
                auto row = (r == 0) ? c.removeFromTop (rh) : c;
                const int cw = row.getWidth() / 4;
                for (int col = 0; col < 4; ++col)
                {
                    const int d = r * 4 + col;
                    auto pad = (col == 3 ? row : row.removeFromLeft (cw)).reduced (3, 2);
                    auto& ui = drumPadUIs[static_cast<size_t> (d)];
                    auto top = pad.removeFromTop (21);
                    ui.soloBtn.setBounds (top.removeFromRight (26)); top.removeFromRight (2);
                    ui.muteBtn.setBounds (top.removeFromRight (26)); top.removeFromRight (2);
                    ui.rndBtn.setBounds  (top.removeFromRight (26)); top.removeFromRight (2);
                    ui.trigBtn.setBounds (top);
                    pad.removeFromTop (2);
                    ui.modelBox.setBounds (pad.removeFromTop (20));
                    const int k5 = pad.getWidth() / 5;
                    ui.pitchK.setBounds (pad.removeFromLeft (k5)); ui.decayK.setBounds (pad.removeFromLeft (k5));
                    ui.toneK.setBounds  (pad.removeFromLeft (k5)); ui.driveK.setBounds (pad.removeFromLeft (k5));
                    ui.levelK.setBounds (pad);
                }
            }
        }
        // Bottom: 8x16 Aggrotech Drum Matrix + Controls
        {
            auto c = subCardRects[1].reduced (10, 6); c.removeFromTop (22);
            auto bar = c.removeFromTop (26);
            drumSeqOnTog.setBounds   (bar.removeFromLeft (120));
            drumKeyTrigTog.setBounds (bar.removeFromLeft (172));
            drumLockTog.setBounds    (bar.removeFromLeft (102));
            dPat1.setBounds (bar.removeFromLeft (96).reduced (2, 0));
            dPat2.setBounds (bar.removeFromLeft (96).reduced (2, 0));
            dPat3.setBounds (bar.removeFromLeft (88).reduced (2, 0));
            dPat4.setBounds (bar.removeFromLeft (78).reduced (2, 0));
            dPatRnd.setBounds (bar.removeFromLeft (90).reduced (2, 0));
            dKitRnd.setBounds (bar.removeFromLeft (86).reduced (2, 0));
            dragMidiBtn.setBounds (bar.removeFromRight (110).reduced (2, 0));
            c.removeFromTop (4);
            drumMatrix.setBounds (c);
        }
    }
    else if (activeTab == 4)
    {
        auto row = tabAreaRect; const int w4 = (row.getWidth() - 24) / 4;
        for (int i = 0; i < 4; ++i) { subCardRects[static_cast<size_t> (i)] = (i == 3) ? row : row.removeFromLeft (w4); if (i < 3) row.removeFromLeft (8); }
        {
            auto c = subCardRects[0].reduced (10, 8); c.removeFromTop (26);
            distOnTog.setBounds (c.removeFromTop (24)); distModeCmb.setBounds (c.removeFromTop (40)); c.removeFromTop (12);
            auto r1 = c.removeFromTop (145); distDriveKnob.setBounds (r1.removeFromLeft (r1.getWidth() / 2).reduced (8, 4)); distMixKnob.setBounds (r1.reduced (8, 4));
            c.removeFromTop (12);
            auto r2 = c.removeFromTop (145); phaserMixKnob.setBounds (r2.removeFromLeft (r2.getWidth() / 2).reduced (8, 4)); chorusMixKnob.setBounds (r2.reduced (8, 4));
        }
        {
            auto c = subCardRects[1].reduced (10, 8); c.removeFromTop (26);
            delaySyncTog.setBounds (c.removeFromTop (22)); c.removeFromTop (4);
            auto rD = c.removeFromTop (124); const int k3d = rD.getWidth() / 3;
            auto dA = rD.removeFromLeft (k3d);
            delayMsKnob.setBounds (dA.reduced (2, 2)); delayDivCmb.setBounds (dA.reduced (2, 28));
            delayFbKnob.setBounds  (rD.removeFromLeft (k3d).reduced (2, 2));
            delayMixKnob.setBounds (rD.reduced (2, 2));
            c.removeFromTop (8);
            auto rR1 = c.removeFromTop (115);
            revSizeKnob.setBounds (rR1.removeFromLeft (rR1.getWidth() / 2).reduced (8, 2));
            revDampKnob.setBounds (rR1.reduced (8, 2));
            auto rR2 = c.removeFromTop (115);
            revShimmerKnob.setBounds (rR2.removeFromLeft (rR2.getWidth() / 2).reduced (8, 2));
            revMixKnob.setBounds     (rR2.reduced (8, 2));
        }
        {
            auto c = subCardRects[2].reduced (10, 8); c.removeFromTop (26); c.removeFromTop (12);
            auto r1 = c.removeFromTop (155); const int k3a = r1.getWidth() / 3;
            lowCutKnob.setBounds (r1.removeFromLeft (k3a).reduced (2, 4));
            eqLowKnob.setBounds  (r1.removeFromLeft (k3a).reduced (2, 4));
            eqMidKnob.setBounds  (r1.reduced (2, 4));
            c.removeFromTop (14);
            auto r2 = c.removeFromTop (155); const int k3b = r2.getWidth() / 3;
            eqHighKnob.setBounds       (r2.removeFromLeft (k3b).reduced (2, 4));
            analogWarmthKnob.setBounds (r2.removeFromLeft (k3b).reduced (2, 4));
            coldAirKnob.setBounds      (r2.reduced (2, 4));
        }
        {
            auto c = subCardRects[3].reduced (10, 8); c.removeFromTop (26);
            bassMonoTog.setBounds (c.removeFromTop (24)); c.removeFromTop (12);
            auto r1 = c.removeFromTop (150);
            duckAmtKnob.setBounds (r1.removeFromLeft (r1.getWidth() / 2).reduced (8, 4));
            pumpKnob.setBounds    (r1.reduced (8, 4));
            c.removeFromTop (12);
            masterGainKnob.setBounds (c.removeFromTop (150).reduced (65, 4));
        }
    }

    if (presetOverlay != nullptr) presetOverlay->setBounds (getLocalBounds());
    if (helpOverlay   != nullptr) helpOverlay->setBounds   (getLocalBounds());
}

//==============================================================================
// HellgateAudioProcessorEditor
//==============================================================================
HellgateAudioProcessorEditor::HellgateAudioProcessorEditor (HellgateAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p), content (p, [this] (float s) { applyZoomScale (s); })
{
    addAndMakeVisible (content);
    content.setBounds (0, 0, HellgateMainContentView::kBaseW, HellgateMainContentView::kBaseH);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio (static_cast<double> (HellgateMainContentView::kBaseW) / static_cast<double> (HellgateMainContentView::kBaseH));
    setResizeLimits (920, 533, 2760, 1600);
    setSize (HellgateMainContentView::kBaseW, HellgateMainContentView::kBaseH);
    startTimerHz (30);
}

void HellgateAudioProcessorEditor::applyZoomScale (float scale)
{
    const float s = juce::jlimit (0.75f, 2.0f, scale);
    setSize (juce::roundToInt (HellgateMainContentView::kBaseW * s), juce::roundToInt (HellgateMainContentView::kBaseH * s));
}

void HellgateAudioProcessorEditor::resized()
{
    const float sc = juce::jmin (static_cast<float> (getWidth()) / static_cast<float> (HellgateMainContentView::kBaseW),
                                 static_cast<float> (getHeight()) / static_cast<float> (HellgateMainContentView::kBaseH));
    content.setTransform (juce::AffineTransform::scale (sc));
    content.updateZoomBox (sc);
}
