#include "AuroraLookAndFeel.h"

namespace aurora
{
using namespace theme;

namespace
{
    juce::Point<float> pointOnCircle (juce::Point<float> c, float radius, float angle)
    {
        return { c.x + radius * std::sin (angle), c.y - radius * std::cos (angle) };
    }

    /** Strokes a path several times, wider and fainter each time: a cheap neon glow. */
    void strokeWithGlow (juce::Graphics& g, const juce::Path& p, float width, const juce::ColourGradient& grad,
                         float glowStrength = 1.0f)
    {
        for (int i = 4; i >= 1; --i)
        {
            auto glow = grad;
            for (int c = 0; c < glow.getNumColours(); ++c)
                glow.setColour (c, glow.getColour (c).withAlpha (0.07f * glowStrength));
            g.setGradientFill (glow);
            g.strokePath (p, juce::PathStrokeType (width + (float) i * width * 0.9f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
        }
        g.setGradientFill (grad);
        g.strokePath (p, juce::PathStrokeType (width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
} // namespace

AuroraLookAndFeel::AuroraLookAndFeel()
{
    setColour (juce::Label::textColourId, text);
    setColour (juce::ComboBox::textColourId, text);
    setColour (juce::ComboBox::arrowColourId, textDim);
    setColour (juce::PopupMenu::backgroundColourId, bgMid);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    setColour (juce::TextButton::textColourOffId, textDim);
    setColour (juce::TextButton::textColourOnId, juce::Colours::white);
    setColour (juce::TooltipWindow::textColourId, text);
    setColour (juce::AlertWindow::backgroundColourId, bgMid);
    setColour (juce::AlertWindow::textColourId, text);
    setColour (juce::TextEditor::backgroundColourId, bgDeep);
    setColour (juce::TextEditor::textColourId, text);
    setColour (juce::TextEditor::outlineColourId, glassBorder);
}

// -----------------------------------------------------------------------------
void AuroraLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos,
                                          float startAngle, float endAngle, juce::Slider& slider)
{
    const bool hero = slider.getProperties()["hero"];
    const auto accentA = slider.findColour (juce::Slider::rotarySliderFillColourId);
    const auto accentB = slider.findColour (juce::Slider::thumbColourId);
    const bool active = slider.isMouseOverOrDragging();

    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
    const float size = juce::jmin (bounds.getWidth(), bounds.getHeight());
    const auto centre = bounds.getCentre();
    const float trackWidth = hero ? 7.0f : 4.0f;
    const float arcRadius = size * 0.5f - trackWidth * 2.2f;
    const float angle = startAngle + pos * (endAngle - startAngle);

    // ---- track
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.strokePath (track, juce::PathStrokeType (trackWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // ---- value arc with neon glow
    const juce::ColourGradient arcGradient (accentA, centre.x - arcRadius, centre.y + arcRadius,
                                            accentB, centre.x + arcRadius, centre.y - arcRadius * 0.3f, false);
    if (pos > 0.001f)
    {
        juce::Path value;
        value.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, angle, true);
        strokeWithGlow (g, value, trackWidth, arcGradient, active ? 1.6f : 1.0f);
    }

    // ---- knob body (dark glass disc)
    const float bodyRadius = arcRadius - trackWidth * 2.0f - (hero ? 6.0f : 2.0f);
    const auto body = juce::Rectangle<float> (bodyRadius * 2.0f, bodyRadius * 2.0f).withCentre (centre);

    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (body.translated (0.0f, bodyRadius * 0.12f).expanded (2.0f));

    juce::ColourGradient bodyFill (bgHigh.brighter (0.25f), body.getX(), body.getY(),
                                   bgDeep, body.getRight(), body.getBottom(), false);
    g.setGradientFill (bodyFill);
    g.fillEllipse (body);

    // subtle coloured inner light that follows the value
    juce::ColourGradient innerGlow (accentA.interpolatedWith (accentB, pos).withAlpha (active ? 0.30f : 0.18f),
                                    centre.x, centre.y, juce::Colours::transparentBlack,
                                    centre.x, centre.y + bodyRadius, true);
    g.setGradientFill (innerGlow);
    g.fillEllipse (body);

    juce::ColourGradient rim (juce::Colours::white.withAlpha (0.28f), body.getX(), body.getY(),
                              juce::Colours::white.withAlpha (0.02f), body.getRight(), body.getBottom(), false);
    g.setGradientFill (rim);
    g.drawEllipse (body.reduced (0.5f), 1.0f);

    // ---- pointer: a glowing dot inside the disc
    const auto dot = pointOnCircle (centre, bodyRadius * 0.70f, angle);
    const float dotR = hero ? 4.5f : 2.8f;
    const auto dotColour = accentA.interpolatedWith (accentB, pos);
    g.setColour (dotColour.withAlpha (0.25f));
    g.fillEllipse (juce::Rectangle<float> (dotR * 5.0f, dotR * 5.0f).withCentre (dot));
    g.setColour (juce::Colours::white);
    g.fillEllipse (juce::Rectangle<float> (dotR * 2.0f, dotR * 2.0f).withCentre (dot));

    // ---- spark at the tip of the arc
    if (pos > 0.001f)
    {
        const auto tip = pointOnCircle (centre, arcRadius, angle);
        g.setColour (accentB.withAlpha (0.35f));
        g.fillEllipse (juce::Rectangle<float> (trackWidth * 3.2f, trackWidth * 3.2f).withCentre (tip));
        g.setColour (juce::Colours::white.withAlpha (0.95f));
        g.fillEllipse (juce::Rectangle<float> (trackWidth * 1.1f, trackWidth * 1.1f).withCentre (tip));
    }

    // ---- hero knobs show their value in the centre
    if (hero)
    {
        g.setColour (text);
        g.setFont (wideFont (bodyRadius * 0.34f, 0.02f, false));
        g.drawText (slider.getTextFromValue (slider.getValue()), body.reduced (bodyRadius * 0.15f),
                    juce::Justification::centred, false);
    }
}

// -----------------------------------------------------------------------------
void AuroraLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                              bool isHighlighted, bool isDown)
{
    const auto r = button.getLocalBounds().toFloat().reduced (1.5f);
    const float radius = r.getHeight() * 0.5f;
    const bool on = button.getToggleState();

    if (on)
    {
        // luminous gradient pill with halo
        for (int i = 3; i >= 1; --i)
        {
            g.setColour (pink.withAlpha (0.06f));
            g.fillRoundedRectangle (r.expanded ((float) i * 2.0f), radius + (float) i * 2.0f);
        }
        juce::ColourGradient fill (pink, r.getX(), r.getCentreY(), violet, r.getRight(), r.getCentreY(), false);
        g.setGradientFill (fill);
        g.fillRoundedRectangle (r, radius);

        juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.35f), r.getX(), r.getY(),
                                    juce::Colours::transparentWhite, r.getX(), r.getCentreY(), false);
        g.setGradientFill (sheen);
        g.fillRoundedRectangle (r, radius);
    }
    else
    {
        g.setColour (juce::Colours::white.withAlpha (isDown ? 0.14f : isHighlighted ? 0.09f : 0.05f));
        g.fillRoundedRectangle (r, radius);
        g.setColour (juce::Colours::white.withAlpha (isHighlighted ? 0.22f : 0.12f));
        g.drawRoundedRectangle (r, radius, 1.0f);
    }
}

juce::Font AuroraLookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    return wideFont ((float) buttonHeight * 0.40f, 0.12f);
}

void AuroraLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool isHighlighted, bool)
{
    const bool on = button.getToggleState();
    g.setFont (getTextButtonFont (button, button.getHeight()));
    g.setColour (on ? juce::Colours::white : (isHighlighted ? text : textDim));
    g.drawText (button.getButtonText(), button.getLocalBounds(), juce::Justification::centred, false);
}

void AuroraLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& button, bool isHighlighted, bool)
{
    // Freeze-style pill: glowing cyan when engaged
    const auto r = button.getLocalBounds().toFloat().reduced (1.5f);
    const float radius = r.getHeight() * 0.5f;
    const bool on = button.getToggleState();

    if (on)
    {
        for (int i = 4; i >= 1; --i)
        {
            g.setColour (cyan.withAlpha (0.07f));
            g.fillRoundedRectangle (r.expanded ((float) i * 2.5f), radius + (float) i * 2.5f);
        }
        juce::ColourGradient fill (cyan, r.getX(), r.getY(), blue, r.getRight(), r.getBottom(), false);
        g.setGradientFill (fill);
        g.fillRoundedRectangle (r, radius);
    }
    else
    {
        g.setColour (juce::Colours::white.withAlpha (isHighlighted ? 0.09f : 0.05f));
        g.fillRoundedRectangle (r, radius);
        g.setColour (cyan.withAlpha (isHighlighted ? 0.6f : 0.35f));
        g.drawRoundedRectangle (r, radius, 1.0f);
    }

    // snowflake-ish glyph: three crossing lines
    const auto iconCentre = juce::Point<float> (r.getX() + radius + 2.0f, r.getCentreY());
    const float len = r.getHeight() * 0.22f;
    g.setColour (on ? bgDeep : cyan);
    for (int i = 0; i < 3; ++i)
    {
        const float a = juce::MathConstants<float>::pi * (float) i / 3.0f;
        g.drawLine ({ iconCentre.translated (-len * std::cos (a), -len * std::sin (a)),
                      iconCentre.translated (len * std::cos (a), len * std::sin (a)) }, 1.6f);
    }

    g.setFont (wideFont (r.getHeight() * 0.40f, 0.18f));
    g.setColour (on ? bgDeep : text);
    g.drawText (button.getButtonText(), r.withTrimmedLeft (radius * 1.6f), juce::Justification::centred, false);
}

// -----------------------------------------------------------------------------
void AuroraLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown,
                                      int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (1.0f);
    const float radius = r.getHeight() * 0.5f;

    g.setColour (juce::Colours::white.withAlpha (isButtonDown ? 0.10f : box.isMouseOver (true) ? 0.08f : 0.05f));
    g.fillRoundedRectangle (r, radius);

    juce::ColourGradient edge (violet.withAlpha (0.7f), r.getX(), r.getY(), cyan.withAlpha (0.5f), r.getRight(), r.getBottom(), false);
    g.setGradientFill (edge);
    g.drawRoundedRectangle (r, radius, 1.0f);

    // chevron
    const float cx = r.getRight() - radius - 4.0f;
    const float cy = r.getCentreY();
    juce::Path chevron;
    chevron.startNewSubPath (cx - 4.0f, cy - 2.0f);
    chevron.lineTo (cx, cy + 2.5f);
    chevron.lineTo (cx + 4.0f, cy - 2.0f);
    g.setColour (textDim);
    g.strokePath (chevron, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

juce::Font AuroraLookAndFeel::getComboBoxFont (juce::ComboBox& box)
{
    return font ((float) box.getHeight() * 0.45f, true);
}

void AuroraLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (box.getHeight() / 2, 0, box.getWidth() - box.getHeight() - 8, box.getHeight());
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (juce::Justification::centredLeft);
}

void AuroraLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height);
    juce::ColourGradient fill (bgHigh, 0.0f, 0.0f, bgDeep, 0.0f, (float) height, false);
    g.setGradientFill (fill);
    g.fillRect (r);
    g.setColour (violet.withAlpha (0.5f));
    g.drawRect (r, 1.0f);
}

void AuroraLookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator,
                                           bool isActive, bool isHighlighted, bool isTicked, bool, const juce::String& itemText,
                                           const juce::String&, const juce::Drawable*, const juce::Colour*)
{
    if (isSeparator)
    {
        g.setColour (juce::Colours::white.withAlpha (0.1f));
        g.fillRect (area.reduced (10, 0).withHeight (1).withY (area.getCentreY()));
        return;
    }

    auto r = area.toFloat().reduced (4.0f, 1.0f);
    if (isHighlighted && isActive)
    {
        juce::ColourGradient fill (pink.withAlpha (0.55f), r.getX(), r.getY(), violet.withAlpha (0.45f), r.getRight(), r.getY(), false);
        g.setGradientFill (fill);
        g.fillRoundedRectangle (r, 6.0f);
    }

    if (isTicked)
    {
        g.setColour (cyan);
        g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ r.getX() + 10.0f, r.getCentreY() }));
    }

    g.setColour (isActive ? (isHighlighted ? juce::Colours::white : text) : textFaint);
    g.setFont (getPopupMenuFont());
    g.drawText (itemText, r.withTrimmedLeft (22.0f), juce::Justification::centredLeft, true);
}

juce::Font AuroraLookAndFeel::getPopupMenuFont()
{
    return font (15.0f);
}

juce::Font AuroraLookAndFeel::getLabelFont (juce::Label& label)
{
    return label.getFont();
}

void AuroraLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& tip, int width, int height)
{
    const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height);
    g.setColour (bgMid);
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (violet.withAlpha (0.6f));
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
    g.setColour (text);
    g.setFont (font (13.0f));
    g.drawFittedText (tip, r.reduced (8.0f, 4.0f).toNearestInt(), juce::Justification::centredLeft, 3);
}
} // namespace aurora
