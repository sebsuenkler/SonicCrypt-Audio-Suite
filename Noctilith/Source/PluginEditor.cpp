#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "../../Assets/SonicCryptLogo.h"

using LNF = NoctilithLookAndFeel;

// One-shot parameter change, announced to the host as a complete gesture
static void setParamWithGesture (juce::RangedAudioParameter* p, float normalisedValue)
{
    p->beginChangeGesture();
    p->setValueNotifyingHost (normalisedValue);
    p->endChangeGesture();
}

//==============================================================================
// MidiLearnSlider (Right-Click MIDI Learn + Live CC Badge on Every Knob)
//==============================================================================
void MidiLearnSlider::paint (juce::Graphics& g)
{
    juce::Slider::paint (g);
    if (processor == nullptr || paramId.isEmpty())
        return;

    const bool learning = processor->isLearningParam (paramId);
    const int cc = processor->getMidiCcForParam (paramId);
    if (! learning && cc < 0)
        return;

    const auto b = getLocalBounds().toFloat();
    juce::Rectangle<float> badge (b.getRight() - 40.0f, b.getY() + 1.0f, 39.0f, 13.5f);
    g.setColour (learning ? LNF::kBloodGlow : LNF::kDarkCrimson.withAlpha (0.92f));
    g.fillRoundedRectangle (badge, 3.0f);
    g.setColour (LNF::kBoneWhite.withAlpha (0.75f));
    g.drawRoundedRectangle (badge, 3.0f, 0.8f);
    g.setFont (juce::Font (juce::FontOptions (9.2f).withStyle ("Bold")));
    g.setColour (LNF::kBoneWhite);
    g.drawText (learning ? "LEARN" : ("CC" + juce::String (cc)), badge, juce::Justification::centred, false);
}

void MidiLearnSlider::mouseDown (const juce::MouseEvent& e)
{
    if ((e.mods.isPopupMenu() || e.mods.isRightButtonDown()) && processor != nullptr && paramId.isNotEmpty())
    {
        const bool learning = processor->isLearningParam (paramId);
        const int cc = processor->getMidiCcForParam (paramId);

        juce::PopupMenu menu;
        menu.addItem (1, learning ? ("Cancel MIDI Learn (" + paramTitle + ")")
                                  : ("MIDI Learn: " + paramTitle));
        if (cc >= 0)
            menu.addItem (2, "Clear MIDI CC #" + juce::String (cc));
        menu.addSeparator();
        menu.addItem (3, "Reset to Default");

        const juce::Component::SafePointer<MidiLearnSlider> safe (this);
        auto* proc = processor;
        const auto pid = paramId;
        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                            [this, safe, proc, pid, learning] (int res)
        {
            if (safe == nullptr)
                return; // editor closed while the menu was open
            if (res == 1)
            {
                if (learning) proc->cancelMidiLearn();
                else          proc->startMidiLearn (pid);
                repaint();
            }
            else if (res == 2)
            {
                proc->clearMidiLearnForParam (pid);
                repaint();
            }
            else if (res == 3)
            {
                if (auto* p = proc->apvts.getParameter (pid))
                    setParamWithGesture (p, p->getDefaultValue());
            }
        });
        return;
    }

    juce::Slider::mouseDown (e);
}

//==============================================================================
// EldritchMiniKeyboard (Clickable 3-Octave Lovecraftian Preview Keyboard)
//==============================================================================
EldritchMiniKeyboard::EldritchMiniKeyboard (NoctilithAudioProcessor& p)
    : processor (p)
{
    auto styleBtn = [] (juce::TextButton& b, bool crimson = false)
    {
        b.setColour (juce::TextButton::buttonColourId, crimson ? LNF::kDarkCrimson : juce::Colour (0xff191520));
        b.setColour (juce::TextButton::textColourOffId, LNF::kBoneWhite);
    };
    styleBtn (octDownBtn);
    styleBtn (octUpBtn);
    styleBtn (panicBtn, true);

    octDownBtn.onClick = [this]()
    {
        releaseCurrentMouseNote();
        baseOctave = juce::jlimit (0, 5, baseOctave - 1);
        repaint();
    };
    octUpBtn.onClick = [this]()
    {
        releaseCurrentMouseNote();
        baseOctave = juce::jlimit (0, 5, baseOctave + 1);
        repaint();
    };
    panicBtn.onClick = [this]()
    {
        releaseCurrentMouseNote();
        processor.requestPanic();
    };

    octDownBtn.setTooltip ("Shift mini-keyboard down one octave");
    octUpBtn.setTooltip   ("Shift mini-keyboard up one octave");
    panicBtn.setTooltip   ("PANIC: Immediately stop all active or stuck notes");

    addAndMakeVisible (octDownBtn);
    addAndMakeVisible (octUpBtn);
    addAndMakeVisible (panicBtn);
    setTooltip ("Clickable 3-octave preview keyboard (click & drag for glissando; vertical click position controls velocity)");
}

EldritchMiniKeyboard::~EldritchMiniKeyboard()
{
    releaseCurrentMouseNote();
}

void EldritchMiniKeyboard::resized()
{
    auto b = getLocalBounds().reduced (6, 4);
    auto ctrl = b.removeFromLeft (188);
    auto topR = ctrl.removeFromTop (20);
    octDownBtn.setBounds (topR.removeFromLeft (56).reduced (1, 0));
    octUpBtn.setBounds   (topR.removeFromLeft (56).reduced (1, 0));
    panicBtn.setBounds   (topR.reduced (2, 0));
    b.removeFromLeft (6);
    keysRect = b;
}

int EldritchMiniKeyboard::noteFromPoint (juce::Point<float> pt, float& outVel) const noexcept
{
    const auto kr = keysRect.toFloat();
    if (! kr.contains (pt) || kr.getWidth() < 20.0f)
        return -1;

    static constexpr int kNumOcts = 3;
    static constexpr int kWhiteCount = kNumOcts * 7; // 21 white keys
    static constexpr int kWhiteOffsets[7] = { 0, 2, 4, 5, 7, 9, 11 };
    static constexpr bool kHasSharp[7]    = { true, true, false, true, true, true, false };

    const float kw = kr.getWidth() / static_cast<float> (kWhiteCount);
    const float relY = juce::jlimit (0.0f, 1.0f, (pt.y - kr.getY()) / kr.getHeight());
    outVel = 0.55f + 0.43f * relY;

    const int baseMidi = (baseOctave + 1) * 12;

    // Hit-test black keys first (top 62% of key height)
    if (relY < 0.64f)
    {
        const float bw = kw * 0.62f;
        for (int w = 0; w < kWhiteCount; ++w)
        {
            const int deg = w % 7;
            if (! kHasSharp[deg]) continue;
            const float bx = kr.getX() + (static_cast<float> (w) + 1.0f) * kw - bw * 0.5f;
            if (pt.x >= bx && pt.x <= bx + bw)
                return juce::jlimit (0, 127, baseMidi + (w / 7) * 12 + kWhiteOffsets[deg] + 1);
        }
    }

    // White keys
    const int wIdx = juce::jlimit (0, kWhiteCount - 1, static_cast<int> ((pt.x - kr.getX()) / kw));
    return juce::jlimit (0, 127, baseMidi + (wIdx / 7) * 12 + kWhiteOffsets[wIdx % 7]);
}

void EldritchMiniKeyboard::releaseCurrentMouseNote()
{
    if (currentMouseNote >= 0)
    {
        processor.pushUiMidiNote (currentMouseNote, false, 0.0f);
        currentMouseNote = -1;
    }
}

void EldritchMiniKeyboard::mouseDown (const juce::MouseEvent& e)
{
    float vel = 0.85f;
    const int note = noteFromPoint (e.position, vel);
    if (note >= 0)
    {
        releaseCurrentMouseNote();
        currentMouseNote = note;
        processor.pushUiMidiNote (note, true, vel);
        repaint();
    }
}

void EldritchMiniKeyboard::mouseDrag (const juce::MouseEvent& e)
{
    float vel = 0.85f;
    const int note = noteFromPoint (e.position, vel);
    if (note != currentMouseNote)
    {
        releaseCurrentMouseNote();
        if (note >= 0)
        {
            currentMouseNote = note;
            processor.pushUiMidiNote (note, true, vel);
        }
        repaint();
    }
}

void EldritchMiniKeyboard::mouseUp (const juce::MouseEvent&)
{
    releaseCurrentMouseNote();
    repaint();
}

void EldritchMiniKeyboard::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour (LNF::kStonePanel);
    g.fillRoundedRectangle (b, 7.0f);
    g.setColour (LNF::kStoneBorder);
    g.drawRoundedRectangle (b, 7.0f, 1.2f);

    // Left range label under OCT buttons
    const int baseMidi = (baseOctave + 1) * 12;
    const auto loName = juce::MidiMessage::getMidiNoteName (baseMidi, true, true, 4);
    const auto hiName = juce::MidiMessage::getMidiNoteName (baseMidi + 35, true, true, 4);
    g.setFont (juce::Font (juce::FontOptions (10.5f).withStyle ("Bold")));
    g.setColour (LNF::kBoneDim);
    g.drawText ("KEYS: " + loName + " - " + hiName + "  (CLICK / DRAG)",
                juce::Rectangle<float> (8.0f, b.getBottom() - 19.0f, 188.0f, 16.0f),
                juce::Justification::centredLeft, false);

    // Draw 3-Octave Bone-White & Obsidian-Black Keys
    const auto kr = keysRect.toFloat();
    if (kr.getWidth() < 20.0f) return;

    static constexpr int kWhiteCount = 21;
    static constexpr int kWhiteOffsets[7] = { 0, 2, 4, 5, 7, 9, 11 };
    static constexpr bool kHasSharp[7]    = { true, true, false, true, true, true, false };
    const float kw = kr.getWidth() / static_cast<float> (kWhiteCount);

    // 1. Natural Bone-White Keys
    for (int w = 0; w < kWhiteCount; ++w)
    {
        const int note = baseMidi + (w / 7) * 12 + kWhiteOffsets[w % 7];
        const bool active = processor.isMidiNoteActive (note) || (note == currentMouseNote);

        juce::Rectangle<float> r (kr.getX() + static_cast<float> (w) * kw + 0.6f, kr.getY(), kw - 1.2f, kr.getHeight());
        g.setColour (active ? LNF::kBloodGlow : LNF::kBoneWhite.withAlpha (0.88f));
        g.fillRoundedRectangle (r, 2.5f);
        g.setColour (juce::Colour (0xff1a1620));
        g.drawRoundedRectangle (r, 2.5f, 0.9f);

        if (w % 7 == 0) // Mark C octaves
        {
            g.setFont (juce::Font (juce::FontOptions (9.5f).withStyle ("Bold")));
            g.setColour (active ? LNF::kBoneWhite : juce::Colour (0xff2c2430));
            g.drawText ("C" + juce::String (baseOctave + (w / 7)),
                        r.removeFromBottom (13.0f), juce::Justification::centred, false);
        }
    }

    // 2. Sharp Obsidian-Black Keys
    const float bw = kw * 0.62f;
    const float bh = kr.getHeight() * 0.62f;
    for (int w = 0; w < kWhiteCount; ++w)
    {
        const int deg = w % 7;
        if (! kHasSharp[deg]) continue;
        const int note = baseMidi + (w / 7) * 12 + kWhiteOffsets[deg] + 1;
        const bool active = processor.isMidiNoteActive (note) || (note == currentMouseNote);

        juce::Rectangle<float> r (kr.getX() + (static_cast<float> (w) + 1.0f) * kw - bw * 0.5f, kr.getY(), bw, bh);
        g.setColour (active ? LNF::kBloodCrimson : juce::Colour (0xff100d15));
        g.fillRoundedRectangle (r, 2.2f);
        g.setColour (active ? LNF::kBloodGlow : juce::Colour (0xff3a2f3d));
        g.drawRoundedRectangle (r, 2.2f, 0.9f);
    }
}

//==============================================================================
// RitualOrbComponent (Eldritch X/Y Morph Pad + 4 Glowing Magic Eyes + MIDI Learn)
//==============================================================================
void RitualOrbComponent::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat().reduced (4.0f);
    g.setColour (juce::Colour (0xff0a080d));
    g.fillRoundedRectangle (b, 8.0f);

    // Subtle radial blood-obsidian glow in center
    const float cx = b.getCentreX();
    const float cy = b.getCentreY();
    const float rad = juce::jmin (b.getWidth(), b.getHeight()) * 0.44f;

    juce::ColourGradient centerGlow (LNF::kDarkCrimson.withAlpha (0.35f), cx, cy,
                                     juce::Colours::transparentBlack, cx, cy - rad * 1.15f, true);
    g.setGradientFill (centerGlow);
    g.fillRoundedRectangle (b, 8.0f);

    // Occult concentric geometric sigil rings + 12 arcane compass tick marks
    g.setColour (juce::Colour (0xff3a2836));
    g.drawEllipse (cx - rad, cy - rad, rad * 2.0f, rad * 2.0f, 1.3f);
    g.drawEllipse (cx - rad * 0.65f, cy - rad * 0.65f, rad * 1.30f, rad * 1.30f, 0.9f);
    g.drawEllipse (cx - rad * 0.30f, cy - rad * 0.30f, rad * 0.60f, rad * 0.60f, 0.8f);

    for (int t = 0; t < 12; ++t)
    {
        const float ang = static_cast<float> (t) * juce::MathConstants<float>::twoPi / 12.0f;
        const float rIn  = rad * (t % 3 == 0 ? 0.88f : 0.93f);
        const float rOut = rad * 1.04f;
        g.setColour (t % 3 == 0 ? LNF::kBloodCrimson.withAlpha (0.75f) : juce::Colour (0x55755568));
        g.drawLine (cx + std::cos (ang) * rIn, cy + std::sin (ang) * rIn,
                    cx + std::cos (ang) * rOut, cy + std::sin (ang) * rOut, t % 3 == 0 ? 1.6f : 1.0f);
    }

    // Subtle ritual crosshairs & diagonal sigil lines
    g.setColour (juce::Colour (0x44853646));
    g.drawLine (b.getX() + 18.0f, cy, b.getRight() - 18.0f, cy, 0.9f);
    g.drawLine (cx, b.getY() + 18.0f, cx, b.getBottom() - 18.0f, 0.9f);
    g.drawLine (b.getX() + 26.0f, b.getY() + 26.0f, b.getRight() - 26.0f, b.getBottom() - 26.0f, 0.7f);
    g.drawLine (b.getRight() - 26.0f, b.getY() + 26.0f, b.getX() + 26.0f, b.getBottom() - 26.0f, 0.7f);

    // 4 Corner "Magic Eyes" (HG Fortune AlioNoctis homage!)
    const char* cornerLabels[4] = { "A", "B", "C", "D" };
    const juce::Point<float> eyePos[4] = {
        { b.getX() + 24.0f,     b.getY() + 22.0f },
        { b.getRight() - 24.0f, b.getY() + 22.0f },
        { b.getX() + 24.0f,     b.getBottom() - 22.0f },
        { b.getRight() - 24.0f, b.getBottom() - 22.0f }
    };

    for (int i = 0; i < 4; ++i)
    {
        const float lvl = juce::jlimit (0.0f, 1.0f, processor.getMagicEyeLevel (i));
        const float eyeR = 11.5f;
        const auto ep = eyePos[i];

        // Outer glowing aura
        g.setColour (LNF::kBloodGlow.withAlpha (0.12f + lvl * 0.45f));
        g.fillEllipse (ep.x - eyeR - 3.5f, ep.y - eyeR - 3.5f, (eyeR + 3.5f) * 2.0f, (eyeR + 3.5f) * 2.0f);

        // Eye socket
        g.setColour (juce::Colour (0xff151018));
        g.fillEllipse (ep.x - eyeR, ep.y - eyeR, eyeR * 2.0f, eyeR * 2.0f);

        // Glowing crimson iris proportional to layer weight
        const float irisR = 4.0f + lvl * 6.5f;
        g.setColour (LNF::kBloodCrimson.interpolatedWith (LNF::kBloodGlow, lvl));
        g.fillEllipse (ep.x - irisR, ep.y - irisR, irisR * 2.0f, irisR * 2.0f);

        g.setColour (LNF::kBoneWhite.withAlpha (0.6f + 0.4f * lvl));
        g.drawEllipse (ep.x - eyeR, ep.y - eyeR, eyeR * 2.0f, eyeR * 2.0f, 1.1f);

        g.setFont (juce::Font (juce::FontOptions (11.5f).withStyle ("Bold")));
        g.setColour (LNF::kBoneWhite);
        g.drawText (cornerLabels[i], juce::Rectangle<float> (ep.x - 10.0f, ep.y - 10.0f, 20.0f, 20.0f),
                    juce::Justification::centred, false);
    }

    // Active drag anchor (user set morphX / morphY)
    const auto inner = b.reduced (24.0f, 22.0f);
    const float baseX = inner.getX() + processor.apvts.getRawParameterValue ("morphX")->load() * inner.getWidth();
    const float baseY = inner.getY() + processor.apvts.getRawParameterValue ("morphY")->load() * inner.getHeight();

    // Live modulated orb (after Orbit + Chaos Drift!)
    const float liveX = inner.getX() + processor.getLiveMorphX() * inner.getWidth();
    const float liveY = inner.getY() + processor.getLiveMorphY() * inner.getHeight();

    // Tether line from anchor to live drifting orb
    g.setColour (LNF::kBoneDim.withAlpha (0.45f));
    g.drawLine (baseX, baseY, liveX, liveY, 1.2f);

    // Anchor reticle (Bone White)
    g.setColour (LNF::kBoneWhite.withAlpha (0.80f));
    g.drawEllipse (baseX - 6.0f, baseY - 6.0f, 12.0f, 12.0f, 1.3f);

    // Live pulsing Blood-Crimson Ritual Orb
    g.setColour (LNF::kBloodGlow.withAlpha (0.30f));
    g.fillEllipse (liveX - 15.0f, liveY - 15.0f, 30.0f, 30.0f);
    g.setColour (LNF::kBloodGlow);
    g.fillEllipse (liveX - 7.5f, liveY - 7.5f, 15.0f, 15.0f);
    g.setColour (LNF::kBoneWhite);
    g.fillEllipse (liveX - 3.0f, liveY - 3.0f, 6.0f, 6.0f);

    g.setColour (LNF::kStoneBorder);
    g.drawRoundedRectangle (b, 8.0f, 1.4f);

    // Subtle MIDI Learn / CC badge for Ritual X & Y
    const int ccX = processor.getMidiCcForParam ("morphX");
    const int ccY = processor.getMidiCcForParam ("morphY");
    const bool lrnX = processor.isLearningParam ("morphX");
    const bool lrnY = processor.isLearningParam ("morphY");
    if (ccX >= 0 || ccY >= 0 || lrnX || lrnY)
    {
        juce::String txt;
        if (lrnX)      txt += "LEARN X  ";
        else if (ccX >= 0) txt += "X:CC" + juce::String (ccX) + "  ";
        if (lrnY)      txt += "LEARN Y";
        else if (ccY >= 0) txt += "Y:CC" + juce::String (ccY);

        juce::Rectangle<float> pill (cx - 64.0f, b.getBottom() - 18.0f, 128.0f, 14.0f);
        g.setColour ((lrnX || lrnY) ? LNF::kBloodGlow : LNF::kDarkCrimson.withAlpha (0.90f));
        g.fillRoundedRectangle (pill, 3.0f);
        g.setFont (juce::Font (juce::FontOptions (9.5f).withStyle ("Bold")));
        g.setColour (LNF::kBoneWhite);
        g.drawText (txt.trim(), pill, juce::Justification::centred, false);
    }
}

void RitualOrbComponent::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu() || e.mods.isRightButtonDown())
    {
        showMidiLearnMenu();
        return;
    }
    if (! gestureActive)
    {
        gestureActive = true;
        for (const char* id : { "morphX", "morphY" })
            if (auto* p = processor.apvts.getParameter (id))
                p->beginChangeGesture();
    }
    setFromPos (e.position);
}

void RitualOrbComponent::mouseUp (const juce::MouseEvent&)
{
    if (! gestureActive)
        return;

    gestureActive = false;
    for (const char* id : { "morphX", "morphY" })
        if (auto* p = processor.apvts.getParameter (id))
            p->endChangeGesture();
}

void RitualOrbComponent::showMidiLearnMenu()
{
    const int ccX = processor.getMidiCcForParam ("morphX");
    const int ccY = processor.getMidiCcForParam ("morphY");
    juce::PopupMenu menu;
    menu.addItem (1, processor.isLearningParam ("morphX") ? "Cancel Learn Ritual X" : "MIDI Learn: Ritual X");
    menu.addItem (2, processor.isLearningParam ("morphY") ? "Cancel Learn Ritual Y" : "MIDI Learn: Ritual Y");
    if (ccX >= 0) menu.addItem (3, "Clear Ritual X (CC #" + juce::String (ccX) + ")");
    if (ccY >= 0) menu.addItem (4, "Clear Ritual Y (CC #" + juce::String (ccY) + ")");
    menu.addSeparator();
    menu.addItem (5, "Center Ritual Orb (0.5 / 0.5)");

    const juce::Component::SafePointer<RitualOrbComponent> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this, safe] (int res)
    {
        if (safe == nullptr)
            return; // editor closed while the menu was open
        if (res == 1) { if (processor.isLearningParam ("morphX")) processor.cancelMidiLearn(); else processor.startMidiLearn ("morphX"); }
        else if (res == 2) { if (processor.isLearningParam ("morphY")) processor.cancelMidiLearn(); else processor.startMidiLearn ("morphY"); }
        else if (res == 3) processor.clearMidiLearnForParam ("morphX");
        else if (res == 4) processor.clearMidiLearnForParam ("morphY");
        else if (res == 5)
        {
            if (auto* px = processor.apvts.getParameter ("morphX")) setParamWithGesture (px, 0.5f);
            if (auto* py = processor.apvts.getParameter ("morphY")) setParamWithGesture (py, 0.5f);
        }
        repaint();
    });
}

void RitualOrbComponent::setFromPos (juce::Point<float> pos)
{
    const auto inner = getLocalBounds().toFloat().reduced (28.0f, 26.0f);
    const float nx = juce::jlimit (0.0f, 1.0f, (pos.x - inner.getX()) / juce::jmax (1.0f, inner.getWidth()));
    const float ny = juce::jlimit (0.0f, 1.0f, (pos.y - inner.getY()) / juce::jmax (1.0f, inner.getHeight()));

    if (auto* px = processor.apvts.getParameter ("morphX"))
        px->setValueNotifyingHost (nx);
    if (auto* py = processor.apvts.getParameter ("morphY"))
        py->setValueNotifyingHost (ny);
    repaint();
}

//==============================================================================
// LayerDropZone (Drag & Drop WAV/FLAC/AIFF + Waveform Preview)
//==============================================================================
void LayerDropZone::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour (isHovering ? juce::Colour (0xff2b111a) : juce::Colour (0xff0b090e));
    g.fillRoundedRectangle (b, 5.0f);
    g.setColour (isHovering ? LNF::kBloodGlow : juce::Colour (0xff312633));
    g.drawRoundedRectangle (b.reduced (0.5f), 5.0f, isHovering ? 1.8f : 1.0f);

    const juce::String pre = "L" + juce::String (layerIdx) + "_";
    const int eng = static_cast<int> (processor.apvts.getRawParameterValue (pre + "engine")->load());

    if (eng == 0) // Live Morphing Dark Wavetable (Factory or Imported Custom WAV!)
    {
        const int wtIdx   = static_cast<int> (processor.apvts.getRawParameterValue (pre + "wt")->load());
        const float morph = processor.apvts.getRawParameterValue (pre + "morph")->load() * 0.01f;
        const auto& bank  = processor.getWavetableBank();
        const auto customWt = bank.getCustomWavetableForLayer (layerIdx);

        juce::Path wtPath;
        const float midY = b.getCentreY() + 4.0f;
        const float ampH = b.getHeight() * 0.34f;
        const float w    = b.getWidth() - 10.0f;

        for (int i = 0; i < 96; ++i)
        {
            const double ph = static_cast<double> (i) / 95.0;
            const float val = (customWt != nullptr)
                                ? Noctilith::DarkWavetableBank::sampleCustom (*customWt, morph, ph)
                                : bank.sample (wtIdx, morph, ph);
            const float px  = b.getX() + 5.0f + static_cast<float> (ph) * w;
            const float py  = midY - val * ampH;
            if (i == 0) wtPath.startNewSubPath (px, py);
            else        wtPath.lineTo (px, py);
        }

        g.setColour (customWt != nullptr ? LNF::kBoneWhite : LNF::kBloodGlow.withAlpha (0.85f));
        g.strokePath (wtPath, juce::PathStrokeType (1.65f));

        const auto& wtNames = Noctilith::getWavetableNames();
        const juce::String lbl = (customWt != nullptr)
            ? ("CUSTOM WT // " + customWt->displayName)
            : ("WT // " + wtNames[juce::jlimit (0, wtNames.size() - 1, wtIdx)]);
        g.setFont (juce::Font (juce::FontOptions (10.5f).withStyle ("Bold")));
        g.setColour (customWt != nullptr ? LNF::kBloodGlow : LNF::kBoneWhite);
        g.drawFittedText (lbl, getLocalBounds().reduced (6, 2), juce::Justification::topLeft, 1, 0.80f);
        return;
    }

    if (eng == 2) // Procedural Horror Noise / Foley
    {
        const int nIdx = static_cast<int> (processor.apvts.getRawParameterValue (pre + "noise")->load());
        const auto& nNames = Noctilith::getNoiseModeNames();
        g.setFont (juce::Font (juce::FontOptions (11.0f).withStyle ("Bold")));
        g.setColour (LNF::kBloodGlow);
        g.drawFittedText ("NOISE // " + nNames[juce::jlimit (0, nNames.size() - 1, nIdx)],
                          getLocalBounds().reduced (6, 2), juce::Justification::centred, 1, 0.85f);
        return;
    }

    if (eng == 3) // Sub / FM Drone
    {
        g.setFont (juce::Font (juce::FontOptions (11.0f).withStyle ("Bold")));
        g.setColour (LNF::kBoneDim);
        g.drawFittedText ("SUB ABYSS // FM DRONE", getLocalBounds().reduced (6, 2), juce::Justification::centred, 1, 0.85f);
        return;
    }

    // Sample / Granular Mode with Interactive Visual Start/End Trim Handles!
    if (auto smp = processor.samplePool.getLayerSample (layerIdx))
    {
        const float midY  = b.getCentreY() + 3.0f;
        const float halfH = b.getHeight() * 0.34f;
        const float leftX = b.getX() + 4.0f;
        const float w     = b.getWidth() - 8.0f;

        const float s0 = juce::jlimit (0.0f, 0.95f, processor.apvts.getRawParameterValue (pre + "smpStart")->load());
        const float s1 = juce::jlimit (s0 + 0.04f, 1.0f, processor.apvts.getRawParameterValue (pre + "smpEnd")->load());
        const float xStart = leftX + s0 * w;
        const float xEnd   = leftX + s1 * w;

        g.setColour (LNF::kBloodCrimson.withAlpha (0.88f));
        for (int i = 0; i < 128; ++i)
        {
            const float px = leftX + (static_cast<float> (i) / 127.0f) * w;
            const float amp = smp->previewPeaks[static_cast<size_t> (i)] * halfH;
            const bool inside = (px >= xStart && px <= xEnd);
            g.setColour (inside ? LNF::kBloodCrimson.withAlpha (0.92f) : juce::Colour (0xff3c2832));
            g.drawVerticalLine (static_cast<int> (px), midY - amp, midY + amp);
        }

        // Shaded trim curtains outside [xStart, xEnd]
        g.setColour (juce::Colour (0x8807050a));
        if (xStart > leftX)
            g.fillRect (leftX, b.getY() + 1.0f, xStart - leftX, b.getHeight() - 2.0f);
        if (xEnd < leftX + w)
            g.fillRect (xEnd, b.getY() + 1.0f, (leftX + w) - xEnd, b.getHeight() - 2.0f);

        // Glowing Start & End vertical trim bars + S/E grab flags
        g.setColour (LNF::kBoneWhite);
        g.drawVerticalLine (static_cast<int> (xStart), b.getY() + 2.0f, b.getBottom() - 2.0f);
        g.setColour (LNF::kBloodGlow);
        g.drawVerticalLine (static_cast<int> (xEnd), b.getY() + 2.0f, b.getBottom() - 2.0f);

        g.setColour (LNF::kBoneWhite);
        g.fillRoundedRectangle (xStart, b.getBottom() - 13.0f, 11.0f, 11.0f, 2.0f);
        g.setColour (LNF::kObsidianBg);
        g.setFont (juce::Font (juce::FontOptions (8.5f).withStyle ("Bold")));
        g.drawText ("S", juce::Rectangle<float> (xStart, b.getBottom() - 13.0f, 11.0f, 11.0f), juce::Justification::centred, false);

        g.setColour (LNF::kBloodGlow);
        g.fillRoundedRectangle (xEnd - 11.0f, b.getBottom() - 13.0f, 11.0f, 11.0f, 2.0f);
        g.setColour (LNF::kBoneWhite);
        g.drawText ("E", juce::Rectangle<float> (xEnd - 11.0f, b.getBottom() - 13.0f, 11.0f, 11.0f), juce::Justification::centred, false);

        g.setFont (juce::Font (juce::FontOptions (10.5f).withStyle ("Bold")));
        g.setColour (LNF::kBoneWhite);
        g.drawFittedText (smp->displayName, getLocalBounds().reduced (6, 2), juce::Justification::topLeft, 1, 0.78f);
    }
    else
    {
        g.setFont (juce::Font (juce::FontOptions (10.5f)));
        g.setColour (LNF::kBoneDim);
        g.drawFittedText ("Drop WAV/FLAC (Sample or Custom WT)", getLocalBounds().reduced (6, 2),
                          juce::Justification::centred, 2, 0.85f);
    }
}

void LayerDropZone::mouseDown (const juce::MouseEvent& e)
{
    const juce::String pre = "L" + juce::String (layerIdx) + "_";
    const int eng = static_cast<int> (processor.apvts.getRawParameterValue (pre + "engine")->load());
    if (eng != 1 || processor.samplePool.getLayerSample (layerIdx) == nullptr)
        return;

    const float leftX = 4.0f;
    const float w = juce::jmax (10.0f, static_cast<float> (getWidth()) - 8.0f);
    const float s0 = processor.apvts.getRawParameterValue (pre + "smpStart")->load();
    const float s1 = processor.apvts.getRawParameterValue (pre + "smpEnd")->load();
    const float xStart = leftX + s0 * w;
    const float xEnd   = leftX + s1 * w;

    const float dStart = std::abs (e.position.x - xStart);
    const float dEnd   = std::abs (e.position.x - xEnd);
    if (dragHandle != 0)
        mouseUp (e); // second mouse button: finish the running drag first
    dragHandle = (dStart <= dEnd) ? 1 : 2;
    if (auto* p = processor.apvts.getParameter (pre + (dragHandle == 1 ? "smpStart" : "smpEnd")))
        p->beginChangeGesture();
    mouseDrag (e);
}

void LayerDropZone::mouseUp (const juce::MouseEvent&)
{
    if (dragHandle == 0)
        return;

    if (auto* p = processor.apvts.getParameter ("L" + juce::String (layerIdx) + (dragHandle == 1 ? "_smpStart" : "_smpEnd")))
        p->endChangeGesture();
    dragHandle = 0;
}

void LayerDropZone::mouseDrag (const juce::MouseEvent& e)
{
    if (dragHandle == 0)
        return;

    const juce::String pre = "L" + juce::String (layerIdx) + "_";
    const float leftX = 4.0f;
    const float w = juce::jmax (10.0f, static_cast<float> (getWidth()) - 8.0f);
    const float norm = juce::jlimit (0.0f, 1.0f, (e.position.x - leftX) / w);

    const float curStart = processor.apvts.getRawParameterValue (pre + "smpStart")->load();
    const float curEnd   = processor.apvts.getRawParameterValue (pre + "smpEnd")->load();

    if (dragHandle == 1)
    {
        const float newStart = juce::jlimit (0.0f, juce::jmax (0.0f, curEnd - 0.04f), norm);
        if (auto* p = processor.apvts.getParameter (pre + "smpStart"))
            p->setValueNotifyingHost (p->convertTo0to1 (newStart));
    }
    else if (dragHandle == 2)
    {
        const float newEnd = juce::jlimit (juce::jmin (1.0f, curStart + 0.04f), 1.0f, norm);
        if (auto* p = processor.apvts.getParameter (pre + "smpEnd"))
            p->setValueNotifyingHost (p->convertTo0to1 (newEnd));
    }
    repaint();
}

void LayerDropZone::mouseDoubleClick (const juce::MouseEvent&)
{
    const juce::String pre = "L" + juce::String (layerIdx) + "_";
    if (auto* p0 = processor.apvts.getParameter (pre + "smpStart"))
        setParamWithGesture (p0, p0->convertTo0to1 (0.0f));
    if (auto* p1 = processor.apvts.getParameter (pre + "smpEnd"))
        setParamWithGesture (p1, p1->convertTo0to1 (1.0f));
    repaint();
}

bool LayerDropZone::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
        if (f.endsWithIgnoreCase (".wav") || f.endsWithIgnoreCase (".aif")
         || f.endsWithIgnoreCase (".aiff") || f.endsWithIgnoreCase (".flac") || f.endsWithIgnoreCase (".ogg"))
            return true;
    return false;
}

void LayerDropZone::filesDropped (const juce::StringArray& files, int, int)
{
    isHovering = false;
    const juce::String pre = "L" + juce::String (layerIdx) + "_";
    const int eng = static_cast<int> (processor.apvts.getRawParameterValue (pre + "engine")->load());

    for (const auto& path : files)
    {
        juce::File f (path);
        if (eng == 0)
        {
            // Dropping a WAV while in Wavetable mode imports it as a Custom Wavetable!
            if (processor.getWavetableBank().loadCustomWavetableForLayer (layerIdx, f))
            {
                if (onSampleDropped) onSampleDropped();
                break;
            }
        }
        else if (processor.samplePool.loadFileToLayer (layerIdx, f))
        {
            if (auto* param = processor.apvts.getParameter (pre + "engine"))
                setParamWithGesture (param, param->convertTo0to1 (1.0f));
            if (auto* p0 = processor.apvts.getParameter (pre + "smpStart"))
                setParamWithGesture (p0, p0->convertTo0to1 (0.0f));
            if (auto* p1 = processor.apvts.getParameter (pre + "smpEnd"))
                setParamWithGesture (p1, p1->convertTo0to1 (1.0f));

            if (onSampleDropped) onSampleDropped();
            break;
        }
    }
    repaint();
}

//==============================================================================
// RitualSeqMatrix (16-Step Pitch & Probability Matrix)
//==============================================================================
void RitualSeqMatrix::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0b090e));
    g.fillRoundedRectangle (b, 6.0f);
    g.setColour (LNF::kStoneBorder);
    g.drawRoundedRectangle (b.reduced (0.5f), 6.0f, 1.1f);

    const auto inner = b.reduced (8.0f, 6.0f);
    const float pitchH = inner.getHeight() * 0.68f;
    const float probY  = inner.getY() + pitchH + 8.0f;
    const float probH  = inner.getBottom() - probY;
    const float stepW  = inner.getWidth() / 16.0f;

    const int activeLen = juce::jlimit (1, 16, static_cast<int> (processor.apvts.getRawParameterValue ("seqSteps")->load()));
    const int playStep  = processor.getLiveSeqStep();

    // Center 0-semitone guide line
    const float zeroY = inner.getY() + pitchH * 0.5f;
    g.setColour (juce::Colour (0xff2b222c));
    g.drawHorizontalLine (static_cast<int> (zeroY), inner.getX(), inner.getRight());

    for (int i = 0; i < 16; ++i)
    {
        const auto& st = processor.ritualSeq.getStep (i);
        const bool on   = st.active.load (std::memory_order_relaxed);
        const int pitch = st.pitchOffset.load (std::memory_order_relaxed);
        const float pr  = st.probability.load (std::memory_order_relaxed);
        const int rat   = juce::jlimit (1, 3, st.ratchet.load (std::memory_order_relaxed));
        const bool isPlay = (i == playStep);
        const bool inRange = (i < activeLen);

        const float sx = inner.getX() + static_cast<float> (i) * stepW;
        juce::Rectangle<float> pCell (sx + 2.5f, inner.getY(), stepW - 5.0f, pitchH);
        g.setColour (isPlay ? juce::Colour (0xff2b1018) : juce::Colour (0xff131018));
        g.fillRoundedRectangle (pCell, 4.0f);

        if (on)
        {
            const float normP = static_cast<float> (pitch) / 12.0f;
            const float barY = zeroY - normP * (pitchH * 0.44f);
            const float top  = juce::jmin (zeroY, barY);
            const float h    = juce::jmax (6.0f, std::abs (barY - zeroY));
            g.setColour ((isPlay ? LNF::kBloodGlow : LNF::kBloodCrimson).withAlpha (inRange ? 0.90f : 0.25f));
            g.fillRoundedRectangle (pCell.getX() + 3.0f, top, pCell.getWidth() - 6.0f, h, 2.5f);

            g.setFont (juce::Font (juce::FontOptions (11.5f).withStyle ("Bold")));
            g.setColour (LNF::kBoneWhite.withAlpha (inRange ? 1.0f : 0.3f));
            const juce::String pTxt = (pitch > 0 ? "+" : "") + juce::String (pitch);
            g.drawText (pTxt, pCell.withHeight (18.0f), juce::Justification::centred, false);

            if (rat > 1)
            {
                juce::Rectangle<float> rb (pCell.getX() + 4.0f, pCell.getBottom() - 17.0f, pCell.getWidth() - 8.0f, 14.0f);
                g.setColour (juce::Colour (0xcc09070c));
                g.fillRoundedRectangle (rb, 3.0f);
                g.setColour (LNF::kBloodGlow);
                g.setFont (juce::Font (juce::FontOptions (10.0f).withStyle ("Bold")));
                g.drawText (juce::String (rat) + "x", rb, juce::Justification::centred, false);
            }
        }
        else
        {
            g.setFont (juce::Font (juce::FontOptions (10.5f)));
            g.setColour (juce::Colour (0xff493e4a));
            g.drawText ("OFF", pCell, juce::Justification::centred, false);
        }

        g.setColour (isPlay ? LNF::kBloodGlow : juce::Colour (0xff2c232e));
        g.drawRoundedRectangle (pCell, 4.0f, isPlay ? 1.5f : 0.9f);

        // Probability Bar underneath
        juce::Rectangle<float> prCell (sx + 2.5f, probY, stepW - 5.0f, probH);
        g.setColour (juce::Colour (0xff131018));
        g.fillRoundedRectangle (prCell, 3.0f);

        if (on)
        {
            const float fh = prCell.getHeight() * pr;
            g.setColour (LNF::kBoneWhite.withAlpha (inRange ? 0.65f : 0.2f));
            g.fillRoundedRectangle (prCell.getX() + 2.0f, prCell.getBottom() - fh, prCell.getWidth() - 4.0f, fh, 2.0f);
        }

        g.setFont (juce::Font (juce::FontOptions (10.0f).withStyle ("Bold")));
        g.setColour (LNF::kBoneDim);
        g.drawText (juce::String (i + 1), prCell, juce::Justification::centred, false);
    }
}

void RitualSeqMatrix::interact (juce::Point<float> pos, bool isClick, bool isRight, bool isRatchetClick)
{
    if (isClick)
        dragMode = 0;
    else if (isRight)
        return; // a moving right-click must not paint

    const auto inner = getLocalBounds().toFloat().reduced (8.0f, 6.0f);
    if (! inner.contains (pos))
        return;

    const float pitchH = inner.getHeight() * 0.68f;
    const float probY  = inner.getY() + pitchH + 8.0f;
    const float stepW  = inner.getWidth() / 16.0f;
    const int stepIdx  = juce::jlimit (0, 15, static_cast<int> ((pos.x - inner.getX()) / stepW));
    auto& st = processor.ritualSeq.getStep (stepIdx);

    if (isRight && isClick)
    {
        st.active.store (! st.active.load());
        repaint();
        return;
    }

    if (isRatchetClick && isClick)
    {
        st.active.store (true);
        st.ratchet.store ((st.ratchet.load() % 3) + 1);
        repaint();
        return;
    }

    if (isClick)
        dragMode = (pos.y >= probY) ? 2 : 1;

    if (dragMode == 1)
    {
        st.active.store (true);
        const float norm = 1.0f - juce::jlimit (0.0f, 1.0f, (pos.y - inner.getY()) / pitchH);
        const int semi = juce::roundToInt ((norm * 2.0f - 1.0f) * 12.0f);
        st.pitchOffset.store (juce::jlimit (-12, 12, semi));
    }
    else if (dragMode == 2)
    {
        const float pr = 1.0f - juce::jlimit (0.0f, 1.0f, (pos.y - probY) / juce::jmax (1.0f, inner.getBottom() - probY));
        st.probability.store (juce::jlimit (0.05f, 1.0f, pr));
    }
    repaint();
}

//==============================================================================
// PresetGrimoireOverlay (Categories, Tags, Search, Favorites & Save)
//==============================================================================
void PresetGrimoireOverlay::PresetListContent::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0c0a0f));
    if (entries == nullptr || entries->empty()) return;

    const float rowH = 34.0f;
    const auto clip = g.getClipBounds();
    const size_t firstRow = static_cast<size_t> (juce::jmax (0, static_cast<int> (std::floor (static_cast<float> (clip.getY()) / rowH)) - 1));
    const size_t lastRow  = static_cast<size_t> (juce::jmin (static_cast<int> (entries->size()),
                                                             static_cast<int> (std::ceil (static_cast<float> (clip.getBottom()) / rowH)) + 1));

    for (size_t i = firstRow; i < lastRow; ++i)
    {
        const auto& e = (*entries)[i];
        juce::Rectangle<float> row (4.0f, static_cast<float> (i) * rowH + 2.0f, static_cast<float> (getWidth() - 8), rowH - 4.0f);
        g.setColour (i % 2 == 0 ? juce::Colour (0xff15121a) : juce::Colour (0xff110e15));
        g.fillRoundedRectangle (row, 4.0f);
        g.setColour (juce::Colour (0xff2b222e));
        g.drawRoundedRectangle (row, 4.0f, 0.9f);

        // Star Favorite indicator
        g.setFont (juce::Font (juce::FontOptions (15.0f).withStyle ("Bold")));
        g.setColour (e.isFavorite ? LNF::kBloodGlow : juce::Colour (0xff4a3f4d));
        g.drawText (e.isFavorite ? "*" : "o", juce::Rectangle<float> (row.getX() + 6.0f, row.getY(), 24.0f, row.getHeight()),
                    juce::Justification::centred, false);

        // Name
        g.setFont (juce::Font (juce::FontOptions (13.0f).withStyle ("Bold")));
        g.setColour (LNF::kBoneWhite);
        g.drawFittedText (e.name, juce::Rectangle<int> (static_cast<int> (row.getX() + 34), static_cast<int> (row.getY()),
                                                        290, static_cast<int> (row.getHeight())),
                          juce::Justification::centredLeft, 1, 0.85f);

        // Category pill
        juce::Rectangle<float> catPill (row.getX() + 332.0f, row.getY() + 5.0f, 132.0f, row.getHeight() - 10.0f);
        g.setColour (e.isFactory ? juce::Colour (0xff2b1620) : juce::Colour (0xff1d2428));
        g.fillRoundedRectangle (catPill, 3.0f);
        g.setFont (juce::Font (juce::FontOptions (11.0f).withStyle ("Bold")));
        g.setColour (e.isFactory ? LNF::kBloodGlow : LNF::kBoneWhite);
        g.drawText (e.category + (e.isFactory ? " [F]" : ""), catPill, juce::Justification::centred, false);

        // Tags
        g.setFont (juce::Font (juce::FontOptions (11.5f)));
        g.setColour (LNF::kBoneDim);
        juce::String tagStr;
        for (const auto& t : e.tags) tagStr += "#" + t + "  ";
        const float delReserve = e.isFactory ? 12.0f : 106.0f;
        g.drawFittedText (tagStr, juce::Rectangle<int> (static_cast<int> (catPill.getRight() + 12), static_cast<int> (row.getY()),
                                                        static_cast<int> (row.getRight() - catPill.getRight() - delReserve - 12.0f), static_cast<int> (row.getHeight())),
                          juce::Justification::centredLeft, 1, 0.85f);

        // TAG / MOVE & DEL pills on User Presets
        if (! e.isFactory)
        {
            juce::Rectangle<float> tagPill (row.getRight() - 98.0f, row.getY() + 5.0f, 44.0f, row.getHeight() - 10.0f);
            g.setColour (juce::Colour (0xff261e2e));
            g.fillRoundedRectangle (tagPill, 3.0f);
            g.setFont (juce::Font (juce::FontOptions (10.5f).withStyle ("Bold")));
            g.setColour (LNF::kBoneWhite);
            g.drawText ("TAG", tagPill, juce::Justification::centred, false);

            juce::Rectangle<float> delPill (row.getRight() - 48.0f, row.getY() + 5.0f, 42.0f, row.getHeight() - 10.0f);
            g.setColour (LNF::kDarkCrimson);
            g.fillRoundedRectangle (delPill, 3.0f);
            g.setColour (LNF::kBoneWhite);
            g.drawText ("DEL", delPill, juce::Justification::centred, false);
        }
    }
}

void PresetGrimoireOverlay::PresetListContent::mouseDown (const juce::MouseEvent& e)
{
    if (entries == nullptr) return;
    const int idx = static_cast<int> (e.position.y / 34.0f);
    if (idx < 0 || idx >= static_cast<int> (entries->size())) return;

    const auto& entry = (*entries)[static_cast<size_t> (idx)];
    if (! entry.isFactory && (e.mods.isPopupMenu() || e.mods.isRightButtonDown()))
    {
        if (onEditMeta) onEditMeta (entry);
        return;
    }

    if (e.position.x < 34.0f && ! entry.isFactory)
    {
        if (onToggleFav) onToggleFav (entry);
    }
    else if (e.position.x > static_cast<float> (getWidth() - 56) && ! entry.isFactory)
    {
        if (onDelete) onDelete (entry);
    }
    else if (e.position.x > static_cast<float> (getWidth() - 106) && ! entry.isFactory)
    {
        if (onEditMeta) onEditMeta (entry);
    }
    else
    {
        if (onLoad) onLoad (entry);
    }
}

PresetGrimoireOverlay::PresetGrimoireOverlay (NoctilithAudioProcessor& p, std::function<void()> onClosed)
    : processor (p),
      closeCallback (std::move (onClosed))
{
    closeBtn.setColour (juce::TextButton::buttonColourId, LNF::kDarkCrimson);
    closeBtn.setColour (juce::TextButton::textColourOffId, LNF::kBoneWhite);
    closeBtn.onClick = [this]() { if (closeCallback) closeCallback(); };
    addAndMakeVisible (closeBtn);

    searchBox.setTextToShowWhenEmpty ("Search Grimoire presets or tags...", LNF::kBoneDim);
    searchBox.setFont (juce::Font (juce::FontOptions (13.0f)));
    searchBox.onTextChange = [this]() { rebuildFilteredList(); };
    addAndMakeVisible (searchBox);

    userOnlyBtn.onClick = [this]()
    {
        userOnly = userOnlyBtn.getToggleState();
        rebuildFilteredList();
    };
    addAndMakeVisible (userOnlyBtn);

    favOnlyBtn.onClick = [this]()
    {
        favoritesOnly = favOnlyBtn.getToggleState();
        rebuildFilteredList();
    };
    addAndMakeVisible (favOnlyBtn);

    // Category Sidebar Buttons
    for (const auto& cat : Noctilith::getPresetCategories())
    {
        auto b = std::make_unique<juce::TextButton> (cat);
        b->onClick = [this, cat]()
        {
            selectedCategory = cat;
            processor.setBrowseCategory (cat); // refreshEntries() reads it back, e.g. after a click on a star
            rebuildFilteredList();
            repaint();
        };
        addAndMakeVisible (*b);
        catButtons.push_back (std::move (b));
    }

    // Tag Filter Pills
    for (const auto& tag : Noctilith::getAvailableTags())
    {
        auto b = std::make_unique<juce::TextButton> ("#" + tag);
        b->onClick = [this, tag]()
        {
            if (activeFilterTags.contains (tag))
                activeFilterTags.removeString (tag);
            else
                activeFilterTags.add (tag);
            rebuildFilteredList();
        };
        addAndMakeVisible (*b);
        tagFilterButtons.push_back (std::move (b));
    }

    listContent.entries = &filteredEntries;
    listContent.onLoad = [this] (const Noctilith::PresetEntry& e) { loadEntry (e); };
    listContent.onToggleFav = [this] (const Noctilith::PresetEntry& e)
    {
        Noctilith::PresetGrimoire::toggleFavoriteOnUserFile (e.file);
        refreshEntries();
    };
    listContent.onEditMeta = [this] (const Noctilith::PresetEntry& e) { showUserPresetEditMenu (e); };
    listContent.onDelete = [this] (const Noctilith::PresetEntry& e)
    {
        Noctilith::PresetGrimoire::deleteUserPresetFile (e.file);
        refreshEntries();
    };
    listViewport.setViewedComponent (&listContent, false);
    addAndMakeVisible (listViewport);

    // Bottom Save Drawer
    saveNameBox.setFont (juce::Font (juce::FontOptions (13.0f).withStyle ("Bold")));
    saveNameBox.setText (processor.getCurrentPresetName(), false);
    addAndMakeVisible (saveNameBox);

    genNameBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff241c28));
    genNameBtn.setColour (juce::TextButton::textColourOffId, LNF::kBoneWhite);
    genNameBtn.onClick = [this]() { saveNameBox.setText (Noctilith::PresetGrimoire::generateEldritchName(), false); };
    addAndMakeVisible (genNameBtn);

    const auto& cats = Noctilith::getPresetCategories();
    for (int i = 1; i < cats.size(); ++i)
        saveCatBox.addItem (cats[i], i);
    saveCatBox.setSelectedId (1, juce::dontSendNotification);
    addAndMakeVisible (saveCatBox);

    for (const auto& tag : Noctilith::getAvailableTags())
    {
        auto b = std::make_unique<juce::TextButton> ("#" + tag);
        b->onClick = [this, tag]()
        {
            if (saveSelectedTags.contains (tag)) saveSelectedTags.removeString (tag);
            else saveSelectedTags.add (tag);
            rebuildFilteredList();
        };
        addAndMakeVisible (*b);
        saveTagButtons.push_back (std::move (b));
    }

    saveBtn.setColour (juce::TextButton::buttonColourId, LNF::kBloodCrimson);
    saveBtn.setColour (juce::TextButton::textColourOffId, LNF::kBoneWhite);
    saveBtn.onClick = [this]()
    {
        const auto nm = saveNameBox.getText().trim();
        if (nm.isNotEmpty())
        {
            const auto cat = saveCatBox.getText();
            processor.saveGrimoirePreset (nm, cat, saveSelectedTags, false);
            if (selectedCategory != "All" && selectedCategory != cat)
            {
                selectedCategory = cat;
                processor.setBrowseCategory (cat);
            }
            refreshEntries();
            repaint();
        }
    };
    addAndMakeVisible (saveBtn);

    refreshEntries();
}

void PresetGrimoireOverlay::refreshEntries()
{
    allEntries = processor.grimoire.scanAllPresets();
    selectedCategory = processor.getBrowseCategory();
    saveNameBox.setText (processor.getCurrentPresetName(), false);
    rebuildFilteredList();
}

void PresetGrimoireOverlay::rebuildFilteredList()
{
    filteredEntries.clear();
    const auto q = searchBox.getText().trim().toLowerCase();

    for (const auto& e : allEntries)
    {
        if (userOnly && e.isFactory)
            continue;
        if (selectedCategory != "All" && e.category != selectedCategory)
            continue;
        if (favoritesOnly && ! e.isFavorite)
            continue;

        bool tagsOk = true;
        for (const auto& reqTag : activeFilterTags)
        {
            if (! e.tags.contains (reqTag))
            {
                tagsOk = false;
                break;
            }
        }
        if (! tagsOk) continue;

        if (q.isNotEmpty())
        {
            bool match = e.name.toLowerCase().contains (q) || e.category.toLowerCase().contains (q);
            for (const auto& t : e.tags)
                if (t.toLowerCase().contains (q)) match = true;
            if (! match) continue;
        }

        filteredEntries.push_back (e);
    }

    // Update Category & Tag button colors
    for (auto& b : catButtons)
    {
        const bool sel = (b->getButtonText() == selectedCategory);
        b->setColour (juce::TextButton::buttonColourId, sel ? LNF::kBloodCrimson : juce::Colour (0xff19151f));
        b->setColour (juce::TextButton::textColourOffId, sel ? LNF::kBoneWhite : LNF::kBoneDim);
    }

    const auto& availTags = Noctilith::getAvailableTags();
    for (size_t i = 0; i < tagFilterButtons.size(); ++i)
    {
        const bool sel = activeFilterTags.contains (availTags[static_cast<int> (i)]);
        tagFilterButtons[i]->setColour (juce::TextButton::buttonColourId, sel ? LNF::kBloodCrimson : juce::Colour (0xff17131d));
        tagFilterButtons[i]->setColour (juce::TextButton::textColourOffId, sel ? LNF::kBoneWhite : LNF::kBoneDim);
    }

    for (size_t i = 0; i < saveTagButtons.size(); ++i)
    {
        const bool sel = saveSelectedTags.contains (availTags[static_cast<int> (i)]);
        saveTagButtons[i]->setColour (juce::TextButton::buttonColourId, sel ? LNF::kDarkCrimson : juce::Colour (0xff15121a));
        saveTagButtons[i]->setColour (juce::TextButton::textColourOffId, sel ? LNF::kBoneWhite : LNF::kBoneDim);
    }

    const int contentH = juce::jmax (listViewport.getHeight(), static_cast<int> (filteredEntries.size()) * 34 + 8);
    listContent.setBounds (0, 0, juce::jmax (200, listViewport.getWidth() - 16), contentH);
    listContent.repaint();
}

void PresetGrimoireOverlay::showUserPresetEditMenu (const Noctilith::PresetEntry& entry)
{
    if (entry.isFactory || ! entry.file.existsAsFile())
        return;

    juce::PopupMenu menu;
    juce::PopupMenu catMenu;
    const auto& cats = Noctilith::getPresetCategories();
    for (int i = 1; i < cats.size(); ++i)
        catMenu.addItem (100 + i, cats[i], true, entry.category == cats[i]);
    menu.addSubMenu ("Move to Category", catMenu);

    juce::PopupMenu tagMenu;
    const auto& availTags = Noctilith::getAvailableTags();
    for (int i = 0; i < availTags.size(); ++i)
        tagMenu.addItem (200 + i, "#" + availTags[i], true, entry.tags.contains (availTags[i]));
    menu.addSubMenu ("Toggle Tags", tagMenu);

    menu.addSeparator();
    menu.addItem (1, entry.isFavorite ? "Unmark Favorite" : "Mark as Favorite");

    const juce::Component::SafePointer<PresetGrimoireOverlay> safe (this);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&listViewport),
                        [this, safe, entry, cats, availTags] (int res)
    {
        if (safe == nullptr)
            return; // editor closed while the menu was open
        if (res == 1)
        {
            Noctilith::PresetGrimoire::toggleFavoriteOnUserFile (entry.file);
            refreshEntries();
        }
        else if (res > 100 && res < 100 + cats.size())
        {
            const auto newCat = cats[res - 100];
            Noctilith::PresetGrimoire::updateUserPresetMeta (entry.file, newCat, entry.tags);
            if (processor.getCurrentPresetName() == entry.name)
                processor.setCurrentPresetMeta (entry.name, newCat, entry.tags);
            refreshEntries();
        }
        else if (res >= 200 && res < 200 + availTags.size())
        {
            auto newTags = entry.tags;
            const auto t = availTags[res - 200];
            if (newTags.contains (t)) newTags.removeString (t);
            else                      newTags.add (t);
            Noctilith::PresetGrimoire::updateUserPresetMeta (entry.file, entry.category, newTags);
            if (processor.getCurrentPresetName() == entry.name)
                processor.setCurrentPresetMeta (entry.name, entry.category, newTags);
            refreshEntries();
        }
    });
}

void PresetGrimoireOverlay::loadEntry (const Noctilith::PresetEntry& entry)
{
    // Keep the chosen Grimoire category active for < and > preset arrow stepping!
    processor.setBrowseCategory (selectedCategory);

    if (entry.isFactory)
        processor.loadFactoryPreset (entry.factoryIdx);
    else
        processor.loadGrimoirePresetFile (entry.file);

    if (closeCallback)
        closeCallback();
}

void PresetGrimoireOverlay::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xea070609));

    const auto panel = getLocalBounds().reduced (44, 34).toFloat();
    g.setColour (LNF::kStonePanel);
    g.fillRoundedRectangle (panel, 10.0f);
    g.setColour (LNF::kBloodCrimson);
    g.drawRoundedRectangle (panel, 10.0f, 1.8f);

    g.setFont (juce::Font (juce::FontOptions (20.0f).withStyle ("Bold")));
    g.setColour (LNF::kBoneWhite);
    g.drawText ("PRESET GRIMOIRE // ARCHIVE OF SOUNDS",
                juce::Rectangle<float> (panel.getX() + 18.0f, panel.getY() + 12.0f, 470.0f, 28.0f),
                juce::Justification::centredLeft);

    g.setFont (juce::Font (juce::FontOptions (12.5f).withStyle ("Bold")));
    g.setColour (LNF::kBloodGlow);
    g.drawText (juce::String (filteredEntries.size()) + " / " + juce::String (allEntries.size()) + " PRESETS",
                juce::Rectangle<float> (panel.getRight() - 285.0f, panel.getY() + 14.0f, 160.0f, 24.0f),
                juce::Justification::centredRight);

    g.setFont (juce::Font (juce::FontOptions (12.0f).withStyle ("Bold")));
    g.setColour (LNF::kBloodGlow);
    g.drawText ("INSCRIBE CURRENT SOUND TO GRIMOIRE:",
                juce::Rectangle<float> (panel.getX() + 18.0f, panel.getBottom() - 114.0f, 400.0f, 20.0f),
                juce::Justification::centredLeft);
}

void PresetGrimoireOverlay::resized()
{
    auto panel = getLocalBounds().reduced (44, 34).reduced (16, 14);
    auto topBar = panel.removeFromTop (32);
    closeBtn.setBounds (topBar.removeFromRight (100));
    panel.removeFromTop (10);

    // Search + User Only + Favorites row
    auto filterRow = panel.removeFromTop (30);
    favOnlyBtn.setBounds (filterRow.removeFromRight (146));
    filterRow.removeFromRight (6);
    userOnlyBtn.setBounds (filterRow.removeFromRight (116));
    filterRow.removeFromRight (10);
    searchBox.setBounds (filterRow);
    panel.removeFromTop (8);

    // Tag Filter Pills Row
    auto tagRow = panel.removeFromTop (28);
    const int tw = tagRow.getWidth() / juce::jmax (1, static_cast<int> (tagFilterButtons.size()));
    for (auto& b : tagFilterButtons)
        b->setBounds (tagRow.removeFromLeft (tw).reduced (2, 1));
    panel.removeFromTop (10);

    // Bottom Save Drawer (104px)
    auto saveArea = panel.removeFromBottom (104);
    panel.removeFromBottom (10);

    saveArea.removeFromTop (24);
    auto saveRow1 = saveArea.removeFromTop (32);
    saveBtn.setBounds    (saveRow1.removeFromRight (170));
    saveRow1.removeFromRight (8);
    saveCatBox.setBounds (saveRow1.removeFromRight (170));
    saveRow1.removeFromRight (8);
    genNameBtn.setBounds (saveRow1.removeFromRight (104));
    saveRow1.removeFromRight (8);
    saveNameBox.setBounds (saveRow1);

    saveArea.removeFromTop (8);
    auto saveTagRow = saveArea.removeFromTop (28);
    const int stw = saveTagRow.getWidth() / juce::jmax (1, static_cast<int> (saveTagButtons.size()));
    for (auto& b : saveTagButtons)
        b->setBounds (saveTagRow.removeFromLeft (stw).reduced (2, 1));

    // Left Categories + Right Preset List
    auto catCol = panel.removeFromLeft (180);
    panel.removeFromLeft (12);
    for (auto& b : catButtons)
        b->setBounds (catCol.removeFromTop (34).reduced (0, 2));

    listViewport.setBounds (panel);
    rebuildFilteredList();
}

//==============================================================================
// HelpGrimoireOverlay (In-Plugin English Quick-Reference Manual)
//==============================================================================
HelpGrimoireOverlay::HelpGrimoireOverlay (std::function<void()> onClosed)
    : closeCallback (std::move (onClosed))
{
    closeBtn.setColour (juce::TextButton::buttonColourId, LNF::kDarkCrimson);
    closeBtn.setColour (juce::TextButton::textColourOffId, LNF::kBoneWhite);
    closeBtn.onClick = [this]() { if (closeCallback) closeCallback(); };
    addAndMakeVisible (closeBtn);

    static const char* kTitles[5] = {
        "1 // QUICK START",
        "2 // SAMPLES & WAVETABLES",
        "3 // CORRUPT & ABYSS FX",
        "4 // CHAOS, MOD & SEQ",
        "5 // PRESETS & MIDI LEARN"
    };
    for (int i = 0; i < 5; ++i)
    {
        pageButtons[static_cast<size_t> (i)].setButtonText (kTitles[i]);
        pageButtons[static_cast<size_t> (i)].onClick = [this, i]() { selectPage (i); };
        addAndMakeVisible (pageButtons[static_cast<size_t> (i)]);
    }
    selectPage (0);
}

void HelpGrimoireOverlay::selectPage (int pageIdx)
{
    activePage = juce::jlimit (0, 4, pageIdx);
    for (int i = 0; i < 5; ++i)
    {
        const bool sel = (i == activePage);
        pageButtons[static_cast<size_t> (i)].setColour (juce::TextButton::buttonColourId, sel ? LNF::kBloodCrimson : juce::Colour (0xff191520));
        pageButtons[static_cast<size_t> (i)].setColour (juce::TextButton::textColourOffId, sel ? LNF::kBoneWhite : LNF::kBoneDim);
    }
    repaint();
}

void HelpGrimoireOverlay::resized()
{
    auto panel = getLocalBounds().reduced (64, 48).reduced (18, 16);
    auto topBar = panel.removeFromTop (32);
    closeBtn.setBounds (topBar.removeFromRight (120));
    panel.removeFromTop (12);

    auto tabRow = panel.removeFromTop (32);
    const int tw = tabRow.getWidth() / 5;
    for (int i = 0; i < 5; ++i)
        pageButtons[static_cast<size_t> (i)].setBounds (tabRow.removeFromLeft (tw).reduced (3, 0));
}

void HelpGrimoireOverlay::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xec07060a));

    const auto panel = getLocalBounds().reduced (64, 48).toFloat();
    g.setColour (LNF::kStonePanel);
    g.fillRoundedRectangle (panel, 10.0f);
    g.setColour (LNF::kBloodCrimson);
    g.drawRoundedRectangle (panel, 10.0f, 1.8f);

    g.setFont (juce::Font (juce::FontOptions (20.0f).withStyle ("Bold")));
    g.setColour (LNF::kBoneWhite);
    g.drawText ("NOCTILITH // QUICK REFERENCE & MANUAL",
                juce::Rectangle<float> (panel.getX() + 18.0f, panel.getY() + 14.0f, 560.0f, 28.0f),
                juce::Justification::centredLeft);

    auto body = getLocalBounds().reduced (64, 48).reduced (24, 16);
    body.removeFromTop (96);
    const auto bf = body.toFloat();
    g.setColour (juce::Colour (0xff0c0a10));
    g.fillRoundedRectangle (bf, 7.0f);
    g.setColour (LNF::kStoneBorder);
    g.drawRoundedRectangle (bf, 7.0f, 1.1f);

    struct HelpBlock { const char* heading; const char* text; };
    std::vector<HelpBlock> blocks;

    if (activePage == 0)
    {
        blocks = {
            { "ARCHITECTURE (4 LAYERS + X/Y MORPH)",
              "Noctilith combines 4 independent sound layers (A, B, C, D) placed in the four corners of the Ritual X/Y Orb. "
              "Each layer can run one of 100 Dark Wavetables, an imported Custom WAV Wavetable, a User Sample (Loop / Granular / One-Shot), "
              "one of 10 procedural Horror Noise & Foley generators, or a deep Sub/FM Drone." },
            { "RITUAL X/Y ORB & MAGIC EYES",
              "Drag the glowing crimson orb to smoothly morph between Layer A (top-left), B (top-right), C (bottom-left), and D (bottom-right). "
              "The 4 Magic Eyes glow proportionally to each layer's active level. In Tab '3 // CHAOS & MOD', the Orbit LFO animates the orb organically." },
            { "DRONE LATCH SWITCH (HEADER)",
              "Enable 'DRONE' in the top bar for hands-free infinite Dark Ambient sustain. Set the root note (e.g. C2) and sinister interval "
              "(Unison, Fifth +7, Tritone +6, Minor 2nd +1, or Sub Octave -12) right beside it." },
            { "LAZY RANDOMIZERS, LAYER LOCK, A/B & UNDO",
              "Use the LAZY buttons in the right cockpit card to instantly summon new Sources, Samples, Corrupt FX, Motion, Space, or ALL. "
              "Enable 'LOCK' on any layer to protect it from randomization. 'UNDO' reverts up to 15 steps, and 'A/B' compares two snapshots." }
        };
    }
    else if (activePage == 1)
    {
        blocks = {
            { "1) DEFINE A SAMPLE POOL FOLDER (RANDOM LAYERING)",
              "Click 'SELECT SAMPLE FOLDER...' at the top of the right cockpit card ('LAZY SUMMONING & SAMPLE POOL'). "
              "Noctilith scans the folder recursively for WAV, AIFF, FLAC, and OGG files and remembers it permanently. "
              "Click 'LAZY SAMPLES' to randomly layer samples from your folder across all unlocked layers!" },
            { "2) LOAD & BROWSE INDIVIDUAL SAMPLES (TAB 1 // SOURCES)",
              "Beside each layer's waveform are 5 compact buttons: 'SMP' loads a single audio file, '<' and '>' step through your sample pool "
              "folder, and 'RND' picks a random sample. You can also drag and drop WAV/FLAC/AIFF/OGG files directly onto any layer waveform!" },
            { "3) START / END TRIM HANDLES, PLAY MODES & KEYTRACK",
              "In 'Sample/Gran' mode, drag the white 'S' (Start) and crimson 'E' (End) handles directly on the waveform to trim your sample "
              "(double-click to reset to 0-100%). PLAY MODE offers XFade Loop (click-free endless pad), Granular Cloud, and One-Shot. "
              "Tip: Turn 'KEY' OFF to keep field recordings at their original pitch across the keyboard!" },
            { "4) IMPORT CUSTOM WAV AS WAVETABLE (WT+)",
              "Click 'WT+' on any layer (or drag & drop a WAV onto the waveform while Engine = 'Wavetable'): Noctilith automatically converts your "
              "audio into an 8-frame morphing Custom Wavetable. Active custom tables glow red as 'WT*' - click to load another or clear back to the 100 factory tables." }
        };
    }
    else if (activePage == 2)
    {
        blocks = {
            { "DUAL / GHOST FORMANT FILTER & FILTER FM (TAB 2)",
              "Choose between Dark LP24, Hollow Bandpass, Ghost Formant (eerie vocal resonances), and Cold Highpass. "
              "'FILTER FM' modulates cutoff at audio rate for metallic, harsh, or unsettling overtones." },
            { "WATERPHONE RESONATOR & INHARMONIC FREQUENCY SHIFTER",
              "The Waterphone Resonator excites 4 detuned virtual bowed-metal rods for classic horror-film textures. "
              "Inharmonic Shift shifts all frequencies linearly in Hz instead of musical semitones, turning even simple chords into eerie metallic timbres." },
            { "BROKEN TAPE / VHS & INDUSTRIAL DRIVE",
              "Broken Tape simulates warped magnetic tape (Wow/Flutter), high-frequency decay (Degrade), and random tape Dropouts. "
              "Industrial Drive offers Dark Tube, Cold Diode, Fold Chaos (wavefolder), and Fuzz Scream." },
            { "ABYSS SPACE, FREEZE & 5 SHIMMER INTERVALS (TAB 5)",
              "'FREEZE ABYSS CLOUD' locks the reverb tail into an infinite frozen ambient cloud. The Shimmer pitcher supports 5 intervals "
              "from -12 ST Sub Abyss to +6 ST Horror Tritone and +12 ST Ghost. 'ROTATE' swirls the stereo image in classic HG Fortune style." }
        };
    }
    else if (activePage == 3)
    {
        blocks = {
            { "AMP ADSR, ORBIT DRIFT & UNCANNY DETUNE (TAB 3)",
              "Shape global Attack, Decay, Sustain, and Release on the left. 'ORBIT' moves the X/Y Orb in an organic Lissajous pattern. "
              "'CHAOS %' adds slow random-walk drift, and 'UNCANNY' introduces unsettling slow pitch warble between layers." },
            { "6-SLOT FREE MODULATION MATRIX (TAB 3 RIGHT)",
              "Route up to 6 sources (LFO 1, LFO 2, Chaos Drift, Modwheel CC1, Velocity) to 10 targets (Filter Cutoff, Filter FM, Layer Morph, "
              "Ritual X/Y, Waterphone Hz, Inharmonic Hz, Tape Wow, Shimmer Amt, Space Rotation) with bipolar depth (-100% to +100%)." },
            { "RITUAL DARK SEQUENCER & CHORD ARPEGGIATOR (TAB 4)",
              "Enable 'RITUAL SEQ ON' and hold a chord (or enable DRONE / DAW transport). ARP MODE supports Step Offset, Chord Up/Down, "
              "Random Walk, Chaos Drift, and Chord Pulse - quantized to 6 dark scales (Phrygian, Locrian, Diminished, Whole-Tone, Tritone)." },
            { "SEQUENCER MATRIX MOUSE CONTROLS",
              "- Left-Click / Drag (top area): Step pitch offset in semitones\n"
              "- Right-Click on a step: Toggle step ON / OFF\n"
              "- Shift + Click (or Middle-Click): Cycle step ratchets (1x / 2x / 3x)\n"
              "- Left-Click / Drag (bottom bar): Step trigger probability" }
        };
    }
    else
    {
        blocks = {
            { "PRESET GRIMOIRE & CATEGORY-LOCKED ARROWS (< / >)",
              "Click 'GRIMOIRE // ...' in the top bar to browse all 500 Factory Presets + User '.noct' presets by category, tags, search, and favorites. "
              "When you load a preset from a specific category (e.g. 'Horror FX'), the '<' and '>' arrows stay locked to that category until you switch back to 'All'." },
            { "RIGHT-CLICK MIDI LEARN ON KNOBS, MACROS & X/Y ORB",
              "Right-click any rotary knob, Macro, or the Ritual X/Y Orb -> choose 'MIDI Learn' -> move any hardware MIDI CC controller. "
              "Mapped controls display a 'CC##' badge. Use the same right-click menu to clear a CC mapping or reset any knob to its default value." },
            { "CLICKABLE MINI-KEYBOARD (BOTTOM BAR)",
              "Audition patches directly by clicking or dragging across the 3-octave keyboard at the bottom (ideal for Standalone or quick preset browsing). "
              "Use 'OCT -' / 'OCT +' to shift range, and 'PANIC' to silence all active notes immediately." },
            { "TOOLTIPS & HIDPI SCALING",
              "Hover over any knob, button, waveform, orb, or sequencer cell for instant English tooltips. "
              "Scale the vector UI smoothly from 75% to 200% using the Zoom menu or by dragging the window corner." }
        };
    }

    auto inner = body.reduced (22, 18);
    const int blockH = inner.getHeight() / juce::jmax (1, static_cast<int> (blocks.size()));
    for (const auto& blk : blocks)
    {
        auto area = inner.removeFromTop (blockH).reduced (0, 6);
        auto hdr = area.removeFromTop (24);
        g.setColour (LNF::kBloodCrimson);
        g.fillRoundedRectangle (static_cast<float> (hdr.getX()), static_cast<float> (hdr.getY() + 5), 6.0f, 14.0f, 2.0f);
        g.setFont (juce::Font (juce::FontOptions (14.5f).withStyle ("Bold")));
        g.setColour (LNF::kBloodGlow);
        g.drawText (blk.heading, hdr.withTrimmedLeft (14), juce::Justification::centredLeft, false);

        g.setFont (juce::Font (juce::FontOptions (13.5f)));
        g.setColour (LNF::kBoneWhite.withAlpha (0.92f));
        g.drawFittedText (blk.text, area.withTrimmedLeft (14).withTrimmedTop (2), juce::Justification::topLeft, 5, 0.92f);
    }
}

//==============================================================================
// NoctilithMainContentView Implementation (1360 x 934 Logical Canvas)
//==============================================================================
NoctilithMainContentView::NoctilithMainContentView (NoctilithAudioProcessor& p, std::function<void (float)> onZoom)
    : processor (p),
      zoomCallback (std::move (onZoom)),
      ritualOrb (p),
      seqMatrix (p),
      miniKeyboard (p)
{
    addAndMakeVisible (brand);
    // --- Header Controls ---
    auto stylePresetArrow = [this] (juce::TextButton& b, int delta)
    {
        b.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff201928));
        b.setColour (juce::TextButton::textColourOffId, LNF::kBoneWhite);
        b.onClick = [this, delta]()
        {
            processor.stepPreset (delta);
            refreshHeaderLabels();
            updateCustomWtButtons();
            repaint();
        };
        addAndMakeVisible (b);
    };
    stylePresetArrow (prevPresetBtn, -1);
    stylePresetArrow (nextPresetBtn, +1);

    quickSaveBtn.setColour (juce::TextButton::buttonColourId, LNF::kDarkCrimson);
    quickSaveBtn.setColour (juce::TextButton::textColourOffId, LNF::kBoneWhite);
    quickSaveBtn.setTooltip ("Quick-Save current or LAZY-generated sound directly to User Presets (move category & edit tags inside Grimoire)");
    quickSaveBtn.onClick = [this]()
    {
        if (processor.quickSaveCurrentPreset())
        {
            quickSaveFlashTicks = 36; // ~1.2s at 30 Hz
            quickSaveBtn.setButtonText ("SAVED!");
            quickSaveBtn.setColour (juce::TextButton::buttonColourId, LNF::kBloodGlow);
            refreshHeaderLabels();
            repaint();
        }
    };
    addAndMakeVisible (quickSaveBtn);

    presetBarBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff191520));
    presetBarBtn.setColour (juce::TextButton::textColourOffId, LNF::kBoneWhite);
    presetBarBtn.onClick = [this]()
    {
        if (grimoireOverlay != nullptr)
        {
            grimoireOverlay->refreshEntries();
            grimoireOverlay->setVisible (true);
            grimoireOverlay->toFront (true);
        }
    };
    addAndMakeVisible (presetBarBtn);

    midiLearnBannerBtn.setColour (juce::TextButton::buttonColourId, LNF::kBloodGlow);
    midiLearnBannerBtn.setColour (juce::TextButton::textColourOffId, LNF::kBoneWhite);
    midiLearnBannerBtn.onClick = [this]()
    {
        processor.cancelMidiLearn();
        midiLearnBannerBtn.setVisible (false);
        repaint();
    };
    addChildComponent (midiLearnBannerBtn);

    abToggleBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff241a24));
    abToggleBtn.setColour (juce::TextButton::textColourOffId, LNF::kBoneWhite);
    abToggleBtn.onClick = [this]()
    {
        processor.toggleABSlot();
        refreshStateButtons();
        refreshHeaderLabels();
        repaint();
    };
    addAndMakeVisible (abToggleBtn);

    abCopyBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1a1520));
    abCopyBtn.setColour (juce::TextButton::textColourOffId, LNF::kBoneDim);
    abCopyBtn.onClick = [this]() { processor.copyToOtherABSlot(); };
    addAndMakeVisible (abCopyBtn);

    droneBtn.setColour (juce::ToggleButton::textColourId, LNF::kBoneWhite);
    addAndMakeVisible (droneBtn);
    droneAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "droneOn", droneBtn);

    droneRootSlider.setSliderStyle (juce::Slider::IncDecButtons);
    droneRootSlider.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 44, 24);
    addAndMakeVisible (droneRootSlider);
    droneRootAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "droneRoot", droneRootSlider);
    // After the attachment, which installs its own text function
    droneRootSlider.textFromValueFunction = [] (double val)
    {
        return juce::MidiMessage::getMidiNoteName (juce::roundToInt (val), true, true, 4);
    };
    droneRootSlider.updateText();

    setupCombo (droneIntervalCombo, "droneInterval", "DRONE CHORD",
                { "Unison", "Fifth +7", "Tritone +6", "Min2nd +1", "Sub -12" });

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
    zoomBox.setTooltip ("Scale plugin window (75% to 200% HiDPI vector UI)");
    addAndMakeVisible (zoomBox);

    helpBtn.setColour (juce::TextButton::buttonColourId, LNF::kDarkCrimson);
    helpBtn.setColour (juce::TextButton::textColourOffId, LNF::kBoneWhite);
    helpBtn.setTooltip ("Open In-Plugin Quick Reference & Manual (Samples, FX, Sequencer, MIDI Learn)");
    helpBtn.onClick = [this]()
    {
        if (helpOverlay != nullptr)
        {
            const bool show = ! helpOverlay->isVisible();
            helpOverlay->setVisible (show);
            if (show) helpOverlay->toFront (true);
        }
    };
    addAndMakeVisible (helpBtn);

    // Header Tooltips
    presetBarBtn.setTooltip ("Open Preset Grimoire (500 Factory Presets + User Presets, categories, tags, search & save)");
    abToggleBtn.setTooltip  ("Switch between sound snapshots A and B (A/B compare)");
    abCopyBtn.setTooltip    ("Copy current sound into the other A/B slot");
    droneBtn.setTooltip     ("DRONE Mode: Holds an infinite root note + interval without pressing a MIDI key (ideal for Dark Ambient)");
    droneRootSlider.setTooltip ("Root note for DRONE Mode (e.g. C2 for deep subterranean foundation)");
    droneIntervalCombo.box.setTooltip ("Second voice interval for DRONE Mode (Unison, Fifth +7, Tritone +6, Min 2nd +1, Sub -12)");

    // --- Ritual Cockpit ---
    ritualOrb.setTooltip ("Ritual X/Y Morph Orb: Drag to morph live between Layer A (TL), B (TR), C (BL) & D (BR). Right-click for MIDI Learn (X / Y)!");
    addAndMakeVisible (ritualOrb);

    setupKnob (macroDarkKnob,    "macroDarkness", "DARKNESS", LNF::kBoneWhite);
    setupKnob (macroCorruptKnob, "macroCorrupt",  "CORRUPT",  LNF::kBloodGlow);
    setupKnob (macroDriftKnob,   "macroDrift",    "DRIFT",    LNF::kBoneWhite);
    setupKnob (macroAbyssKnob,   "macroAbyss",    "ABYSS",    LNF::kBloodCrimson);
    macroDarkKnob.slider.setTooltip    ("Macro DARKNESS: Darkens the main filter and tames harsh highs (Right-click: MIDI Learn)");
    macroCorruptKnob.slider.setTooltip ("Macro CORRUPT: Boosts Drive, Broken Tape decay, Resonator & Inharmonic FX (Right-click: MIDI Learn)");
    macroDriftKnob.slider.setTooltip   ("Macro DRIFT: Increases X/Y Orbit movement, Chaos Drift & Uncanny Detune (Right-click: MIDI Learn)");
    macroAbyssKnob.slider.setTooltip   ("Macro ABYSS: Expands cavern reverb, Sub-Shimmer & dark delay depth (Right-click: MIDI Learn)");

    auto styleLazyBtn = [] (juce::TextButton& b, bool primary = false)
    {
        b.setColour (juce::TextButton::buttonColourId, primary ? LNF::kBloodCrimson : juce::Colour (0xff1c1722));
        b.setColour (juce::TextButton::textColourOffId, LNF::kBoneWhite);
    };
    styleLazyBtn (lazySrcBtn);
    styleLazyBtn (lazySmpBtn);
    styleLazyBtn (lazyDarkBtn);
    styleLazyBtn (lazyMotionBtn);
    styleLazyBtn (lazySpaceBtn);
    styleLazyBtn (undoBtn);
    styleLazyBtn (lazyAllBtn, true);
    styleLazyBtn (samplePoolBtn);
    styleLazyBtn (clearPoolBtn);

    samplePoolBtn.setTooltip ("Select your Sample Pool folder (scans WAV/AIFF/FLAC/OGG recursively) for Random Layering & '< >' stepping");
    clearPoolBtn.setTooltip  ("Reset Sample Pool folder (LAZY randomizers will only use Wavetables/Noise/Sub until you pick a folder again)");
    clearPoolBtn.onClick = [this]()
    {
        processor.samplePool.clearSampleFolder();
        refreshHeaderLabels();
        repaint();
    };
    lazySrcBtn.setTooltip    ("LAZY SOURCES: Randomize wavetables, noise & sub layers (LOCKed layers are protected)");
    lazySmpBtn.setTooltip    ("LAZY SAMPLES: Randomly layer audio samples from your Sample Pool folder across unlocked layers");
    lazyDarkBtn.setTooltip   ("LAZY CORRUPT: Randomize Filter, Waterphone Resonator, Inharmonic Shift, Broken Tape & Drive");
    lazyMotionBtn.setTooltip ("LAZY MOTION: Randomize X/Y Orbit, LFOs, Chaos Drift & Uncanny Detune");
    lazySpaceBtn.setTooltip  ("LAZY SPACE: Randomize Abyss Reverb, Shimmer, Space Rotation & Dark Delay");
    undoBtn.setTooltip       ("UNDO: Revert the last LAZY randomization (up to 15 steps)");
    lazyAllBtn.setTooltip    ("LAZY ALL // SUMMON: Summon a brand-new Dark Ambient / Horror sound with a generated Eldritch name");

    lazySrcBtn.onClick    = [this]() { processor.lazySources (true); refreshHeaderLabels(); repaint(); };
    lazySmpBtn.onClick    = [this]()
    {
        if (processor.samplePool.getPoolFileCount() == 0)
            pickSampleFolder();
        else
        {
            processor.lazySampleLayers();
            refreshHeaderLabels();
            repaint();
        }
    };
    lazyDarkBtn.onClick   = [this]() { processor.lazyDarkCorrupt(); refreshHeaderLabels(); };
    lazyMotionBtn.onClick = [this]() { processor.lazyMotion(); refreshHeaderLabels(); };
    lazySpaceBtn.onClick  = [this]() { processor.lazySpace(); refreshHeaderLabels(); };
    undoBtn.onClick       = [this]()
    {
        if (processor.undoLastChange())
        {
            refreshHeaderLabels();
            repaint();
        }
    };
    lazyAllBtn.onClick    = [this]()
    {
        processor.lazyAll();
        refreshHeaderLabels();
        repaint();
    };
    samplePoolBtn.onClick = [this]() { pickSampleFolder(); };

    addAndMakeVisible (lazySrcBtn);
    addAndMakeVisible (lazySmpBtn);
    addAndMakeVisible (lazyDarkBtn);
    addAndMakeVisible (lazyMotionBtn);
    addAndMakeVisible (lazySpaceBtn);
    addAndMakeVisible (undoBtn);
    addAndMakeVisible (lazyAllBtn);
    addAndMakeVisible (samplePoolBtn);
    addChildComponent (clearPoolBtn);

    // --- 5 Workspace Tabs ---
    static const char* kTabNames[5] = {
        "1 // SOURCES (A-D)",
        "2 // CORRUPT & FILTER",
        "3 // CHAOS & MOD",
        "4 // RITUAL SEQ / ARP",
        "5 // ABYSS SPACE"
    };
    for (int i = 0; i < 5; ++i)
    {
        tabButtons[static_cast<size_t> (i)].setButtonText (kTabNames[i]);
        tabButtons[static_cast<size_t> (i)].onClick = [this, i]() { selectTab (i); };
        addAndMakeVisible (tabButtons[static_cast<size_t> (i)]);
    }

    // --- Tab 0: 4 Hybrid Layers (A-D) ---
    for (int l = 0; l < Noctilith::kNumLayers; ++l)
    {
        auto& ui = layerUIs[static_cast<size_t> (l)];
        const juce::String pre = "L" + juce::String (l) + "_";

        setupToggle (ui.onToggle,  pre + "on",  "ON");
        setupToggle (ui.keyToggle, pre + "key", "KEY");
        setupToggle (ui.revToggle, pre + "rev", "REV");
        ui.onToggle.btn.setTooltip  ("Enable or bypass this layer");
        ui.keyToggle.btn.setTooltip ("Keytrack: Turn OFF for fixed original pitch (ideal for field recordings & atmospheric samples)");
        ui.revToggle.btn.setTooltip ("Reverse: Play loaded audio samples backwards");

        ui.soloBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1a1520));
        ui.soloBtn.setColour (juce::TextButton::textColourOffId, LNF::kBoneDim);
        ui.soloBtn.setTooltip ("SOLO: Isolate this layer cleanly (bypasses X/Y orb attenuation to audition samples or wavetables)");
        ui.soloBtn.onClick = [this, l]()
        {
            const bool next = ! processor.isLayerSoloed (l);
            processor.setLayerSoloed (l, next);
            refreshStateButtons();
        };
        addAndMakeVisible (ui.soloBtn);

        ui.lockBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1a1520));
        ui.lockBtn.setColour (juce::TextButton::textColourOffId, LNF::kBoneDim);
        ui.lockBtn.setTooltip ("LOCK: Protect this layer from being overwritten by LAZY SOURCES / LAZY SAMPLES / LAZY ALL");
        ui.lockBtn.onClick = [this, l]()
        {
            const bool next = ! processor.isLayerLocked (l);
            processor.setLayerLocked (l, next);
            refreshStateButtons();
        };
        addAndMakeVisible (ui.lockBtn);

        setupCombo (ui.engineCombo,  pre + "engine",  "ENGINE",   { "Wavetable", "Sample/Gran", "Noise/Foley", "Sub/FM" });
        setupCombo (ui.wtCombo,      pre + "wt",      "WAVETABLE", Noctilith::getWavetableNames());
        setupCombo (ui.noiseCombo,   pre + "noise",   "NOISE",     Noctilith::getNoiseModeNames());
        setupCombo (ui.smpModeCombo, pre + "smpMode", "PLAY MODE", { "XFade Loop", "Granular", "One-Shot" });
        ui.engineCombo.box.setTooltip  ("Sound source engine: 100 Wavetables, Sample/Granular, 10 Horror Noise/Foley generators, or Sub/FM");
        ui.wtCombo.box.setTooltip      ("Select from 100 Dark Ambient & Horror Wavetables (active when Engine = Wavetable)");
        ui.noiseCombo.box.setTooltip   ("Select from 10 procedural Horror Noise & Foley engines (Wind, Geiger, Whispers, Drips, Numbers Station ...)");
        ui.smpModeCombo.box.setTooltip ("Sample playback mode: XFade Loop (seamless infinite pad), Granular Cloud, or One-Shot");

        setupKnob (ui.levelKnob,  pre + "level",  "LEVEL",  LNF::kBloodGlow);
        setupKnob (ui.morphKnob,  pre + "morph",  "MORPH",  LNF::kBoneWhite);
        setupKnob (ui.semiKnob,   pre + "semi",   "PITCH",  LNF::kBoneWhite);
        setupKnob (ui.detuneKnob, pre + "detune", "DETUNE", LNF::kBoneDim);
        setupKnob (ui.panKnob,    pre + "pan",    "PAN",    LNF::kBoneDim);
        ui.levelKnob.slider.setTooltip  ("Layer output level (Right-click: MIDI Learn)");
        ui.morphKnob.slider.setTooltip  ("Wavetable morph / Sample position & granular cloud / Noise character / Sub FM index");
        ui.semiKnob.slider.setTooltip   ("Layer pitch transpose in semitones (-24 to +24 ST)");
        ui.detuneKnob.slider.setTooltip ("Fine pitch detune in cents (-50 to +50 ct)");
        ui.panKnob.slider.setTooltip    ("Layer stereo pan (Left / Right)");

        ui.loadSmpBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff211a26));
        ui.loadSmpBtn.setColour (juce::TextButton::textColourOffId, LNF::kBoneWhite);
        ui.loadSmpBtn.setTooltip ("Load a single audio file (WAV/FLAC/AIFF/OGG) as a sample into this layer");
        ui.loadSmpBtn.onClick = [this, l]() { pickSampleForLayer (l); };
        addAndMakeVisible (ui.loadSmpBtn);

        ui.importWtBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1e1624));
        ui.importWtBtn.setColour (juce::TextButton::textColourOffId, LNF::kBoneWhite);
        ui.importWtBtn.setTooltip ("Import a custom WAV file as an 8-frame Custom Wavetable (glows red as WT* when active)");
        ui.importWtBtn.onClick = [this, l]()
        {
            if (processor.getWavetableBank().hasCustomWavetable (l))
            {
                juce::PopupMenu m;
                m.addItem (1, "Import Different WAV as Custom Wavetable...");
                m.addItem (2, "Clear Custom Wavetable (Use 100 Factory)");
                const juce::Component::SafePointer<NoctilithMainContentView> safe (this);
                m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&layerUIs[static_cast<size_t> (l)].importWtBtn),
                                 [this, safe, l] (int res)
                {
                    if (safe == nullptr)
                        return; // editor closed while the menu was open
                    if (res == 1)
                        pickCustomWavetableForLayer (l);
                    else if (res == 2)
                    {
                        processor.getWavetableBank().clearCustomWavetableForLayer (l);
                        updateCustomWtButtons();
                        layerUIs[static_cast<size_t> (l)].dropZone->repaint();
                    }
                });
            }
            else
            {
                pickCustomWavetableForLayer (l);
            }
        };
        addAndMakeVisible (ui.importWtBtn);

        ui.rndSmpBtn.setColour (juce::TextButton::buttonColourId, LNF::kDarkCrimson);
        ui.rndSmpBtn.setColour (juce::TextButton::textColourOffId, LNF::kBoneWhite);
        ui.rndSmpBtn.onClick = [this, l]()
        {
            if (processor.samplePool.getPoolFileCount() == 0)
            {
                pickSampleFolder();
            }
            else if (processor.samplePool.loadRandomSampleToLayer (l))
            {
                if (auto* param = processor.apvts.getParameter ("L" + juce::String (l) + "_engine"))
                    setParamWithGesture (param, param->convertTo0to1 (1.0f));
                layerUIs[static_cast<size_t> (l)].dropZone->repaint();
            }
        };
        addAndMakeVisible (ui.rndSmpBtn);

        auto setupStepBtn = [this, l] (juce::TextButton& b, int delta)
        {
            b.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1a1620));
            b.setColour (juce::TextButton::textColourOffId, LNF::kBoneWhite);
            b.onClick = [this, l, delta]()
            {
                if (processor.samplePool.getPoolFileCount() == 0)
                    pickSampleFolder();
                else if (processor.samplePool.stepSampleInLayer (l, delta))
                {
                    if (auto* param = processor.apvts.getParameter ("L" + juce::String (l) + "_engine"))
                        setParamWithGesture (param, param->convertTo0to1 (1.0f));
                    layerUIs[static_cast<size_t> (l)].dropZone->repaint();
                }
            };
            addAndMakeVisible (b);
        };
        setupStepBtn (ui.prevSmpBtn, -1);
        setupStepBtn (ui.nextSmpBtn, +1);

        ui.rndSmpBtn.setTooltip  ("Load a random sample from your Sample Pool folder into this layer");
        ui.prevSmpBtn.setTooltip ("Load previous sample from your Sample Pool folder");
        ui.nextSmpBtn.setTooltip ("Load next sample from your Sample Pool folder");

        ui.dropZone = std::make_unique<LayerDropZone> (processor, l);
        ui.dropZone->setTooltip ("Waveform Preview & Drag-and-Drop: Drop WAV/FLAC here! In Sample mode, drag S/E handles to trim (double-click to reset).");
        ui.dropZone->onSampleDropped = [this]() { updateCustomWtButtons(); repaint(); };
        addAndMakeVisible (*ui.dropZone);
    }

    // --- Tab 1: Corrupt & Filter ---
    setupToggle (filterOnTog, "filterOn", "FILTER ON");
    setupCombo  (filterModeCombo, "filterMode", "MODE", { "Dark LP24", "Hollow BP", "Ghost Formant", "Cold HP" });
    setupKnob   (filterCutKnob,  "filterCutoff", "CUTOFF Hz", LNF::kBoneWhite);
    setupKnob   (filterResoKnob, "filterReso",   "RESONANCE", LNF::kBloodGlow);
    setupKnob   (filterFmKnob,   "filterFmAmt",  "FILTER FM", LNF::kBloodCrimson);
    setupKnob   (filterFmHzKnob, "filterFmHz",   "FM FREQ",   LNF::kBoneDim);
    filterModeCombo.box.setTooltip ("Filter type: Dark LP24, Hollow Bandpass, Ghost Formant (eerie vocal resonances), or Cold Highpass");
    filterCutKnob.slider.setTooltip ("Filter cutoff frequency in Hz (Right-click: MIDI Learn)");
    filterResoKnob.slider.setTooltip ("Filter resonance emphasis at the cutoff frequency");
    filterFmKnob.slider.setTooltip ("Audio-rate Filter FM: Generates metallic, harsh, unsettling overtones");
    filterFmHzKnob.slider.setTooltip ("Filter FM modulation frequency in Hz");

    setupToggle (resOnTog, "resOn", "WATERPHONE ON");
    setupKnob   (resHzKnob,    "resHz",    "PITCH Hz",   LNF::kBoneWhite);
    setupKnob   (resDecayKnob, "resDecay", "DECAY %",    LNF::kBloodGlow);
    setupKnob   (resDissKnob,  "resDiss",  "HORROR %",   LNF::kBloodCrimson);
    setupKnob   (resMixKnob,   "resMix",   "RES MIX",    LNF::kBoneWhite);
    resOnTog.btn.setTooltip ("Waterphone / Bowed-Metal Resonator (4 virtual detuned metallic rods)");
    resHzKnob.slider.setTooltip ("Fundamental tuning of the metallic resonator rods");
    resDecayKnob.slider.setTooltip ("Resonator ring-out / decay time");
    resDissKnob.slider.setTooltip ("Inharmonic horror detune spread across the 4 resonator rods");

    setupToggle (dissOnTog, "dissOn", "INHARMONIC ON");
    setupKnob   (dissHzKnob,  "dissHz",  "SHIFT Hz", LNF::kBloodGlow);
    setupKnob   (dissMixKnob, "dissMix", "MIX %",    LNF::kBoneWhite);
    dissOnTog.btn.setTooltip ("Hilbert Frequency Shifter: Shifts frequencies linearly in Hz for eerie, inharmonic horror timbres");
    dissHzKnob.slider.setTooltip ("Linear frequency shift (-220 to +220 Hz)");

    setupToggle (tapeOnTog, "tapeOn", "BROKEN TAPE ON");
    setupKnob   (tapeWowKnob,  "tapeWow",     "WOW/FLUT", LNF::kBoneWhite);
    setupKnob   (tapeDegKnob,  "tapeDegrade", "DEGRADE",  LNF::kBloodCrimson);
    setupKnob   (tapeDropKnob, "tapeDropout", "DROPOUT",  LNF::kBloodGlow);
    tapeOnTog.btn.setTooltip ("Broken Tape / VHS: Warped pitch wow/flutter, dark tape decay & random dropouts");
    tapeWowKnob.slider.setTooltip ("Analog magnetic tape pitch warble (Wow & Flutter)");
    tapeDegKnob.slider.setTooltip ("High-frequency roll-off & lo-fi tape saturation");
    tapeDropKnob.slider.setTooltip ("Probability of random brief VHS / magnetic tape dropouts");

    setupToggle (driveOnTog, "driveOn", "DRIVE ON");
    setupCombo  (driveModeCombo, "driveMode", "DRIVE TYPE", { "Dark Tube", "Cold Diode", "Fold Chaos", "Fuzz Scream" });
    setupKnob   (driveDbKnob,  "driveDb",  "DRIVE dB",  LNF::kBloodGlow);
    setupKnob   (driveMixKnob, "driveMix", "DRIVE MIX", LNF::kBoneWhite);
    driveModeCombo.box.setTooltip ("Distortion character: Warm Dark Tube, Cold Diode clip, Wavefolder Chaos, or extreme Industrial Fuzz");

    // --- Tab 2: Chaos & Mod + ADSR ---
    setupKnob (envAtkKnob, "envAttack",  "ATTACK s",  LNF::kBoneWhite);
    setupKnob (envDecKnob, "envDecay",   "DECAY s",   LNF::kBoneWhite);
    setupKnob (envSusKnob, "envSustain", "SUSTAIN %", LNF::kBoneWhite);
    setupKnob (envRelKnob, "envRelease", "RELEASE s", LNF::kBloodGlow);
    envAtkKnob.slider.setTooltip ("Amplitude attack time (slow for pads/drones, fast for ritual arps/plucks)");
    envRelKnob.slider.setTooltip ("Amplitude release tail after note-off");

    setupKnob (orbitRateKnob,  "orbitRate",  "ORBIT Hz",  LNF::kBloodGlow);
    setupKnob (orbitDepthKnob, "orbitDepth", "ORBIT %",   LNF::kBloodCrimson);
    setupKnob (xyDepthKnob,    "xyDepth",    "X/Y DEPTH", LNF::kBoneWhite);
    orbitRateKnob.slider.setTooltip  ("Speed of the automatic Lissajous figure-8 orbit inside the Ritual X/Y Orb");
    orbitDepthKnob.slider.setTooltip ("Radius of automatic X/Y Orb orbit movement");
    xyDepthKnob.slider.setTooltip    ("How strongly the X/Y Orb weights the 4 layers (0% = equal mix of all 4 layers)");

    setupKnob (lfo1RateKnob,  "lfo1Rate",      "LFO1 Hz",  LNF::kBoneWhite);
    setupKnob (lfo1FiltKnob,  "lfo1ToFilter",  "-> FILT",  LNF::kBloodGlow);
    setupKnob (lfo2RateKnob,  "lfo2Rate",      "LFO2 Hz",  LNF::kBoneWhite);
    setupKnob (lfo2MorphKnob, "lfo2ToMorph",   "-> MORPH", LNF::kBloodGlow);
    setupKnob (chaosKnob,     "chaosDepth",    "CHAOS %",  LNF::kBloodCrimson);
    setupKnob (uncannyKnob,   "uncannyDetune", "UNCANNY",  LNF::kBloodGlow);
    chaosKnob.slider.setTooltip   ("Organic random-walk drift modulating the X/Y Orb, Filter & Wavetable Morph");
    uncannyKnob.slider.setTooltip ("Slow, unsettling pitch warble detuning layers against each other");

    // 6-Slot Free Modulation Matrix
    const juce::StringArray modSrcItems { "Off", "LFO 1", "LFO 2", "Chaos Drift", "Modwheel CC1", "Velocity" };
    const juce::StringArray modDstItems {
        "Filter Cutoff", "Filter FM", "Layer Morph", "Ritual X", "Ritual Y",
        "Waterphone Hz", "Inharmonic Hz", "Tape Wow", "Shimmer Amt", "Space Rotation"
    };
    for (int m = 0; m < 6; ++m)
    {
        auto& s = modSlotUIs[static_cast<size_t> (m)];
        const juce::String mp = "mod" + juce::String (m) + "_";
        s.srcBox.addItemList (modSrcItems, 1);
        s.dstBox.addItemList (modDstItems, 1);
        s.srcBox.setTooltip ("Modulation source for slot " + juce::String (m + 1));
        s.dstBox.setTooltip ("Modulation destination for slot " + juce::String (m + 1));
        s.amtSlider.setTooltip ("Bipolar modulation depth (-100% to +100%)");
        s.amtSlider.setSliderStyle (juce::Slider::LinearHorizontal);
        s.amtSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 44, 22);
        s.amtSlider.setColour (juce::Slider::thumbColourId, LNF::kBloodGlow);
        s.amtSlider.setColour (juce::Slider::trackColourId, LNF::kBloodCrimson);
        addAndMakeVisible (s.srcBox);
        addAndMakeVisible (s.dstBox);
        addAndMakeVisible (s.amtSlider);
        s.srcAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, mp + "src", s.srcBox);
        s.dstAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, mp + "dst", s.dstBox);
        s.amtAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>   (processor.apvts, mp + "amt", s.amtSlider);
    }

    // --- Tab 3: Ritual Seq / Arp ---
    setupToggle (seqOnTog, "seqOn", "RITUAL SEQ ON");
    setupCombo  (seqArpModeCombo, "seqArpMode", "ARP MODE", { "Step Offset", "Chord Up", "Chord Down", "Random Walk", "Chaos Drift", "Chord Pulse" });
    setupCombo  (seqRateCombo,    "seqRate",    "STEP RATE",  { "1/2 Slow", "1/4 Ritual", "1/8 Pulse", "1/16 Dark" });
    setupCombo  (seqScaleCombo,   "seqScale",   "DARK SCALE", { "Chromatic", "Phrygian", "Locrian", "Diminished", "Whole-Tone", "Tritone" });
    setupKnob   (seqLenKnob,    "seqSteps",  "STEPS",  LNF::kBoneWhite);
    setupKnob   (seqBpmKnob,    "seqBpm",    "BPM",    LNF::kBoneDim);
    setupKnob   (seqDetuneKnob, "seqDetune", "DETUNE", LNF::kBloodGlow);
    seqOnTog.btn.setTooltip ("Enable Ritual Sequencer / Chord Arpeggiator (runs on held MIDI notes, DRONE, or DAW play)");
    seqArpModeCombo.box.setTooltip ("Arpeggiator mode for held chords (Step Offset, Chord Up/Down, Random Walk, Chaos Drift, Chord Pulse)");
    seqScaleCombo.box.setTooltip   ("Dark scale quantization (Chromatic, Phrygian, Locrian, Diminished, Whole-Tone, Tritone Ritual)");
    seqDetuneKnob.slider.setTooltip ("Random per-step micro-detune in cents for dark organic instability");
    seqMatrix.setTooltip ("Left-Drag top: Pitch | Right-Click: Step ON/OFF | Shift+Click: 1x-3x Ratchet | Left-Drag bottom: Probability");

    lazySeqBtn.setColour (juce::TextButton::buttonColourId, LNF::kBloodCrimson);
    lazySeqBtn.setColour (juce::TextButton::textColourOffId, LNF::kBoneWhite);
    lazySeqBtn.setTooltip ("Generate a new dark sequencer, pitch & ratchet pattern");
    lazySeqBtn.onClick = [this]() { processor.ritualSeq.randomize(); seqMatrix.repaint(); };
    addAndMakeVisible (lazySeqBtn);
    addAndMakeVisible (seqMatrix);

    // --- Tab 4: Abyss Space ---
    setupToggle (revFreezeTog, "reverbFreeze", "FREEZE ABYSS CLOUD");
    setupCombo  (shimmerModeCombo, "shimmerMode", "SHIMMER INT",
                 { "-12 ST Sub", "-7 ST Dark 5th", "+6 ST Tritone", "+7 ST Fifth", "+12 ST Ghost" });
    setupKnob (revSizeKnob,    "reverbSize",    "CAVERN %",     LNF::kBoneWhite);
    setupKnob (revDampKnob,    "reverbDamp",    "DARK DAMP",    LNF::kBoneDim);
    setupKnob (revMixKnob,     "reverbMix",     "ABYSS MIX",    LNF::kBloodGlow);
    setupKnob (subShimKnob,    "subShimmer",    "SHIMMER %",    LNF::kBloodCrimson);
    setupKnob (rotRateKnob,    "spaceRotRate",  "ROTATE Hz",    LNF::kBoneWhite);
    setupKnob (rotDepthKnob,   "spaceRotDepth", "ROT DEPTH",    LNF::kBloodGlow);
    setupKnob (delTimeKnob,    "delayTime",     "DELAY ms",     LNF::kBoneWhite);
    setupKnob (delFbKnob,      "delayFb",       "FEEDBACK",     LNF::kBloodCrimson);
    setupKnob (delMixKnob,     "delayMix",      "DELAY MIX",    LNF::kBoneWhite);
    setupKnob (subBoostKnob,   "subBoost",      "SUB BOOST",    LNF::kBloodGlow);
    setupKnob (masterGainKnob, "masterGain",    "MASTER dB",    LNF::kBoneWhite);
    revFreezeTog.btn.setTooltip     ("Freeze the current reverb tail into an endless ambient cloud!");
    shimmerModeCombo.box.setTooltip ("Shimmer pitch-shift interval (-12 ST Sub, -7 ST Dark 5th, +6 ST Horror Tritone, +7 ST Fifth, +12 ST Ghost)");
    rotDepthKnob.slider.setTooltip  ("HG Fortune-inspired stereo space rotation depth");
    subBoostKnob.slider.setTooltip  ("Deep sub-bass enhancer below 90 Hz");
    masterGainKnob.slider.setTooltip ("Master output gain before the built-in soft limiter");

    // --- On-Screen Mini-Keyboard ---
    addAndMakeVisible (miniKeyboard);

    // --- Preset Grimoire Overlay (Hidden by default) ---
    grimoireOverlay = std::make_unique<PresetGrimoireOverlay> (processor, [this]()
    {
        grimoireOverlay->setVisible (false);
        refreshHeaderLabels();
        updateCustomWtButtons();
        repaint();
    });
    addChildComponent (*grimoireOverlay);

    // --- In-Plugin Help Manual Overlay (Hidden by default) ---
    helpOverlay = std::make_unique<HelpGrimoireOverlay> ([this]()
    {
        helpOverlay->setVisible (false);
        repaint();
    });
    addChildComponent (*helpOverlay);

    refreshHeaderLabels();
    refreshStateButtons();
    selectTab (0);
    setBounds (0, 0, kBaseWidth, kBaseHeight);
}

void NoctilithMainContentView::setupKnob (LabeledKnob& k, const juce::String& id, const juce::String& title, juce::Colour accent)
{
    k.slider.configureMidiLearn (&processor, id, title);
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 68, 17);
    k.slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    addAndMakeVisible (k.slider);

    k.label.setText (title, juce::dontSendNotification);
    k.label.setFont (juce::Font (juce::FontOptions (11.5f).withStyle ("Bold")));
    k.label.setColour (juce::Label::textColourId, LNF::kBoneDim);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setMinimumHorizontalScale (0.78f);
    addAndMakeVisible (k.label);

    k.attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, id, k.slider);
}

void NoctilithMainContentView::setupCombo (LabeledCombo& c, const juce::String& id, const juce::String& title, const juce::StringArray& items)
{
    c.box.addItemList (items, 1);
    addAndMakeVisible (c.box);

    c.label.setText (title, juce::dontSendNotification);
    c.label.setFont (juce::Font (juce::FontOptions (11.5f).withStyle ("Bold")));
    c.label.setColour (juce::Label::textColourId, LNF::kBoneDim);
    c.label.setJustificationType (juce::Justification::centred);
    c.label.setMinimumHorizontalScale (0.78f);
    addAndMakeVisible (c.label);

    c.attach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, id, c.box);
}

void NoctilithMainContentView::setupToggle (LabeledToggle& t, const juce::String& id, const juce::String& title)
{
    t.btn.setButtonText (title);
    addAndMakeVisible (t.btn);
    t.attach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, id, t.btn);
}

void NoctilithMainContentView::refreshHeaderLabels()
{
    const auto browseCat = processor.getBrowseCategory();
    const juce::String catSuffix = (browseCat == "All")
        ? ("  [" + processor.getCurrentPresetCategory() + "]")
        : ("  [" + browseCat + " | FILTER]");

    presetBarBtn.setButtonText ("GRIMOIRE // " + processor.getCurrentPresetName() + catSuffix);

    const juce::String arrowTip = (browseCat == "All")
        ? "Step Previous / Next Preset (All 500+ presets - select a category in the Grimoire to filter)"
        : ("Step Previous / Next Preset within category '" + browseCat + "' (change filter in Grimoire)");
    prevPresetBtn.setTooltip (arrowTip);
    nextPresetBtn.setTooltip (arrowTip);

    const int n = processor.samplePool.getPoolFileCount();
    const bool hasFolder = processor.samplePool.getSampleFolder().isDirectory();
    if (n > 0)
        samplePoolBtn.setButtonText ("SAMPLE POOL: " + juce::String (n) + " FILES");
    else if (hasFolder)
        samplePoolBtn.setButtonText ("SAMPLE POOL: 0 FILES");
    else
        samplePoolBtn.setButtonText ("SELECT SAMPLE FOLDER...");

    clearPoolBtn.setVisible (hasFolder || n > 0);

    undoBtn.setEnabled (processor.canUndo());
    undoBtn.setColour (juce::TextButton::textColourOffId, processor.canUndo() ? LNF::kBoneWhite : juce::Colour (0xff584e5a));
}

void NoctilithMainContentView::pickSampleFolder()
{
    fileChooser = std::make_unique<juce::FileChooser> (
        "Select Sample Pool Folder for Random Layering",
        processor.samplePool.getSampleFolder().isDirectory()
            ? processor.samplePool.getSampleFolder()
            : juce::File::getSpecialLocation (juce::File::userDocumentsDirectory));

    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                              [this] (const juce::FileChooser& chooser)
    {
        auto dir = chooser.getResult();
        if (dir.isDirectory())
        {
            processor.samplePool.setSampleFolder (dir);
            refreshHeaderLabels();
            repaint();
        }
    });
}

void NoctilithMainContentView::pickSampleForLayer (int layerIdx)
{
    fileChooser = std::make_unique<juce::FileChooser> (
        "Load Audio Sample into Layer",
        processor.samplePool.getSampleFolder().isDirectory()
            ? processor.samplePool.getSampleFolder()
            : juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
        "*.wav;*.aif;*.aiff;*.flac;*.ogg");

    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this, layerIdx] (const juce::FileChooser& chooser)
    {
        auto f = chooser.getResult();
        if (f.existsAsFile() && processor.samplePool.loadFileToLayer (layerIdx, f))
        {
            const juce::String pre = "L" + juce::String (layerIdx) + "_";
            if (auto* param = processor.apvts.getParameter (pre + "engine"))
                setParamWithGesture (param, param->convertTo0to1 (1.0f));
            if (auto* p0 = processor.apvts.getParameter (pre + "smpStart"))
                setParamWithGesture (p0, p0->convertTo0to1 (0.0f));
            if (auto* p1 = processor.apvts.getParameter (pre + "smpEnd"))
                setParamWithGesture (p1, p1->convertTo0to1 (1.0f));
            layerUIs[static_cast<size_t> (layerIdx)].dropZone->repaint();
        }
    });
}

void NoctilithMainContentView::pickCustomWavetableForLayer (int layerIdx)
{
    fileChooser = std::make_unique<juce::FileChooser> (
        "Import WAV/AIFF/FLAC as 8-Frame Custom Wavetable",
        processor.samplePool.getSampleFolder().isDirectory()
            ? processor.samplePool.getSampleFolder()
            : juce::File::getSpecialLocation (juce::File::userDocumentsDirectory),
        "*.wav;*.aif;*.aiff;*.flac;*.ogg");

    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this, layerIdx] (const juce::FileChooser& chooser)
    {
        auto f = chooser.getResult();
        if (f.existsAsFile() && processor.getWavetableBank().loadCustomWavetableForLayer (layerIdx, f))
        {
            if (auto* param = processor.apvts.getParameter ("L" + juce::String (layerIdx) + "_engine"))
                setParamWithGesture (param, param->convertTo0to1 (0.0f));
            updateCustomWtButtons();
            layerUIs[static_cast<size_t> (layerIdx)].dropZone->repaint();
        }
    });
}

void NoctilithMainContentView::updateCustomWtButtons()
{
    for (int l = 0; l < Noctilith::kNumLayers; ++l)
    {
        const bool hasCust = processor.getWavetableBank().hasCustomWavetable (l);
        auto& btn = layerUIs[static_cast<size_t> (l)].importWtBtn;
        btn.setButtonText (hasCust ? "WT*" : "WT+");
        btn.setColour (juce::TextButton::buttonColourId, hasCust ? LNF::kBloodCrimson : juce::Colour (0xff1e1624));
        btn.setColour (juce::TextButton::textColourOffId, LNF::kBoneWhite);
    }
}

// Buttons without a parameter attachment follow the processor (editor reopened, undo, A/B, state loaded by the host)
void NoctilithMainContentView::refreshStateButtons()
{
    const bool slotB = processor.isSlotBActive();
    abToggleBtn.setButtonText (slotB ? "A/B: B" : "A/B: A");
    abCopyBtn.setButtonText   (slotB ? "B>A" : "A>B");
    abToggleBtn.setColour (juce::TextButton::buttonColourId, slotB ? LNF::kBloodCrimson : juce::Colour (0xff241a24));

    for (int l = 0; l < Noctilith::kNumLayers; ++l)
    {
        auto& ui = layerUIs[static_cast<size_t> (l)];
        const bool solo = processor.isLayerSoloed (l);
        const bool lock = processor.isLayerLocked (l);
        ui.soloBtn.setColour (juce::TextButton::buttonColourId, solo ? LNF::kBloodGlow : juce::Colour (0xff1a1520));
        ui.soloBtn.setColour (juce::TextButton::textColourOffId, solo ? LNF::kBoneWhite : LNF::kBoneDim);
        ui.lockBtn.setColour (juce::TextButton::buttonColourId, lock ? LNF::kBloodCrimson : juce::Colour (0xff1a1520));
        ui.lockBtn.setColour (juce::TextButton::textColourOffId, lock ? LNF::kBoneWhite : LNF::kBoneDim);
    }
    updateCustomWtButtons();
}

void NoctilithMainContentView::selectTab (int tabIdx)
{
    activeTab = juce::jlimit (0, 4, tabIdx);
    for (int i = 0; i < 5; ++i)
    {
        const bool sel = (i == activeTab);
        tabButtons[static_cast<size_t> (i)].setColour (juce::TextButton::buttonColourId, sel ? LNF::kBloodCrimson : juce::Colour (0xff17131d));
        tabButtons[static_cast<size_t> (i)].setColour (juce::TextButton::textColourOffId, sel ? LNF::kBoneWhite : LNF::kBoneDim);
    }
    updateTabVisibility();
    resized();
    repaint();
}

void NoctilithMainContentView::updateTabVisibility()
{
    const auto isTab = [this] (int t) { return activeTab == t; };

    for (auto& ui : layerUIs)
    {
        ui.onToggle.setVisible (isTab (0));
        ui.keyToggle.setVisible (isTab (0));
        ui.revToggle.setVisible (isTab (0));
        ui.soloBtn.setVisible (isTab (0));
        ui.lockBtn.setVisible (isTab (0));
        ui.engineCombo.setVisible (isTab (0));
        ui.wtCombo.setVisible (isTab (0));
        ui.noiseCombo.setVisible (isTab (0));
        ui.smpModeCombo.setVisible (isTab (0));
        ui.levelKnob.setVisible (isTab (0));
        ui.morphKnob.setVisible (isTab (0));
        ui.semiKnob.setVisible (isTab (0));
        ui.detuneKnob.setVisible (isTab (0));
        ui.panKnob.setVisible (isTab (0));
        ui.loadSmpBtn.setVisible (isTab (0));
        ui.importWtBtn.setVisible (isTab (0));
        ui.rndSmpBtn.setVisible (isTab (0));
        ui.prevSmpBtn.setVisible (isTab (0));
        ui.nextSmpBtn.setVisible (isTab (0));
        ui.dropZone->setVisible (isTab (0));
    }

    filterOnTog.setVisible (isTab (1)); filterModeCombo.setVisible (isTab (1));
    filterCutKnob.setVisible (isTab (1)); filterResoKnob.setVisible (isTab (1));
    filterFmKnob.setVisible (isTab (1)); filterFmHzKnob.setVisible (isTab (1));
    resOnTog.setVisible (isTab (1)); resHzKnob.setVisible (isTab (1));
    resDecayKnob.setVisible (isTab (1)); resDissKnob.setVisible (isTab (1)); resMixKnob.setVisible (isTab (1));
    dissOnTog.setVisible (isTab (1)); dissHzKnob.setVisible (isTab (1)); dissMixKnob.setVisible (isTab (1));
    tapeOnTog.setVisible (isTab (1)); tapeWowKnob.setVisible (isTab (1));
    tapeDegKnob.setVisible (isTab (1)); tapeDropKnob.setVisible (isTab (1));
    driveOnTog.setVisible (isTab (1)); driveModeCombo.setVisible (isTab (1));
    driveDbKnob.setVisible (isTab (1)); driveMixKnob.setVisible (isTab (1));

    envAtkKnob.setVisible (isTab (2)); envDecKnob.setVisible (isTab (2));
    envSusKnob.setVisible (isTab (2)); envRelKnob.setVisible (isTab (2));
    orbitRateKnob.setVisible (isTab (2)); orbitDepthKnob.setVisible (isTab (2)); xyDepthKnob.setVisible (isTab (2));
    lfo1RateKnob.setVisible (isTab (2)); lfo1FiltKnob.setVisible (isTab (2));
    lfo2RateKnob.setVisible (isTab (2)); lfo2MorphKnob.setVisible (isTab (2));
    chaosKnob.setVisible (isTab (2)); uncannyKnob.setVisible (isTab (2));
    for (auto& ms : modSlotUIs) ms.setVisible (isTab (2));

    seqOnTog.setVisible (isTab (3)); seqArpModeCombo.setVisible (isTab (3));
    seqRateCombo.setVisible (isTab (3)); seqScaleCombo.setVisible (isTab (3));
    seqLenKnob.setVisible (isTab (3)); seqBpmKnob.setVisible (isTab (3)); seqDetuneKnob.setVisible (isTab (3));
    lazySeqBtn.setVisible (isTab (3)); seqMatrix.setVisible (isTab (3));

    revFreezeTog.setVisible (isTab (4)); shimmerModeCombo.setVisible (isTab (4));
    revSizeKnob.setVisible (isTab (4)); revDampKnob.setVisible (isTab (4));
    revMixKnob.setVisible (isTab (4)); subShimKnob.setVisible (isTab (4));
    rotRateKnob.setVisible (isTab (4)); rotDepthKnob.setVisible (isTab (4));
    delTimeKnob.setVisible (isTab (4)); delFbKnob.setVisible (isTab (4)); delMixKnob.setVisible (isTab (4));
    subBoostKnob.setVisible (isTab (4)); masterGainKnob.setVisible (isTab (4));
}

void NoctilithMainContentView::updateZoomBox (float scale)
{
    const int pct = juce::roundToInt (scale * 100.0f);
    static constexpr int kOpts[] = { 75, 90, 100, 125, 150, 175, 200 };
    for (int o : kOpts)
    {
        if (std::abs (o - pct) <= 3)
        {
            zoomBox.setSelectedId (o, juce::dontSendNotification);
            return;
        }
    }
    zoomBox.setText (juce::String (pct) + "%", juce::dontSendNotification);
}

void NoctilithMainContentView::tickUI()
{
    if (quickSaveFlashTicks > 0)
    {
        if (--quickSaveFlashTicks == 0)
        {
            quickSaveBtn.setButtonText ("SAVE");
            quickSaveBtn.setColour (juce::TextButton::buttonColourId, LNF::kDarkCrimson);
        }
    }

    refreshStateButtons();
    processor.samplePool.releaseRetiredAssets();
    processor.getWavetableBank().releaseRetiredAssets();

    const bool mlActive = processor.isMidiLearnActive();
    if (mlActive)
    {
        midiLearnBannerBtn.setButtonText ("MIDI LEARN: " + processor.getMidiLearnParamName().toUpperCase()
                                          + "  // MOVE ANY CC (CLICK TO CANCEL)");
        if (! midiLearnBannerBtn.isVisible())
        {
            midiLearnBannerBtn.setVisible (true);
            midiLearnBannerBtn.toFront (false);
        }
    }
    else if (midiLearnBannerBtn.isVisible())
    {
        midiLearnBannerBtn.setVisible (false);
        repaint();
    }

    ritualOrb.repaint();
    miniKeyboard.repaint();
    if (activeTab == 0)
    {
        for (auto& ui : layerUIs)
            ui.dropZone->repaint();
    }
    else if (activeTab == 3)
    {
        seqMatrix.repaint();
    }
    repaint (scopeRect);
    repaint (meterRect);
}

void NoctilithMainContentView::paint (juce::Graphics& g)
{
    // Deep Lovecraftian Obsidian Vignette Background
    juce::ColourGradient bg (juce::Colour (0xff120f17), static_cast<float> (getWidth()) * 0.5f, 0.0f,
                             LNF::kObsidianBg, static_cast<float> (getWidth()) * 0.5f, static_cast<float> (getHeight()), false);
    g.setGradientFill (bg);
    g.fillAll();

    // --- Top Header Monolith ---
    g.setColour (LNF::kStonePanel);
    g.fillRoundedRectangle (headerRect.toFloat(), 8.0f);
    g.setColour (LNF::kStoneBorder);
    g.drawRoundedRectangle (headerRect.toFloat(), 8.0f, 1.3f);

    // Live Voice Counter & Stereo Blood-Crimson Peak Meter in Header
    if (! meterRect.isEmpty())
    {
        const auto mr = meterRect.toFloat();
        g.setColour (juce::Colour (0xff0a080d));
        g.fillRoundedRectangle (mr, 4.0f);
        g.setColour (LNF::kStoneBorder);
        g.drawRoundedRectangle (mr, 4.0f, 1.0f);

        const float pkL = juce::jlimit (0.0f, 1.0f, processor.getOutputPeakL());
        const float pkR = juce::jlimit (0.0f, 1.0f, processor.getOutputPeakR());
        const float barW = mr.getWidth() - 10.0f;

        g.setColour (juce::Colour (0xff231b26));
        g.fillRoundedRectangle (mr.getX() + 5.0f, mr.getY() + 5.0f, barW, 6.0f, 2.0f);
        g.fillRoundedRectangle (mr.getX() + 5.0f, mr.getY() + 13.0f, barW, 6.0f, 2.0f);

        g.setColour (pkL > 0.88f ? LNF::kBloodGlow : LNF::kBloodCrimson);
        g.fillRoundedRectangle (mr.getX() + 5.0f, mr.getY() + 5.0f, barW * pkL, 6.0f, 2.0f);
        g.setColour (pkR > 0.88f ? LNF::kBloodGlow : LNF::kBloodCrimson);
        g.fillRoundedRectangle (mr.getX() + 5.0f, mr.getY() + 13.0f, barW * pkR, 6.0f, 2.0f);

        g.setFont (juce::Font (juce::FontOptions (10.0f).withStyle ("Bold")));
        g.setColour (LNF::kBoneDim);
        g.drawText ("VOX: " + juce::String (processor.getActiveVoiceCount()),
                    juce::Rectangle<float> (mr.getX() + 4.0f, mr.getY() + 21.0f, mr.getWidth() - 8.0f, 14.0f),
                    juce::Justification::centred, false);
    }

    // --- Cockpit 3 Cards ---
    auto drawCard = [&] (juce::Rectangle<int> r, const juce::String& title, bool crimsonBorder = false)
    {
        const auto rf = r.toFloat();
        g.setColour (LNF::kStonePanel);
        g.fillRoundedRectangle (rf, 8.0f);
        g.setColour (crimsonBorder ? LNF::kBloodCrimson.withAlpha (0.65f) : LNF::kStoneBorder);
        g.drawRoundedRectangle (rf, 8.0f, 1.3f);

        g.setColour (LNF::kBloodCrimson);
        g.fillRoundedRectangle (rf.getX() + 12.0f, rf.getY() + 10.0f, 14.0f, 4.0f, 1.5f);
        g.setFont (juce::Font (juce::FontOptions (12.5f).withStyle ("Bold")));
        g.setColour (LNF::kBoneWhite);
        g.drawText (title, juce::Rectangle<float> (rf.getX() + 32.0f, rf.getY() + 4.0f, rf.getWidth() - 40.0f, 18.0f),
                    juce::Justification::centredLeft);
    };

    drawCard (macroCardRect, "ELDRITCH MACROS & WAVEFORM");
    drawCard (orbCardRect,   "RITUAL X/Y MORPH ORB // MAGIC EYES", true);
    drawCard (lazyCardRect,  "LAZY SUMMONING & SAMPLE POOL");

    // Live Bone-White / Blood-Crimson Waveform Scope inside Macro Card
    if (! scopeRect.isEmpty())
    {
        const auto sc = scopeRect.toFloat();
        g.setColour (juce::Colour (0xff09070c));
        g.fillRoundedRectangle (sc, 5.0f);

        std::array<float, NoctilithAudioProcessor::kScopeSize> data;
        processor.copyScope (data);
        juce::Path wave;
        const float midY = sc.getCentreY();
        const float ampH = sc.getHeight() * 0.44f;
        for (int i = 0; i < NoctilithAudioProcessor::kScopeSize; ++i)
        {
            const float px = sc.getX() + 3.0f + (static_cast<float> (i) / static_cast<float> (NoctilithAudioProcessor::kScopeSize - 1)) * (sc.getWidth() - 6.0f);
            const float py = midY - juce::jlimit (-1.0f, 1.0f, data[static_cast<size_t> (i)]) * ampH;
            if (i == 0) wave.startNewSubPath (px, py);
            else        wave.lineTo (px, py);
        }
        g.setColour (LNF::kBloodGlow);
        g.strokePath (wave, juce::PathStrokeType (1.7f));
        g.setColour (juce::Colour (0xff2b222e));
        g.drawRoundedRectangle (sc, 5.0f, 1.0f);
    }

    // --- Active Tab Sub-Cards ---
    if (activeTab == 0)
    {
        const char* names[4] = { "LAYER A // TOP-LEFT", "LAYER B // TOP-RIGHT", "LAYER C // BOTTOM-LEFT", "LAYER D // BOTTOM-RIGHT" };
        for (int i = 0; i < 4; ++i)
            drawCard (subCardRects[static_cast<size_t> (i)], names[i]);
    }
    else if (activeTab == 1)
    {
        const char* names[5] = { "DUAL / FORMANT FILTER", "WATERPHONE RESONATOR", "INHARMONIC SHIFT", "BROKEN TAPE / VHS", "INDUSTRIAL DRIVE" };
        for (int i = 0; i < 5; ++i)
            drawCard (subCardRects[static_cast<size_t> (i)], names[i]);
    }
    else if (activeTab == 2)
    {
        drawCard (subCardRects[0], "AMP ENVELOPE (ADSR)");
        drawCard (subCardRects[1], "ORBIT, CHAOS & LFOS");
        drawCard (subCardRects[2], "MODULATION MATRIX (6 SLOTS)", true);
    }
    else if (activeTab == 3)
    {
        drawCard (subCardRects[0], "RITUAL DARK SEQUENCER & CHORD ARP  (L-Drag: Pitch | R-Click: On/Off | Shift+Click: 1-3x Ratchet)");
    }
    else if (activeTab == 4)
    {
        drawCard (subCardRects[0], "DARK ABYSS REVERB & SUB-SHIMMER (-12 ST)");
        drawCard (subCardRects[1], "HG SPACE ROTATION & DARK DELAY");
        drawCard (subCardRects[2], "SUB ENHANCER & MASTER");
    }
}

void NoctilithMainContentView::resized()
{
    auto b = getLocalBounds().reduced (12, 10);

    // 1. Header Bar (56px)
    headerRect = b.removeFromTop (56);
    brand.setBounds (headerRect.getX() + 10, headerRect.getY() + 6, 232, 44);
    b.removeFromTop (8);

    auto hr = headerRect.reduced (10, 8);
    hr.removeFromLeft (236);

    helpBtn.setBounds (hr.removeFromRight (30).reduced (0, 4));
    hr.removeFromRight (4);
    zoomBox.setBounds (hr.removeFromRight (64).reduced (0, 4));
    hr.removeFromRight (6);
    meterRect = hr.removeFromRight (76).reduced (0, 2);
    hr.removeFromRight (6);

    droneIntervalCombo.label.setVisible (false);
    droneIntervalCombo.box.setBounds (hr.removeFromRight (114).reduced (0, 4));
    hr.removeFromRight (5);
    droneRootSlider.setBounds (hr.removeFromRight (88).reduced (0, 5));
    hr.removeFromRight (5);
    droneBtn.setBounds (hr.removeFromRight (74).reduced (0, 4));
    hr.removeFromRight (8);

    abCopyBtn.setBounds   (hr.removeFromRight (44).reduced (0, 4));
    hr.removeFromRight (3);
    abToggleBtn.setBounds (hr.removeFromRight (62).reduced (0, 4));
    hr.removeFromRight (8);

    auto presetGroup = hr.reduced (0, 3);
    prevPresetBtn.setBounds (presetGroup.removeFromLeft (26));
    presetGroup.removeFromLeft (2);
    quickSaveBtn.setBounds  (presetGroup.removeFromRight (52));
    presetGroup.removeFromRight (3);
    nextPresetBtn.setBounds (presetGroup.removeFromRight (26));
    presetGroup.removeFromRight (2);
    presetBarBtn.setBounds (presetGroup);
    midiLearnBannerBtn.setBounds (hr.reduced (0, 3));

    // Reserve 48px Bottom Strip for Clickable Lovecraftian Mini-Keyboard!
    keyboardRect = b.removeFromBottom (48);
    b.removeFromBottom (6);
    miniKeyboard.setBounds (keyboardRect);

    // 2. Ritual Cockpit (290px)
    cockpitRect = b.removeFromTop (290);
    b.removeFromTop (8);

    auto cp = cockpitRect;
    macroCardRect = cp.removeFromLeft (448);
    cp.removeFromLeft (10);
    lazyCardRect = cp.removeFromRight (448);
    cp.removeFromRight (10);
    orbCardRect = cp;

    // Layout Macro Card (4 knobs + Waveform Scope)
    auto mc = macroCardRect.reduced (12, 8);
    mc.removeFromTop (24);
    scopeRect = mc.removeFromBottom (74);
    mc.removeFromBottom (8);
    const int mkW = mc.getWidth() / 4;
    macroDarkKnob.setBounds    (mc.removeFromLeft (mkW).reduced (4, 4));
    macroCorruptKnob.setBounds (mc.removeFromLeft (mkW).reduced (4, 4));
    macroDriftKnob.setBounds   (mc.removeFromLeft (mkW).reduced (4, 4));
    macroAbyssKnob.setBounds   (mc.reduced (4, 4));

    // Layout Center X/Y Ritual Orb
    auto oc = orbCardRect.reduced (10, 8);
    oc.removeFromTop (22);
    ritualOrb.setBounds (oc);

    // Layout Right LAZY Altar Card (with LAZY SPACE + UNDO!)
    auto lc = lazyCardRect.reduced (14, 10);
    lc.removeFromTop (26);
    auto poolRow = lc.removeFromTop (34);
    clearPoolBtn.setBounds (poolRow.removeFromRight (46));
    poolRow.removeFromRight (5);
    samplePoolBtn.setBounds (poolRow);
    lc.removeFromTop (8);
    auto lzRow1 = lc.removeFromTop (38);
    lazySrcBtn.setBounds (lzRow1.removeFromLeft (lzRow1.getWidth() / 2 - 4));
    lzRow1.removeFromLeft (8);
    lazySmpBtn.setBounds (lzRow1);
    lc.removeFromTop (8);
    auto lzRow2 = lc.removeFromTop (38);
    lazyDarkBtn.setBounds (lzRow2.removeFromLeft (lzRow2.getWidth() / 2 - 4));
    lzRow2.removeFromLeft (8);
    lazyMotionBtn.setBounds (lzRow2);
    lc.removeFromTop (8);
    auto lzRow3 = lc.removeFromTop (36);
    lazySpaceBtn.setBounds (lzRow3.removeFromLeft (lzRow3.getWidth() / 2 - 4));
    lzRow3.removeFromLeft (8);
    undoBtn.setBounds (lzRow3);
    lc.removeFromTop (10);
    lazyAllBtn.setBounds (lc.removeFromTop (44));

    // 3. 5 Workspace Tab Strip (34px)
    auto tabRow = b.removeFromTop (34);
    b.removeFromTop (8);
    const int tabW = tabRow.getWidth() / 5;
    for (int i = 0; i < 5; ++i)
        tabButtons[static_cast<size_t> (i)].setBounds (tabRow.removeFromLeft (tabW).reduced (2, 0));

    tabAreaRect = b;

    // 4. Active Tab Content
    if (activeTab == 0) // SOURCES (A-D)
    {
        auto row = tabAreaRect;
        const int cardW = (row.getWidth() - 24) / 4;
        for (int l = 0; l < 4; ++l)
        {
            auto card = (l == 3) ? row : row.removeFromLeft (cardW);
            if (l < 3) row.removeFromLeft (8);
            subCardRects[static_cast<size_t> (l)] = card;

            auto c = card.reduced (10, 8);
            c.removeFromTop (24);

            auto& ui = layerUIs[static_cast<size_t> (l)];
            auto topRow = c.removeFromTop (24);
            ui.onToggle.setBounds  (topRow.removeFromLeft (52));
            ui.keyToggle.setBounds (topRow.removeFromLeft (58));
            ui.revToggle.setBounds (topRow.removeFromLeft (58));
            ui.lockBtn.setBounds   (topRow.removeFromRight (48));
            topRow.removeFromRight (4);
            ui.soloBtn.setBounds   (topRow.removeFromRight (26));
            c.removeFromTop (4);

            // Drop Zone + SMP/WT+ + < RND > Sample folder steppers
            auto smpRow = c.removeFromTop (56);
            auto btnCol = smpRow.removeFromRight (78);
            smpRow.removeFromRight (4);
            ui.dropZone->setBounds (smpRow);
            auto bTop = btnCol.removeFromTop (26);
            ui.loadSmpBtn.setBounds  (bTop.removeFromLeft (38));
            bTop.removeFromLeft (2);
            ui.importWtBtn.setBounds (bTop);
            btnCol.removeFromTop (4);
            auto bBot = btnCol;
            ui.prevSmpBtn.setBounds (bBot.removeFromLeft (21));
            ui.nextSmpBtn.setBounds (bBot.removeFromRight (21));
            ui.rndSmpBtn.setBounds  (bBot.reduced (2, 0));
            c.removeFromTop (6);

            // Engine & Source Selectors (2x2)
            auto selRow1 = c.removeFromTop (46);
            ui.engineCombo.setBounds (selRow1.removeFromLeft (selRow1.getWidth() / 2).reduced (2, 0));
            ui.wtCombo.setBounds     (selRow1.reduced (2, 0));
            c.removeFromTop (4);

            auto selRow2 = c.removeFromTop (46);
            ui.noiseCombo.setBounds   (selRow2.removeFromLeft (selRow2.getWidth() / 2).reduced (2, 0));
            ui.smpModeCombo.setBounds (selRow2.reduced (2, 0));
            c.removeFromTop (6);

            // 5 Knobs in 2 compact rows (Top: LEVEL, MORPH, PITCH; Bottom: DETUNE, PAN)
            auto kRow1 = c.removeFromTop (108);
            const int k3 = kRow1.getWidth() / 3;
            ui.levelKnob.setBounds (kRow1.removeFromLeft (k3).reduced (2, 2));
            ui.morphKnob.setBounds (kRow1.removeFromLeft (k3).reduced (2, 2));
            ui.semiKnob.setBounds  (kRow1.reduced (2, 2));

            auto kRow2 = c;
            const int k2 = kRow2.getWidth() / 2;
            ui.detuneKnob.setBounds (kRow2.removeFromLeft (k2).reduced (8, 2));
            ui.panKnob.setBounds    (kRow2.reduced (8, 2));
        }
    }
    else if (activeTab == 1) // CORRUPT & FILTER
    {
        auto row = tabAreaRect;
        const int w5 = (row.getWidth() - 32) / 5;
        for (int i = 0; i < 5; ++i)
        {
            subCardRects[static_cast<size_t> (i)] = (i == 4) ? row : row.removeFromLeft (w5);
            if (i < 4) row.removeFromLeft (8);
        }

        // Card 0: Filter
        {
            auto c = subCardRects[0].reduced (10, 8); c.removeFromTop (26);
            filterOnTog.setBounds (c.removeFromTop (28));
            filterModeCombo.setBounds (c.removeFromTop (52));
            auto r1 = c.removeFromTop (135);
            filterCutKnob.setBounds  (r1.removeFromLeft (r1.getWidth() / 2).reduced (4, 6));
            filterResoKnob.setBounds (r1.reduced (4, 6));
            auto r2 = c.removeFromTop (135);
            filterFmKnob.setBounds   (r2.removeFromLeft (r2.getWidth() / 2).reduced (4, 6));
            filterFmHzKnob.setBounds (r2.reduced (4, 6));
        }
        // Card 1: Waterphone Resonator
        {
            auto c = subCardRects[1].reduced (10, 8); c.removeFromTop (26);
            resOnTog.setBounds (c.removeFromTop (28));
            c.removeFromTop (18);
            auto r1 = c.removeFromTop (145);
            resHzKnob.setBounds    (r1.removeFromLeft (r1.getWidth() / 2).reduced (4, 6));
            resDecayKnob.setBounds (r1.reduced (4, 6));
            auto r2 = c.removeFromTop (145);
            resDissKnob.setBounds  (r2.removeFromLeft (r2.getWidth() / 2).reduced (4, 6));
            resMixKnob.setBounds   (r2.reduced (4, 6));
        }
        // Card 2: Inharmonic Shift
        {
            auto c = subCardRects[2].reduced (10, 8); c.removeFromTop (26);
            dissOnTog.setBounds (c.removeFromTop (28));
            c.removeFromTop (28);
            dissHzKnob.setBounds  (c.removeFromTop (145).reduced (30, 6));
            dissMixKnob.setBounds (c.removeFromTop (145).reduced (30, 6));
        }
        // Card 3: Broken Tape
        {
            auto c = subCardRects[3].reduced (10, 8); c.removeFromTop (26);
            tapeOnTog.setBounds (c.removeFromTop (28));
            c.removeFromTop (18);
            auto r1 = c.removeFromTop (145);
            tapeWowKnob.setBounds (r1.removeFromLeft (r1.getWidth() / 2).reduced (4, 6));
            tapeDegKnob.setBounds (r1.reduced (4, 6));
            tapeDropKnob.setBounds (c.removeFromTop (145).reduced (40, 6));
        }
        // Card 4: Industrial Drive
        {
            auto c = subCardRects[4].reduced (10, 8); c.removeFromTop (26);
            driveOnTog.setBounds (c.removeFromTop (28));
            driveModeCombo.setBounds (c.removeFromTop (56));
            c.removeFromTop (12);
            auto r1 = c.removeFromTop (155);
            driveDbKnob.setBounds  (r1.removeFromLeft (r1.getWidth() / 2).reduced (4, 6));
            driveMixKnob.setBounds (r1.reduced (4, 6));
        }
    }
    else if (activeTab == 2) // CHAOS, LFOs & 6-SLOT FREE MOD MATRIX
    {
        auto row = tabAreaRect;
        subCardRects[0] = row.removeFromLeft (290); row.removeFromLeft (8);
        subCardRects[1] = row.removeFromLeft (470); row.removeFromLeft (8);
        subCardRects[2] = row;

        auto c0 = subCardRects[0].reduced (10, 8); c0.removeFromTop (28);
        auto a1 = c0.removeFromTop (162);
        envAtkKnob.setBounds (a1.removeFromLeft (a1.getWidth() / 2).reduced (6, 8));
        envDecKnob.setBounds (a1.reduced (6, 8));
        auto a2 = c0.removeFromTop (162);
        envSusKnob.setBounds (a2.removeFromLeft (a2.getWidth() / 2).reduced (6, 8));
        envRelKnob.setBounds (a2.reduced (6, 8));

        auto c1 = subCardRects[1].reduced (10, 8); c1.removeFromTop (28);
        auto m1 = c1.removeFromTop (162);
        const int mw = m1.getWidth() / 5;
        orbitRateKnob.setBounds  (m1.removeFromLeft (mw).reduced (2, 8));
        orbitDepthKnob.setBounds (m1.removeFromLeft (mw).reduced (2, 8));
        xyDepthKnob.setBounds    (m1.removeFromLeft (mw).reduced (2, 8));
        lfo1RateKnob.setBounds   (m1.removeFromLeft (mw).reduced (2, 8));
        lfo1FiltKnob.setBounds   (m1.reduced (2, 8));

        auto m2 = c1.removeFromTop (162);
        const int mw2 = m2.getWidth() / 4;
        lfo2RateKnob.setBounds  (m2.removeFromLeft (mw2).reduced (4, 8));
        lfo2MorphKnob.setBounds (m2.removeFromLeft (mw2).reduced (4, 8));
        chaosKnob.setBounds     (m2.removeFromLeft (mw2).reduced (4, 8));
        uncannyKnob.setBounds   (m2.reduced (4, 8));

        // 6-Slot Mod Matrix Card
        auto c2 = subCardRects[2].reduced (12, 8); c2.removeFromTop (30);
        const int rowH = c2.getHeight() / 6;
        for (int m = 0; m < 6; ++m)
        {
            auto mr = c2.removeFromTop (rowH).reduced (0, 6);
            auto& s = modSlotUIs[static_cast<size_t> (m)];
            s.srcBox.setBounds    (mr.removeFromLeft (145).reduced (2, 2));
            mr.removeFromLeft (6);
            s.dstBox.setBounds    (mr.removeFromLeft (155).reduced (2, 2));
            mr.removeFromLeft (6);
            s.amtSlider.setBounds (mr.reduced (2, 2));
        }
    }
    else if (activeTab == 3) // RITUAL SEQ / CHORD ARP
    {
        subCardRects[0] = tabAreaRect;
        auto c = subCardRects[0].reduced (14, 10);
        c.removeFromTop (28);

        auto topCtrl = c.removeFromTop (92);
        seqOnTog.setBounds        (topCtrl.removeFromLeft (156).reduced (4, 24));
        seqArpModeCombo.setBounds (topCtrl.removeFromLeft (154).reduced (4, 12));
        seqRateCombo.setBounds    (topCtrl.removeFromLeft (140).reduced (4, 12));
        seqScaleCombo.setBounds   (topCtrl.removeFromLeft (154).reduced (4, 12));
        seqLenKnob.setBounds      (topCtrl.removeFromLeft (98).reduced (4, 2));
        seqBpmKnob.setBounds      (topCtrl.removeFromLeft (98).reduced (4, 2));
        seqDetuneKnob.setBounds   (topCtrl.removeFromLeft (98).reduced (4, 2));
        lazySeqBtn.setBounds      (topCtrl.removeFromRight (130).reduced (4, 24));

        c.removeFromTop (8);
        seqMatrix.setBounds (c);
    }
    else if (activeTab == 4) // ABYSS SPACE
    {
        auto row = tabAreaRect;
        subCardRects[0] = row.removeFromLeft (470); row.removeFromLeft (10);
        subCardRects[1] = row.removeFromLeft (530); row.removeFromLeft (10);
        subCardRects[2] = row;

        auto c0 = subCardRects[0].reduced (14, 10); c0.removeFromTop (28);
        auto topRev = c0.removeFromTop (48);
        revFreezeTog.setBounds     (topRev.removeFromLeft (195).reduced (2, 10));
        shimmerModeCombo.setBounds (topRev.reduced (4, 0));
        c0.removeFromTop (6);
        auto r1 = c0.removeFromTop (148);
        revSizeKnob.setBounds (r1.removeFromLeft (r1.getWidth() / 2).reduced (14, 6));
        revDampKnob.setBounds (r1.reduced (14, 6));
        auto r2 = c0.removeFromTop (148);
        revMixKnob.setBounds  (r2.removeFromLeft (r2.getWidth() / 2).reduced (14, 6));
        subShimKnob.setBounds (r2.reduced (14, 6));

        auto c1 = subCardRects[1].reduced (14, 10); c1.removeFromTop (34);
        auto d1 = c1.removeFromTop (165);
        rotRateKnob.setBounds  (d1.removeFromLeft (d1.getWidth() / 2).reduced (16, 10));
        rotDepthKnob.setBounds (d1.reduced (16, 10));
        auto d2 = c1.removeFromTop (165);
        const int dw = d2.getWidth() / 3;
        delTimeKnob.setBounds (d2.removeFromLeft (dw).reduced (8, 10));
        delFbKnob.setBounds   (d2.removeFromLeft (dw).reduced (8, 10));
        delMixKnob.setBounds  (d2.reduced (8, 10));

        auto c2 = subCardRects[2].reduced (14, 10); c2.removeFromTop (34);
        subBoostKnob.setBounds   (c2.removeFromTop (165).reduced (44, 10));
        masterGainKnob.setBounds (c2.removeFromTop (165).reduced (44, 10));
    }

    if (grimoireOverlay != nullptr)
        grimoireOverlay->setBounds (getLocalBounds());
    if (helpOverlay != nullptr)
        helpOverlay->setBounds (getLocalBounds());
}

//==============================================================================
// NoctilithAudioProcessorEditor (Vector-Scaled Container)
//==============================================================================
NoctilithAudioProcessorEditor::NoctilithAudioProcessorEditor (NoctilithAudioProcessor& p)
    : AudioProcessorEditor (&p),
      contentView (p, [this] (float scale)
      {
          const int w = juce::roundToInt (static_cast<float> (NoctilithMainContentView::kBaseWidth)  * scale);
          const int h = juce::roundToInt (static_cast<float> (NoctilithMainContentView::kBaseHeight) * scale);
          setSize (w, h);
      })
{
    const int lastWidth = p.apvts.state.getProperty ("uiWidth", NoctilithMainContentView::kBaseWidth); // read first: resizing below stores the size
    setLookAndFeel (&lookAndFeel);
    addAndMakeVisible (contentView);

    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio (static_cast<double> (NoctilithMainContentView::kBaseWidth)
                                         / static_cast<double> (NoctilithMainContentView::kBaseHeight));
    setResizeLimits (952, 654, 2720, 1868);

    setSize (lastWidth, juce::roundToInt (static_cast<double> (lastWidth) * NoctilithMainContentView::kBaseHeight / NoctilithMainContentView::kBaseWidth));
    sendLookAndFeelChange(); // value boxes pick up the suite colours
    startTimerHz (30);
}

NoctilithAudioProcessorEditor::~NoctilithAudioProcessorEditor()
{
    static_cast<NoctilithAudioProcessor&> (processor).apvts.state.setProperty ("uiWidth", getWidth(), nullptr); // loading a preset may have replaced it
    stopTimer();
    setLookAndFeel (nullptr);
}

void NoctilithAudioProcessorEditor::timerCallback()
{
    contentView.tickUI();
}

void NoctilithAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (LNF::kObsidianBg);
}

void NoctilithAudioProcessorEditor::resized()
{
    if (getWidth() > 100)
        static_cast<NoctilithAudioProcessor&> (processor).apvts.state.setProperty ("uiWidth", getWidth(), nullptr);

    const float sx = static_cast<float> (getWidth())  / static_cast<float> (NoctilithMainContentView::kBaseWidth);
    const float sy = static_cast<float> (getHeight()) / static_cast<float> (NoctilithMainContentView::kBaseHeight);
    const float s  = juce::jmin (sx, sy);

    lookAndFeel.setUiScale (s);
    contentView.setBounds (0, 0, NoctilithMainContentView::kBaseWidth, NoctilithMainContentView::kBaseHeight);
    contentView.setTransform (juce::AffineTransform::scale (s));
    contentView.updateZoomBox (s);
}
