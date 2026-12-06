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
/** 13 steps x 13 semitones (C1..C2): one cell per step pitch, plus accent lane. */
class StepGrid : public juce::Component
{
public:
    static constexpr int steps   = 13;
    static constexpr int notes   = 13;   // C1 .. C2

    StepGrid() { setMouseCursor (juce::MouseCursor::PointingHandCursor); }

    // data access, wired to the processor by the editor
    std::function<bool (int)> isStepActive;
    std::function<bool (int)> isStepAccent;
    std::function<int  (int)> pitchOf;

    // edits
    std::function<void (int, int)> onSetPitch;   // click: pitch + arm / disarm
    std::function<void (int, int)> onDragPitch;  // drag: pitch only, keeps the step armed
    std::function<void (int)>      onToggleActive;
    std::function<void (int)>      onToggleAccent;
    std::function<void (int)>      onAudition;

    int currentStep = -1;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    juce::Rectangle<int> cellRect (int step, int note) const;
    int stepAt (juce::Point<int>) const;
    int noteAt (juce::Point<int>) const;

    int dragStep = -1;
    const int headerH = 16, rowH = 13, accentH = 20, labelW = 24, colW = 26, colGap = 4;
};

//==============================================================================
/** Horizontal segmented switch (OCTAVE 0 / +1, LFO destination). */
class SegSwitch : public juce::Component
{
public:
    SegSwitch() { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    juce::StringArray labels;
    std::function<int()> getter;
    std::function<void (int)> setter;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    int segAt (int x) const;
};

//==============================================================================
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

