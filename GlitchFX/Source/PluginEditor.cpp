#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "../../Assets/SonicCryptLogo.h"
#include "SonicCryptTutorialOverlay.h"

namespace
{
    static const juce::Colour kLaneColours[Antigravity::kNumLanes] = {
        juce::Colour (0xff00e5ff), // 0: Gate (Cyan)
        juce::Colour (0xff3a86ff), // 1: Stutter (Electric Blue)
        juce::Colour (0xffffbe0b), // 2: Tape Stop (Amber)
        juce::Colour (0xffc77dff), // 3: Reverse (Neon Purple)
        juce::Colour (0xffff007f), // 4: Pitch Shift (Hot Magenta)
        juce::Colour (0xffaacc00), // 5: Ring Mod (Acid Lime)
        juce::Colour (0xff06d6a0), // 6: Bitcrush (Mint/Emerald)
        juce::Colour (0xffff2a55), // 7: Distortion (Crimson)
        juce::Colour (0xffff7b00), // 8: Filter Wobble (Solar Orange)
        juce::Colour (0xff8338ec), // 9: Comb / Delay (Cyber Violet)
        juce::Colour (0xff2ec4b6), // 10: Granular Synthesis (Aqua/Turquoise)
        juce::Colour (0xffff6b9d)  // 11: Frequency Shifter (Coral Pink)
    };

    static const char* const kLaneNames[Antigravity::kNumLanes] = {
        "TRANCE GATE",
        "STUTTER",
        "TAPE STOP",
        "REVERSE",
        "PITCH SHIFT",
        "RING MOD",
        "BITCRUSH",
        "DIST BOOST",
        "FILTER WOBBLE",
        "COMB / DELAY",
        "GRANULAR",
        "FREQ SHIFT"
    };

    static const char* const kLaneShortNames[Antigravity::kNumLanes] = {
        "GATE",
        "STUT",
        "TAPE",
        "REV",
        "PITCH",
        "RING",
        "CRUSH",
        "DIST",
        "FILT",
        "COMB",
        "GRAN",
        "FSHIFT"
    };
}

//==============================================================================
// StepMatrixComponent Implementation (Crisp Larger Vector Typography)
//==============================================================================
StepMatrixComponent::StepMatrixComponent (AntigravityGlitchFXAudioProcessor& proc)
    : processor (proc)
{
}

StepMatrixComponent::LayoutMetrics StepMatrixComponent::computeMetrics() const noexcept
{
    LayoutMetrics m;
    auto b = getLocalBounds().toFloat().reduced (10.0f, 8.0f);
    m.leftColX  = b.getX();
    m.leftColW  = 274.0f;
    m.grid      = b.withTrimmedLeft (m.leftColW + 8.0f);
    m.headerH   = 25.0f;
    m.gateBarH  = 72.0f;
    m.lanesTopY = m.grid.getY() + m.headerH + m.gateBarH + 6.0f;
    m.laneH     = (m.grid.getBottom() - m.lanesTopY) / static_cast<float> (Antigravity::kNumLanes);
    m.stepW     = m.grid.getWidth() / static_cast<float> (Antigravity::kNumSteps);
    return m;
}

void StepMatrixComponent::paint (juce::Graphics& g)
{
    const auto fullBounds = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0e121a));
    g.fillRoundedRectangle (fullBounds, 8.0f);
    g.setColour (juce::Colour (0xff232c40));
    g.drawRoundedRectangle (fullBounds.reduced (0.5f), 8.0f, 1.3f);

    const auto m = computeMetrics();

    const int activeSteps = juce::jlimit (1, 16, static_cast<int> (processor.apvts.getRawParameterValue ("numSteps")->load()));
    const int playStep    = processor.getCurrentStep();
    const float playPhase = processor.getCurrentStepPhase();
    const bool seqEnabled = processor.apvts.getRawParameterValue ("seqEnabled")->load() > 0.5f;
    const bool seqRunning = seqEnabled && processor.isTransportRunning();
    const bool anySolo    = processor.sequencerData.anyLaneSoloed();

    // --- Left Column Header for Gate Envelope Bar ---
    g.setFont (juce::Font (juce::FontOptions (13.5f).withStyle ("Bold")));
    g.setColour (juce::Colour (0xff00e5ff));
    g.drawText ("GATE ENV / CHOP",
                juce::Rectangle<float> (m.leftColX + 4.0f, m.grid.getY() + m.headerH, m.leftColW - 8.0f, 24.0f),
                juce::Justification::centredLeft, false);

    g.setFont (juce::Font (juce::FontOptions (11.2f)));
    g.setColour (juce::Colour (0xff95a8c9));
    g.drawText ("L-Drag: Level  |  R-Click: 1-4x",
                juce::Rectangle<float> (m.leftColX + 4.0f, m.grid.getY() + m.headerH + 24.0f, m.leftColW - 8.0f, 20.0f),
                juce::Justification::centredLeft, false);

    g.setColour (juce::Colour (0xff7a8dab));
    g.drawText ("ON | S=Solo | RND: L=Rnd R=Clr",
                juce::Rectangle<float> (m.leftColX + 4.0f, m.grid.getY() + m.headerH + 45.0f, m.leftColW - 8.0f, 20.0f),
                juce::Justification::centredLeft, false);

    // --- Left Column Controls for Each of the 12 Lanes ---
    const float powerW = 36.0f;
    const float soloW  = 26.0f;
    const float rndW   = 38.0f;
    const float gap    = 4.0f;
    const float nameW  = m.leftColW - powerW - soloW - rndW - gap * 3.0f;

    for (int lane = 0; lane < Antigravity::kNumLanes; ++lane)
    {
        const auto laneEnum = static_cast<Antigravity::EffectLane> (lane);
        const bool laneOn   = processor.sequencerData.isLaneEnabled (laneEnum);
        const bool laneSolo = processor.sequencerData.isLaneSolo (laneEnum);
        const bool effOn    = processor.sequencerData.isLaneEffectivelyEnabled (laneEnum);
        const bool isSel    = (lane == selectedLane);
        const juce::Colour col = kLaneColours[lane];

        const float ly = m.lanesTopY + static_cast<float> (lane) * m.laneH;
        const float ch = m.laneH - 3.0f;
        const float cy = ly + 1.5f;

        // 1) Power ON/OFF Pill
        juce::Rectangle<float> pwrRect (m.leftColX, cy, powerW, ch);
        if (laneOn)
        {
            g.setColour (col.withAlpha (anySolo && ! laneSolo ? 0.12f : 0.25f));
            g.fillRoundedRectangle (pwrRect, 4.0f);
            g.setColour (col.withAlpha (anySolo && ! laneSolo ? 0.40f : 1.0f));
            g.drawRoundedRectangle (pwrRect, 4.0f, 1.1f);
            g.setFont (juce::Font (juce::FontOptions (11.0f).withStyle ("Bold")));
            g.drawText ("ON", pwrRect, juce::Justification::centred, false);
        }
        else
        {
            g.setColour (juce::Colour (0xff151a24));
            g.fillRoundedRectangle (pwrRect, 4.0f);
            g.setColour (juce::Colour (0xff343e54));
            g.drawRoundedRectangle (pwrRect, 4.0f, 1.0f);
            g.setFont (juce::Font (juce::FontOptions (11.0f).withStyle ("Bold")));
            g.setColour (juce::Colour (0xff5c6780));
            g.drawText ("OFF", pwrRect, juce::Justification::centred, false);
        }

        // 2) Solo ("S") Pill
        juce::Rectangle<float> soloRect (pwrRect.getRight() + gap, cy, soloW, ch);
        if (laneSolo)
        {
            g.setColour (juce::Colour (0xffffbe0b));
            g.fillRoundedRectangle (soloRect, 4.0f);
            g.setFont (juce::Font (juce::FontOptions (11.5f).withStyle ("Bold")));
            g.setColour (juce::Colour (0xff0b0e14));
            g.drawText ("S", soloRect, juce::Justification::centred, false);
        }
        else
        {
            g.setColour (juce::Colour (0xff151b26));
            g.fillRoundedRectangle (soloRect, 4.0f);
            g.setColour (juce::Colour (0xff333d54));
            g.drawRoundedRectangle (soloRect, 4.0f, 1.0f);
            g.setFont (juce::Font (juce::FontOptions (11.5f).withStyle ("Bold")));
            g.setColour (juce::Colour (0xff8a98b3));
            g.drawText ("S", soloRect, juce::Justification::centred, false);
        }

        // 3) Lane Name / Select Pill
        juce::Rectangle<float> nameRect (soloRect.getRight() + gap, cy, nameW, ch);
        if (isSel)
        {
            g.setColour (col.withAlpha (0.22f));
            g.fillRoundedRectangle (nameRect, 4.0f);
            g.setColour (col.withAlpha (0.95f));
            g.drawRoundedRectangle (nameRect, 4.0f, 1.2f);
        }
        else
        {
            g.setColour (juce::Colour (0xff141925));
            g.fillRoundedRectangle (nameRect, 4.0f);
        }

        g.setColour (effOn ? col : juce::Colour (0xff434d63));
        g.fillRoundedRectangle (nameRect.getX() + 4.0f, nameRect.getY() + 3.0f, 3.5f, nameRect.getHeight() - 6.0f, 1.5f);

        g.setFont (juce::Font (juce::FontOptions (12.5f).withStyle ("Bold")));
        g.setColour (effOn ? (isSel ? juce::Colours::white : juce::Colour (0xffe0ecff))
                           : juce::Colour (0xff64708a));
        g.drawFittedText (kLaneNames[lane],
                          nameRect.withTrimmedLeft (11.0f).withTrimmedRight (4.0f).toNearestInt(),
                          juce::Justification::centredLeft, 1, 0.85f);

        // 4) Per-Lane Randomize Button ("RND")
        juce::Rectangle<float> rndRect (nameRect.getRight() + gap, cy, rndW, ch);
        g.setColour (juce::Colour (0xff1a2336));
        g.fillRoundedRectangle (rndRect, 4.0f);
        g.setColour (col.withAlpha (0.60f));
        g.drawRoundedRectangle (rndRect, 4.0f, 1.0f);
        g.setFont (juce::Font (juce::FontOptions (10.8f).withStyle ("Bold")));
        g.setColour (juce::Colour (0xffc9daf5));
        g.drawText ("RND", rndRect, juce::Justification::centred, false);
    }

    // --- Draw 16 Steps ---
    const bool gateLaneEnabled = processor.sequencerData.isLaneEffectivelyEnabled (Antigravity::EffectLane::Gate);

    for (int i = 0; i < Antigravity::kNumSteps; ++i)
    {
        const float sx = m.grid.getX() + static_cast<float> (i) * m.stepW;
        const bool isInRange   = (i < activeSteps);
        const bool isPlaying   = seqRunning && (i == playStep);
        const bool isBeatStart = (i % 4 == 0);

        if ((i / 4) % 2 == 1)
        {
            g.setColour (juce::Colour (0x08ffffff));
            g.fillRect (sx, m.grid.getY(), m.stepW, m.grid.getHeight());
        }

        // 1. Step Number Header
        juce::Rectangle<float> numBox (sx + 2.0f, m.grid.getY(), m.stepW - 4.0f, m.headerH - 2.0f);
        if (isPlaying)
        {
            g.setColour (juce::Colour (0xff00e5ff).withAlpha (0.28f));
            g.fillRoundedRectangle (numBox, 4.0f);
            g.setColour (juce::Colour (0xff00e5ff));
            g.drawRoundedRectangle (numBox, 4.0f, 1.4f);
        }
        else if (isBeatStart)
        {
            g.setColour (juce::Colour (0xff1c2436));
            g.fillRoundedRectangle (numBox, 4.0f);
        }

        g.setFont (juce::Font (juce::FontOptions (12.5f).withStyle (isBeatStart ? "Bold" : "Regular")));
        g.setColour (! isInRange ? juce::Colour (0xff454f66)
                                 : (isPlaying ? juce::Colours::white : juce::Colour (0xffadc0de)));
        g.drawText (juce::String (i + 1), numBox, juce::Justification::centred, false);

        // 2. Glitch Gate Level & Sub-Chop Bar
        const auto& step = processor.sequencerData.getStep (i);
        const bool gateOn = step.gateActive.load (std::memory_order_relaxed);
        const float gateLvl = juce::jlimit (0.0f, 1.0f, step.gateLevel.load (std::memory_order_relaxed));
        const int subdiv = juce::jlimit (1, 4, step.gateSubdiv.load (std::memory_order_relaxed));

        juce::Rectangle<float> barBox (sx + 2.5f, m.grid.getY() + m.headerH, m.stepW - 5.0f, m.gateBarH - 2.0f);
        g.setColour (juce::Colour (0xff151b26));
        g.fillRoundedRectangle (barBox, 4.0f);

        const float gateVisAlpha = (isInRange && gateLaneEnabled) ? 1.0f : 0.24f;

        if (gateOn)
        {
            const float fillH = barBox.getHeight() * gateLvl;
            juce::Rectangle<float> fillRect (barBox.getX(), barBox.getBottom() - fillH, barBox.getWidth(), fillH);

            const float sliceW = (fillRect.getWidth() - static_cast<float> (subdiv - 1) * 1.5f) / static_cast<float> (subdiv);
            for (int s = 0; s < subdiv; ++s)
            {
                const float slX = fillRect.getX() + static_cast<float> (s) * (sliceW + 1.5f);
                juce::Rectangle<float> sliceRect (slX, fillRect.getY(), sliceW, fillRect.getHeight());

                juce::Colour topCol = juce::Colour (0xff00e5ff).withAlpha (0.88f * gateVisAlpha);
                juce::Colour botCol = juce::Colour (0xff0077b6).withAlpha (0.65f * gateVisAlpha);
                if (isPlaying && gateLaneEnabled)
                    topCol = topCol.brighter (0.35f);

                juce::ColourGradient grad (topCol, sliceRect.getX(), sliceRect.getY(),
                                           botCol, sliceRect.getX(), sliceRect.getBottom(), false);
                g.setGradientFill (grad);
                g.fillRoundedRectangle (sliceRect, 2.5f);
            }
        }
        else
        {
            g.setColour (juce::Colour (0xff3c4760));
            g.setFont (juce::Font (juce::FontOptions (11.0f).withStyle ("Bold")));
            g.drawText ("MUTE", barBox, juce::Justification::centred, false);
        }

        if (subdiv > 1)
        {
            juce::Rectangle<float> subBadge (barBox.getX() + 2.0f, barBox.getBottom() - 16.0f, barBox.getWidth() - 4.0f, 14.0f);
            g.setColour (juce::Colour (0xcc0b0f17));
            g.fillRoundedRectangle (subBadge, 3.0f);
            g.setColour (juce::Colour (0xffffbe0b).withAlpha (gateVisAlpha));
            g.setFont (juce::Font (juce::FontOptions (10.5f).withStyle ("Bold")));
            g.drawText (juce::String (subdiv) + "x", subBadge, juce::Justification::centred, false);
        }

        g.setColour (isPlaying ? juce::Colour (0xff00e5ff) : juce::Colour (0xff252f42));
        g.drawRoundedRectangle (barBox, 4.0f, isPlaying ? 1.5f : 1.0f);

        // 3. 12 Multi-Effect Lanes
        for (int lane = 0; lane < Antigravity::kNumLanes; ++lane)
        {
            const auto laneEnum = static_cast<Antigravity::EffectLane> (lane);
            const bool effEnabled = processor.sequencerData.isLaneEffectivelyEnabled (laneEnum);
            const float ly = m.lanesTopY + static_cast<float> (lane) * m.laneH;
            juce::Rectangle<float> cell (sx + 2.5f, ly + 1.5f, m.stepW - 5.0f, m.laneH - 3.0f);

            const bool active = processor.sequencerData.getLaneActive (i, laneEnum);
            const juce::Colour col = kLaneColours[lane];

            if (active)
            {
                const float alpha = (! isInRange) ? 0.18f
                                  : (! effEnabled ? 0.20f
                                  : (isPlaying ? 1.0f : 0.86f));
                g.setColour (col.withAlpha (alpha * 0.30f));
                g.fillRoundedRectangle (cell, 3.5f);

                g.setColour (col.withAlpha (alpha));
                g.fillRoundedRectangle (cell.reduced (3.2f, 3.0f), 2.5f);
                g.drawRoundedRectangle (cell, 3.5f, (isPlaying && effEnabled) ? 1.6f : 0.9f);
            }
            else
            {
                g.setColour (lane == selectedLane ? juce::Colour (0xff192030) : juce::Colour (0xff141a24));
                g.fillRoundedRectangle (cell, 3.5f);
                g.setColour (juce::Colour (0xff222a3a));
                g.drawRoundedRectangle (cell, 3.5f, 0.9f);
            }
        }

        // Playhead vertical line
        if (isPlaying)
        {
            const float playX = sx + playPhase * m.stepW;
            g.setColour (juce::Colours::white.withAlpha (0.70f));
            g.drawVerticalLine (static_cast<int> (playX), m.grid.getY() + m.headerH, m.grid.getBottom());
        }
    }
}

void StepMatrixComponent::mouseDown (const juce::MouseEvent& e)
{
    handleMouseInteraction (e.position, true, e.mods.isPopupMenu() || e.mods.isRightButtonDown());
}

void StepMatrixComponent::mouseDrag (const juce::MouseEvent& e)
{
    handleMouseInteraction (e.position, false, e.mods.isPopupMenu() || e.mods.isRightButtonDown());
}

void StepMatrixComponent::handleMouseInteraction (juce::Point<float> pos, bool isInitialClick, bool isRightClick)
{
    const auto m = computeMetrics();

    if (isInitialClick && pos.x >= m.leftColX && pos.x <= (m.leftColX + m.leftColW)
        && pos.y >= m.lanesTopY && pos.y <= m.grid.getBottom())
    {
        const int laneIdx = juce::jlimit (0, Antigravity::kNumLanes - 1,
                                          static_cast<int> ((pos.y - m.lanesTopY) / m.laneH));
        const auto laneEnum = static_cast<Antigravity::EffectLane> (laneIdx);

        const float powerW = 36.0f;
        const float soloW  = 26.0f;
        const float rndW   = 38.0f;
        const float gap    = 4.0f;
        const float nameW  = m.leftColW - powerW - soloW - rndW - gap * 3.0f;

        const float relX = pos.x - m.leftColX;

        if (relX <= powerW)
        {
            const bool cur = processor.sequencerData.isLaneEnabled (laneEnum);
            processor.sequencerData.setLaneEnabled (laneEnum, ! cur);
            repaint();
            if (onLaneSelected)
                onLaneSelected (selectedLane);
        }
        else if (relX <= (powerW + gap + soloW))
        {
            const bool cur = processor.sequencerData.isLaneSolo (laneEnum);
            processor.sequencerData.setLaneSolo (laneEnum, ! cur);
            repaint();
            if (onLaneSelected)
                onLaneSelected (selectedLane);
        }
        else if (relX >= (powerW + gap + soloW + gap + nameW + gap))
        {
            if (isRightClick)
            {
                processor.sequencerData.clearLane (laneEnum);
            }
            else
            {
                processor.sequencerData.randomizeLane (laneEnum);
                processor.randomizeLaneParameters (laneEnum);
                selectedLane = laneIdx;
                if (onLaneSelected)
                    onLaneSelected (laneIdx);
            }
            repaint();
        }
        else
        {
            selectedLane = laneIdx;
            if (onLaneSelected)
                onLaneSelected (laneIdx);
            repaint();
        }
        dragLaneIndex = -1;
        return;
    }

    if (! m.grid.contains (pos.x, juce::jlimit (m.grid.getY(), m.grid.getBottom() - 1.0f, pos.y)))
        return;

    const int stepIdx = juce::jlimit (0, Antigravity::kNumSteps - 1,
                                      static_cast<int> ((pos.x - m.grid.getX()) / m.stepW));
    const float gateTopY = m.grid.getY() + m.headerH;
    auto& step = processor.sequencerData.getStep (stepIdx);

    if (pos.y >= gateTopY && pos.y <= gateTopY + m.gateBarH)
    {
        if (isInitialClick)
        {
            dragLaneIndex = -100;
            selectedLane = 0;
            if (onLaneSelected)
                onLaneSelected (0);
        }

        if (dragLaneIndex == -100)
        {
            if (isRightClick && isInitialClick)
            {
                const int curSub = step.gateSubdiv.load();
                step.gateSubdiv.store ((curSub % 4) + 1);
            }
            else if (! isRightClick)
            {
                const float norm = 1.0f - juce::jlimit (0.0f, 1.0f, (pos.y - gateTopY) / m.gateBarH);
                if (norm < 0.06f)
                {
                    step.gateActive.store (false);
                    step.gateLevel.store (0.0f);
                }
                else
                {
                    step.gateActive.store (true);
                    step.gateLevel.store (norm);
                }
            }
            repaint();
        }
        return;
    }

    if (pos.y >= m.lanesTopY && pos.y <= m.grid.getBottom())
    {
        const int laneIdx = juce::jlimit (0, Antigravity::kNumLanes - 1,
                                          static_cast<int> ((pos.y - m.lanesTopY) / m.laneH));
        const auto laneEnum = static_cast<Antigravity::EffectLane> (laneIdx);

        if (isInitialClick)
        {
            dragLaneIndex = laneIdx;
            selectedLane = laneIdx;
            if (onLaneSelected)
                onLaneSelected (laneIdx);

            const bool cur = processor.sequencerData.getLaneActive (stepIdx, laneEnum);
            dragPaintState = isRightClick ? false : (! cur);
        }

        if (dragLaneIndex >= 0 && dragLaneIndex < Antigravity::kNumLanes)
        {
            const auto targetLane = static_cast<Antigravity::EffectLane> (dragLaneIndex);
            processor.sequencerData.setLaneActive (stepIdx, targetLane, dragPaintState);
            if (targetLane == Antigravity::EffectLane::Gate && dragPaintState && step.gateLevel.load() < 0.1f)
                step.gateLevel.store (0.85f);
            repaint();
        }
    }
}

//==============================================================================
// GlitchMainContentView (Fixed Logical 1320 x 860, Crisp Large Fonts)
//==============================================================================
GlitchMainContentView::GlitchMainContentView (AntigravityGlitchFXAudioProcessor& p, std::function<void (float)> onZoomRequested)
    : audioProcessor (p),
      zoomCallback (std::move (onZoomRequested)),
      stepMatrix (p)
{
    stepMatrix.onLaneSelected = [this] (int laneIdx)
    {
        selectInspectorLane (laneIdx);
    };
    addAndMakeVisible (stepMatrix);

    // --- Header Bar Controls ---
    seqEnableBtn.setColour (juce::ToggleButton::textColourId, juce::Colour (0xffe8f1ff));
    seqEnableBtn.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xff00e5ff));
    addAndMakeVisible (seqEnableBtn);
    seqEnableAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.apvts, "seqEnabled", seqEnableBtn);

    presetBox.onChange = [this]()
    {
        const int id = presetBox.getSelectedId();
        if (id == 5)
        {
            audioProcessor.sequencerData.loadPreset (0);
            audioProcessor.setCurrentPresetName (presetBox.getText());
        }
        else if (id >= 1 && id <= 4)
        {
            audioProcessor.sequencerData.loadPreset (id);
            audioProcessor.setCurrentPresetName (presetBox.getText());
        }
        else if (id >= 100)
        {
            const int userIdx = id - 100;
            if (userIdx >= 0 && userIdx < userPresetFiles.size())
            {
                audioProcessor.loadPresetFromFile (userPresetFiles[userIdx]);
                audioProcessor.setCurrentPresetName (userPresetFiles[userIdx].getFileNameWithoutExtension());
            }
        }
        stepMatrix.repaint();
        selectInspectorLane (activeInspectorLane);
    };
    presetBox.onReselect = presetBox.onChange; // picking the shown preset again reloads it
    addAndMakeVisible (presetBox);
    refreshPresetList (audioProcessor.getCurrentPresetName());

    savePresetBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1a2b28));
    savePresetBtn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff06d6a0));
    savePresetBtn.onClick = [this]() { openSavePresetDialog(); };
    addAndMakeVisible (savePresetBtn);

    loadPresetBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1d2638));
    loadPresetBtn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff9ec5ff));
    loadPresetBtn.onClick = [this]() { openLoadPresetDialog(); };
    addAndMakeVisible (loadPresetBtn);

    randomBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1f293d));
    randomBtn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff00e5ff));
    randomBtn.onClick = [this]()
    {
        audioProcessor.sequencerData.randomizePattern();
        audioProcessor.randomizeAllEffectParameters();
        const auto uniqueName = audioProcessor.generateUniqueRandomPresetName();
        presetBox.setText (uniqueName, juce::dontSendNotification);
        stepMatrix.repaint();
    };
    addAndMakeVisible (randomBtn);

    clearBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1f293d));
    clearBtn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xffff6b6b));
    clearBtn.onClick = [this]()
    {
        audioProcessor.sequencerData.clearAll();
        stepMatrix.repaint();
    };
    addAndMakeVisible (clearBtn);

    testLoopBtn.setColour (juce::ToggleButton::textColourId, juce::Colour (0xffffbe0b));
    testLoopBtn.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffffbe0b));
    testLoopBtn.setToggleState (audioProcessor.isTestToneActive(), juce::dontSendNotification);
    testLoopBtn.onClick = [this]()
    {
        audioProcessor.setTestToneActive (testLoopBtn.getToggleState());
    };
    addAndMakeVisible (testLoopBtn);

    guideBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff142630));
    guideBtn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff00e5ff));
    guideBtn.setTooltip ("Open Interactive Quick-Start Guide & Tutorial");
    guideBtn.onClick = [this]() { openTutorial(); };
    addAndMakeVisible (guideBtn);

    // Quick HiDPI Zoom Selector (scales entire vector UI + fonts!)
    zoomBox.addItem ("75%",  75);
    zoomBox.addItem ("90%",  90);
    zoomBox.addItem ("100%", 100);
    zoomBox.addItem ("125%", 125);
    zoomBox.addItem ("150%", 150);
    zoomBox.addItem ("175%", 175);
    zoomBox.addItem ("200%", 200);
    zoomBox.setSelectedId (100, juce::dontSendNotification);
    zoomBox.onChange = [this]()
    {
        const int pct = zoomBox.getSelectedId();
        if (pct > 0 && zoomCallback)
            zoomCallback (static_cast<float> (pct) * 0.01f);
    };
    addAndMakeVisible (zoomBox);

    // --- 12 Effect Inspector Tab Buttons ---
    for (int i = 0; i < Antigravity::kNumLanes; ++i)
    {
        auto& btn = laneTabButtons[static_cast<size_t> (i)];
        btn.setButtonText (kLaneShortNames[i]);
        btn.onClick = [this, i]()
        {
            stepMatrix.setSelectedLane (i);
            selectInspectorLane (i);
        };
        addAndMakeVisible (btn);
    }

    rndParamsBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1c2638));
    rndParamsBtn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xff00e5ff));
    rndParamsBtn.onClick = [this]()
    {
        audioProcessor.randomizeLaneParameters (static_cast<Antigravity::EffectLane> (activeInspectorLane));
    };
    addAndMakeVisible (rndParamsBtn);

    // --- Always-Visible Sequencer & Master Controls ---
    setupCombo (stepRateCombo,    "stepDivision", "STEP RATE", { "1/4 Beat", "1/8 Note", "1/16 Grid", "1/32 Fast" });
    setupCombo (triggerModeCombo, "triggerMode",  "TRIG MODE", { "DAW+Audio", "DAW Only", "Audio Trig", "Free Run" });
    setupKnob  (lengthKnob,       "numSteps",     "STEPS",     juce::Colour (0xff00e5ff));
    setupKnob  (swingKnob,        "swing",        "SWING %",   juce::Colour (0xff00e5ff));
    setupKnob  (fallbackBpmKnob,  "fallbackBpm",  "INT BPM",   juce::Colour (0xffffbe0b));
    setupKnob  (toneFilterKnob,   "toneFilter",   "DJ LP/HP",  juce::Colour (0xffff7b00));
    setupKnob  (dryWetKnob,       "dryWet",       "DRY / WET", juce::Colour (0xffe0ecff));
    setupKnob  (outputGainKnob,   "outputGain",   "OUT dB",    juce::Colour (0xffe0ecff));

    // --- 1. Trance / Glitch Gate ---
    const auto cGate = kLaneColours[0];
    trancePatternBox.addItem ("Euro Trance 16th", 1);
    trancePatternBox.addItem ("Psytrance Roll",   2);
    trancePatternBox.addItem ("Offbeat Pump",     3);
    trancePatternBox.addItem ("Glitch Ratchet",   4);
    trancePatternBox.addItem ("UK Syncopated",    5);
    trancePatternBox.addItem ("All Open (Off)",   6);
    trancePatternBox.setTextWhenNothingSelected ("Load Rhythm...");
    trancePatternBox.onChange = [this]()
    {
        const int id = trancePatternBox.getSelectedId();
        if (id >= 1 && id <= 6)
        {
            audioProcessor.sequencerData.loadTranceGatePattern (id - 1);
            trancePatternBox.setSelectedId (0, juce::dontSendNotification); // so the same rhythm can be loaded again
            stepMatrix.repaint();
        }
    };
    addAndMakeVisible (trancePatternBox);

    trancePatternLabel.setText ("TRANCE RHYTHM", juce::dontSendNotification);
    trancePatternLabel.setFont (juce::Font (juce::FontOptions (12.0f).withStyle ("Bold")));
    trancePatternLabel.setColour (juce::Label::textColourId, juce::Colour (0xffaec0de));
    trancePatternLabel.setJustificationType (juce::Justification::centred);
    trancePatternLabel.setMinimumHorizontalScale (0.78f);
    addAndMakeVisible (trancePatternLabel);

    setupKnob (gateDepthKnob,     "gateDepth",     "DEPTH %",    cGate);
    setupKnob (gateWidthKnob,     "gateWidth",     "WIDTH %",    cGate);
    setupKnob (gateAttackKnob,    "gateAttack",    "ATTACK ms",  cGate);
    setupKnob (gateReleaseKnob,   "gateRelease",   "RELEASE ms", cGate);
    setupKnob (gateFilterEnvKnob, "gateFilterEnv", "FILTER ENV", cGate);
    setupKnob (gateStereoPanKnob, "gateStereoPan", "PING-PONG",  cGate);

    // --- 2. Stutter ---
    const auto cStut = kLaneColours[1];
    setupCombo (stutterSubdivCombo,   "stutterSubdiv",    "STUTTER DIV", { "1x Step", "2x Fast", "4x Micro", "8x Buzz" });
    setupKnob  (stutterMixKnob,       "stutterMix",       "STUTTER MIX", cStut);
    setupKnob  (stutterPitchRampKnob, "stutterPitchRamp", "PITCH RAMP",  cStut);
    setupKnob  (stutterDecayKnob,     "stutterDecay",     "DECAY %",     cStut);
    setupKnob  (stutterWindowKnob,    "stutterWindow",    "WINDOW %",    cStut);

    // --- 3. Tape Stop ---
    const auto cTape = kLaneColours[2];
    setupCombo (tapeDirectionCombo, "tapeDirection", "TAPE MODE",   { "Tape Stop", "Spin-Up" });
    setupKnob  (tapeBrakeKnob,      "tapeStopCurve", "BRAKE CURVE", cTape);
    setupKnob  (tapeSpeedKnob,      "tapeSpeed",     "BRAKE SPEED", cTape);
    setupKnob  (tapeMixKnob,        "tapeMix",       "TAPE MIX",    cTape);

    // --- 4. Reverse ---
    const auto cRev = kLaneColours[3];
    setupCombo  (reverseLengthCombo,      "reverseLength",     "GRAIN LEN",  { "1/4 Step", "1/2 Step", "1 Step", "2 Steps" });
    setupKnob   (reverseMixKnob,          "reverseMix",        "REVERSE MIX",cRev);
    setupKnob   (reverseSpeedKnob,        "reverseSpeed",      "SPEED",      cRev);
    setupKnob   (reverseFadeKnob,         "reverseFade",       "FADE %",     cRev);
    setupToggle (reverseStereoSwapToggle, "reverseStereoSwap", "L/R SWAP",   cRev);

    // --- 5. Pitch Shift ---
    const auto cPitch = kLaneColours[4];
    setupKnob (pitchSemitonesKnob, "pitchSemitones", "SEMITONES", cPitch);
    setupKnob (pitchFineKnob,      "pitchFineCents", "FINE CENTS",cPitch);
    setupKnob (pitchGrainKnob,     "pitchGrainMs",   "GRAIN ms",  cPitch);
    setupKnob (pitchGlideKnob,     "pitchGlide",     "GLIDE %",   cPitch);
    setupKnob (pitchMixKnob,       "pitchMix",       "PITCH MIX", cPitch);

    // --- 6. Ring Mod ---
    const auto cRing = kLaneColours[5];
    setupCombo (ringModWaveCombo,  "ringModWave",   "WAVEFORM",   { "Sine", "Triangle", "Square", "Saw" });
    setupKnob  (ringModFreqKnob,   "ringModFreq",   "FREQ Hz",    cRing);
    setupKnob  (ringModSweepKnob,  "ringModSweep",  "STEP SWEEP", cRing);
    setupKnob  (ringModStereoKnob, "ringModStereo", "STEREO Hz",  cRing);
    setupKnob  (ringModMixKnob,    "ringModMix",    "RING MIX",   cRing);

    // --- 7. Bitcrusher ---
    const auto cCrush = kLaneColours[6];
    setupKnob   (crushBitsKnob,       "crushBits",       "BIT DEPTH",  cCrush);
    setupKnob   (crushDownsampleKnob, "crushDownsample", "DOWNSAMPLE", cCrush);
    setupKnob   (crushJitterKnob,     "crushJitter",     "JITTER %",   cCrush);
    setupKnob   (crushMixKnob,        "crushMix",        "CRUSH MIX",  cCrush);
    setupToggle (crushGlobalToggle,   "crushGlobal",     "ALWAYS ON",  cCrush);

    // --- 8. Distortion ---
    const auto cDist = kLaneColours[7];
    setupCombo  (distModeCombo,    "distMode",      "DIST MODE", { "Tube Warm", "Brutal Clip", "Wavefolder", "Rect Fuzz" });
    setupKnob   (distDriveKnob,    "distDrive",     "DRIVE dB",  cDist);
    setupKnob   (distBoostKnob,    "distStepBoost", "STEP +dB",  cDist);
    setupKnob   (distAsymKnob,     "distAsym",      "ASYMMETRY", cDist);
    setupKnob   (distMixKnob,      "distMix",       "DIST MIX",  cDist);
    setupToggle (distGlobalToggle, "distGlobal",    "ALWAYS ON", cDist);

    // --- 9. Filter Wobble ---
    const auto cFilt = kLaneColours[8];
    setupCombo (wobbleFilterTypeCombo, "wobbleFilterType",  "FILTER TYPE",  { "Lowpass", "Bandpass", "Highpass" });
    setupCombo (wobbleRateCombo,       "filterWobbleRate",  "WOBBLE RATE",  { "0.5x Slow", "1x Step", "2x Double", "4x Fast" });
    setupCombo (wobbleShapeCombo,      "filterWobbleShape", "WOBBLE SHAPE", { "Sine Arch", "Saw Down", "Saw Up" });
    setupKnob  (filterWobbleKnob,      "filterWobble",      "WOBBLE %",     cFilt);
    setupKnob  (filterResoKnob,        "filterReso",        "RESONANCE",    cFilt);

    // --- 10. Comb / Delay ---
    const auto cComb = kLaneColours[9];
    setupKnob (combDelayKnob,        "combDelayMs",      "DELAY ms",   cComb);
    setupKnob (combFeedbackKnob,     "combFeedback",     "FEEDBACK %", cComb);
    setupKnob (combStereoSpreadKnob, "combStereoSpread", "STEREO %",   cComb);
    setupKnob (combDampKnob,         "combDamp",         "HF DAMP %",  cComb);
    setupKnob (combMixKnob,          "combMix",          "COMB MIX",   cComb);

    // --- 11. Granular Synthesis ---
    const auto cGran = kLaneColours[10];
    setupCombo (granularModeCombo,   "granularMode",    "CLOUD MODE", { "Fwd Cloud", "Rev Cloud", "Oct Shimmer", "Freeze Spray" });
    setupKnob  (granularDensityKnob, "granularDensity", "DENSITY Hz", cGran);
    setupKnob  (granularSizeKnob,    "granularSizeMs",  "GRAIN ms",   cGran);
    setupKnob  (granularSprayKnob,   "granularSpray",   "SPRAY %",    cGran);
    setupKnob  (granularPitchKnob,   "granularPitchSt", "PITCH ST",   cGran);
    setupKnob  (granularMixKnob,     "granularMix",     "GRAN MIX",   cGran);

    // --- 12. Frequency Shifter ---
    const auto cFsh = kLaneColours[11];
    setupKnob (freqShiftHzKnob,     "freqShiftHz",       "SHIFT Hz",   cFsh);
    setupKnob (freqShiftStereoKnob, "freqShiftStereo",   "BARBERPOLE", cFsh);
    setupKnob (freqShiftFbKnob,     "freqShiftFeedback", "FEEDBACK %", cFsh);
    setupKnob (freqShiftSweepKnob,  "freqShiftSweep",    "STEP SWEEP", cFsh);
    setupKnob (freqShiftMixKnob,    "freqShiftMix",      "SHIFT MIX",  cFsh);

    selectInspectorLane (0);
    setBounds (0, 0, kBaseWidth, kBaseHeight);
}

void GlitchMainContentView::setupKnob (LabeledKnob& k, const juce::String& paramId,
                                       const juce::String& title, juce::Colour accent)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 72, 18);
    k.slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    addAndMakeVisible (k.slider);

    k.label.setText (title, juce::dontSendNotification);
    k.label.setFont (juce::Font (juce::FontOptions (12.0f).withStyle ("Bold")));
    k.label.setColour (juce::Label::textColourId, juce::Colour (0xffaec0de));
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setMinimumHorizontalScale (0.80f);
    addAndMakeVisible (k.label);

    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.apvts, paramId, k.slider);
}

void GlitchMainContentView::setupCombo (LabeledCombo& c, const juce::String& paramId,
                                        const juce::String& title, const juce::StringArray& items)
{
    c.box.addItemList (items, 1);
    addAndMakeVisible (c.box);

    c.label.setText (title, juce::dontSendNotification);
    c.label.setFont (juce::Font (juce::FontOptions (12.0f).withStyle ("Bold")));
    c.label.setColour (juce::Label::textColourId, juce::Colour (0xffaec0de));
    c.label.setJustificationType (juce::Justification::centred);
    c.label.setMinimumHorizontalScale (0.80f);
    addAndMakeVisible (c.label);

    c.attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        audioProcessor.apvts, paramId, c.box);
}

void GlitchMainContentView::setupToggle (LabeledToggle& t, const juce::String& paramId,
                                         const juce::String& title, juce::Colour accent)
{
    t.button.setButtonText (title);
    t.button.setColour (juce::ToggleButton::textColourId, juce::Colour (0xffe4eefc));
    t.button.setColour (juce::ToggleButton::tickColourId, accent);
    addAndMakeVisible (t.button);

    t.attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        audioProcessor.apvts, paramId, t.button);
}

void GlitchMainContentView::updateZoomComboFromScale (float scale)
{
    const int pct = juce::roundToInt (scale * 100.0f);
    static constexpr int kOptions[] = { 75, 90, 100, 125, 150, 175, 200 };
    int bestMatch = 100;
    int bestDiff = 9999;
    for (int opt : kOptions)
    {
        const int d = std::abs (opt - pct);
        if (d < bestDiff)
        {
            bestDiff = d;
            bestMatch = opt;
        }
    }
    if (bestDiff <= 3)
        zoomBox.setSelectedId (bestMatch, juce::dontSendNotification);
    else
        zoomBox.setText (juce::String (pct) + "%", juce::dontSendNotification);
}

void GlitchMainContentView::selectInspectorLane (int laneIndex)
{
    activeInspectorLane = juce::jlimit (0, Antigravity::kNumLanes - 1, laneIndex);

    for (int i = 0; i < Antigravity::kNumLanes; ++i)
    {
        auto& btn = laneTabButtons[static_cast<size_t> (i)];
        const bool isActive = (i == activeInspectorLane);
        const bool isEffOn = audioProcessor.sequencerData.isLaneEffectivelyEnabled (static_cast<Antigravity::EffectLane> (i));
        const juce::Colour col = kLaneColours[i];

        btn.setColour (juce::TextButton::buttonColourId,
                       isActive ? col.withAlpha (0.34f) : juce::Colour (0xff151b28));
        btn.setColour (juce::TextButton::textColourOffId,
                       isActive ? juce::Colours::white : (isEffOn ? col.withAlpha (0.94f) : juce::Colour (0xff525d75)));
    }

    rndParamsBtn.setColour (juce::TextButton::textColourOffId, kLaneColours[activeInspectorLane]);

    updateInspectorVisibility();
    resized();
    repaint();
}

void GlitchMainContentView::updateInspectorVisibility()
{
    const auto show = [this] (int lane) { return activeInspectorLane == lane; };

    trancePatternBox.setVisible (show (0));
    trancePatternLabel.setVisible (show (0));
    gateDepthKnob.setVisible (show (0));
    gateWidthKnob.setVisible (show (0));
    gateAttackKnob.setVisible (show (0));
    gateReleaseKnob.setVisible (show (0));
    gateFilterEnvKnob.setVisible (show (0));
    gateStereoPanKnob.setVisible (show (0));

    stutterSubdivCombo.setVisible (show (1));
    stutterMixKnob.setVisible (show (1));
    stutterPitchRampKnob.setVisible (show (1));
    stutterDecayKnob.setVisible (show (1));
    stutterWindowKnob.setVisible (show (1));

    tapeDirectionCombo.setVisible (show (2));
    tapeBrakeKnob.setVisible (show (2));
    tapeSpeedKnob.setVisible (show (2));
    tapeMixKnob.setVisible (show (2));

    reverseLengthCombo.setVisible (show (3));
    reverseMixKnob.setVisible (show (3));
    reverseSpeedKnob.setVisible (show (3));
    reverseFadeKnob.setVisible (show (3));
    reverseStereoSwapToggle.setVisible (show (3));

    pitchSemitonesKnob.setVisible (show (4));
    pitchFineKnob.setVisible (show (4));
    pitchGrainKnob.setVisible (show (4));
    pitchGlideKnob.setVisible (show (4));
    pitchMixKnob.setVisible (show (4));

    ringModWaveCombo.setVisible (show (5));
    ringModFreqKnob.setVisible (show (5));
    ringModSweepKnob.setVisible (show (5));
    ringModStereoKnob.setVisible (show (5));
    ringModMixKnob.setVisible (show (5));

    crushBitsKnob.setVisible (show (6));
    crushDownsampleKnob.setVisible (show (6));
    crushJitterKnob.setVisible (show (6));
    crushMixKnob.setVisible (show (6));
    crushGlobalToggle.setVisible (show (6));

    distModeCombo.setVisible (show (7));
    distDriveKnob.setVisible (show (7));
    distBoostKnob.setVisible (show (7));
    distAsymKnob.setVisible (show (7));
    distMixKnob.setVisible (show (7));
    distGlobalToggle.setVisible (show (7));

    wobbleFilterTypeCombo.setVisible (show (8));
    wobbleRateCombo.setVisible (show (8));
    wobbleShapeCombo.setVisible (show (8));
    filterWobbleKnob.setVisible (show (8));
    filterResoKnob.setVisible (show (8));

    combDelayKnob.setVisible (show (9));
    combFeedbackKnob.setVisible (show (9));
    combStereoSpreadKnob.setVisible (show (9));
    combDampKnob.setVisible (show (9));
    combMixKnob.setVisible (show (9));

    granularModeCombo.setVisible (show (10));
    granularDensityKnob.setVisible (show (10));
    granularSizeKnob.setVisible (show (10));
    granularSprayKnob.setVisible (show (10));
    granularPitchKnob.setVisible (show (10));
    granularMixKnob.setVisible (show (10));

    freqShiftHzKnob.setVisible (show (11));
    freqShiftStereoKnob.setVisible (show (11));
    freqShiftFbKnob.setVisible (show (11));
    freqShiftSweepKnob.setVisible (show (11));
    freqShiftMixKnob.setVisible (show (11));
}

void GlitchMainContentView::layoutInspectorControls (juce::Rectangle<int> area)
{
    auto placeRow6 = [&] (auto& c0, auto& c1, auto& c2, auto& c3, auto& c4, auto& c5)
    {
        auto r = area;
        const int comboW = 148;
        c0.setBounds (r.removeFromLeft (comboW).reduced (4, 6));
        const int colW = r.getWidth() / 5;
        c1.setBounds (r.removeFromLeft (colW).reduced (4, 6));
        c2.setBounds (r.removeFromLeft (colW).reduced (4, 6));
        c3.setBounds (r.removeFromLeft (colW).reduced (4, 6));
        c4.setBounds (r.removeFromLeft (colW).reduced (4, 6));
        c5.setBounds (r.reduced (4, 6));
    };

    auto placeRow5 = [&] (auto& c0, auto& c1, auto& c2, auto& c3, auto& c4)
    {
        const int colW = area.getWidth() / 5;
        auto r = area;
        c0.setBounds (r.removeFromLeft (colW).reduced (5, 6));
        c1.setBounds (r.removeFromLeft (colW).reduced (5, 6));
        c2.setBounds (r.removeFromLeft (colW).reduced (5, 6));
        c3.setBounds (r.removeFromLeft (colW).reduced (5, 6));
        c4.setBounds (r.reduced (5, 6));
    };

    auto placeRow4 = [&] (auto& c0, auto& c1, auto& c2, auto& c3)
    {
        const int colW = area.getWidth() / 4;
        auto r = area;
        c0.setBounds (r.removeFromLeft (colW).reduced (8, 6));
        c1.setBounds (r.removeFromLeft (colW).reduced (8, 6));
        c2.setBounds (r.removeFromLeft (colW).reduced (8, 6));
        c3.setBounds (r.reduced (8, 6));
    };

    switch (activeInspectorLane)
    {
        case 0:
        {
            auto r = area;
            auto patCol = r.removeFromLeft (156).reduced (4, 6);
            trancePatternLabel.setBounds (patCol.removeFromTop (18));
            trancePatternBox.setBounds   (patCol.withSizeKeepingCentre (patCol.getWidth() - 4, 30));
            const int colW = r.getWidth() / 6;
            gateDepthKnob.setBounds     (r.removeFromLeft (colW).reduced (2, 6));
            gateWidthKnob.setBounds     (r.removeFromLeft (colW).reduced (2, 6));
            gateAttackKnob.setBounds    (r.removeFromLeft (colW).reduced (2, 6));
            gateReleaseKnob.setBounds   (r.removeFromLeft (colW).reduced (2, 6));
            gateFilterEnvKnob.setBounds (r.removeFromLeft (colW).reduced (2, 6));
            gateStereoPanKnob.setBounds (r.reduced (2, 6));
            break;
        }
        case 1:  placeRow5 (stutterSubdivCombo, stutterMixKnob, stutterPitchRampKnob, stutterDecayKnob, stutterWindowKnob); break;
        case 2:  placeRow4 (tapeDirectionCombo, tapeBrakeKnob, tapeSpeedKnob, tapeMixKnob); break;
        case 3:  placeRow5 (reverseLengthCombo, reverseMixKnob, reverseSpeedKnob, reverseFadeKnob, reverseStereoSwapToggle); break;
        case 4:  placeRow5 (pitchSemitonesKnob, pitchFineKnob, pitchGrainKnob, pitchGlideKnob, pitchMixKnob); break;
        case 5:  placeRow5 (ringModWaveCombo, ringModFreqKnob, ringModSweepKnob, ringModStereoKnob, ringModMixKnob); break;
        case 6:  placeRow5 (crushBitsKnob, crushDownsampleKnob, crushJitterKnob, crushMixKnob, crushGlobalToggle); break;
        case 7:  placeRow6 (distModeCombo, distDriveKnob, distBoostKnob, distAsymKnob, distMixKnob, distGlobalToggle); break;
        case 8:  placeRow5 (wobbleFilterTypeCombo, wobbleRateCombo, wobbleShapeCombo, filterWobbleKnob, filterResoKnob); break;
        case 9:  placeRow5 (combDelayKnob, combFeedbackKnob, combStereoSpreadKnob, combDampKnob, combMixKnob); break;
        case 10: placeRow6 (granularModeCombo, granularDensityKnob, granularSizeKnob, granularSprayKnob, granularPitchKnob, granularMixKnob); break;
        case 11: placeRow5 (freqShiftHzKnob, freqShiftStereoKnob, freqShiftFbKnob, freqShiftSweepKnob, freqShiftMixKnob); break;
        default: break;
    }
}

void GlitchMainContentView::refreshPresetList (const juce::String& selectPresetName)
{
    const int prevId = presetBox.getSelectedId();
    presetBox.clear (juce::dontSendNotification);

    presetBox.addSectionHeading ("Factory Patterns");
    presetBox.addItem ("Musical Glitch & Trance Gate", 1);
    presetBox.addItem ("Euro Trance Gate & Shimmer", 2);
    presetBox.addItem ("Renoise Breakbeat Chopper", 3);
    presetBox.addItem ("Ambient Granular & Reverse", 4);
    presetBox.addItem ("Clean Open Pass (Init)", 5);

    userPresetFiles = audioProcessor.getAvailableUserPresets();
    if (! userPresetFiles.isEmpty())
    {
        presetBox.addSeparator();
        presetBox.addSectionHeading ("User Presets");
        for (int i = 0; i < userPresetFiles.size(); ++i)
            presetBox.addItem (userPresetFiles[i].getFileNameWithoutExtension(), 100 + i);
    }

    const juce::String desiredName = selectPresetName.isNotEmpty() ? selectPresetName : audioProcessor.getCurrentPresetName();
    int matchedId = 0;

    for (int idx = 0; idx < presetBox.getNumItems(); ++idx)
    {
        if (presetBox.getItemText (idx) == desiredName)
        {
            matchedId = presetBox.getItemId (idx);
            break;
        }
    }

    if (matchedId > 0)
        presetBox.setSelectedId (matchedId, juce::dontSendNotification);
    else if (desiredName.isNotEmpty())
        presetBox.setText (desiredName, juce::dontSendNotification);
    else
        presetBox.setSelectedId ((prevId > 0) ? prevId : 1, juce::dontSendNotification);
}

void GlitchMainContentView::openSavePresetDialog()
{
    auto startDir = AntigravityGlitchFXAudioProcessor::getUserPresetsDirectory();
    auto suggestedName = juce::File::createLegalFileName (audioProcessor.getCurrentPresetName().replace ("#", ""));
    if (suggestedName.trim().isEmpty())
        suggestedName = "MyGlitchPreset";

    fileChooser = std::make_unique<juce::FileChooser> (
        "Save SonicCrypt GlitchFX Preset",
        startDir.getChildFile (suggestedName.trim() + ".agfx"),
        "*.agfx");

    auto chooserFlags = juce::FileBrowserComponent::saveMode
                      | juce::FileBrowserComponent::canSelectFiles
                      | juce::FileBrowserComponent::warnAboutOverwriting;

    fileChooser->launchAsync (chooserFlags, [this] (const juce::FileChooser& chooser)
    {
        auto file = chooser.getResult();
        if (file != juce::File{})
        {
            if (audioProcessor.savePresetToFile (file))
            {
                const auto savedBaseName = file.getFileNameWithoutExtension();
                audioProcessor.setCurrentPresetName (savedBaseName);
                refreshPresetList (savedBaseName);
            }
        }
    });
}

void GlitchMainContentView::openLoadPresetDialog()
{
    auto startDir = AntigravityGlitchFXAudioProcessor::getUserPresetsDirectory();
    fileChooser = std::make_unique<juce::FileChooser> (
        "Load SonicCrypt GlitchFX Preset",
        startDir,
        "*.agfx");

    auto chooserFlags = juce::FileBrowserComponent::openMode
                      | juce::FileBrowserComponent::canSelectFiles;

    fileChooser->launchAsync (chooserFlags, [this] (const juce::FileChooser& chooser)
    {
        auto file = chooser.getResult();
        if (file.existsAsFile())
        {
            if (audioProcessor.loadPresetFromFile (file))
            {
                const auto loadedBaseName = file.getFileNameWithoutExtension();
                audioProcessor.setCurrentPresetName (loadedBaseName);
                refreshPresetList (loadedBaseName);
                stepMatrix.repaint();
                selectInspectorLane (activeInspectorLane);
            }
        }
    });
}

void GlitchMainContentView::tickUI()
{
    stepMatrix.repaint();
    repaint (headerRect);
}

void GlitchMainContentView::paint (juce::Graphics& g)
{
    juce::ColourGradient bgGrad (juce::Colour (0xff0b0e14), 0.0f, 0.0f,
                                 juce::Colour (0xff121722), 0.0f, static_cast<float> (getHeight()), false);
    g.setGradientFill (bgGrad);
    g.fillAll();

    // --- Header Bar ---
    g.setColour (juce::Colour (0xff111622));
    g.fillRoundedRectangle (headerRect.toFloat(), 8.0f);
    g.setColour (juce::Colour (0xff242e44));
    g.drawRoundedRectangle (headerRect.toFloat(), 8.0f, 1.3f);

    const float titleX = static_cast<float> (headerRect.getX() + 14);
    const float titleY = static_cast<float> (headerRect.getY() + 6);
    g.setFont (juce::Font (juce::FontOptions (19.5f).withStyle ("Bold")));
    SonicCrypt::drawLogo (g, juce::Rectangle<float> (titleX, titleY + 1.0f, 154.0f, 22.0f), juce::Colour (0xff00e5ff));

    g.setFont (juce::Font (juce::FontOptions (19.0f).withStyle ("Bold")));
    g.setColour (juce::Colours::white);
    g.drawText ("// GLITCHFX 12X", juce::Rectangle<float> (titleX + 158.0f, titleY, 160.0f, 24.0f), juce::Justification::centredLeft);

    g.setFont (juce::Font (juce::FontOptions (10.2f)));
    g.setColour (juce::Colour (0xff8ca0c2));
    g.drawText ("12-LANE SEQUENCED MULTI-FX + GRANULAR",
                juce::Rectangle<float> (titleX, titleY + 26.0f, 290.0f, 16.0f),
                juce::Justification::centredLeft);

    // Sync Badge
    if (! syncBadgeRect.isEmpty())
    {
        const bool synced    = audioProcessor.isHostSynced();
        const bool running   = audioProcessor.isTransportRunning();
        const bool audioTrig = audioProcessor.isAudioTriggered();
        const float bpm      = audioProcessor.getCurrentBpm();
        const auto sb = syncBadgeRect.toFloat();

        juce::Colour statusCol = juce::Colour (0xff6c7890);
        juce::String statusTxt = "DAW WAIT";
        if (synced)
        {
            statusCol = juce::Colour (0xff06d6a0);
            statusTxt = "DAW PLAY";
        }
        else if (audioTrig)
        {
            statusCol = juce::Colour (0xff00e5ff);
            statusTxt = "AUDIO TRIG";
        }
        else if (running)
        {
            statusCol = juce::Colour (0xffffbe0b);
            statusTxt = audioProcessor.isTestToneActive() ? "TEST RUN" : "FREE RUN";
        }

        g.setColour (juce::Colour (0xff171e2e));
        g.fillRoundedRectangle (sb, 5.0f);
        g.setColour (statusCol);
        g.drawRoundedRectangle (sb, 5.0f, 1.2f);

        g.setFont (juce::Font (juce::FontOptions (11.0f).withStyle ("Bold")));
        g.drawText (statusTxt, sb.withHeight (sb.getHeight() * 0.5f), juce::Justification::centred);
        g.setColour (juce::Colours::white);
        g.drawText (juce::String (bpm, 1) + " BPM", sb.withTrimmedTop (sb.getHeight() * 0.48f), juce::Justification::centred);
    }

    // Real-Time Scope
    if (scopeRect.getWidth() > 40)
    {
        const auto sc = scopeRect.toFloat();
        g.setColour (juce::Colour (0xff0a0d13));
        g.fillRoundedRectangle (sc, 4.0f);

        std::array<AntigravityGlitchFXAudioProcessor::ScopePoint, AntigravityGlitchFXAudioProcessor::kScopeSize> scopeData;
        audioProcessor.copyScopeData (scopeData);

        juce::Path wavePath, gatePath;
        for (int i = 0; i < AntigravityGlitchFXAudioProcessor::kScopeSize; ++i)
        {
            const float normX = static_cast<float> (i) / static_cast<float> (AntigravityGlitchFXAudioProcessor::kScopeSize - 1);
            const float px = sc.getX() + 3.0f + normX * (sc.getWidth() - 6.0f);
            const float peak = juce::jlimit (0.0f, 1.0f, scopeData[static_cast<size_t> (i)].outPeak);
            const float gEnv = juce::jlimit (0.0f, 1.0f, scopeData[static_cast<size_t> (i)].gateEnv);

            const float pyWave = sc.getBottom() - 3.0f - peak * (sc.getHeight() - 6.0f);
            const float pyGate = sc.getBottom() - 3.0f - gEnv * (sc.getHeight() - 6.0f);

            if (i == 0)
            {
                wavePath.startNewSubPath (px, sc.getBottom() - 3.0f);
                wavePath.lineTo (px, pyWave);
                gatePath.startNewSubPath (px, pyGate);
            }
            else
            {
                wavePath.lineTo (px, pyWave);
                gatePath.lineTo (px, pyGate);
            }
        }
        wavePath.lineTo (sc.getRight() - 3.0f, sc.getBottom() - 3.0f);
        wavePath.closeSubPath();

        g.setColour (juce::Colour (0x55ff2a55));
        g.fillPath (wavePath);
        g.setColour (juce::Colour (0xff00e5ff));
        g.strokePath (gatePath, juce::PathStrokeType (1.5f));
        g.setColour (juce::Colour (0xff242e44));
        g.drawRoundedRectangle (sc, 4.0f, 1.0f);
    }

    // --- Bottom Rack Panel 1: Sequencer & Master ---
    {
        const auto r = masterRackRect.toFloat();
        g.setColour (juce::Colour (0xff101520));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (juce::Colour (0xff232c40));
        g.drawRoundedRectangle (r, 8.0f, 1.3f);

        g.setColour (juce::Colour (0xff00e5ff));
        g.fillRoundedRectangle (r.getX() + 12.0f, r.getY() + 10.0f, 18.0f, 4.5f, 2.0f);
        g.setFont (juce::Font (juce::FontOptions (13.0f).withStyle ("Bold")));
        g.setColour (juce::Colour (0xffe2ecfc));
        g.drawText ("SEQUENCER & MASTER", juce::Rectangle<float> (r.getX() + 36.0f, r.getY() + 4.0f, r.getWidth() - 44.0f, 18.0f),
                    juce::Justification::centredLeft);
    }

    // --- Bottom Rack Panel 2: 12-Effect Inspector ---
    {
        const auto r = inspectorRackRect.toFloat();
        const auto laneEnum = static_cast<Antigravity::EffectLane> (activeInspectorLane);
        const juce::Colour laneCol = kLaneColours[activeInspectorLane];
        const bool effOn = audioProcessor.sequencerData.isLaneEffectivelyEnabled (laneEnum);
        const bool isSolo = audioProcessor.sequencerData.isLaneSolo (laneEnum);

        g.setColour (juce::Colour (0xff101520));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (laneCol.withAlpha (0.50f));
        g.drawRoundedRectangle (r, 8.0f, 1.4f);

        g.setColour (laneCol);
        g.fillRoundedRectangle (r.getX() + 12.0f, r.getY() + 10.0f, 18.0f, 4.5f, 2.0f);

        g.setFont (juce::Font (juce::FontOptions (13.0f).withStyle ("Bold")));
        g.setColour (juce::Colour (0xffe2ecfc));
        juce::String heading = "EFFECT SETTINGS // " + juce::String (kLaneNames[activeInspectorLane]);
        if (isSolo)
            heading += "  [SOLO]";
        else if (! effOn)
            heading += "  [MUTED]";

        g.drawText (heading, juce::Rectangle<float> (r.getX() + 36.0f, r.getY() + 4.0f, r.getWidth() - 160.0f, 18.0f),
                    juce::Justification::centredLeft);
    }
}

void GlitchMainContentView::resized()
{
    auto bounds = getLocalBounds().reduced (10, 8);

    // 1. Header Bar (54px tall for big, clear controls)
    headerRect = bounds.removeFromTop (54);
    bounds.removeFromTop (6);

    auto hRight = headerRect.reduced (8, 9);
    hRight.removeFromLeft (324);

    syncBadgeRect = hRight.removeFromLeft (106);
    hRight.removeFromLeft (6);

    auto zoomR   = hRight.removeFromRight (72);
    hRight.removeFromRight (4);
    auto guideR  = hRight.removeFromRight (58);
    hRight.removeFromRight (4);
    auto testR   = hRight.removeFromRight (66);
    hRight.removeFromRight (4);
    auto clearR  = hRight.removeFromRight (46);
    hRight.removeFromRight (4);
    auto rndR    = hRight.removeFromRight (78);
    hRight.removeFromRight (4);
    auto loadR   = hRight.removeFromRight (54);
    hRight.removeFromRight (4);
    auto saveR   = hRight.removeFromRight (54);
    hRight.removeFromRight (4);
    auto presetR = hRight.removeFromRight (214);
    hRight.removeFromRight (4);
    auto seqR    = hRight.removeFromRight (60);
    hRight.removeFromRight (6);

    scopeRect = hRight;

    seqEnableBtn.setBounds  (seqR);
    presetBox.setBounds     (presetR);
    savePresetBtn.setBounds (saveR);
    loadPresetBtn.setBounds (loadR);
    randomBtn.setBounds     (rndR);
    clearBtn.setBounds      (clearR);
    testLoopBtn.setBounds   (testR);
    guideBtn.setBounds      (guideR);
    zoomBox.setBounds       (zoomR);

    // 2. Bottom Rack Area (254px tall for large knobs & crisp textboxes)
    auto bottomArea = bounds.removeFromBottom (254);
    bounds.removeFromBottom (6);

    // 3. Center 16-Step x 12-Lane Matrix
    stepMatrix.setBounds (bounds);

    // 4. Split Bottom Rack: Left (Sequencer & Master) + Right (12-Effect Inspector)
    masterRackRect = bottomArea.removeFromLeft (468);
    bottomArea.removeFromLeft (8);
    inspectorRackRect = bottomArea;

    auto mInner = masterRackRect.reduced (10, 6);
    mInner.removeFromTop (24);

    auto mRow1 = mInner.removeFromTop (mInner.getHeight() / 2);
    auto mRow2 = mInner;

    const int comboColW = 148;
    const int r1KnobW   = (mRow1.getWidth() - comboColW) / 3;
    stepRateCombo.setBounds   (mRow1.removeFromLeft (comboColW).reduced (2, 2));
    lengthKnob.setBounds      (mRow1.removeFromLeft (r1KnobW).reduced (2, 2));
    swingKnob.setBounds       (mRow1.removeFromLeft (r1KnobW).reduced (2, 2));
    fallbackBpmKnob.setBounds (mRow1.reduced (2, 2));

    const int r2KnobW = (mRow2.getWidth() - comboColW) / 3;
    triggerModeCombo.setBounds (mRow2.removeFromLeft (comboColW).reduced (2, 2));
    toneFilterKnob.setBounds   (mRow2.removeFromLeft (r2KnobW).reduced (2, 2));
    dryWetKnob.setBounds       (mRow2.removeFromLeft (r2KnobW).reduced (2, 2));
    outputGainKnob.setBounds   (mRow2.reduced (2, 2));

    // Layout Right Panel: Inspector Header + 12 Tabs + Active Effect Controls
    auto iInner = inspectorRackRect.reduced (10, 6);
    auto titleRow = iInner.removeFromTop (24);
    rndParamsBtn.setBounds (titleRow.removeFromRight (114).reduced (0, 1));

    iInner.removeFromTop (4);
    auto tabRow = iInner.removeFromTop (30);
    iInner.removeFromTop (6);

    const int tabW = tabRow.getWidth() / Antigravity::kNumLanes;
    for (int i = 0; i < Antigravity::kNumLanes; ++i)
    {
        auto tr = (i == Antigravity::kNumLanes - 1) ? tabRow : tabRow.removeFromLeft (tabW);
        laneTabButtons[static_cast<size_t> (i)].setBounds (tr.reduced (1, 1));
    }

    layoutInspectorControls (iInner);

    if (tutorialOverlay != nullptr)
        tutorialOverlay->setBounds (getLocalBounds());
}

void GlitchMainContentView::openTutorial()
{
    std::vector<SonicCrypt::TutorialStep> steps = {
        {
            "1. QUICK START",
            "12-Lane Sequenced Multi-FX & Granular Glitch Engine",
            "Paint rhythmic audio destruction onto any synth, drum bus, vocal, or full mix using a 16-step x 12-lane effect matrix.",
            "AUDIO IN --> [16-STEP x 12-LANE MATRIX] --> [ACTIVE FX LANES] --> TONE FILTER & DRY/WET --> OUT",
            {
                { "STEP 1 - PAINT EFFECT STEPS",
                  "Click or drag across the 16-step matrix to activate any of the 12 effect lanes on specific beats. Top row controls Trance Gate level & sub-chops." },
                { "STEP 2 - ENABLE / SOLO / RANDOMIZE LANES",
                  "On the left of every lane: toggle ON/OFF, click S to Solo a lane, click the lane name to edit its parameters below, or click RND to randomize just that lane." },
                { "STEP 3 - TRY TEST MODE",
                  "Enable TEST in the top header to audition your glitch pattern immediately with a built-in synth test loop even before feeding audio from your DAW." },
                { "STEP 4 - LOAD PRESETS OR RND ALL",
                  "Pick a factory preset in the header dropdown, save/load your own patterns, or hit RND ALL for instant rhythmic chaos." }
            }
        },
        {
            "2. 12 EFFECT LANES",
            "From Trance Gates & Tape Stops to Granular Clouds",
            "Select any lane tab in the bottom-right Effect Inspector to fine-tune its dedicated sound parameters.",
            "GATE | STUTTER | TAPE STOP | REVERSE | PITCH | RING MOD | BITCRUSH | DIST | WOBBLE | COMB | GRANULAR | FREQ SHIFT",
            {
                { "RHYTHMIC & TIME FX (LANES 1-4)",
                  "Trance Gate (depth, width, filter env, stereo pan), Stutter (sub-chop pitch ramp), Tape Stop (brake/speed/reverse), and Reverse buffer slices." },
                { "PITCH & MODULATION FX (LANES 5-6, 12)",
                  "Pitch Shift (semitones/fine/glide), Ring Modulator (wave/freq/sweep/stereo), and Frequency Shifter (inharmonic Hz shift with feedback)." },
                { "DESTRUCTION & FILTER (LANES 7-9)",
                  "Bitcrusher (bits, downsample, jitter + Global mode), Multi-Mode Distortion (+ Global mode), and tempo-synced Filter Wobble." },
                { "SPACE & TEXTURE (LANES 10-11)",
                  "Metallic Comb/Delay resonator with stereo spread & damping, plus a full Granular Synthesis cloud engine (density, size, spray, pitch)." }
            }
        },
        {
            "3. SYNC & TRIGGER",
            "DAW Sync, Audio Retrigger & Free Run Modes",
            "Control how the 16-step sequencer locks to your song or reacts dynamically to incoming transients.",
            "SEQUENCER & MASTER (Bottom Left): RATE | LENGTH | SWING | TRIGGER MODE | TONE | DRY/WET",
            {
                { "DAW SYNC MODE",
                  "Locks tightly to your host DAW's BPM and transport position so every stutter, gate, and tape stop lands dead on the grid." },
                { "AUDIO RETRIGGER MODE",
                  "Restarts the 16-step sequence automatically whenever incoming audio crosses the trigger threshold - ideal for drum hits and vocals." },
                { "FREE RUN & FALLBACK BPM",
                  "Runs independently using the Fallback BPM knob - great for Standalone use or un-synced experimental live jamming." },
                { "GLOBAL MASTER CONTROLS",
                  "Shape the overall glitch mix with STEP LENGTH (1-16), SWING, bipolar TONE FILTER, parallel DRY/WET blend, and OUTPUT GAIN." }
            }
        },
        {
            "4. PRO TIPS",
            "Creative Workflow, Parameter Randomizer & HiDPI Zoom",
            "Get maximum mileage out of GlitchFX in seconds.",
            "RND PARAMS (Inspector)   |   PER-LANE RND   |   75%-200% VECTOR ZOOM",
            {
                { "RND PARAMS PER EFFECT",
                  "Click RND PARAMS in the bottom-right inspector header to randomize only the knobs of the currently selected effect without touching your step pattern." },
                { "GLOBAL DISTORTION & BITCRUSH",
                  "Enable the Global toggle inside Bitcrusher or Distortion to keep those processors always active on your signal while sequencing all other lanes." },
                { "REAL-TIME WAVEFORM & GATE SCOPE",
                  "Watch the header scope: crimson shows output peak level while cyan traces the live Trance Gate envelope." },
                { "4K-READY VECTOR ZOOM",
                  "Use the top-right Zoom selector (75% to 200%) or drag the window corner to scale the entire crisp vector interface smoothly." }
            }
        }
    };

    tutorialOverlay = std::make_unique<SonicCrypt::TutorialOverlay> (
        "GLITCHFX", juce::Colour (0xff00e5ff), std::move (steps), [this]() { closeTutorial(); });
    addAndMakeVisible (*tutorialOverlay);
    tutorialOverlay->setBounds (getLocalBounds());
    tutorialOverlay->toFront (true);
    tutorialOverlay->grabKeyboardFocus();
}

void GlitchMainContentView::closeTutorial()
{
    tutorialOverlay.reset();
}

//==============================================================================
// AntigravityGlitchFXAudioProcessorEditor (Vector-Scaled Container)
//==============================================================================
AntigravityGlitchFXAudioProcessorEditor::AntigravityGlitchFXAudioProcessorEditor (AntigravityGlitchFXAudioProcessor& p)
    : AudioProcessorEditor (&p),
      contentView (p, [this] (float scale)
      {
          const int newW = juce::roundToInt (static_cast<float> (GlitchMainContentView::kBaseWidth)  * scale);
          const int newH = juce::roundToInt (static_cast<float> (GlitchMainContentView::kBaseHeight) * scale);
          setSize (newW, newH);
      })
{
    setLookAndFeel (&customLookAndFeel);
    addAndMakeVisible (contentView);

    // Fixed aspect ratio + full vector zoom from 70% up to 200% (4K ready!)
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio (static_cast<double> (GlitchMainContentView::kBaseWidth)
                                         / static_cast<double> (GlitchMainContentView::kBaseHeight));
    setResizeLimits (924, 602, 2640, 1720);

    setSize (GlitchMainContentView::kBaseWidth, GlitchMainContentView::kBaseHeight);
    startTimerHz (30);
}

AntigravityGlitchFXAudioProcessorEditor::~AntigravityGlitchFXAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void AntigravityGlitchFXAudioProcessorEditor::timerCallback()
{
    contentView.tickUI();
}

void AntigravityGlitchFXAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0b0e14));
}

void AntigravityGlitchFXAudioProcessorEditor::resized()
{
    const float scaleX = static_cast<float> (getWidth())  / static_cast<float> (GlitchMainContentView::kBaseWidth);
    const float scaleY = static_cast<float> (getHeight()) / static_cast<float> (GlitchMainContentView::kBaseHeight);
    const float scale  = juce::jmin (scaleX, scaleY);

    customLookAndFeel.setUiScale (scale);
    contentView.setBounds (0, 0, GlitchMainContentView::kBaseWidth, GlitchMainContentView::kBaseHeight);
    contentView.setTransform (juce::AffineTransform::scale (scale));
    contentView.updateZoomComboFromScale (scale);
}
