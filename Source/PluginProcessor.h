#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include "Circuit303.h"

class Ss303AudioProcessor : public juce::AudioProcessor
{
public:
    Ss303AudioProcessor();
    ~Ss303AudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "ss303"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "ss303"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    //==============================================================================
    juce::AudioProcessorValueTreeState apvts;
    float getParamValue (const juce::String& id) const;

    //==============================================================================
    static constexpr int numSteps  = 13;          // 13 steps
    static constexpr int lowestNote = 24;         // C1
    static constexpr int highestNote = 36;        // C2
    static constexpr int numPitches = highestNote - lowestNote + 1;

    void noteOn (int midiNote, bool accent);
    void allNotesOff();

    void setStepActive (int step, bool state);
    bool isStepActive (int step) const;
    void setStepPitch (int step, int midiNote);
    int  getStepPitch (int step) const;
    void setStepAccent (int step, bool state);
    bool isStepAccent (int step) const;
    void setStepSlide (int step, bool state);
    bool isStepSlide (int step) const;

    int  getCurrentStep() const { return currentStep.load (std::memory_order_relaxed); }
    float getScopeValue() const { return scopeValue.load (std::memory_order_relaxed); }
    juce::String getPatternName() const;
    void cyclePattern (int delta);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    std::array<std::atomic<bool>, numSteps> stepActive {};
    std::array<std::atomic<int>,  numSteps> stepPitch {};
    std::array<std::atomic<bool>, numSteps> stepAcc {};
    std::array<std::atomic<bool>, numSteps> stepSlide {};

    std::atomic<int> currentStep { -1 };
    std::atomic<float> scopeValue { 0.0f };

    double sr = 44100.0;
    float phase = 0.0f, subPhase = 0.0f, vibPhase = 0.0f;
    float env = 0.0f, ampEnv = 0.0f;
    bool  ampAttackPhase = false;
    float glideFreq = 200.0f, targetFreq = 200.0f;
    bool gate = false;
    bool stepAccentOn = false;
    bool stepSlideOn = false;
    bool fadingOut = false;
    bool lastSeqOn = false;
    int gateSamplesLeft = 0;
    int stepSamples = 11025, stepCounter = 0;
    float smoothedCutoff = 200.0f;
    DiodeLadder303 ladder;

    std::atomic<bool> triggerRequest { false };
    std::atomic<int>  triggerNote { 60 };
    std::atomic<bool> triggerAccent { false };
    std::atomic<bool> triggerSlide { false };
    std::atomic<bool> allOffRequest { false };

    int patternIndex = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Ss303AudioProcessor)
};


