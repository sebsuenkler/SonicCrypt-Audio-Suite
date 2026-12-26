#pragma once
#include <JuceHeader.h>
#include "../Assets/SonicCryptLogo.h"
#include <functional>
#include <memory>

/**
 * One look for the whole SonicCrypt Audio Suite: palette, brand block, about window,
 * look-and-feel, cards and the freely scalable editor window.
 */
namespace SonicCrypt
{
namespace Palette
{
    const juce::Colour obsidian    { 0xff070507 };
    const juce::Colour carbon      { 0xff110c0f };
    const juce::Colour field       { 0xff181115 };
    const juce::Colour border      { 0xff2b1c22 };
    const juce::Colour crimson     { 0xffc81428 };
    const juce::Colour crimsonGlow { 0xffff2e46 };
    const juce::Colour amber       { 0xffff8828 };
    const juce::Colour cyan        { 0xff3ad8ff };
    const juce::Colour violet      { 0xffb85cff };
    const juce::Colour text        { 0xfff2edf0 };
    const juce::Colour dim         { 0xff9b8a91 };
}

// Year of the build, so the notice never goes out of date.
inline juce::String copyrightNotice()
{
    return juce::String (juce::CharPointer_UTF8 ("\xc2\xa9 ")) + juce::String (__DATE__).getLastCharacters (4) + " SonicCrypt";
}

inline juce::Font boldFont (float height)  { return juce::Font (juce::FontOptions (height, juce::Font::bold)); }
inline juce::Font plainFont (float height) { return juce::Font (juce::FontOptions (height, juce::Font::plain)); }

// Panel with a coloured line on top, as used across the suite.
inline void drawCard (juce::Graphics& g, juce::Rectangle<int> box, const juce::String& title, juce::Colour accent)
{
    const auto f = box.toFloat();
    g.setColour (Palette::carbon);
    g.fillRoundedRectangle (f, 6.0f);
    g.setColour (Palette::border);
    g.drawRoundedRectangle (f, 6.0f, 1.0f);
    g.setColour (accent.withAlpha (0.85f));
    g.fillRoundedRectangle (f.getX() + 1.0f, f.getY() + 1.0f, f.getWidth() - 2.0f, 3.0f, 1.5f);
    g.setFont (boldFont (11.0f));
    g.setColour (accent);
    g.drawText (title, box.getX() + 10, box.getY() + 9, box.getWidth() - 20, 18, juce::Justification::centredLeft);
}

inline void drawHeaderBar (juce::Graphics& g, int width)
{
    const juce::Rectangle<float> bar (0.0f, 0.0f, static_cast<float> (width), 64.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff191016), 0.0f, 0.0f, Palette::obsidian, 0.0f, 64.0f, false));
    g.fillRect (bar);
    g.setColour (Palette::crimson.withAlpha (0.55f));
    g.fillRect (0.0f, 63.0f, static_cast<float> (width), 1.0f);
}

//==============================================================================
class SuiteLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SuiteLookAndFeel()
    {
        using namespace Palette;
        setColour (juce::ResizableWindow::backgroundColourId, obsidian);
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff160f13));
        setColour (juce::PopupMenu::highlightedBackgroundColourId, crimson);
        setColour (juce::PopupMenu::textColourId, text);
        setColour (juce::ComboBox::backgroundColourId, field);
        setColour (juce::ComboBox::outlineColourId, border);
        setColour (juce::ComboBox::textColourId, text);
        setColour (juce::ComboBox::arrowColourId, dim);
        setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1c1318));
        setColour (juce::TextButton::buttonOnColourId, crimson);
        setColour (juce::TextButton::textColourOffId, text);
        setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        setColour (juce::Slider::rotarySliderFillColourId, crimsonGlow);
        setColour (juce::Slider::textBoxTextColourId, text);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxHighlightColourId, crimson);
        setColour (juce::Label::textColourId, text);
        setColour (juce::TextEditor::backgroundColourId, field);
        setColour (juce::TextEditor::outlineColourId, border);
        setColour (juce::TextEditor::focusedOutlineColourId, crimson);
        setColour (juce::TextEditor::textColourId, text);
        setColour (juce::ListBox::backgroundColourId, juce::Colour (0xff0b0709));
        setColour (juce::ScrollBar::thumbColourId, juce::Colour (0xff4a323b));
    }

    juce::Font getTextButtonFont (juce::TextButton&, int height) override { return boldFont (juce::jlimit (9.5f, 15.0f, static_cast<float> (height) * 0.42f)); }
    juce::Font getComboBoxFont (juce::ComboBox&) override                 { return plainFont (13.0f); }
    juce::Font getPopupMenuFont() override                                { return plainFont (14.0f); }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos,
                           float startAngle, float endAngle, juce::Slider& slider) override
    {
        const float radius = static_cast<float> (juce::jmin (width, height)) * 0.42f;
        const float cx = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
        const float cy = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
        const float angle = startAngle + pos * (endAngle - startAngle);
        const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId).withMultipliedAlpha (slider.isEnabled() ? 1.0f : 0.35f);
        const auto stroke = [] (float w) { return juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); };

        juce::Path track;
        track.addCentredArc (cx, cy, radius, radius, 0.0f, startAngle, endAngle, true);
        g.setColour (juce::Colour (0xff261b20));
        g.strokePath (track, stroke (3.2f));

        juce::Path value;
        value.addCentredArc (cx, cy, radius, radius, 0.0f, startAngle, angle, true);
        g.setColour (accent.withMultipliedAlpha (0.28f));
        g.strokePath (value, stroke (6.0f));
        g.setColour (accent);
        g.strokePath (value, stroke (3.0f));

        const float body = radius * 0.74f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a2024), cx - body, cy - body,
                                                 juce::Colour (0xff0c080a), cx + body, cy + body, false));
        g.fillEllipse (cx - body, cy - body, body * 2.0f, body * 2.0f);
        g.setColour (juce::Colour (0xff3c2b33));
        g.drawEllipse (cx - body, cy - body, body * 2.0f, body * 2.0f, 1.0f);

        juce::Path pointer;
        pointer.addRoundedRectangle (-1.4f, -body * 0.85f, 2.8f, body * 0.52f, 1.2f);
        g.setColour (Palette::text);
        g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (cx, cy));
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& colour, bool over, bool down) override
    {
        const auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        auto base = colour.isTransparent() ? juce::Colour (0xff1c1318) : colour;
        if (! b.isEnabled()) base = base.withMultipliedAlpha (0.5f);
        else if (down)       base = base.brighter (0.22f);
        else if (over)       base = base.brighter (0.12f);
        g.setColour (base);
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (b.getToggleState() ? Palette::crimsonGlow : Palette::border.brighter (0.2f));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool) override
    {
        const auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const bool on = b.getToggleState();
        const auto accent = b.isColourSpecified (juce::ToggleButton::tickColourId) ? b.findColour (juce::ToggleButton::tickColourId)
                                                                                  : Palette::crimson;
        g.setColour (on ? accent.withAlpha (0.85f) : juce::Colour (0xff191116).brighter (over ? 0.1f : 0.0f));
        g.fillRoundedRectangle (r, 3.5f);
        g.setColour (on ? accent.brighter (0.3f) : Palette::border);
        g.drawRoundedRectangle (r, 3.5f, 1.0f);
        g.setColour (on ? (accent.getPerceivedBrightness() > 0.6f ? Palette::obsidian : juce::Colours::white) : Palette::dim);
        g.setFont (boldFont (10.5f));
        g.drawText (b.getButtonText(), r, juce::Justification::centred, false);
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box) override
    {
        const juce::Rectangle<float> r (0.5f, 0.5f, static_cast<float> (width) - 1.0f, static_cast<float> (height) - 1.0f);
        g.setColour (Palette::field);
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (Palette::border.brighter (0.15f));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
        const float ax = static_cast<float> (width) - 12.0f, ay = static_cast<float> (height) * 0.5f;
        juce::Path arrow;
        arrow.addTriangle (ax - 3.5f, ay - 2.0f, ax + 3.5f, ay - 2.0f, ax, ay + 3.0f);
        g.setColour (Palette::dim.withMultipliedAlpha (box.isEnabled() ? 1.0f : 0.4f));
        g.fillPath (arrow);
    }
};

//==============================================================================
// The same info window in every plugin.
class AboutWindow : public juce::Component
{
public:
    AboutWindow (juce::String nameIn, juce::String textIn, juce::Colour accentIn, std::function<void()> closeIn)
        : name (std::move (nameIn)), description (std::move (textIn)), accent (accentIn), close (std::move (closeIn))
    {
        setLookAndFeel (&lnf);
        setWantsKeyboardFocus (true);
        for (auto* l : { &license, &website, &madeWith })
        {
            l->setColour (juce::HyperlinkButton::textColourId, accent.brighter (0.2f));
            l->setFont (plainFont (13.0f), false, juce::Justification::centredLeft);
            addAndMakeVisible (*l);
        }
        closeBtn.onClick = [this] { if (close) close(); };
        addAndMakeVisible (closeBtn);
    }

    ~AboutWindow() override { setLookAndFeel (nullptr); }

    void resized() override
    {
        const auto c = card();
        website.setBounds  (c.getX() + 28,  c.getY() + 206, 110, 20);
        license.setBounds  (c.getX() + 148, c.getY() + 206, 160, 20);
        madeWith.setBounds (c.getX() + 318, c.getY() + 206, 120, 20);
        closeBtn.setBounds (c.getRight() - 106, c.getBottom() - 46, 84, 28);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colours::black.withAlpha (0.82f));
        const auto c = card();
        const auto f = c.toFloat();
        g.setColour (juce::Colour (0xff100b0e));
        g.fillRoundedRectangle (f, 8.0f);
        g.setColour (accent);
        g.drawRoundedRectangle (f, 8.0f, 1.6f);
        drawLogo (g, { f.getX() + 26.0f, f.getY() + 20.0f, 236.0f, 50.0f });

        auto t = c.reduced (28, 0).withTrimmedTop (84);
        g.setColour (Palette::text);
        g.setFont (boldFont (18.0f));
        g.drawText (name + "  " + JucePlugin_VersionString, t.removeFromTop (24), juce::Justification::centredLeft);
        t.removeFromTop (4);
        g.setColour (Palette::dim);
        g.setFont (plainFont (13.5f));
        g.drawFittedText (description, t.removeFromTop (38), juce::Justification::topLeft, 2);
        t.removeFromTop (8);
        g.setColour (Palette::text);
        g.drawText (juce::CharPointer_UTF8 ("Idea & Development: Sebastian S\xc3\xbcnkler"), t.removeFromTop (20), juce::Justification::centredLeft);
        g.drawText (copyrightNotice(), t.removeFromTop (20), juce::Justification::centredLeft);
        g.setColour (Palette::dim.withAlpha (0.7f));
        g.setFont (plainFont (10.5f));
        g.drawFittedText ("VST is a registered trademark of Steinberg Media Technologies GmbH.",
                          c.getX() + 28, c.getBottom() - 42, 380, 20, juce::Justification::centredLeft, 1);
    }

    void mouseUp (const juce::MouseEvent& e) override { if (! card().contains (e.getPosition()) && close) close(); }

    bool keyPressed (const juce::KeyPress& key) override
    {
        if (key != juce::KeyPress::escapeKey) return false;
        if (close) close();
        return true;
    }

private:
    juce::Rectangle<int> card() const { return getLocalBounds().withSizeKeepingCentre (540, 292); }

    SuiteLookAndFeel lnf;
    juce::String name, description;
    juce::Colour accent;
    std::function<void()> close;
    juce::SharedResourcePointer<LogoArtwork> art;
    juce::HyperlinkButton website  { "soniccrypt.org", juce::URL ("https://soniccrypt.org") };
    juce::HyperlinkButton license  { "GNU AGPL v3 License", juce::URL ("https://www.gnu.org/licenses/agpl-3.0.html.en") };
    juce::HyperlinkButton madeWith { "Made with JUCE", juce::URL ("https://juce.com") };
    juce::TextButton closeBtn { "CLOSE" };
};

//==============================================================================
// Logo + plugin name, top left in every plugin. A click opens the info window.
class BrandHeader : public juce::Component
{
public:
    BrandHeader (juce::String nameIn, juce::String subtitleIn, juce::String aboutIn, juce::Colour accentIn = Palette::crimsonGlow)
        : name (std::move (nameIn)), subtitle (std::move (subtitleIn)), aboutText (std::move (aboutIn)), accent (accentIn)
    {
        setComponentID ("brand");
        setTitle ("About " + name);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
        setBufferedToImage (true); // header areas are repainted for the meters all the time
    }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        const float h = r.getHeight();
        g.setColour (accent);
        g.fillRoundedRectangle (r.getX(), r.getY() + 2.0f, 3.5f, h - 4.0f, 1.75f);

        const float logoH = h * 0.60f;
        drawLogo (g, { r.getX() + 10.0f, r.getY(), r.getWidth() - 10.0f, logoH });

        const float nameH = juce::jlimit (11.0f, 15.0f, h * 0.30f);
        auto font = boldFont (nameH);
        font.setExtraKerningFactor (0.10f);
        auto row = r.withTrimmedTop (logoH).withTrimmedLeft (11.0f);
        g.setFont (font);
        g.setColour (Palette::text);
        g.drawText (name, row, juce::Justification::centredLeft, false);

        const auto small = plainFont (9.6f);
        row.removeFromLeft (juce::GlyphArrangement::getStringWidth (font, name) + 10.0f);
        if (subtitle.isNotEmpty() && juce::GlyphArrangement::getStringWidth (small, subtitle) <= row.getWidth())
        {
            g.setFont (small);
            g.setColour (Palette::dim);
            g.drawText (subtitle, row.translated (0.0f, 1.0f), juce::Justification::centredLeft, false);
        }
    }

    void mouseUp (const juce::MouseEvent& e) override { if (contains (e.getPosition())) showAbout(); }

    void showAbout()
    {
        auto* parent = getParentComponent();
        if (parent == nullptr || about != nullptr) return;
        juce::Component::SafePointer<BrandHeader> self (this);
        about = std::make_unique<AboutWindow> (name, aboutText, accent, [self]
        {
            juce::MessageManager::callAsync ([self] { if (self != nullptr) self->about.reset(); });
        });
        parent->addAndMakeVisible (*about);
        about->setBounds (parent->getLocalBounds());
        about->toFront (true);
    }

private:
    juce::String name, subtitle, aboutText;
    juce::Colour accent;
    juce::SharedResourcePointer<LogoArtwork> art;
    std::unique_ptr<AboutWindow> about;
};

//==============================================================================
// Editor window that scales its content as a whole: drag the corner, nothing is cut off, texts stay sharp.
template <class Content, int BaseW, int BaseH>
class ScaledEditor : public juce::AudioProcessorEditor
{
public:
    static constexpr float kMinScale = 0.65f, kMaxScale = 2.5f;

    template <class Processor>
    ScaledEditor (Processor& p, int lastWidth, std::function<void (int, int)> storeSizeIn)
        : juce::AudioProcessorEditor (&p), content (p), storeSize (std::move (storeSizeIn))
    {
        addAndMakeVisible (content);
        content.setBounds (0, 0, BaseW, BaseH);
        setResizable (true, true);
        getConstrainer()->setFixedAspectRatio (static_cast<double> (BaseW) / static_cast<double> (BaseH));
        setResizeLimits (juce::roundToInt (BaseW * kMinScale), juce::roundToInt (BaseH * kMinScale),
                         juce::roundToInt (BaseW * kMaxScale), juce::roundToInt (BaseH * kMaxScale));
        const float s = lastWidth > 100 ? juce::jlimit (kMinScale, kMaxScale, static_cast<float> (lastWidth) / static_cast<float> (BaseW)) : 1.0f;
        setSize (juce::roundToInt (BaseW * s), juce::roundToInt (BaseH * s));
        ready = true;
    }

    ~ScaledEditor() override
    {
        if (storeSize) storeSize (getWidth(), getHeight()); // loading a preset may have replaced the stored size
    }

    void paint (juce::Graphics& g) override { g.fillAll (Palette::obsidian); }

    void resized() override
    {
        const float s = juce::jmin (static_cast<float> (getWidth()) / static_cast<float> (BaseW),
                                    static_cast<float> (getHeight()) / static_cast<float> (BaseH));
        content.setTransform (juce::AffineTransform::scale (s));
        if (ready && storeSize && getWidth() > 100)
            storeSize (getWidth(), getHeight());
    }

private:
    Content content;
    std::function<void (int, int)> storeSize;
    bool ready = false;
};
} // namespace SonicCrypt
