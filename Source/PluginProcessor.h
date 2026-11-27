#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>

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
    static constexpr int numKeys = 15;

    void noteOn (int midiNote, bool accent);
    void allNotesOff();

    void setStepActive (int step, bool state);
    bool isStepActive (int step) const;
    int  getKeyNote (int step) const;
    int  getCurrentStep() const { return currentStep.load (std::memory_order_relaxed); }
    float getScopeValue() const { return scopeValue.load (std::memory_order_relaxed); }
    juce::String getPatternName() const;
    void cyclePattern (int delta);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    std::array<std::atomic<bool>, numKeys> stepActive {};
    std::array<int, numKeys> stepNotes {};

    std::atomic<int> currentStep { 0 };
    std::atomic<float> scopeValue { 0.0f };

    double sr = 44100.0;
    float phase = 0.0f, subPhase = 0.0f, vibPhase = 0.0f;
    float env = 0.0f, ampEnv = 0.0f;
    float glideFreq = 200.0f, targetFreq = 200.0f;
    bool gate = false;
    int gateSamplesLeft = 0;
    int stepSamples = 11025, stepCounter = 0;
    float smoothedCutoff = 200.0f;
    float z1 = 0.0f, z2 = 0.0f;

    std::atomic<bool> triggerRequest { false };
    std::atomic<int>  triggerNote { 60 };
    std::atomic<bool> triggerAccent { false };
    std::atomic<bool> allOffRequest { false };

    int patternIndex = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Ss303AudioProcessor)
};
