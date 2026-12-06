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
    constexpr const char* attackId    = "attack";
    constexpr const char* sustainId   = "sustain";
    constexpr const char* releaseId   = "release";
    constexpr const char* accentId    = "accent";
    constexpr const char* octaveId    = "octave";
    constexpr const char* subwaveId   = "subwave";
    constexpr const char* subvolId    = "subvolume";
    constexpr const char* lfoRateId   = "lforate";
    constexpr const char* lfoDepthId  = "lfodepth";
    constexpr const char* lfoDestId   = "lfodest";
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
    // a starting line inside C1..C2, one pitch per step
    static const int start[13] = { 24, 24, 26, 24, 28, 31, 24, 29, 24, 33, 31, 24, 36 };
    static const bool on[13]   = { true, false, true, true, false, true, false, true, true, false, true, false, true };
    static const bool acc[13]  = { false, false, false, true, false, true, false, false, true, false, false, false, false };

    for (int i = 0; i < numSteps; ++i)
    {
        stepPitch[(size_t) i].store (start[i]);
        stepActive[(size_t) i].store (on[i]);
        stepAcc[(size_t) i].store (acc[i]);
        stepSlide[(size_t) i].store (false);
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
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.55f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (envmodId, "ENV MOD",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.55f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (decayId, "DECAY",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.45f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (attackId, "ATTACK",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.05f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (sustainId, "SUSTAIN",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.22f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (releaseId, "RELEASE",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.16f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (accentId, "ACCENT",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.55f));
    layout.add (std::make_unique<juce::AudioParameterChoice> (octaveId, "OCTAVE",
                 juce::StringArray { "0", "+1" }, 0));
    layout.add (std::make_unique<juce::AudioParameterChoice> (subwaveId, "SUB OSC",
                 juce::StringArray { "SAW", "SQUARE", "TRI" }, 0));
    layout.add (std::make_unique<juce::AudioParameterFloat> (subvolId, "SUB VOL",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.35f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (lfoRateId, "LFO RATE",
                 juce::NormalisableRange<float> (0.05f, 18.0f, 0.01f), 2.2f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (lfoDepthId, "LFO DEPTH",
                 juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));
    layout.add (std::make_unique<juce::AudioParameterChoice> (lfoDestId, "LFO DEST",
                 juce::StringArray { "PITCH", "CUTOFF", "VOL" }, 1));
    layout.add (std::make_unique<juce::AudioParameterFloat> (driveId, "DRIVE",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.35f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (drywetId, "DRY / WET",
                 juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f));
    layout.add (std::make_unique<juce::AudioParameterBool> (seqId, "SECTION", false));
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
    ampAttackPhase = false;
    gate = false;
    stepAccentOn = false;
    stepCounter = 0;
    gateSamplesLeft = 0;
    currentStep.store (-1);
    smoothedCutoff = 200.0f;
    ladder.prepare (newSampleRate);
    scopeValue.store (0.0f);
}

void Ss303AudioProcessor::noteOn (int midiNote, bool accent)
{
    triggerNote.store (juce::jlimit (lowestNote, highestNote, midiNote));
    triggerAccent.store (accent);
    triggerSlide.store (false);
    triggerRequest.store (true);
}

void Ss303AudioProcessor::allNotesOff()
{
    allOffRequest.store (true);
}

void Ss303AudioProcessor::setStepActive (int step, bool state)
{
    if (step >= 0 && step < numSteps) stepActive[(size_t) step].store (state);
}

bool Ss303AudioProcessor::isStepActive (int step) const
{
    if (step < 0 || step >= numSteps) return false;
    return stepActive[(size_t) step].load();
}

void Ss303AudioProcessor::setStepPitch (int step, int midiNote)
{
    if (step >= 0 && step < numSteps)
        stepPitch[(size_t) step].store (juce::jlimit (lowestNote, highestNote, midiNote));
}

int Ss303AudioProcessor::getStepPitch (int step) const
{
    if (step < 0 || step >= numSteps) return lowestNote;
    return stepPitch[(size_t) step].load();
}

void Ss303AudioProcessor::setStepAccent (int step, bool state)
{
    if (step >= 0 && step < numSteps) stepAcc[(size_t) step].store (state);
}

bool Ss303AudioProcessor::isStepAccent (int step) const
{
    if (step < 0 || step >= numSteps) return false;
    return stepAcc[(size_t) step].load();
}

void Ss303AudioProcessor::setStepSlide (int step, bool state)
{
    if (step >= 0 && step < numSteps) stepSlide[(size_t) step].store (state);
}

bool Ss303AudioProcessor::isStepSlide (int step) const
{
    if (step < 0 || step >= numSteps) return false;
    return stepSlide[(size_t) step].load();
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
    const float attack      = getParamValue (attackId);
    const float sustain     = getParamValue (sustainId);
    const float release     = getParamValue (releaseId);
    const float accentAmt   = getParamValue (accentId);
    const float pitch       = getParamValue (pitchId);
    const float subVol      = getParamValue (subvolId);
    const float lfoRate     = getParamValue (lfoRateId);
    const float lfoDepth    = getParamValue (lfoDepthId);
    const int   lfoDest     = (int) getParamValue (lfoDestId);
    const float drive       = getParamValue (driveId);
    const float wet         = getParamValue (drywetId);
    const int   wave        = (int) getParamValue (waveformId);
    const int   subWave     = (int) getParamValue (subwaveId);
    const int   octaveSemis = 12 * (int) getParamValue (octaveId);
    const bool  holdOn      = getParamValue (holdId) > 0.5f;
    const bool  seqOn       = getParamValue (seqId) > 0.5f;
    const bool  slideGlobal = getParamValue (slideId) > 0.5f;
    const bool  accMaster   = getParamValue (accseqId) > 0.5f;

    const float tempo = juce::jmax (40.0f, getParamValue (tempoId));
    stepSamples = juce::jmax (1, (int) (sr * 60.0f / (tempo * 4.0f)));

    const int numSamples = buffer.getNumSamples();
    auto* outL = buffer.getWritePointer (0);
    auto* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;

    const float envDecay = std::exp (-1.0f / (float) (sr * (0.03 + decay * 0.45)));   // filter env
    const float ampDecay = std::exp (-1.0f / (float) (sr * (0.02 + decay * 0.30)));   // amp decay to sustain
    const float relDecay = std::exp (-1.0f / (float) (sr * 0.006));                   // hard stop, click free
    const float ampAtkInc = 1.0f / juce::jmax (1.0f, (float) sr * (0.002f + attack * attack * 0.32f));
    const float susLvl = juce::jlimit (0.0f, 1.0f, sustain);
    const float relLvl = std::exp (-1.0f / (float) (sr * (0.012 + release * release * 0.45)));
    if (ampAtkInc >= 1.0f) ampEnv = juce::jmax (ampEnv, 1.0f);
    const float baseHz   = 30.0f * std::pow (60.0f, cutoff);

    for (int i = 0; i < numSamples; ++i)
    {
        // ---- sequencer clock: one advance per step, first step after start
        if (seqOn)
        {
            if (! lastSeqOn)                              // switched on: fire step 0 now
            {
                currentStep.store (-1);
                stepCounter = stepSamples;
                lastSeqOn = true;
            }

            if (++stepCounter >= stepSamples)
            {
                stepCounter = 0;

                int next = currentStep.load (std::memory_order_relaxed) + 1;
                if (next >= numSteps) next = 0;
                currentStep.store (next);

                if (stepActive[(size_t) next].load())
                {
                    int note = stepPitch[(size_t) next].load() + octaveSemis + (int) std::round (pitch);
                    note = juce::jlimit (12, 84, note);
                    triggerNote.store (note);
                    triggerAccent.store (stepAcc[(size_t) next].load() || accMaster);
                    triggerSlide.store (stepSlide[(size_t) next].load() || slideGlobal);
                    triggerRequest.store (true);
                }
                else
                {
                    gate = false;                          // rest: let the gate close
                    fadingOut = true;
                }
            }
        }
        else if (lastSeqOn)
        {
            lastSeqOn = false;
            currentStep.store (-1);
            stepCounter = 0;
            gate = false;
            fadingOut = true;
        }

        if (allOffRequest.exchange (false))
        {
            gate = false;
            fadingOut = true;               // 6 ms fade, no click, no tail
            stepAccentOn = false;
        }

        if (triggerRequest.exchange (false))
        {
            const bool sl = triggerSlide.load();
            stepSlideOn = sl;
            if (! sl)
            {
                phase = 0.0f;
                subPhase = 0.0f;
            }
            env = 1.0f;
            ampAttackPhase = ampAtkInc < 0.995f;
            ampEnv = ampAttackPhase ? 0.0f : 1.0f;
            gate = true;
            fadingOut = false;
            stepAccentOn = triggerAccent.load();
            gateSamplesLeft = juce::jmax (1, (int) ((float) stepSamples * 0.9f));
            const int n = triggerNote.load();
            targetFreq = 440.0f * std::pow (2.0f, (float) (n - 69) / 12.0f);
            if (! sl) glideFreq = targetFreq;
        }

        if (gate && gateSamplesLeft > 0)
        {
            --gateSamplesLeft;
            if (gateSamplesLeft == 0) gate = holdOn;
        }

        env *= envDecay;

        if (fadingOut)
            ampEnv *= relDecay;                       // hard stop / rest: fast fade
        else if (gate)
        {
            if (ampAttackPhase)                       // ATTACK: linear rise to 1
            {
                ampEnv += ampAtkInc;
                if (ampEnv >= 1.0f) { ampEnv = 1.0f; ampAttackPhase = false; }
            }
            else                                      // DECAY: fall towards SUSTAIN
                ampEnv = susLvl + (ampEnv - susLvl) * ampDecay;
        }
        else
            ampEnv *= relLvl;                         // RELEASE

        if (ampEnv < 1.0e-4f) { ampEnv = 0.0f; ampAttackPhase = false; }

        const float glideCoeff = stepSlideOn ? 0.00045f : 0.02f;
        glideFreq += (targetFreq - glideFreq) * glideCoeff;

        vibPhase += juce::MathConstants<float>::twoPi * lfoRate / (float) sr;
        if (vibPhase > juce::MathConstants<float>::twoPi)
            vibPhase -= juce::MathConstants<float>::twoPi;
        const float lfo = std::sin (vibPhase);

        float freq = glideFreq;
        if (lfoDest == 0) freq *= 1.0f + lfo * lfoDepth * 0.11f;   // vibrato, ~±1.2 semitone
        freq = juce::jlimit (20.0f, (float) (sr * 0.45), freq);
        const float inc = juce::jlimit (0.0f, 0.49f, freq / (float) sr);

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

        const float ac = stepAccentOn ? accentAmt : 0.0f;
        float fc = baseHz * (1.0f + env * envMod * 6.0f) * (1.0f + ac * 1.5f);
        if (lfoDest == 1) fc *= 1.0f + lfo * lfoDepth * 0.55f;       // filter sweep
        fc = juce::jlimit (20.0f, 8000.0f, fc);
        smoothedCutoff += (fc - smoothedCutoff) * 0.35f;

        ladder.setCutoffHz (smoothedCutoff);
        ladder.setResonance (resonance);
        ladder.setDrive (1.0f + drive * 2.0f);

        float filtered = ladder.process (in);
        const float ampLfo = (lfoDest == 2) ? (1.0f - lfoDepth * 0.45f * (1.0f - lfo) * 0.5f) : 1.0f;
        filtered *= ampEnv * ampLfo * (stepAccentOn ? (1.0f + accentAmt * 0.9f) : 1.0f);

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
    auto state = apvts.copyState();
    auto pattern = state.getOrCreateChildWithName ("PATTERN", nullptr);

    pattern.setProperty ("steps", numSteps, nullptr);
    for (int i = 0; i < numSteps; ++i)
    {
        juce::String key ("s" + juce::String (i));
        pattern.setProperty (key + "p", stepPitch[(size_t) i].load(), nullptr);
        pattern.setProperty (key + "a", stepActive[(size_t) i].load(), nullptr);
        pattern.setProperty (key + "x", stepAcc[(size_t) i].load(), nullptr);
        pattern.setProperty (key + "l", stepSlide[(size_t) i].load(), nullptr);
    }

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void Ss303AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        apvts.replaceState (state);

        if (auto pattern = state.getChildWithName ("PATTERN"); pattern.isValid())
        {
            for (int i = 0; i < numSteps; ++i)
            {
                juce::String key ("s" + juce::String (i));
                if (pattern.hasProperty (key + "p")) setStepPitch  (i, (int) pattern[key + "p"]);
                if (pattern.hasProperty (key + "a")) setStepActive (i, (bool) pattern[key + "a"]);
                if (pattern.hasProperty (key + "x")) setStepAccent (i, (bool) pattern[key + "x"]);
                if (pattern.hasProperty (key + "l")) setStepSlide  (i, (bool) pattern[key + "l"]);
            }
        }
    }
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










