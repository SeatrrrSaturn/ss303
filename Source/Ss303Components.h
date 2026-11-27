#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "Ss303LookAndFeel.h"

namespace ss
{
    void drawSpacedText (juce::Graphics&, const juce::String& text, juce::Rectangle<float> area,
                         juce::Font font, juce::Colour colour, float extraSpacing,
                         juce::Justification justification = juce::Justification::centred);

    void drawLed (juce::Graphics&, juce::Point<float> centre, float radius, bool on, juce::Colour lit);
    void drawGreyKey (juce::Graphics&, juce::Rectangle<float> area, float corner);
}

//==============================================================================
/** Saw / square selector on the top metal strip. */
class WaveSwitch : public juce::Component
{
public:
    WaveSwitch() { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    std::function<bool()> isSquare;
    std::function<void (bool)> onChange;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    bool square = false;
};

//==============================================================================
/** Green phosphor "GERMANIUM" display. */
class LedScope : public juce::Component
{
public:
    void setLevel (float l)
    {
        const float n = juce::jlimit (0.0f, 1.0f, l);
        if (std::abs (n - level) > 0.002f) { level = n; repaint(); }
    }
    void paint (juce::Graphics&) override;

private:
    float level = 0.0f;
    float phase = 0.0f;
};

//==============================================================================
/** Black "< Carbon Based >" field. */
class PatternBox : public juce::Component
{
public:
    PatternBox() { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    std::function<juce::String()> getName;
    std::function<void (int)> onCycle;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
};

//==============================================================================
/** One pattern key with its LED and note-trigger behaviour. */
class PianoKey : public juce::Component
{
public:
    PianoKey() { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    int index = 0;
    bool active = false;
    bool highlighted = false;
    std::function<void (int)> onToggle;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
};

//==============================================================================
/** Grey strip switch (SLIDE / ACCENT / VIBRATO lanes). */
class StripToggle : public juce::Component
{
public:
    StripToggle() { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    std::function<bool()> getter;
    std::function<void (bool)> setter;
    bool red = false;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
};

//==============================================================================
/** Small rotary switch with lamp (SEQ / ARP / EXT). */
class MiniRotary : public juce::Component
{
public:
    MiniRotary() { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    std::function<bool()> getter;
    std::function<void (bool)> setter;
    bool red = false;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    bool on = false;
};
