#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "Ss303LookAndFeel.h"
#include "Ss303Components.h"
#include "GuiImage.h"

class Ss303AudioProcessorEditor : public juce::AudioProcessorEditor,
                                  private juce::Timer
{
public:
    explicit Ss303AudioProcessorEditor (Ss303AudioProcessor&);
    ~Ss303AudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void buildKnobs();
    void drawMetalPanel (juce::Graphics&, juce::Rectangle<int> area,
                         juce::Colour top, juce::Colour mid, juce::Colour bot);
    void drawDivider (juce::Graphics&, int x, int top, int bottom);

    struct KnobSpec
    {
        const char* paramId;
        const char* label;
        int cx, cy, size;
        bool cyan;
        int labelY;
        int labelH;
        int labelX;
        int labelW;
    };

    Ss303AudioProcessor& processor;
    Ss303LookAndFeel lookAndFeel;

    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> attachments;
    juce::OwnedArray<PianoKey> keys;

    std::unique_ptr<WaveSwitch>  waveSwitch;
    std::unique_ptr<LedScope>    scope;
    std::unique_ptr<PatternBox>  patternBox;
    std::unique_ptr<MiniRotary>  seqT, arpT, extT;
    std::unique_ptr<StripToggle> slideT, accentT, vibT;
    juce::TextButton             holdButton;

    std::vector<KnobSpec> knobSpecs;
    int lastStep = -1;
    juce::Image artwork;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Ss303AudioProcessorEditor)
};
