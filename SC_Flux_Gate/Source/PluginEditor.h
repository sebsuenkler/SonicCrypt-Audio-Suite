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

#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "../../Shared/SonicCryptSuiteUI.h"

// --- ADVANCED VELOCITY VISUALIZER ---
class FluxVisualizer : public juce::Component {
public:
    std::vector<float> pattern;
    int currentStep = -1;

    // Callback liefert jetzt Index UND Level (0.0 - 1.0)
    std::function<void(int, float)> onStepLevelChanged;

    bool hitTest(int x, int y) override { return true; }

    // Hilfsfunktion: Mausposition in Step & Level umrechnen
    void handleMouseInput(const juce::MouseEvent& e) {
        int steps = (int)pattern.size();
        if (steps <= 0) return;

        auto bounds = getLocalBounds().toFloat();

        // 1. Welcher Step? (X-Achse)
        float widthPerStep = bounds.getWidth() / (float)steps;
        int stepIndex = (int)(e.position.x / widthPerStep);

        // 2. Welcher Level? (Y-Achse)
        // Y=0 ist oben (Level 1.0), Y=Height ist unten (Level 0.0)
        float level = 1.0f - (e.position.y / bounds.getHeight());

        // Clamp values
        if (stepIndex < 0) stepIndex = 0;
        if (stepIndex >= steps) stepIndex = steps - 1;
        level = juce::jlimit(0.0f, 1.0f, level);

        // Snap to Zero/Full
        if (level < 0.05f) level = 0.0f;
        if (level > 0.95f) level = 1.0f;

        if (onStepLevelChanged) onStepLevelChanged(stepIndex, level);
    }

    void mouseDown(const juce::MouseEvent& e) override {
        handleMouseInput(e);
    }

    void mouseDrag(const juce::MouseEvent& e) override {
        handleMouseInput(e);
    }

    void paint(juce::Graphics& g) override {
        // Hintergrund
        g.setColour(juce::Colour(0xff0b0709));
        g.fillRoundedRectangle(getLocalBounds().toFloat(), 4.0f);

        int steps = (int)pattern.size();
        if (steps <= 0) {
            g.setColour(juce::Colours::white);
            g.drawText("NO DATA", getLocalBounds(), juce::Justification::centred);
            return;
        }

        auto bounds = getLocalBounds().toFloat();
        float stepWidth = bounds.getWidth() / (float)steps;
        float totalHeight = bounds.getHeight();

        for (int i = 0; i < steps; ++i) {
            float val = pattern[i]; // 0.0 bis 1.0
            bool isCurrent = (i == currentStep);

            // X Position
            float x = i * stepWidth;
            float gap = 2.0f;

            // Höhe des Balkens
            float barHeight = totalHeight * val;

            // Rechteck von UNTEN nach OBEN
            juce::Rectangle<float> barRect(x + gap / 2,
                totalHeight - barHeight,
                stepWidth - gap,
                barHeight);

            // Farbe basierend auf Höhe
            if (val > 0.01f) {
                juce::Colour baseCol = SonicCrypt::Palette::crimsonGlow;
                if (isCurrent) baseCol = juce::Colours::white;

                g.setGradientFill(juce::ColourGradient(baseCol, 0.0f, barRect.getY(), isCurrent ? SonicCrypt::Palette::dim : SonicCrypt::Palette::crimson.darker(1.1f), 0.0f, totalHeight, false));
                g.fillRoundedRectangle(barRect, 2.0f);
            }
            else {
                // Leerer Step (Ghost)
                g.setColour(juce::Colour(0xff241920));
                if (isCurrent) g.setColour(juce::Colours::grey.withAlpha(0.5f));

                juce::Rectangle<float> ghostRect(x + gap / 2, totalHeight - (totalHeight * 0.1f), stepWidth - gap, totalHeight * 0.1f);
                g.fillRoundedRectangle(ghostRect, 2.0f);
            }

            // Playhead Cursor Rahmen
            if (isCurrent) {
                g.setColour(juce::Colours::white.withAlpha(0.6f));
                juce::Rectangle<float> slotRect(x + gap / 2, 0, stepWidth - gap, totalHeight);
                g.drawRoundedRectangle(slotRect, 2.0f, 1.0f);
            }
        }
    }
};

// --- PRESET LIST ---
class PresetListComponent : public juce::ListBoxModel {
public:
    PresetListComponent(juce::ListBox& lb, std::function<void(juce::File)> onSelect) : listBox(lb), onSelection(onSelect) {}
    int getNumRows() override { return presets.size(); }
    void paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override {
        if (rowIsSelected) { g.setColour(SonicCrypt::Palette::crimson.withAlpha(0.55f)); g.fillRoundedRectangle(juce::Rectangle<float>(2.0f, 1.0f, (float)width - 4.0f, (float)height - 2.0f), 3.0f); }
        if (!juce::isPositiveAndBelow(rowNumber, presets.size())) return;
        g.setColour(rowIsSelected ? juce::Colours::white : SonicCrypt::Palette::text.withAlpha(0.85f)); g.setFont(SonicCrypt::plainFont(13.0f));
        g.drawText(presets[rowNumber].getFileNameWithoutExtension(), 10, 0, width - 16, height, juce::Justification::centredLeft);
    }
    void listBoxItemClicked(int row, const juce::MouseEvent&) override { if (onSelection && juce::isPositiveAndBelow(row, presets.size())) onSelection(presets[row]); }
    void refresh(const juce::File& folder) { presets.clear(); if (folder.isDirectory()) for (auto entry : juce::RangedDirectoryIterator(folder, false, "*.scp")) presets.add(entry.getFile()); listBox.updateContent(); }
private: juce::ListBox& listBox; juce::Array<juce::File> presets; std::function<void(juce::File)> onSelection;
};

// --- HEADER ---
class FluxGateContentView : public juce::Component, public juce::Button::Listener, public juce::Timer
{
public:
    FluxGateContentView(SonicCryptFluxGateAudioProcessor&);
    ~FluxGateContentView() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void buttonClicked(juce::Button*) override;
    void timerCallback() override;

private:
    SonicCryptFluxGateAudioProcessor& audioProcessor;
    SonicCrypt::SuiteLookAndFeel lnf;
    SonicCrypt::BrandHeader brand { "FLUX GATE", "EUCLIDEAN RHYTHM GATE",
                                    "Slices pads, drones and vocals into mathematically balanced Euclidean rhythms." };
    juce::Rectangle<int> presetCard, patternCard, geometryCard, grooveCard, outputCard;

    juce::ListBox presetListBox; std::unique_ptr<PresetListComponent> presetListModel;
    juce::TextButton savePresetButton{ "SAVE" }, refreshButton{ "REFRESH" };
    juce::TextButton guideBtn{ "GUIDE" };
    std::unique_ptr<juce::Component> tutorialOverlay;
    void openTutorial();
    void closeTutorial();

    FluxVisualizer visualizer;
    juce::TextButton fluxButton{ "FLUX" };

    // 9 Regler für 3x3 Grid
    juce::Slider stepsS, pulsesS, rotS;
    juce::Slider swingS, glitchS, rateS;
    juce::Slider smoothS, mixS, widthS;

    juce::Label stepsL, pulsesL, rotL;
    juce::Label swingL, glitchL, rateL;
    juce::Label smoothL, mixL, widthL;

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAtt> stepsAtt, pulsesAtt, rotAtt;
    std::unique_ptr<SliderAtt> swingAtt, glitchAtt, rateAtt;
    std::unique_ptr<SliderAtt> smoothAtt, mixAtt, widthAtt;

    std::shared_ptr<juce::FileChooser> fileChooser;
    void setupKnob(juce::Slider& s, juce::Label& l, std::unique_ptr<SliderAtt>& att, juce::String paramId, juce::String name, juce::Colour accent);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FluxGateContentView)
};

// Freely scalable plugin window around the content view.
class SonicCryptFluxGateAudioProcessorEditor : public SonicCrypt::ScaledEditor<FluxGateContentView, 1060, 680>
{
public:
    explicit SonicCryptFluxGateAudioProcessorEditor (SonicCryptFluxGateAudioProcessor& p)
        : ScaledEditor (p, p.lastUIWidth, [&p] (int w, int h) { p.lastUIWidth = w; p.lastUIHeight = h; }) {}
};
