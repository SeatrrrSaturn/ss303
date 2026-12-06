#include "PluginEditor.h"

namespace
{
    constexpr int W = 900;
    constexpr int H = 600;

    const juce::Colour cBg     { 0xff16181a };
    const juce::Colour cPanel  { 0xff1c1e21 };
    const juce::Colour cRule   { 0xff2b2e32 };
    const juce::Colour cLabel  { 0xff9aa0a6 };
    const juce::Colour cBright { 0xffe6e3dc };
    const juce::Colour cAccent { 0xff35dfc6 };

    juce::String stepNoteName (int midi)
    {
        static const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        return juce::String (names[midi % 12]) + juce::String (midi / 12 - 1);
    }
}

//==============================================================================
Ss303AudioProcessorEditor::Ss303AudioProcessorEditor (Ss303AudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lookAndFeel);
    setSize (W, H);

    knobSpecs = {
        { "cutoff",    "CUTOFF",   148, 152, 104, true  },
        { "resonance", "RESONANCE",300, 152,  84, true  },
        { "decay",     "DECAY",    436, 152,  70, true  },
        { "envmod",    "ENV MOD",   68, 258,  50, false },
        { "accent",    "ACCENT",   140, 258,  50, false },
        { "pitch",     "PITCH",    212, 258,  50, false },
        { "attack",    "ATTACK",   284, 258,  50, false },
        { "sustain",   "SUSTAIN",  356, 258,  50, false },
        { "release",   "RELEASE",  428, 258,  50, false },

        { "subvolume", "SUB VOL",  610, 168,  52, false },
        { "drive",     "DRIVE",    716, 168,  52, true  },
        { "drywet",    "DRY / WET",822, 168,  52, false },
        { "lforate",   "LFO RATE", 622, 262,  46, false },
        { "lfodepth",  "LFO DEPTH",706, 262,  46, false },

        { "tempo",     "TEMPO",    552, 410, 104, true  },
    };

    buildKnobs();

    waveSwitch = std::make_unique<WaveSwitch>();
    waveSwitch->isSquare = [this] { return processor.getParamValue ("waveform") > 0.5f; };
    waveSwitch->onChange = [this] (bool sq)
    {
        if (auto* par = processor.apvts.getParameter ("waveform"))
            par->setValueNotifyingHost (sq ? 1.0f : 0.0f);
        repaint();
    };
    addAndMakeVisible (*waveSwitch);

    // ---- step grid ---------------------------------------------------------
    stepGrid = std::make_unique<StepGrid>();
    stepGrid->isStepActive = [this] (int s) { return processor.isStepActive (s); };
    stepGrid->isStepAccent = [this] (int s) { return processor.isStepAccent (s); };
    stepGrid->pitchOf      = [this] (int s) { return processor.getStepPitch (s); };

    stepGrid->onSetPitch = [this] (int s, int note)
    {
        // a hit on the armed cell of the same pitch disarms the step
        if (processor.isStepActive (s) && processor.getStepPitch (s) == note)
        {
            processor.setStepActive (s, false);
            return;
        }
        processor.setStepPitch (s, note);
        processor.setStepActive (s, true);
        auditionStep (s);
    };
    stepGrid->onDragPitch = [this] (int s, int note)
    {
        processor.setStepPitch (s, note);
        processor.setStepActive (s, true);
    };
    stepGrid->onToggleActive = [this] (int s)
    {
        processor.setStepActive (s, ! processor.isStepActive (s));
    };
    stepGrid->onToggleAccent = [this] (int s)
    {
        processor.setStepAccent (s, ! processor.isStepAccent (s));
    };
    addAndMakeVisible (*stepGrid);

    auto makeToggle = [this] (std::unique_ptr<MiniRotary>& c, const juce::String& id, bool isRed)
    {
        c = std::make_unique<MiniRotary>();
        c->red = isRed;
        c->getter = [this, id] { return processor.getParamValue (id) > 0.5f; };
        c->setter = [this, &c, id] (bool v)
        {
            if (auto* par = processor.apvts.getParameter (id))
                par->setValueNotifyingHost (v ? 1.0f : 0.0f);
            if (c != nullptr) c->repaint();
        };
        addAndMakeVisible (*c);
    };
    makeToggle (seqT, "seq", true);
    makeToggle (acctT, "accseq", false);
    makeToggle (slideT, "slide", false);
    makeToggle (holdT, "hold", false);

    auto makeSeg = [this] (std::unique_ptr<SegSwitch>& c, const juce::String& id, juce::StringArray labs)
    {
        c = std::make_unique<SegSwitch>();
        c->labels = labs;
        c->getter = [this, id] { return (int) processor.getParamValue (id); };
        c->setter = [this, &c, id] (int idx)
        {
            const int n = juce::jmax (1, c->labels.size());
            if (auto* par = processor.apvts.getParameter (id))
                par->setValueNotifyingHost ((float) (idx + 0.5f) / (float) n);
            if (c != nullptr) c->repaint();
        };
        addAndMakeVisible (*c);
    };
    makeSeg (octaveSw, "octave", juce::StringArray { "0", "+1" });
    makeSeg (destSw,   "lfodest", juce::StringArray { "PITCH", "CUT", "VOL" });

    startTimerHz (30);
    resized();
}

Ss303AudioProcessorEditor::~Ss303AudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void Ss303AudioProcessorEditor::auditionStep (int step)
{
    processor.noteOn (processor.getStepPitch (step), processor.isStepAccent (step));
}

void Ss303AudioProcessorEditor::buildKnobs()
{
    for (auto& spec : knobSpecs)
    {
        auto* s = sliders.add (new juce::Slider());
        s->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s->setRotaryParameters (juce::MathConstants<float>::pi * 1.18f,
                                juce::MathConstants<float>::pi * 2.82f, true);
        s->setMouseDragSensitivity (170);
        s->setDoubleClickReturnValue (true, 0.5);
        if (spec.cyan) s->setComponentID ("cyan");
        addAndMakeVisible (s);
        attachments.add (new juce::AudioProcessorValueTreeState::SliderAttachment (
            processor.apvts, spec.paramId, *s));
    }
}

//==============================================================================
void Ss303AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (cBg);

    g.setColour (cPanel);
    g.fillRoundedRectangle (10.0f, 10.0f, (float) W - 20.0f, (float) H - 20.0f, 4.0f);
    g.setColour (cRule);
    g.drawRoundedRectangle (10.5f, 10.5f, (float) W - 21.0f, (float) H - 21.0f, 4.0f, 1.0f);

    g.setColour (cBright);
    g.setFont (juce::Font (juce::FontOptions (17.0f).withStyle ("Bold")));
    g.drawText ("ss303", 30, 24, 150, 24, juce::Justification::centredLeft);

    g.setColour (cLabel);
    g.setFont (juce::Font (juce::FontOptions (9.0f)));
    g.drawText ("Seater Saturn", 30, 46, 150, 14, juce::Justification::centredLeft);

    g.setColour (cRule);
    g.drawHorizontalLine (70, 30.0f, (float) W - 30.0f);

    g.setColour (cLabel);
    g.setFont (juce::Font (juce::FontOptions (9.5f)));
    g.drawText ("TONE", 30, 80, 120, 14, juce::Justification::centredLeft);
    g.drawText ("SOURCE", 500, 80, 150, 14, juce::Justification::centredLeft);

    g.setColour (cRule);
    g.drawVerticalLine (474, 76.0f, 316.0f);
    g.drawHorizontalLine (222, 496.0f, (float) W - 30.0f);

    for (const auto& spec : knobSpecs)
    {
        const bool tempoKnob = juce::String (spec.paramId) == "tempo";
        g.setColour (spec.cyan ? cLabel.brighter (0.25f) : cLabel);
        g.setFont (juce::Font (juce::FontOptions (spec.size >= 84 ? 10.0f : 8.6f)));
        g.drawText (spec.label,
                    spec.cx - 60, spec.cy + spec.size / 2 + 4, 120, 12,
                    juce::Justification::centred);

        if (tempoKnob)
        {
            const float bpm = processor.getParamValue ("tempo");
            g.setColour (cBright);
            g.setFont (juce::Font (juce::FontOptions (13.0f)));
            g.drawText (juce::String (bpm, 1) + " BPM",
                        spec.cx - 60, spec.cy + spec.size / 2 + 20, 120, 18,
                        juce::Justification::centred);
        }
    }

    g.setColour (cLabel);
    g.setFont (juce::Font (juce::FontOptions (8.6f)));
    g.setColour (cLabel);
    g.setFont (juce::Font (juce::FontOptions (8.2f)));
    g.drawText ("MODULATION", 30, 228, 200, 12, juce::Justification::centredLeft);
    g.setColour (cLabel.withAlpha (0.85f));
    g.drawText ("AMP ENVELOPE", 254, 228, 220, 12, juce::Justification::centredLeft);
    g.setColour (cRule);
    g.drawVerticalLine (244, 232.0f, 292.0f);

    g.setColour (cLabel);
    g.setFont (juce::Font (juce::FontOptions (8.6f)));
    g.drawText ("WAVE", 500, 100, 90, 12, juce::Justification::centredLeft);
    g.drawText ("OCTAVE", 500, 230, 88, 12, juce::Justification::centred);
    g.drawText ("LFO DEST", 768, 230, 100, 12, juce::Justification::centred);

    // ---- sequencer ---------------------------------------------------------
    g.setColour (cRule);
    g.drawHorizontalLine (324.0f, 30.0f, (float) W - 30.0f);

    g.setColour (cBright);
    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    g.drawText ("SEQUENCER", 30, 328, 130, 14, juce::Justification::centredLeft);

    g.setColour (cLabel);
    g.setFont (juce::Font (juce::FontOptions (8.6f)));
    g.drawText ("13 STEPS  /  C1 - C2", 122, 328, 220, 14, juce::Justification::centredLeft);

    // toggle lane labels
    g.setColour (cLabel);
    g.setFont (juce::Font (juce::FontOptions (8.4f)));
    g.drawText ("SEQ",   622, 364, 46, 12, juce::Justification::centred);
    g.drawText ("ACC",   684, 364, 46, 12, juce::Justification::centred);
    g.drawText ("SLIDE", 746, 364, 46, 12, juce::Justification::centred);
    g.drawText ("HOLD",  808, 364, 46, 12, juce::Justification::centred);

    // step readout
    const int step = processor.getCurrentStep();
    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    if (step >= 0)
    {
        const int note = processor.getStepPitch (step);
        g.setColour (cAccent);
        g.drawText ("STEP " + juce::String (step + 1).paddedLeft ('0', 2),
                    620, 508, 110, 16, juce::Justification::centredLeft);

        g.setColour (cBright);
        g.drawText (stepNoteName (note),
                    730, 508, 90, 16, juce::Justification::centredLeft);

        if (processor.isStepAccent (step))
        {
            g.setColour (juce::Colour (0xffe8a13c));
            g.drawText ("ACC", 820, 508, 50, 16, juce::Justification::centredLeft);
        }
    }
    else
    {
        g.setColour (cLabel);
        g.drawText ("STEP --", 620, 508, 110, 16, juce::Justification::centredLeft);
    }

    g.setColour (cLabel);
    g.setFont (juce::Font (juce::FontOptions (8.2f)));
    g.drawText ("click a cell: pitch + arm   |   click the armed cell: rest   |   header: arm / disarm   |   ACC lane: accent",
                30, 548, 500, 12, juce::Justification::centredLeft);

    g.setColour (cRule);
    g.drawHorizontalLine (570.0f, 30.0f, (float) W - 30.0f);
    g.setColour (cLabel.withAlpha (0.6f));
    g.setFont (juce::Font (juce::FontOptions (8.0f)));
    g.drawText ("4-pole diode ladder  /  Newton + cached jacobian",
                30, 574.0f, 320, 12, juce::Justification::centredLeft);
    g.drawText ("1.0.0", (float) W - 90.0f, 574.0f, 60, 12, juce::Justification::centredRight);
}

//==============================================================================
void Ss303AudioProcessorEditor::resized()
{
    for (int i = 0; i < knobSpecs.size(); ++i)
    {
        const auto& s = knobSpecs[(size_t) i];
        if (i < sliders.size())
            sliders[i]->setBounds (s.cx - s.size / 2, s.cy - s.size / 2, s.size, s.size);
    }

    if (waveSwitch != nullptr)
        waveSwitch->setBounds (500, 116, 96, 26);

    if (octaveSw != nullptr) octaveSw->setBounds (500, 244, 88, 26);
    if (destSw != nullptr)   destSw->setBounds (768, 244, 100, 26);

    if (stepGrid != nullptr)
        stepGrid->setBounds (30, 344, 410, 202);

    const int ty = 380;
    if (seqT != nullptr)   seqT->setBounds (622, ty, 46, 48);
    if (acctT != nullptr)  acctT->setBounds (684, ty, 46, 48);
    if (slideT != nullptr) slideT->setBounds (746, ty, 46, 48);
    if (holdT != nullptr)  holdT->setBounds (808, ty, 46, 48);
}

//==============================================================================
void Ss303AudioProcessorEditor::timerCallback()
{
    const int step = processor.getCurrentStep();
    if (step != lastStep)
    {
        lastStep = step;
        if (stepGrid != nullptr)
        {
            stepGrid->currentStep = step;
            stepGrid->repaint();
        }
        repaint();
    }

    if (waveSwitch != nullptr) waveSwitch->repaint();
    if (seqT != nullptr) seqT->repaint();
    if (acctT != nullptr) acctT->repaint();
    if (slideT != nullptr) slideT->repaint();
    if (holdT != nullptr) holdT->repaint();
    if (octaveSw != nullptr) octaveSw->repaint();
    if (destSw != nullptr) destSw->repaint();
}



