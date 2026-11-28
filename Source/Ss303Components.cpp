#include "Ss303Components.h"

namespace ss
{
    void drawSpacedText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area,
                         juce::Font font, juce::Colour colour, float extraSpacing,
                         juce::Justification justification)
    {
        g.setColour (colour);
        g.setFont (font);

        const int n = text.length();
        if (n == 0) return;

        float total = 0.0f;
        std::vector<float> widths;
        widths.reserve ((size_t) n);
        for (int i = 0; i < n; ++i)
        {
            const float w = juce::GlyphArrangement::getStringWidth (font, text.substring (i, i + 1));
            widths.push_back (w);
            total += w;
        }
        total += extraSpacing * (float) (n - 1);

        float x = area.getX();
        if (justification.testFlags (juce::Justification::horizontallyCentred))
            x = area.getCentreX() - total * 0.5f;
        else if (justification.testFlags (juce::Justification::right))
            x = area.getRight() - total;

        const float baseY = area.getCentreY() + font.getAscent() * 0.5f - font.getDescent() * 0.5f;

        for (int i = 0; i < n; ++i)
        {
            g.drawSingleLineText (text.substring (i, i + 1), (int) std::round (x), (int) std::round (baseY),
                                  juce::Justification::horizontallyCentred);
            x += widths[(size_t) i] + extraSpacing;
        }
    }

    void drawLed (juce::Graphics& g, juce::Point<float> c, float r, bool on, juce::Colour lit)
    {
        g.setColour (juce::Colour (0xff0a0908));
        g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);

        juce::Colour base = on ? lit : juce::Colour (0xff5e1a1e);
        juce::ColourGradient body (base.brighter (on ? 0.55f : 0.30f), c.x - r * 0.35f, c.y - r * 0.45f,
                                   base.darker (0.75f), c.x + r * 0.35f, c.y + r * 0.45f, true);
        g.setGradientFill (body);
        g.fillEllipse (c.x - r * 0.92f, c.y - r * 0.92f, r * 1.84f, r * 1.84f);

        if (on)
        {
            g.setColour (lit.withAlpha (0.24f));
            g.fillEllipse (c.x - r * 1.35f, c.y - r * 1.35f, r * 2.7f, r * 2.7f);
        }

        g.setColour (juce::Colours::white.withAlpha (on ? 0.85f : 0.45f));
        g.fillEllipse (c.x - r * 0.55f, c.y - r * 0.62f, r * 0.55f, r * 0.55f);

        g.setColour (juce::Colour (0xff171310).withAlpha (0.55f));
        g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 0.8f);
    }

    void drawGreyKey (juce::Graphics& g, juce::Rectangle<float> r, float corner)
    {
        juce::ColourGradient grad (juce::Colour (0xffdedcd7), r.getX(), r.getY(),
                                   juce::Colour (0xffa9a7a2), r.getX(), r.getBottom(), false);
        grad.addColour (0.55, juce::Colour (0xffc4c2bd));
        g.setGradientFill (grad);
        g.fillRoundedRectangle (r, corner);

        g.setColour (juce::Colour (0xffffffff).withAlpha (0.9f));
        g.drawLine (r.getX() + 1.0f, r.getY() + 1.0f, r.getRight() - 1.0f, r.getY() + 1.0f, 1.2f);

        g.setColour (juce::Colour (0xff14110d));
        g.drawRoundedRectangle (r.reduced (0.6f), corner, 1.3f);
    }
}

//==============================================================================
void WaveSwitch::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const bool sq = isSquare ? isSquare() : square;

    // dark track
    juce::ColourGradient track (juce::Colour (0xff2a2724), r.getX(), r.getY(),
                                juce::Colour (0xff100d0a), r.getX(), r.getBottom(), false);
    g.setGradientFill (track);
    g.fillRoundedRectangle (r, 2.0f);
    g.setColour (juce::Colour (0xff6f6b64).withAlpha (0.85f));
    g.drawRoundedRectangle (r.reduced (0.5f), 2.0f, 1.0f);

    // thumb
    const float tw = r.getWidth() * 0.46f;
    auto thumb = r.reduced (1.5f).withWidth (tw);
    if (sq) thumb.setX (r.getRight() - tw - 1.5f);

    juce::ColourGradient tg (juce::Colour (0xff8d8981), thumb.getX(), thumb.getY(),
                             juce::Colour (0xff565149), thumb.getX(), thumb.getBottom(), false);
    g.setGradientFill (tg);
    g.fillRoundedRectangle (thumb, 1.5f);
    g.setColour (juce::Colour (0xffd8d4cd).withAlpha (0.7f));
    g.drawRoundedRectangle (thumb.reduced (0.4f), 1.5f, 1.0f);
}

void WaveSwitch::mouseDown (const juce::MouseEvent&)
{
    square = ! (isSquare ? isSquare() : square);
    if (onChange) onChange (square);
    repaint();
}

//==============================================================================
void LedScope::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();

    // black bezel
    g.setColour (juce::Colour (0xff0b0a09));
    g.fillRoundedRectangle (r, 1.5f);
    g.setColour (juce::Colour (0xff4a4740).withAlpha (0.9f));
    g.drawRoundedRectangle (r.reduced (0.5f), 1.5f, 1.0f);

    auto inner = r.reduced (4.0f);
    g.setColour (juce::Colour (0xff03140c));
    g.fillRect (inner);

    // phosphor glow
    juce::ColourGradient glow (juce::Colour (0xff18c98c).withAlpha (0.55f), inner.getCentreX(), inner.getCentreY(),
                               juce::Colour (0xff03140c), inner.getX(), inner.getY(), true);
    g.setGradientFill (glow);
    g.fillRect (inner);

    phase += 0.10f;

    const int steps = (int) inner.getWidth();
    juce::Path p;
    for (int i = 0; i < steps; ++i)
    {
        const float t = (float) i / (float) juce::jmax (1, steps - 1);
        const float amp = 0.30f + level * 0.75f;
        float v = std::sin (t * juce::MathConstants<float>::twoPi * 2.6f + phase * 0.6f);
        v += 0.35f * std::sin (t * juce::MathConstants<float>::twoPi * 5.1f - phase);
        v *= std::exp (-std::abs (t - 0.5f) * 3.0f);
        const float y = inner.getCentreY() - v * inner.getHeight() * 0.42f * amp;
        if (i == 0) p.startNewSubPath (inner.getX(), y);
        else        p.lineTo (inner.getX() + (float) i, y);
    }

    g.setColour (juce::Colour (0xff0ee39a).withAlpha (0.20f));
    g.strokePath (p, juce::PathStrokeType (9.0f));
    g.setColour (juce::Colour (0xff3ef2b8).withAlpha (0.75f));
    g.strokePath (p, juce::PathStrokeType (2.6f));
    g.setColour (juce::Colour (0xffe9fff6));
    g.strokePath (p, juce::PathStrokeType (1.0f));

    // flat end caps
    g.setColour (juce::Colour (0xffe9fff6));
    g.fillRect (inner.getX(), inner.getCentreY() - 4.0f, 3.0f, 8.0f);
    g.fillRect (inner.getRight() - 3.0f, inner.getCentreY() - 4.0f, 3.0f, 8.0f);
}

//==============================================================================
void PatternBox::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();

    juce::ColourGradient bg (juce::Colour (0xff171512), r.getX(), r.getY(),
                             juce::Colour (0xff050403), r.getX(), r.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (r, 1.5f);
    g.setColour (juce::Colour (0xff35322d));
    g.drawRoundedRectangle (r.reduced (0.5f), 1.5f, 1.0f);

    g.setColour (ss::mint);
    g.setFont (ss::labelFont (9.5f, false));
    g.drawText (getName ? getName() : juce::String ("Carbon Based"),
                r.reduced (6.0f, 0.0f).withTrimmedRight (20.0f), juce::Justification::centredLeft, true);

    g.setColour (juce::Colour (0xffc9c6c0));
    g.setFont (ss::labelFont (8.0f, true));
    g.drawText ("<", r.removeFromRight (22.0f).removeFromLeft (11.0f), juce::Justification::centred);
    g.drawText (">", r.removeFromRight (11.0f), juce::Justification::centred);
}

void PatternBox::mouseDown (const juce::MouseEvent& e)
{
    if (! onCycle) return;
    onCycle (e.x < getWidth() / 2 ? -1 : 1);
    repaint();
}

//==============================================================================
void PianoKey::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();

    const bool lit = active;
    auto led = juce::Point<float> (b.getCentreX(), b.getY() + 9.0f);
    ss::drawLed (g, led, 5.2f, lit, ss::ledRed);

    auto body = b.withTrimmedTop (18.0f).reduced (1.0f, 0.0f);

    if (active)
    {
        g.setColour (juce::Colour (0xff16130f));
        g.fillRoundedRectangle (body.reduced (0.0f, 0.0f), 2.0f);
        g.setColour (juce::Colour (0xff423e37).withAlpha (0.8f));
        g.drawRoundedRectangle (body.reduced (0.5f), 2.0f, 1.0f);

        auto block = body.reduced (3.0f, 6.0f).withTrimmedBottom (8.0f);
        juce::ColourGradient grad (juce::Colour (0xffd6d4cf), block.getX(), block.getY(),
                                   juce::Colour (0xff9f9d98), block.getX(), block.getBottom(), false);
        g.setGradientFill (grad);
        g.fillRect (block);
        g.setColour (juce::Colour (0xffffffff).withAlpha (0.85f));
        g.drawLine (block.getX(), block.getY() + 0.5f, block.getRight(), block.getY() + 0.5f, 1.0f);
        g.setColour (juce::Colour (0xff24211c).withAlpha (0.85f));
        g.drawRect (block, 1.0f);
    }
    else
    {
        auto slim = body.reduced (2.0f, 4.0f).withTrimmedBottom (6.0f);
        ss::drawGreyKey (g, slim, 1.5f);
    }

    if (highlighted)
    {
        g.setColour (ss::mint.withAlpha (0.85f));
        g.drawRoundedRectangle (body.reduced (0.5f), 2.0f, 1.6f);
    }
}

void PianoKey::mouseDown (const juce::MouseEvent&)
{
    if (onToggle) onToggle (index);
}

//==============================================================================
void StripToggle::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    const bool isOn = getter ? getter() : false;

    ss::drawLed (g, juce::Point<float> (b.getCentreX(), b.getY() + 9.0f), 5.2f, isOn, ss::ledRed);

    auto bar = b.withTrimmedTop (22.0f).reduced (12.0f, 0.0f);
    ss::drawGreyKey (g, bar, 1.5f);

    if (isOn)
    {
        g.setColour (juce::Colour (0xff000000).withAlpha (0.22f));
        g.drawRoundedRectangle (bar.reduced (0.6f), 1.5f, 3.0f);
    }
}

void StripToggle::mouseDown (const juce::MouseEvent&)
{
    const bool nv = ! (getter ? getter() : false);
    if (setter) setter (nv);
    repaint();
}

//==============================================================================
void MiniRotary::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    const bool isOn = getter ? getter() : on;

    ss::drawLed (g, juce::Point<float> (b.getCentreX(), b.getY() + 9.0f), 5.2f, isOn, ss::ledRed);

    auto bar = b.withTrimmedTop (20.0f).reduced (10.0f, 0.0f).withHeight (juce::jmin (20.0f, b.getHeight() - 22.0f));
    ss::drawGreyKey (g, bar, 1.5f);
}

void MiniRotary::mouseDown (const juce::MouseEvent&)
{
    on = ! (getter ? getter() : on);
    if (setter) setter (on);
    repaint();
}

//==============================================================================
namespace
{
    juce::String noteName (int midi)
    {
        static const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        return juce::String (names[midi % 12]) + juce::String (midi / 12 - 1);
    }

    bool isBlackKey (int midi)
    {
        const int pc = midi % 12;
        return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
    }
}

juce::Rectangle<int> StepGrid::cellRect (int step, int note) const
{
    const int row = 36 - note;                  // note 36 (C2) -> row 0
    return { labelW + step * (colW + colGap),
             headerH + row * rowH,
             colW, rowH };
}

int StepGrid::stepAt (juce::Point<int> p) const
{
    const int x = p.x - labelW;
    if (x < 0) return -1;
    const int s = x / (colW + colGap);
    if (s < 0 || s >= steps) return -1;
    if (x % (colW + colGap) >= colW) return -1;
    return s;
}

int StepGrid::noteAt (juce::Point<int> p) const
{
    const int y = p.y - headerH;
    if (y < 0) return -1;
    const int r = y / rowH;
    if (r < 0 || r >= notes) return -1;
    return 36 - r;
}

void StepGrid::paint (juce::Graphics& g)
{
    const int gridW = labelW + steps * (colW + colGap) - colGap;
    const int gridH = headerH + notes * rowH;

    // recessed bed
    g.setColour (juce::Colour (0xff101112));
    g.fillRoundedRectangle (0.0f, 0.0f, (float) gridW, (float) gridH, 3.0f);

    // row striping: naturals lighter, black keys deeper
    for (int r = 0; r < notes; ++r)
    {
        const int note = 36 - r;
        const juce::Rectangle<int> rowR (labelW, headerH + r * rowH, steps * (colW + colGap) - colGap, rowH);
        g.setColour (isBlackKey (note) ? juce::Colour (0xff0b0c0d) : juce::Colour (0xff151618));
        g.fillRect (rowR);

        if (r > 0)
        {
            g.setColour (juce::Colour (0xff202225));
            g.drawHorizontalLine (rowR.getY(), (float) rowR.getX(), (float) rowR.getRight());
        }

        // note label
        g.setColour (isBlackKey (note) ? juce::Colour (0xff5f646a) : juce::Colour (0xff8e949a));
        g.setFont (juce::Font (juce::FontOptions (7.4f)));
        g.drawText (noteName (note), 0, rowR.getY(), labelW - 4, rowH,
                    juce::Justification::centredRight);
    }

    for (int s = 0; s < steps; ++s)
    {
        const int x = labelW + s * (colW + colGap);

        // current step wash
        if (s == currentStep)
        {
            g.setColour (ss::mint.withAlpha (0.10f));
            g.fillRect (x, 2, colW, gridH - 4);
        }

        // header: led + step number
        const bool on = isStepActive ? isStepActive (s) : false;
        ss::drawLed (g, { (float) x + 6.5f, 9.0f }, 3.0f, on, ss::ledRed);

        g.setColour (s == currentStep ? ss::mint : juce::Colour (0xff71777d));
        g.setFont (juce::Font (juce::FontOptions (7.6f)));
        g.drawText (juce::String (s + 1).paddedLeft ('0', 2), x + 13, 2, colW - 13, 14,
                    juce::Justification::centredLeft);

        if (on)
        {
            const int note = pitchOf ? pitchOf (s) : 24;
            auto cell = cellRect (s, note).reduced (1, 1).toFloat();

            juce::ColourGradient key (juce::Colour (0xffe2e0da), cell.getX(), cell.getY(),
                                      juce::Colour (0xff8d8b86), cell.getX(), cell.getBottom(), false);
            g.setGradientFill (key);
            g.fillRoundedRectangle (cell, 1.5f);

            g.setColour (juce::Colour (0xffffffff).withAlpha (0.55f));
            g.drawLine (cell.getX() + 1.0f, cell.getY() + 1.0f, cell.getRight() - 1.0f, cell.getY() + 1.0f, 1.0f);

            g.setColour (isStepAccent && isStepAccent (s) ? juce::Colour (0xffe8a13c)
                                                          : juce::Colour (0xff2a2621));
            g.drawRoundedRectangle (cell.reduced (0.5f), 1.5f, isStepAccent && isStepAccent (s) ? 1.6f : 1.0f);
        }
        else
        {
            // an unarmed step still carries its stored pitch as a dim tick
            const int note = pitchOf ? pitchOf (s) : 24;
            auto cell = cellRect (s, note);
            g.setColour (juce::Colour (0xff4a4f55));
            g.fillRect (cell.getX() + 3, cell.getCentreY() - 1, colW - 6, 2);
        }
    }

    // accent lane
    const int laneY = headerH + notes * rowH + 3;
    g.setColour (juce::Colour (0xff0e0f10));
    g.fillRect (labelW, laneY, steps * (colW + colGap) - colGap, 13);
    g.setColour (juce::Colour (0xff757b81));
    g.setFont (juce::Font (juce::FontOptions (7.0f)));
    g.drawText ("ACC", 0, laneY, labelW - 4, 13, juce::Justification::centredRight);

    for (int s = 0; s < steps; ++s)
    {
        const int x = labelW + s * (colW + colGap);
        const bool a = isStepAccent ? isStepAccent (s) : false;
        auto r = juce::Rectangle<float> ((float) x + 8.0f, (float) laneY + 3.0f, (float) colW - 16.0f, 7.0f);
        g.setColour (a ? juce::Colour (0xffe8a13c) : juce::Colour (0xff23262a));
        g.fillRoundedRectangle (r, 1.5f);
        g.setColour (juce::Colour (0xff000000).withAlpha (0.6f));
        g.drawRoundedRectangle (r, 1.5f, 0.8f);
    }

    // outer frame
    g.setColour (juce::Colour (0xff2b2e32));
    g.drawRoundedRectangle (0.5f, 0.5f, (float) gridW - 1.0f, (float) (laneY + 13) - 0.5f, 3.0f, 1.0f);
}

void StepGrid::mouseDown (const juce::MouseEvent& e)
{
    dragStep = -1;
    const auto p = e.getPosition();
    const int s = stepAt (p);
    if (s < 0) return;

    const int laneY = headerH + notes * rowH + 3;
    if (p.y >= laneY && p.y < laneY + 13)
    {
        if (onToggleAccent) onToggleAccent (s);
        repaint();
        return;
    }

    if (p.y < headerH)
    {
        if (onToggleActive) onToggleActive (s);
        repaint();
        return;
    }

    const int note = noteAt (p);
    if (note >= 0)
    {
        dragStep = s;
        if (onSetPitch) onSetPitch (s, note);
    }
    repaint();
}

void StepGrid::mouseUp (const juce::MouseEvent&)
{
    dragStep = -1;
}

void StepGrid::mouseDrag (const juce::MouseEvent& e)
{
    // vertical drag only re-pitches the step that was pressed, so a shaky hand
    // can never write notes into its neighbours or toggle the step off
    if (dragStep < 0) return;
    const int note = noteAt (e.getPosition());
    if (note < 0) return;
    if (onDragPitch) onDragPitch (dragStep, note);
    repaint();
}


//==============================================================================
int SegSwitch::segAt (int x) const
{
    const int n = juce::jmax (1, labels.size());
    const int w = getWidth() / n;
    int i = x / juce::jmax (1, w);
    return juce::jlimit (0, n - 1, i);
}

void SegSwitch::paint (juce::Graphics& g)
{
    const int n = labels.size();
    if (n == 0) return;

    auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0e1011));
    g.fillRoundedRectangle (b, 3.0f);

    const float w = b.getWidth() / (float) n;
    const int sel = getter ? getter() : 0;

    for (int i = 0; i < n; ++i)
    {
        auto seg = b.withWidth (w).withX (b.getX() + w * (float) i).reduced (1.5f, 1.5f);

        if (i == sel)
        {
            juce::ColourGradient lit (juce::Colour (0xffdedcd7), seg.getX(), seg.getY(),
                                      juce::Colour (0xffa7a49f), seg.getX(), seg.getBottom(), false);
            g.setGradientFill (lit);
            g.fillRoundedRectangle (seg, 2.0f);
            g.setColour (juce::Colour (0xff2a2621));
            g.drawRoundedRectangle (seg.reduced (0.5f), 2.0f, 1.0f);
        }

        g.setColour (i == sel ? juce::Colour (0xff16130f) : juce::Colour (0xff82878d));
        g.setFont (juce::Font (juce::FontOptions (i == sel ? 8.6f : 8.4f).withStyle (i == sel ? "Bold" : "")));
        g.drawText (labels[i], seg.toNearestInt(), juce::Justification::centred);

        if (i > 0)
        {
            g.setColour (juce::Colour (0xff202326));
            g.drawVerticalLine ((int) (b.getX() + w * (float) i), b.getY() + 3.0f, b.getBottom() - 3.0f);
        }
    }

    g.setColour (juce::Colour (0xff2b2e32));
    g.drawRoundedRectangle (b.reduced (0.5f), 3.0f, 1.0f);
}

void SegSwitch::mouseDown (const juce::MouseEvent& e)
{
    if (setter) setter (segAt (e.x));
    repaint();
}


