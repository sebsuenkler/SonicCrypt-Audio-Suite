#pragma once
#include <JuceHeader.h>

namespace SonicCrypt
{
// Crisp resolution-independent vector SonicCrypt wordmark + concentric soundwave emblem
inline void drawLogo (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour accent = juce::Colour (0xffc8d4e3))
{
    if (area.getWidth() < 40.0f || area.getHeight() < 10.0f)
        return;

    const float h  = area.getHeight();
    const float cy = area.getCentreY();
    float x = area.getX();

    // 1. Signature SonicCrypt Concentric Wave Arcs (left emblem)
    const float emblemR = h * 0.44f;
    const float cx = x + emblemR + 1.5f;
    for (int i = 0; i < 3; ++i)
    {
        const float rad = emblemR * (1.0f - static_cast<float> (i) * 0.28f);
        juce::Path arc;
        arc.addCentredArc (cx, cy, rad, rad, 0.0f,
                           juce::MathConstants<float>::pi * 0.22f,
                           juce::MathConstants<float>::pi * 1.78f, true);
        g.setColour (i == 0 ? accent.withAlpha (0.95f) : juce::Colours::white.withAlpha (0.80f - static_cast<float> (i) * 0.15f));
        g.strokePath (arc, juce::PathStrokeType (juce::jmax (1.1f, h * 0.075f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    x = cx + emblemR * 0.55f + 4.0f;

    // 2. Crisp Vector Bold Wordmark "SONICCRYPT"
    const float fontH = juce::jlimit (10.5f, 22.0f, h * 0.68f);
    juce::Font font (juce::FontOptions (fontH, juce::Font::bold));
    font.setExtraKerningFactor (0.08f);
    g.setFont (font);

    const float measuredW = juce::GlyphArrangement::getStringWidth (font, "SONICCRYPT") + 4.0f;
    const float maxAvailW = juce::jmax (20.0f, area.getRight() - x - h * 0.72f);
    const float textW     = juce::jmin (maxAvailW, measuredW);
    g.setColour (juce::Colour (0xfff4f7fb));
    g.drawText ("SONICCRYPT", juce::Rectangle<float> (x, area.getY(), textW, h), juce::Justification::centredLeft, false);

    // 3. Signature Mini Waveform Bars (right accent)
    const float barsX = x + textW + 2.0f;
    static constexpr float kBarH[5] = { 0.26f, 0.58f, 0.92f, 0.52f, 0.24f };
    const float bw = juce::jmax (1.2f, h * 0.075f);
    const float gap = bw * 1.85f;
    g.setColour (accent.withAlpha (0.85f));
    for (int i = 0; i < 5; ++i)
    {
        const float bx = barsX + static_cast<float> (i) * gap;
        if (bx + bw > area.getRight()) break;
        const float bh = h * 0.76f * kBarH[i];
        g.fillRoundedRectangle (bx, cy - bh * 0.5f, bw, bh, bw * 0.5f);
    }
}
} // namespace SonicCrypt
