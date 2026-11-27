#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace ss
{
    // palette sampled from the reference art --------------------------------
    inline juce::Colour panelTop   { 0xffd3d1cc };
    inline juce::Colour panelMid   { 0xffc2c0bb };
    inline juce::Colour panelBot   { 0xffaeaca7 };
    inline juce::Colour panelEdge  { 0xff100d07 };
    inline juce::Colour ink        { 0xff221f1c };
    inline juce::Colour inkSoft    { 0xff5b5750 };
    inline juce::Colour mint       { 0xff35dfc6 };
    inline juce::Colour cyan       { 0xff35dfc6 };
    inline juce::Colour ledRed     { 0xffe8262f };
    inline juce::Colour ledOff     { 0xff3a1216 };
    inline juce::Colour darkBg     { 0xff121110 };
    inline juce::Colour darkPanel  { 0xff1b1a19 };
    inline juce::Colour darkLine   { 0xff2a2724 };
    inline juce::Colour cellOff    { 0xffb8b5b0 };
    inline juce::Colour cellOffTop { 0xffd0cec9 };
    inline juce::Colour textLight  { 0xffe8e6e1 };
    inline juce::Colour textDim    { 0xff9d9a94 };

    inline juce::Font labelFont (float h, bool bold = true)
    {
        return juce::Font (juce::FontOptions ("Segoe UI", h, bold ? juce::Font::bold : juce::Font::plain));
    }
}

class Ss303LookAndFeel : public juce::LookAndFeel_V4
{
public:
    Ss303LookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool isHighlighted, bool isDown) override;

    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
};
