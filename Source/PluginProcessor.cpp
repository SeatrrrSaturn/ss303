#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr const char* waveformId  = "waveform";
    constexpr const char* pitchId     = "pitch";
    constexpr const char* cutoffId    = "cutoff";
    constexpr const char* resonanceId = "resonance";
    constexpr const char* envmodId    = "envmod";
    constexpr const char* decayId     = "decay";
    constexpr const char* accentId    = "accent";
    constexpr const char* octaveId    = "octave";
    constexpr const char* subwaveId   = "subwave";
    constexpr const char* subvolId    = "subvolume";
    constexpr const char* vibSpeedId  = "vibspeed";
    constexpr const char* vibAmtId    = "vibamount";
    constexpr const char* driveId     = "drive";
    constexpr const char* drywetId    = "drywet";
    constexpr const char* seqId       = "seq";
    constexpr const char* arpId       = "arp";
    constexpr const char* extId       = "ext";
    constexpr const char* slideId     = "slide";
    constexpr const char* accseqId    = "accseq";
    constexpr const char* vibseqId    = "vibseq";
    constexpr const char* holdId      = "hold";
    constexpr const char* tempoId     = "tempo";

    const char* patternNames[] = { "Carbon Based", "Acid Rain", "Deep Squelch", "Neon 303", "Bass Grease" };
}

//==============================================================================
Ss303AudioProcessor::Ss303AudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ss303", createLayout())
{

    static const int notes[15] = { 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62 };

    for (int i = 0; i < numKeys; ++i)
    {
        stepActive[(size_t) i].store (i == 3 || i == 5 || i == 10 || i == 12);
        stepNotes[(size_t) i] = notes[i];
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout Ss303AudioProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<juce::AudioParameterChoice> (waveformId, "WAVEFORM",
                 juce::StringArray { "SAW", "SQUARE" }, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (pitchId, "PITCH",
                 juce::NormalisableRange<float> (-12.0f, 12.0f, 0.01f), 0.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (cutoffId, "CUTOFF",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.32f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (resonanceId, "RESONANCE",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.66f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (envmodId, "ENV MOD",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.55f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (decayId, "DECAY",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.45f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (accentId, "ACCENT",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.55f));
    layout.add (std::make_unique<juce::AudioParameterChoice> (octaveId, "OCTAVE",
                 juce::StringArray { "-2", "-1", "0" }, 2));
    layout.add (std::make_unique<juce::AudioParameterChoice> (subwaveId, "SUB OSC",
                 juce::StringArray { "SAW", "SQUARE", "TRI" }, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (subvolId, "SUB VOL",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.35f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (vibSpeedId, "VIB SPEED",
                 juce::NormalisableRange<float> (0.2f, 12.0f, 0.01f), 5.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (vibAmtId, "VIB AMOUNT",
                 juce::NormalisableRange<float> (0.0f, 0.5f, 0.001f), 0.08f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (driveId, "DRIVE",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.35f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (drywetId, "DRY / WET",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f));
    layout.add (std::make_unique<juce::AudioParameterBool> (seqId, "SEQ", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (arpId, "ARP", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (extId, "EXT", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (slideId, "SLIDE", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (accseqId, "ACCENT SEQ", true));
    layout.add (std::make_unique<juce::AudioParameterBool> (vibseqId, "VIBRATO SEQ", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (holdId, "HOLD", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> (tempoId, "TEMPO",
                 juce::NormalisableRange<float> (40.0f, 240.0f, 0.01f), 130.0f));

    return layout;
}

float Ss303AudioProcessor::getParamValue (const juce::String& id) const
{
    if (auto* p = apvts.getRawParameterValue (id))
        return p->load();
    return 0.0f;
}

juce::String Ss303AudioProcessor::getPatternName() const
{
    return patternNames[(size_t) juce::jlimit (0, 4, patternIndex)];
}

void Ss303AudioProcessor::cyclePattern (int delta)
{
    patternIndex = juce::jlimit (0, 4, patternIndex + delta);
}

//==============================================================================
void Ss303AudioProcessor::prepareToPlay (double newSampleRate, int)
{
    sr = newSampleRate;
    phase = subPhase = vibPhase = 0.0f;
    env = ampEnv = 0.0f;
    gate = false;
    stepCounter = 0;
    z1 = z2 = 0.0f;
    smoothedCutoff = 200.0f;
    scopeValue.store (0.0f);
}

void Ss303AudioProcessor::noteOn (int midiNote, bool accent)
{
    triggerNote.store (midiNote);
    triggerAccent.store (accent);
    triggerRequest.store (true);
}

void Ss303AudioProcessor::allNotesOff()
{
    allOffRequest.store (true);
}

void Ss303AudioProcessor::setStepActive (int step, bool state)
{
    if (step >= 0 && step < numKeys) stepActive[(size_t) step].store (state);
}

bool Ss303AudioProcessor::isStepActive (int step) const
{
    if (step < 0 || step >= numKeys) return false;
    return stepActive[(size_t) step].load();
}

int Ss303AudioProcessor::getKeyNote (int step) const
{
    if (step < 0 || step >= numKeys) return 48;
    return stepNotes[(size_t) step];
}

//==============================================================================
void Ss303AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        if (msg.isNoteOn())       noteOn (msg.getNoteNumber(), msg.getVelocity() > 96);
        else if (msg.isNoteOff()) allOffRequest.store (true);
    }

    const float cutoff      = getParamValue (cutoffId);
    const float resonance   = getParamValue (resonanceId);
    const float envMod      = getParamValue (envmodId);
    const float decay       = getParamValue (decayId);
    const float accentAmt   = getParamValue (accentId);
    const float pitch       = getParamValue (pitchId);
    const float subVol      = getParamValue (subvolId);
    const float vibSpeed    = getParamValue (vibSpeedId);
    const float vibAmt      = getParamValue (vibAmtId);
    const float drive       = getParamValue (driveId);
    const float wet         = getParamValue (drywetId);
    const int   wave        = (int) getParamValue (waveformId);
    const int   subWave     = (int) getParamValue (subwaveId);
    const int   octaveSemis = (int) getParamValue (octaveId) - 2;
    const bool  holdOn      = getParamValue (holdId) > 0.5f;
    const bool  seqOn       = getParamValue (seqId) > 0.5f;

    const float tempo = juce::jmax (40.0f, getParamValue (tempoId));
    stepSamples = (int) (sr * 60.0f / (tempo * 4.0f));

    const int numSamples = buffer.getNumSamples();
    auto* outL = buffer.getWritePointer (0);
    auto* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;

    const float envDecay = std::exp (-1.0f / (float) (sr * (0.03 + decay * 0.45)));
    const float ampDecay = std::exp (-1.0f / (float) (sr * (0.05 + decay * 0.35)));
    const float baseHz   = 30.0f * std::pow (60.0f, cutoff);

    for (int i = 0; i < numSamples; ++i)
    {
        if (++stepCounter >= stepSamples)
        {
            stepCounter = 0;
            if (seqOn)
            {
                const int next = (currentStep.load (std::memory_order_relaxed) + 1) % numKeys;
                currentStep.store (next);
                if (stepActive[(size_t) next].load())
                {
                    triggerNote.store (stepNotes[(size_t) next] + octaveSemis * 12 + (int) std::round (pitch));
                    triggerAccent.store (getParamValue (accseqId) > 0.5f);
                    triggerRequest.store (true);
                }
            }
        }

        if (allOffRequest.exchange (false))
        {
            gate = false;
            ampEnv = 0.0f;
            env = 0.0f;
        }

        bool accented = false;
        if (triggerRequest.exchange (false))
        {
            phase = 0.0f;
            subPhase = 0.0f;
            env = 1.0f;
            ampEnv = 1.0f;
            gate = true;
            accented = triggerAccent.load();
            const int n = triggerNote.load();
            targetFreq = 440.0f * std::pow (2.0f, (float) (n - 69) / 12.0f);
        }

        if (gate)
            gateSamplesLeft = stepSamples > 0 ? (int) ((float) stepSamples * 0.88f) : (int) (sr * 0.05f);

        if (gateSamplesLeft > 0) --gateSamplesLeft;
        else                     gate = holdOn;

        env    *= envDecay;
        ampEnv *= ampDecay;
        glideFreq += (targetFreq - glideFreq) * 0.0045f;

        vibPhase += juce::MathConstants<float>::twoPi * vibSpeed / (float) sr;
        if (vibPhase > juce::MathConstants<float>::twoPi)
            vibPhase -= juce::MathConstants<float>::twoPi;
        const float vib = std::sin (vibPhase) * vibAmt;

        const float freq = glideFreq * (1.0f + vib * 0.02f);
        const float inc  = juce::jlimit (0.0f, 0.49f, freq / (float) sr);

        phase += inc;
        if (phase >= 1.0f) phase -= 1.0f;

        const float osc = (wave == 0) ? (2.0f * phase - 1.0f)
                                      : (phase < 0.5f ? 1.0f : -1.0f);

        subPhase += inc * 0.5f;
        if (subPhase >= 1.0f) subPhase -= 1.0f;

        float sub = 0.0f;
        if (subWave == 0)      sub = 2.0f * subPhase - 1.0f;
        else if (subWave == 1) sub = subPhase < 0.5f ? 1.0f : -1.0f;
        else                   sub = 1.0f - 4.0f * std::abs (subPhase - 0.5f);

        const float in = osc + sub * subVol * 0.6f;

        const float ac = accented ? accentAmt : 0.0f;
        float fc = baseHz * (1.0f + env * envMod * 6.0f) * (1.0f + ac * 1.5f);
        fc = juce::jlimit (20.0f, 8000.0f, fc);
        smoothedCutoff += (fc - smoothedCutoff) * 0.35f;

        const float g  = std::tan (juce::MathConstants<float>::pi * smoothedCutoff / (float) sr);
        const float k  = 1.0f / (0.7f + resonance * 12.0f);
        const float a1 = 1.0f / (1.0f + g * (g + k));
        const float a2 = g * a1;
        const float a3 = g * a2;

        const float v3 = in - z2;
        const float v1 = a1 * z1 + a2 * v3;
        const float v2 = z2 + a2 * z1 + a3 * v3;
        z1 = 2.0f * v1 - z1;
        z2 = 2.0f * v2 - z2;

        float filtered = v2 * (1.0f + resonance * 1.8f);
        filtered *= ampEnv * (accented ? (1.0f + accentAmt * 0.9f) : 1.0f);

        const float drv = 1.0f + drive * 12.0f;
        float shaped = std::tanh (filtered * drv) / (1.0f + drive * 3.0f);
        shaped *= 0.9f;

        const float outSample = filtered * (1.0f - wet) + shaped * wet;

        outL[i] = outSample;
        if (outR != nullptr) outR[i] = outSample;

        scopeValue.store (std::abs (shaped), std::memory_order_relaxed);
    }
}

//==============================================================================
void Ss303AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void Ss303AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
juce::AudioProcessorEditor* Ss303AudioProcessor::createEditor()
{
    return new Ss303AudioProcessorEditor (*this);
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Ss303AudioProcessor();
}
