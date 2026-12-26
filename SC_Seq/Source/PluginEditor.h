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

#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "../../Shared/SonicCryptSuiteUI.h"

// --- HELPER CLASSES ---

class TinyButton : public juce::Button {
public:
    enum Type { Mute, Solo };
    Type type;
    TinyButton(Type t) : juce::Button(t == Mute ? "M" : "S"), type(t) { setClickingTogglesState(true); }
    void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override {
        auto b = getLocalBounds().toFloat().reduced(2);
        bool on = getToggleState();
        g.setColour(juce::Colour(0xff1c1318));
        if (on) g.setColour(type == Mute ? SonicCrypt::Palette::crimson : SonicCrypt::Palette::amber);
        g.fillRoundedRectangle(b, 3.0f);
        g.setColour(on ? juce::Colours::white : SonicCrypt::Palette::dim);
        g.setFont(juce::FontOptions(12.0f).withStyle("Bold"));
        g.drawText(type == Mute ? "M" : "S", b, juce::Justification::centred);
        if (isMouseOver) g.drawRoundedRectangle(b, 3.0f, 1.0f);
    }
};

class MidiDragButton : public juce::Button
{
public:
    std::function<void()> onDragStartCallback;
    MidiDragButton() : juce::Button("MidiDrag") {}
    void paintButton(juce::Graphics& g, bool isMouseOver, bool isButtonDown) override {
        g.setColour(SonicCrypt::Palette::cyan.withAlpha(isMouseOver ? 1.0f : 0.7f));
        g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2), 4.0f, 2.0f);
        g.setFont(juce::FontOptions(12.0f).withStyle("Bold"));
        g.drawText("DRAG MIDI", getLocalBounds(), juce::Justification::centred);
        if (isButtonDown) g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(2), 4.0f);
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        if (e.mouseWasDraggedSinceMouseDown() && onDragStartCallback) {
            if (dragStarted) return; // one export per drag
            dragStarted = true;
            onDragStartCallback();
        }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        dragStarted = false;
        juce::Button::mouseDown(e);
    }
private:
    bool dragStarted = false;
};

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
    void refresh(const juce::File& folder) { presets.clear(); if (folder.isDirectory()) for (auto entry : juce::RangedDirectoryIterator(folder, false, "*.xml")) presets.add(entry.getFile()); listBox.updateContent(); }
private: juce::ListBox& listBox; juce::Array<juce::File> presets; std::function<void(juce::File)> onSelection;
};

class LockButton : public juce::Button {
public: LockButton() : juce::Button("Lock") { setClickingTogglesState(true); }
      void paintButton(juce::Graphics& g, bool, bool) override {
          const auto b = getLocalBounds().toFloat().withSizeKeepingCentre(14.0f, 16.0f);
          const bool isLocked = getToggleState();
          g.setColour(isLocked ? SonicCrypt::Palette::amber : SonicCrypt::Palette::dim.withAlpha(0.55f));
          juce::Path shackle; const float lift = isLocked ? 0.0f : -2.0f, x = b.getX() + 3.0f, y = b.getY() + 2.5f + lift;
          shackle.startNewSubPath(x, b.getY() + 8.0f); shackle.lineTo(x, y + 3.0f);
          shackle.addArc(x, y, 8.0f, 7.0f, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi);
          if (isLocked) shackle.lineTo(x + 8.0f, b.getY() + 8.0f);
          g.strokePath(shackle, juce::PathStrokeType(1.8f));
          g.fillRoundedRectangle(b.getX(), b.getY() + 7.5f, 14.0f, 8.5f, 2.0f);
      }
};

// --- MAIN EDITOR ---
class SeqContentView : public juce::Component, public juce::Timer, public juce::DragAndDropContainer
{
public:
    SeqContentView(NewProjectAudioProcessor&);
    ~SeqContentView() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

private:
    NewProjectAudioProcessor& audioProcessor;
    SonicCrypt::SuiteLookAndFeel lnf;
    SonicCrypt::BrandHeader brand { "SC SEQ", "POLY-RHYTHMIC SEQUENCER",
                                    "Three independent layers of poly-rhythmic MIDI, ready to drag into your DAW." };
    juce::Rectangle<int> presetCard, layerCard, grooveCard, genCard, seqCard, seqRect;

    juce::ListBox presetListBox;
    std::unique_ptr<PresetListComponent> presetListModel;
    juce::TextButton savePresetButton{ "SAVE NEW" };
    juce::TextButton refreshButton{ "REFRESH" };

    juce::TextButton guideBtn{ "GUIDE" };
    std::unique_ptr<juce::Component> tutorialOverlay;
    void openTutorial();
    void closeTutorial();

    int currentLayerIndex = 0;
    bool stepDragActive = false;
    juce::TextButton layerBtnA{ "LAYER A" };
    juce::TextButton layerBtnB{ "LAYER B" };
    juce::TextButton layerBtnC{ "LAYER C" };

    // Mute Solo Buttons
    TinyButton muteBtn{ TinyButton::Mute };
    TinyButton soloBtn{ TinyButton::Solo };

    juce::ToggleButton layerActiveToggle{ "ACTIVE" };

    juce::TextButton genAllBtn{ "GEN ALL" };
    juce::TextButton genCurrBtn{ "GEN A" };
    juce::ToggleButton chaosToggle{ "CHAOS MODE" };

    MidiDragButton midiDragBtn;

    juce::ComboBox rateCombo; juce::Label rateLabel{ "rate", "RATE" }; LockButton rateLock;
    juce::ComboBox rootCombo; juce::Label rootLabel{ "root", "ROOT" }; LockButton rootLock;
    juce::Slider transSlider; juce::Label transLabel{ "trans", "TRANS" }; LockButton transLock;
    juce::ComboBox scaleCombo; juce::Label scaleLabel{ "scale", "SCALE" }; LockButton scaleLock;
    juce::Slider stepsSlider; juce::Label stepsLabel{ "steps", "STEPS" }; LockButton stepsLock;
    juce::ComboBox dirCombo; juce::Label dirLabel{ "dir", "MODE" }; LockButton dirLock;
    juce::Slider octSlider; juce::Label octLabel{ "oct", "OCTS" }; LockButton octLock;
    juce::Slider gateSlider; juce::Label gateLabel{ "gate", "GATE" }; LockButton gateLock;
    juce::Slider swingSlider; juce::Label swingLabel{ "swing", "SWING" }; LockButton swingLock;

    std::shared_ptr<juce::FileChooser> fileChooser;

    void randomizePattern(bool allLayers);
    void updateUIFromData();
    void selectLayer(int index);
    void openSavePresetDialog();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SeqContentView)
};

// Freely scalable plugin window around the content view.
class NewProjectAudioProcessorEditor : public SonicCrypt::ScaledEditor<SeqContentView, 1180, 720>
{
public:
    explicit NewProjectAudioProcessorEditor (NewProjectAudioProcessor& p)
        : ScaledEditor (p, p.lastUIWidth, [&p] (int w, int h) { p.lastUIWidth = w; p.lastUIHeight = h; }) {}
};
