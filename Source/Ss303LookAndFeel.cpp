#include "Ss303LookAndFeel.h"

Ss303LookAndFeel::Ss303LookAndFeel()
{
    setColour (juce::Slider::rotarySliderFillColourId, ss::mint);
    setColour (juce::Slider::rotarySliderOutlineColourId, ss::inkSoft);
    setColour (juce::Label::textColourId, ss::ink);
}

void Ss303LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                         float pos, float startAngle, float endAngle, juce::Slider& slider)
{
    using namespace juce;

    auto area = Rectangle<float> ((float) x, (float) y, (float) width, (float) height);
    const float radius = jmin (area.getWidth(), area.getHeight()) * 0.5f - 2.0f;
    auto c = area.getCentre();

    const float valueAngle = startAngle + (endAngle - startAngle) * pos;

    // ---- outboard tick marks ----------------------------------------------
    {
        const int numTicks = 23;
        const float a0 = startAngle - 0.19f;
        const float a1 = endAngle   + 0.19f;
        for (int i = 0; i < numTicks; ++i)
        {
            const float a = a0 + (a1 - a0) * (float) i / (float) (numTicks - 1);
            const bool isZero = std::abs (a - (startAngle + (endAngle - startAngle) * 0.5f)) < 0.03f;
            const float inner = radius * (isZero ? 0.955f : 0.965f);
            const float outer = radius * 1.0f;
            g.setColour (Colour (0xff14120e).withAlpha (isZero ? 0.95f : 0.62f));
            g.drawLine (c.x + std::sin (a) * inner, c.y - std::cos (a) * inner,
                        c.x + std::sin (a) * outer, c.y - std::cos (a) * outer,
                        isZero ? 1.6f : 1.15f);
        }
    }

    // ---- black collar ------------------------------------------------------
    {
        const float rOuter = radius * 0.885f;
        ColourGradient collar (Colour (0xff35312a), c.x - rOuter * 0.30f, c.y - rOuter * 0.45f,
                               Colour (0xff050403), c.x + rOuter * 0.32f, c.y + rOuter * 0.48f, true);
        collar.addColour (0.45, Colour (0xff211e18));
        collar.addColour (0.80, Colour (0xff0b0906));
        g.setGradientFill (collar);
        g.fillEllipse (c.x - rOuter, c.y - rOuter, rOuter * 2.0f, rOuter * 2.0f);

        g.setColour (Colour (0xffffffff).withAlpha (0.80f));
        g.drawEllipse (c.x - rOuter, c.y - rOuter, rOuter * 2.0f, rOuter * 2.0f, 1.0f);

        g.setColour (Colour (0xff4c4841).withAlpha (0.55f));
        g.drawEllipse (c.x - rOuter * 0.83f, c.y - rOuter * 0.83f, rOuter * 1.66f, rOuter * 1.66f, 1.2f);
    }

    // ---- cyan value arc riding on the collar (accent knobs only) ------------
    if (slider.getComponentID() == "cyan")
    {
        const float arcR = radius * 0.775f;
        if (std::abs (valueAngle - startAngle) > 0.02f)
        {
            Path value;
            value.addCentredArc (c.x, c.y, arcR, arcR, 0.0f, startAngle, valueAngle, true);
            g.setColour (ss::mint.withAlpha (0.28f));
            g.strokePath (value, PathStrokeType (7.0f));
            g.setColour (ss::mint);
            g.strokePath (value, PathStrokeType (3.6f));
        }

        const float dx = c.x + std::sin (valueAngle) * arcR;
        const float dy = c.y - std::cos (valueAngle) * arcR;
        g.setColour (ss::mint.brighter (0.35f));
        g.fillEllipse (dx - 1.9f, dy - 1.9f, 3.8f, 3.8f);
    }

    // ---- brushed metal cap ---------------------------------------------------
    {
        const float rCap = radius * 0.635f;

        ColourGradient cap (Colour (0xfff5f4f0), c.x - rCap * 0.55f, c.y - rCap * 0.62f,
                            Colour (0xff9e9b95), c.x + rCap * 0.50f, c.y + rCap * 0.60f, true);
        cap.addColour (0.30, Colour (0xffdedbd5));
        cap.addColour (0.55, Colour (0xffc3c0ba));
        cap.addColour (0.82, Colour (0xffa8a5a0));
        g.setGradientFill (cap);
        g.fillEllipse (c.x - rCap, c.y - rCap, rCap * 2.0f, rCap * 2.0f);

        g.setColour (Colour (0xff121008).withAlpha (0.55f));
        g.drawEllipse (c.x - rCap, c.y - rCap, rCap * 2.0f, rCap * 2.0f, 1.2f);

        Path hl;
        hl.addCentredArc (c.x, c.y, rCap * 0.80f, rCap * 0.80f, 0.0f,
                          MathConstants<float>::pi * 1.16f, MathConstants<float>::pi * 1.62f, true);
        g.setColour (Colour (0xffffffff).withAlpha (0.46f));
        g.strokePath (hl, PathStrokeType (rCap * 0.10f));

        {
            const float a = valueAngle;
            const float ux = std::sin (a), uy = -std::cos (a);
            const float px = -uy,     py =  ux;
            const float innerR = rCap * 0.10f;
            const float outerR = rCap * 0.955f;
            const float halfW  = rCap * 0.115f;

            Path wedge;
            wedge.startNewSubPath (c.x + ux * innerR, c.y + uy * innerR);
            wedge.lineTo (c.x + ux * outerR + px * halfW, c.y + uy * outerR + py * halfW);
            wedge.lineTo (c.x + ux * outerR - px * halfW, c.y + uy * outerR - py * halfW);
            wedge.closeSubPath();

            g.setColour (Colour (0xff77746e).withAlpha (0.92f));
            g.fillPath (wedge);
            g.setColour (Colour (0xff3a3732).withAlpha (0.55f));
            g.strokePath (wedge, PathStrokeType (0.8f));
        }

        g.setColour (Colour (0xffe2dfd9));
        g.fillEllipse (c.x - rCap * 0.10f, c.y - rCap * 0.10f, rCap * 0.2f, rCap * 0.2f);
    }
}

void Ss303LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b,
                                             const juce::Colour&, bool isHighlighted, bool isDown)
{
    auto r = b.getLocalBounds().toFloat();
    juce::ColourGradient grad (isDown ? ss::cellOff.darker (0.12f) : ss::cellOffTop, r.getX(), r.getY(),
                               ss::cellOff.darker (isDown ? 0.20f : 0.04f), r.getX(), r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r.reduced (0.5f), 1.5f);
    g.setColour (juce::Colour (0xffffffff).withAlpha (0.85f));
    g.drawLine (r.getX() + 1.0f, r.getY() + 1.0f, r.getRight() - 1.0f, r.getY() + 1.0f, 1.0f);
    g.setColour (ss::darkLine);
    g.drawRoundedRectangle (r.reduced (0.5f), 1.5f, 1.2f);
}

void Ss303LookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool)
{
    g.setFont (ss::labelFont (11.0f));
    g.setColour (ss::ink);
    g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred, false);
}
