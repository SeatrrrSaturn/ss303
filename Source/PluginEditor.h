#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "Ss303LookAndFeel.h"
#include "Ss303Components.h"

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
    void auditionStep (int step);

    struct KnobSpec
    {
        const char* paramId;
        const char* label;
        int cx, cy, size;
        bool cyan;
    };

    Ss303AudioProcessor& processor;
    Ss303LookAndFeel lookAndFeel;

    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> attachments;

    std::unique_ptr<WaveSwitch> waveSwitch;
    std::unique_ptr<StepGrid> stepGrid;
    std::unique_ptr<MiniRotary> seqT, acctT, slideT, holdT;
    std::unique_ptr<SegSwitch> octaveSw, destSw;

    std::vector<KnobSpec> knobSpecs;
    int lastStep = -2;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Ss303AudioProcessorEditor)
};

