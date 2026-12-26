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

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "../../Shared/SonicCryptSuiteUI.h"

class LoadingOverlay : public juce::Component {
public: LoadingOverlay() {} void paint(juce::Graphics& g) override { g.fillAll(juce::Colours::black.withAlpha(0.85f)); g.setColour(SonicCrypt::Palette::crimsonGlow); g.setFont(juce::FontOptions(40.0f).withStyle("Bold")); float alpha = 0.5f + 0.5f * std::sin(juce::Time::getMillisecondCounter() / 150.0); g.setColour(SonicCrypt::Palette::crimsonGlow.withAlpha(alpha)); g.drawText("GENERATING CHAOS...", getLocalBounds(), juce::Justification::centred); }
};

class PresetListComponent : public juce::ListBoxModel {
public: PresetListComponent(juce::ListBox& lb, std::function<void(juce::File)> onSelect) : listBox(lb), onSelection(onSelect) {} int getNumRows() override { return presets.size(); } void paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override { if (rowIsSelected) { g.setColour(SonicCrypt::Palette::crimson.withAlpha(0.55f)); g.fillRoundedRectangle(juce::Rectangle<float>(2.0f, 1.0f, (float)width - 4.0f, (float)height - 2.0f), 3.0f); }
        if (!juce::isPositiveAndBelow(rowNumber, presets.size())) return;
        g.setColour(rowIsSelected ? juce::Colours::white : SonicCrypt::Palette::text.withAlpha(0.85f)); g.setFont(SonicCrypt::plainFont(13.0f));
        g.drawText(presets[rowNumber].getFileNameWithoutExtension(), 10, 0, width - 16, height, juce::Justification::centredLeft); } void listBoxItemClicked(int row, const juce::MouseEvent&) override { if (onSelection && juce::isPositiveAndBelow(row, presets.size())) onSelection(presets[row]); } void refresh(const juce::File& folder) { presets.clear(); if (folder.isDirectory()) for (auto entry : juce::RangedDirectoryIterator(folder, false, "*.scp")) presets.add(entry.getFile()); listBox.updateContent(); }
private: juce::ListBox& listBox; juce::Array<juce::File> presets; std::function<void(juce::File)> onSelection;
};

// --- CHAOS ORB BUTTON ---
class ChaosPulseButton : public juce::Component {
public:
    std::function<void()> onClick;

    void setLevel(float level) {
        currentLevel = currentLevel * 0.8f + level * 0.2f; // Smooth
        repaint();
    }

    void mouseDown(const juce::MouseEvent&) override { isDown = true; repaint(); }
    void mouseUp(const juce::MouseEvent&) override { isDown = false; if (onClick) onClick(); repaint(); }

    void paint(juce::Graphics& g) override {
        const auto bounds = getLocalBounds().toFloat();
        const auto centre = bounds.getCentre();
        const float full = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const float base = full * (isDown ? 0.66f : 0.72f);
        const auto glow = SonicCrypt::Palette::crimsonGlow;

        // open rings, like in the SonicCrypt logo
        for (int i = 0; i < 4; ++i) {
            const float r = full * (0.80f + 0.055f * (float)i) + currentLevel * 6.0f;
            juce::Path ring; ring.addCentredArc(centre.x, centre.y, juce::jmin(r, full - 2.0f), juce::jmin(r, full - 2.0f), 0.0f, juce::MathConstants<float>::pi * (0.25f + 0.07f * (float)i), juce::MathConstants<float>::pi * (1.75f - 0.05f * (float)i), true);
            g.setColour(glow.withAlpha((isOver ? 0.55f : 0.38f) - 0.08f * (float)i));
            g.strokePath(ring, juce::PathStrokeType(i == 1 ? 4.0f : 1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        juce::Path orb;
        if (currentLevel > 0.01f) {
            const int points = 60; const float turn = (float)juce::Time::getMillisecondCounter() / 1000.0f;
            for (int i = 0; i < points; ++i) {
                const float angle = juce::MathConstants<float>::twoPi * (float)i / (float)points + turn;
                const float r = juce::jmin(full - 2.0f, base + currentLevel * 20.0f * (rng.nextFloat() * 2.0f - 1.0f));
                const auto p = centre.getPointOnCircumference(r, angle);
                if (i == 0) orb.startNewSubPath(p); else orb.lineTo(p);
            }
            orb.closeSubPath();
        }
        else orb.addEllipse(centre.x - base, centre.y - base, base * 2.0f, base * 2.0f);

        g.setGradientFill(juce::ColourGradient(glow.brighter(0.15f), centre.x, centre.y - base * 0.7f, juce::Colour(0xff6d0a18), centre.x, centre.y + base, false));
        g.fillPath(orb);
        g.setColour(juce::Colours::white.withAlpha(currentLevel > 0.01f ? 0.8f : (isOver ? 0.45f : 0.2f)));
        g.strokePath(orb, juce::PathStrokeType(1.6f));

        g.setColour(juce::Colours::white);
        auto f = SonicCrypt::boldFont(21.0f); f.setExtraKerningFactor(0.08f); g.setFont(f);
        g.drawText("GENERATE", bounds.withTrimmedBottom(bounds.getHeight() * 0.5f - 1.0f), juce::Justification::centredBottom);
        g.drawText("CHAOS", bounds.withTrimmedTop(bounds.getHeight() * 0.5f + 1.0f), juce::Justification::centredTop);
    }
    void mouseEnter(const juce::MouseEvent&) override { isOver = true; repaint(); }
    void mouseExit(const juce::MouseEvent&) override { isOver = false; repaint(); }

private:
    float currentLevel = 0.0f;
    bool isDown = false, isOver = false;
    juce::Random rng;
};

class ChaosContentView : public juce::Component, public juce::Button::Listener, public juce::Timer {
public:
    ChaosContentView(SonicCryptChaosAudioProcessor&);
    ~ChaosContentView() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void buttonClicked(juce::Button*) override;
    void timerCallback() override;

private:
    SonicCryptChaosAudioProcessor& audioProcessor;
    SonicCrypt::SuiteLookAndFeel lnf;
    SonicCrypt::BrandHeader brand { "CHAOS ENGINE", "INDUSTRIAL NOISE SYNTH",
                                    "Turns any folder of samples into industrial drones, rhythms and harsh one shots." };
    juce::Rectangle<int> presetCard, modeCard, orbCard, lfoCard, fxCard;

    LoadingOverlay overlay;

    juce::ListBox presetListBox; std::unique_ptr<PresetListComponent> presetListModel;
    juce::TextButton savePresetButton{ "SAVE NEW" }, refreshButton{ "REFRESH" };

    juce::TextButton guideBtn{ "GUIDE" };
    std::unique_ptr<juce::Component> tutorialOverlay;
    void openTutorial();
    void closeTutorial();

    // ORB BUTTON REPLACES TEXT BUTTON
    ChaosPulseButton chaosButton;
    juce::TextButton loadFolderButton{ "LOAD FOLDER" };
    juce::Label folderPathLabel;

    juce::ComboBox modeSelector; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAttachment;
    juce::Label typeLabel;

    juce::ComboBox rhythmRateSelector; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> rhythmRateAttachment;
    juce::Label rhythmRateLabel;

    juce::ToggleButton lfoActiveButton{ "ACTIVE" }; std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> lfoActiveAttachment;
    juce::ComboBox lfoRateSelector; std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> lfoRateAttachment; juce::Label lfoRateLabel;
    juce::Slider lfoDepthSlider; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lfoDepthAttachment; juce::Label lfoDepthLabel;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    juce::Slider driveSlider, filterSlider, resSlider, reverbSlider, delaySlider; juce::Label driveLabel, filterLabel, resLabel, reverbLabel, delayLabel;
    std::unique_ptr<SliderAttachment> driveAttachment, filterAttachment, resAttachment, reverbAttachment, delayAttachment;
    std::shared_ptr<juce::FileChooser> fileChooser;
    void setupSlider(juce::Slider&, juce::Label&, std::unique_ptr<SliderAttachment>&, juce::String, juce::String, juce::Colour);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChaosContentView)
};

// Freely scalable plugin window around the content view.
class SonicCryptChaosAudioProcessorEditor : public SonicCrypt::ScaledEditor<ChaosContentView, 1060, 660>
{
public:
    explicit SonicCryptChaosAudioProcessorEditor (SonicCryptChaosAudioProcessor& p)
        : ScaledEditor (p, p.lastUIWidth, [&p] (int w, int h) { p.lastUIWidth = w; p.lastUIHeight = h; }) {}
};
