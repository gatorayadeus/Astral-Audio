#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <cmath>
#include <memory>
#include <vector>

// Interfaz "galaxia + astrologia" compartida por todos los plugins.
namespace galaxy
{
//==============================================================================
struct Theme
{
    juce::Colour main, light, deep1, deep2;
    juce::String title, subtitle;
};

inline juce::Font makeFont (float size, int style = juce::Font::plain)
{
    return juce::Font (juce::FontOptions (size, style));
}

inline juce::Font symbolFont (float size)
{
    return juce::Font (juce::FontOptions ("Segoe UI Symbol", size, juce::Font::plain));
}

//==============================================================================
// Ayudas para crear parametros
inline std::unique_ptr<juce::AudioParameterFloat> makeFloat (const juce::String& id, const juce::String& name,
                                                            float lo, float hi, float def,
                                                            const juce::String& unit = {},
                                                            int decimals = 0, float skew = 1.0f)
{
    juce::NormalisableRange<float> range (lo, hi);
    range.skew = skew;

    auto attrs = juce::AudioParameterFloatAttributes()
                     .withStringFromValueFunction ([unit, decimals] (float v, int)
                                                   { return juce::String (v, decimals) + unit; });

    return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, range, def, attrs);
}

inline std::unique_ptr<juce::AudioParameterChoice> makeChoice (const juce::String& id, const juce::String& name,
                                                              const juce::StringArray& choices, int def)
{
    return std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, choices, def);
}

inline std::unique_ptr<juce::AudioParameterInt> makeInt (const juce::String& id, const juce::String& name,
                                                        int lo, int hi, int def)
{
    return std::make_unique<juce::AudioParameterInt> (juce::ParameterID { id, 1 }, name, lo, hi, def);
}

inline std::unique_ptr<juce::AudioParameterBool> makeBool (const juce::String& id, const juce::String& name, bool def)
{
    return std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def);
}

//==============================================================================
// Dibujo
inline void drawSparkle (juce::Graphics& g, juce::Point<float> c, float r, juce::Colour col)
{
    juce::Path p;
    p.startNewSubPath (c.x, c.y - r);
    p.quadraticTo (c.x, c.y, c.x + r, c.y);
    p.quadraticTo (c.x, c.y, c.x, c.y + r);
    p.quadraticTo (c.x, c.y, c.x - r, c.y);
    p.quadraticTo (c.x, c.y, c.x, c.y - r);
    p.closeSubPath();
    g.setColour (col);
    g.fillPath (p);
}

inline void drawZodiacWheel (juce::Graphics& g, juce::Point<float> c, float R, const Theme& theme)
{
    const float pi = juce::MathConstants<float>::pi;

    g.setColour (theme.light.withAlpha (0.20f));
    g.drawEllipse (c.x - R, c.y - R, R * 2.0f, R * 2.0f, 1.5f);
    g.drawEllipse (c.x - R * 0.84f, c.y - R * 0.84f, R * 1.68f, R * 1.68f, 1.0f);
    g.setColour (theme.light.withAlpha (0.14f));
    g.drawEllipse (c.x - R * 0.45f, c.y - R * 0.45f, R * 0.9f, R * 0.9f, 1.0f);

    for (int k = 0; k < 12; ++k)
    {
        const float a = (float) k * pi / 6.0f;
        const float sx = std::sin (a), cy = -std::cos (a);
        g.setColour (theme.light.withAlpha (0.20f));
        g.drawLine (c.x + sx * R * 0.84f, c.y + cy * R * 0.84f, c.x + sx * R, c.y + cy * R, 1.0f);
        g.setColour (theme.light.withAlpha (0.08f));
        g.drawLine (c.x + sx * R * 0.45f, c.y + cy * R * 0.45f, c.x + sx * R * 0.84f, c.y + cy * R * 0.84f, 0.8f);
    }

    juce::Path star;
    for (int t = 0; t < 2; ++t)
    {
        const float off = (float) t * pi;
        star.addTriangle (c.x + std::sin (off) * R * 0.45f,            c.y - std::cos (off) * R * 0.45f,
                          c.x + std::sin (off + 2.0944f) * R * 0.45f,  c.y - std::cos (off + 2.0944f) * R * 0.45f,
                          c.x + std::sin (off + 4.1888f) * R * 0.45f,  c.y - std::cos (off + 4.1888f) * R * 0.45f);
    }
    g.setColour (theme.light.withAlpha (0.16f));
    g.strokePath (star, juce::PathStrokeType (1.0f));

    g.setFont (symbolFont (20.0f));
    g.setColour (theme.light.withAlpha (0.50f));
    for (int k = 0; k < 12; ++k)
    {
        const float a = ((float) k + 0.5f) * pi / 6.0f;
        const float gx = c.x + std::sin (a) * R * 0.92f;
        const float gy = c.y - std::cos (a) * R * 0.92f;
        const auto glyph = juce::String::charToString (static_cast<juce::juce_wchar> (0x2648 + k));
        g.drawText (glyph, juce::Rectangle<float> (28.0f, 28.0f).withCentre ({ gx, gy }), juce::Justification::centred, false);
    }
}

// Fondo de galaxia: degradado, nebulosas, rueda zodiacal, estrellas y constelaciones.
inline void drawBackdrop (juce::Graphics& g, float w, float h, const Theme& theme, bool wheel,
                          int seed = 20260101, int numStars = 170)
{
    if (numStars < 130)
        numStars = 130;

    g.setGradientFill (juce::ColourGradient (theme.deep1, 0.0f, 0.0f, theme.deep2, 0.0f, h, false));
    g.fillAll();

    auto cloud = [&g] (float cx, float cy, float r, juce::Colour c, float a)
    {
        g.setGradientFill (juce::ColourGradient (c.withAlpha (a), cx, cy, c.withAlpha (0.0f), cx + r, cy, true));
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
    };
    cloud (w * 0.15f, h * 0.30f, juce::jmax (w, h) * 0.45f, theme.main, 0.40f);
    cloud (w * 0.90f, h * 0.75f, juce::jmax (w, h) * 0.50f, theme.light, 0.22f);
    cloud (w * 0.55f, h * 0.05f, juce::jmax (w, h) * 0.30f, theme.main.brighter (0.3f), 0.20f);
    cloud (w * 0.40f, h * 1.00f, juce::jmax (w, h) * 0.40f, theme.main.darker (0.2f), 0.30f);

    if (wheel)
        drawZodiacWheel (g, { w * 0.5f, h * 0.60f }, juce::jmin (w, h) * 0.52f, theme);

    juce::Random rng (seed);
    std::vector<juce::Point<float>> pts;
    for (int i = 0; i < numStars; ++i)
    {
        const float x = rng.nextFloat() * w;
        const float y = rng.nextFloat() * h;
        const float s = 0.6f + rng.nextFloat() * 1.4f;
        const float a = 0.25f + rng.nextFloat() * 0.75f;
        pts.push_back ({ x, y });

        if (s > 1.7f)
            drawSparkle (g, { x, y }, s * 3.2f, juce::Colours::white.withAlpha (a));
        else
        {
            g.setColour (juce::Colours::white.withAlpha (a));
            g.fillEllipse (x - s * 0.5f, y - s * 0.5f, s, s);
        }
    }

    const int starts[] = { 5, 40, 85, 120 };
    g.setColour (theme.light.withAlpha (0.22f));
    for (int start : starts)
        for (int i = start; i < start + 4; ++i)
            g.drawLine (pts[(size_t) i].x, pts[(size_t) i].y, pts[(size_t) i + 1].x, pts[(size_t) i + 1].y, 0.8f);
    g.setColour (theme.light.withAlpha (0.7f));
    for (int start : starts)
        for (int i = start; i < start + 5; ++i)
            g.fillEllipse (pts[(size_t) i].x - 1.6f, pts[(size_t) i].y - 1.6f, 3.2f, 3.2f);
}

inline void drawPlanet (juce::Graphics& g, float px, float py, float r, const Theme& theme)
{
    g.setGradientFill (juce::ColourGradient (theme.light, px - r * 0.4f, py - r * 0.4f,
                                             theme.deep1, px + r, py + r, true));
    g.fillEllipse (px - r, py - r, r * 2.0f, r * 2.0f);
    juce::Path ring;
    ring.addEllipse (px - r * 2.0f, py - r * 0.36f, r * 4.0f, r * 0.72f);
    ring.applyTransform (juce::AffineTransform::rotation (-0.35f, px, py));
    g.setColour (theme.light.withAlpha (0.75f));
    g.strokePath (ring, juce::PathStrokeType (2.0f));
}

//==============================================================================
class KnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    explicit KnobLookAndFeel (const Theme& t) : theme (t)
    {
        setColour (juce::Slider::textBoxTextColourId, juce::Colours::white.withAlpha (0.92f));
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxHighlightColourId, t.main.withAlpha (0.5f));
        setColour (juce::TextEditor::backgroundColourId, t.deep1);
        setColour (juce::TextEditor::textColourId, juce::Colours::white);
        setColour (juce::TextEditor::highlightColourId, t.main);
        setColour (juce::TextEditor::outlineColourId, t.main.withAlpha (0.6f));
        setColour (juce::TextEditor::focusedOutlineColourId, t.light);
        setColour (juce::CaretComponent::caretColourId, juce::Colours::white);
        setColour (juce::TextButton::buttonColourId, t.deep2.brighter (0.2f));
        setColour (juce::TextButton::buttonOnColourId, t.main);
        setColour (juce::TextButton::textColourOffId, juce::Colours::white);
        setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        setColour (juce::ComboBox::backgroundColourId, t.deep1);
        setColour (juce::ComboBox::textColourId, juce::Colours::white);
        setColour (juce::ComboBox::outlineColourId, t.main.withAlpha (0.7f));
        setColour (juce::ComboBox::arrowColourId, t.light);
        setColour (juce::PopupMenu::backgroundColourId, t.deep1);
        setColour (juce::PopupMenu::textColourId, juce::Colours::white);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, t.main);
        setColour (juce::ToggleButton::textColourId, juce::Colours::white);
        setColour (juce::ToggleButton::tickColourId, t.light);
        setColour (juce::ToggleButton::tickDisabledColourId, t.light.withAlpha (0.4f));
    }

    juce::Font getLabelFont (juce::Label&) override { return makeFont (13.0f); }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle, juce::Slider&) override
    {
        auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (6.0f);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const float angle = startAngle + sliderPos * (endAngle - startAngle);

        const float glowR = radius * 1.3f;
        g.setGradientFill (juce::ColourGradient (theme.main.withAlpha (0.35f), centre.x, centre.y,
                                                 theme.main.withAlpha (0.0f), centre.x + glowR, centre.y, true));
        g.fillEllipse (centre.x - glowR, centre.y - glowR, glowR * 2.0f, glowR * 2.0f);

        const float trackR = radius - 3.0f;
        juce::Path track;
        track.addCentredArc (centre.x, centre.y, trackR, trackR, 0.0f, startAngle, endAngle, true);
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.strokePath (track, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path value;
        value.addCentredArc (centre.x, centre.y, trackR, trackR, 0.0f, startAngle, angle, true);
        g.setColour (theme.main.withAlpha (0.35f));
        g.strokePath (value, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (theme.light);
        g.strokePath (value, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float bodyR = radius * 0.68f;
        g.setGradientFill (juce::ColourGradient (theme.deep2.brighter (0.5f), centre.x - bodyR * 0.4f, centre.y - bodyR * 0.6f,
                                                 theme.deep1.darker (0.8f), centre.x + bodyR * 0.6f, centre.y + bodyR * 0.9f, false));
        g.fillEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f);
        g.setColour (theme.main.withAlpha (0.85f));
        g.drawEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.6f);

        juce::Path pointer;
        pointer.addRoundedRectangle (-1.8f, -bodyR + 3.0f, 3.6f, bodyR * 0.45f, 1.8f);
        g.setColour (juce::Colours::white);
        g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
    }

private:
    Theme theme;
};

//==============================================================================
struct KnobHolder
{
    juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
    juce::Label label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

//==============================================================================
class GalaxyEditor : public juce::AudioProcessorEditor
{
public:
    GalaxyEditor (juce::AudioProcessor& p, juce::AudioProcessorValueTreeState& s, Theme t, int numColumns,
                  int width = 700, int height = 440)
        : juce::AudioProcessorEditor (p),
          state (s),
          theme (std::move (t)),
          laf (theme),
          columns (numColumns)
    {
        setSize (width, height);
    }

    ~GalaxyEditor() override
    {
        for (auto& k : knobs)
            k->slider.setLookAndFeel (nullptr);
    }

    KnobHolder& addKnob (const juce::String& paramID, const juce::String& name)
    {
        auto k = std::make_unique<KnobHolder>();
        k->slider.setLookAndFeel (&laf);
        k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 18);

        k->label.setText (name, juce::dontSendNotification);
        k->label.setJustificationType (juce::Justification::centred);
        k->label.setColour (juce::Label::textColourId, theme.light);
        k->label.setFont (makeFont (13.0f, juce::Font::bold));

        addAndMakeVisible (k->slider);
        addAndMakeVisible (k->label);
        k->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramID, k->slider);

        auto& ref = *k;
        knobs.push_back (std::move (k));
        resized();
        return ref;
    }

    void resized() override
    {
        const int n = (int) knobs.size();
        if (n == 0)
            return;

        auto area = getKnobArea();
        const int rows = (n + columns - 1) / columns;
        const int cw = area.getWidth() / columns;
        const int ch = area.getHeight() / rows;

        for (int i = 0; i < n; ++i)
        {
            const int col = i % columns;
            const int row = i / columns;
            auto cell = juce::Rectangle<int> (area.getX() + col * cw, area.getY() + row * ch, cw, ch).reduced (4);
            knobs[(size_t) i]->label.setBounds (cell.removeFromTop (20));
            knobs[(size_t) i]->slider.setBounds (cell);
        }
    }

    void paint (juce::Graphics& g) override
    {
        drawScene (g);
        drawHeader (g);
    }

protected:
    virtual juce::Rectangle<int> getKnobArea() const
    {
        auto a = getLocalBounds().reduced (18, 0);
        a.removeFromTop (78);
        a.removeFromBottom (14);
        return a;
    }

    virtual void drawScene (juce::Graphics& g)
    {
        const float w = (float) getWidth();
        const float h = (float) getHeight();
        drawBackdrop (g, w, h, theme, true);
        drawPlanet (g, w - 72.0f, 46.0f, 22.0f, theme);
    }

    virtual void drawHeader (juce::Graphics& g)
    {
        g.setFont (makeFont (36.0f, juce::Font::bold));
        for (int i = 4; i >= 1; --i)
        {
            g.setColour (theme.main.withAlpha (0.10f));
            g.drawText (theme.title, juce::Rectangle<int> (28 - i, 14 - i, 420 + 2 * i, 44 + 2 * i), juce::Justification::centredLeft);
        }
        g.setColour (juce::Colours::white);
        g.drawText (theme.title, 28, 14, 420, 44, juce::Justification::centredLeft);

        g.setFont (makeFont (12.5f));
        g.setColour (theme.light.withAlpha (0.85f));
        g.drawText (theme.subtitle, 30, 56, 460, 16, juce::Justification::centredLeft);
    }

    juce::AudioProcessorValueTreeState& state;
    Theme theme;
    KnobLookAndFeel laf;
    int columns;
    std::vector<std::unique_ptr<KnobHolder>> knobs;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GalaxyEditor)
};

} // namespace galaxy
