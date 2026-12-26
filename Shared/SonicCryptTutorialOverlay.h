#pragma once
#include <JuceHeader.h>
#include "../Assets/SonicCryptLogo.h"
#include <functional>
#include <vector>

namespace SonicCrypt
{

struct TutorialStep
{
    juce::String tabTitle;
    juce::String heading;
    juce::String subtitle;
    juce::String diagram;        // Optional pure-ASCII signal flow / visual cheat box
    std::vector<std::pair<juce::String, juce::String>> cards; // { Title, Body }
};

/**
 * Interactive multi-step English In-Plugin Tutorial Overlay shared across
 * SonicCrypt Audio Suite plugins (pure ASCII, zero mojibake, HiDPI vector UI).
 */
class TutorialOverlay : public juce::Component
{
public:
    TutorialOverlay (juce::String pluginNameIn,
                     juce::Colour accentIn,
                     std::vector<TutorialStep> stepsIn,
                     std::function<void()> onCloseIn)
        : pluginName (std::move (pluginNameIn)),
          accent (accentIn),
          steps (std::move (stepsIn)),
          onClose (std::move (onCloseIn))
    {
        setWantsKeyboardFocus (true);

        for (size_t i = 0; i < steps.size(); ++i)
        {
            auto btn = std::make_unique<juce::TextButton> (steps[i].tabTitle);
            const int idx = static_cast<int> (i);
            btn->onClick = [this, idx] { setStep (idx); };
            addAndMakeVisible (*btn);
            tabBtns.push_back (std::move (btn));
        }

        prevBtn.onClick = [this] { setStep (juce::jmax (0, currentStep - 1)); };
        nextBtn.onClick = [this]
        {
            if (currentStep + 1 < static_cast<int> (steps.size()))
                setStep (currentStep + 1);
            else if (onClose)
                onClose();
        };
        closeBtn.onClick = [this] { if (onClose) onClose(); };

        addAndMakeVisible (prevBtn);
        addAndMakeVisible (nextBtn);
        addAndMakeVisible (closeBtn);

        setStep (0);
    }

    void setStep (int idx)
    {
        if (steps.empty()) return;
        currentStep = juce::jlimit (0, static_cast<int> (steps.size()) - 1, idx);

        for (size_t i = 0; i < tabBtns.size(); ++i)
        {
            const bool active = (static_cast<int> (i) == currentStep);
            tabBtns[i]->setColour (juce::TextButton::buttonColourId,
                                   active ? accent.darker (0.2f) : juce::Colour (0xff1a1216));
            tabBtns[i]->setColour (juce::TextButton::textColourOffId,
                                   active ? juce::Colours::white : juce::Colour (0xffa898a0));
        }

        prevBtn.setEnabled (currentStep > 0);
        nextBtn.setButtonText (currentStep + 1 < static_cast<int> (steps.size()) ? "NEXT STEP >" : "GOT IT - CLOSE");
        nextBtn.setColour (juce::TextButton::buttonColourId, accent.darker (0.15f));
        closeBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff24181e));
        repaint();
    }

    bool keyPressed (const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress::escapeKey)
        {
            if (onClose) onClose();
            return true;
        }
        if (key == juce::KeyPress::rightKey) { setStep (currentStep + 1); return true; }
        if (key == juce::KeyPress::leftKey)  { setStep (currentStep - 1); return true; }
        return false;
    }

    void resized() override
    {
        auto card = getLocalBounds().reduced (28, 22);
        auto top  = card.removeFromTop (44);
        closeBtn.setBounds (top.removeFromRight (92).reduced (4, 8));

        card.removeFromTop (8);
        auto tabsRow = card.removeFromTop (30).reduced (14, 0);
        if (! tabBtns.empty())
        {
            const int gap = 6;
            const int tw = (tabsRow.getWidth() - gap * (static_cast<int> (tabBtns.size()) - 1)) / static_cast<int> (tabBtns.size());
            for (size_t i = 0; i < tabBtns.size(); ++i)
                tabBtns[i]->setBounds (tabsRow.getX() + static_cast<int> (i) * (tw + gap), tabsRow.getY(), tw, tabsRow.getHeight());
        }

        auto footer = card.removeFromBottom (44).reduced (14, 7);
        prevBtn.setBounds (footer.removeFromLeft (118));
        nextBtn.setBounds (footer.removeFromRight (140));
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colours::black.withAlpha (0.84f));

        auto card = getLocalBounds().reduced (28, 22).toFloat();
        g.setColour (juce::Colour (0xff100b0e));
        g.fillRoundedRectangle (card, 8.0f);
        g.setColour (accent);
        g.drawRoundedRectangle (card, 8.0f, 1.6f);

        // Top Header Band
        auto hdr = card.removeFromTop (44.0f);
        g.setColour (juce::Colour (0xff181015));
        g.fillRoundedRectangle (hdr.reduced (1.0f), 7.0f);
        g.setColour (accent.withAlpha (0.45f));
        g.drawHorizontalLine (static_cast<int> (hdr.getBottom()), card.getX() + 1.0f, card.getRight() - 1.0f);

        SonicCrypt::drawLogo (g, juce::Rectangle<float> (hdr.getX() + 14.0f, hdr.getY() + 5.0f, 164.0f, 34.0f));
        g.setFont (juce::FontOptions (14.5f, juce::Font::bold));
        g.setColour (juce::Colour (0xfff4eff2));
        g.drawText (pluginName + "  |  INTERACTIVE GUIDE & TUTORIAL",
                    static_cast<int> (hdr.getX() + 190.0f), static_cast<int> (hdr.getY()),
                    static_cast<int> (hdr.getWidth() - 300.0f), static_cast<int> (hdr.getHeight()),
                    juce::Justification::centredLeft);

        if (steps.empty()) return;
        const auto& st = steps[static_cast<size_t> (currentStep)];

        auto body = getLocalBounds().reduced (28, 22);
        body.removeFromTop (88);
        body.removeFromBottom (48);
        body = body.reduced (18, 6);

        // Step Heading & Subtitle
        g.setFont (juce::FontOptions (17.0f, juce::Font::bold));
        g.setColour (accent.brighter (0.15f));
        g.drawText (st.heading, body.removeFromTop (24), juce::Justification::centredLeft);

        g.setFont (juce::FontOptions (12.2f, juce::Font::plain));
        g.setColour (juce::Colour (0xffbfb0b7));
        g.drawFittedText (st.subtitle, body.removeFromTop (32), juce::Justification::centredLeft, 2, 1.0f);
        body.removeFromTop (6);

        // Optional ASCII Signal Flow / Cheat Box
        if (st.diagram.isNotEmpty())
        {
            auto diagBox = body.removeFromTop (52).toFloat();
            g.setColour (juce::Colour (0xff0a0709));
            g.fillRoundedRectangle (diagBox, 5.0f);
            g.setColour (accent.withAlpha (0.50f));
            g.drawRoundedRectangle (diagBox, 5.0f, 1.0f);

            g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.6f, juce::Font::bold));
            g.setColour (juce::Colour (0xff7ee8ff));
            g.drawFittedText (st.diagram, diagBox.toNearestInt().reduced (10, 4), juce::Justification::centred, 3);
            body.removeFromTop (10);
        }

        // Info Cards Grid (2 columns)
        const int nCards = static_cast<int> (st.cards.size());
        if (nCards > 0)
        {
            const int cols = (nCards >= 2) ? 2 : 1;
            const int rows = (nCards + cols - 1) / cols;
            const int gapX = 12, gapY = 10;
            const int cw = (body.getWidth() - gapX * (cols - 1)) / cols;
            const int ch = (body.getHeight() - gapY * (rows - 1)) / rows;

            for (int i = 0; i < nCards; ++i)
            {
                const int c = i % cols;
                const int r = i / cols;
                auto box = juce::Rectangle<int> (body.getX() + c * (cw + gapX),
                                                 body.getY() + r * (ch + gapY),
                                                 cw, ch);
                auto f = box.toFloat();
                g.setColour (juce::Colour (0xff171014));
                g.fillRoundedRectangle (f, 6.0f);
                g.setColour (juce::Colour (0xff312028));
                g.drawRoundedRectangle (f, 6.0f, 1.0f);
                g.setColour (accent.withAlpha (0.8f));
                g.fillRoundedRectangle (f.getX() + 1.0f, f.getY() + 1.0f, 3.5f, f.getHeight() - 2.0f, 1.5f);

                auto inner = box.reduced (14, 10);
                g.setFont (juce::FontOptions (12.8f, juce::Font::bold));
                g.setColour (juce::Colour (0xfff6f1f4));
                g.drawText (st.cards[static_cast<size_t> (i)].first, inner.removeFromTop (20), juce::Justification::centredLeft);

                inner.removeFromTop (4);
                g.setFont (juce::FontOptions (11.6f, juce::Font::plain));
                g.setColour (juce::Colour (0xffc9bbc2));
                g.drawFittedText (st.cards[static_cast<size_t> (i)].second, inner, juce::Justification::topLeft, 8, 1.0f);
            }
        }

        // Footer Page Counter
        auto footerBar = getLocalBounds().reduced (28, 22).removeFromBottom (44);
        g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
        g.setColour (juce::Colour (0xff9b8a91));
        g.drawText ("STEP " + juce::String (currentStep + 1) + " OF " + juce::String (static_cast<int> (steps.size()))
                    + "   |   USE LEFT/RIGHT ARROWS OR ESC TO CLOSE",
                    footerBar, juce::Justification::centred);
    }

private:
    juce::String pluginName;
    juce::Colour accent;
    std::vector<TutorialStep> steps;
    std::function<void()> onClose;
    int currentStep = 0;

    std::vector<std::unique_ptr<juce::TextButton>> tabBtns;
    juce::TextButton prevBtn  { "< PREV" };
    juce::TextButton nextBtn  { "NEXT STEP >" };
    juce::TextButton closeBtn { "CLOSE [ESC]" };
};

} // namespace SonicCrypt
