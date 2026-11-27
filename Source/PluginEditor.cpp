#include "PluginEditor.h"

namespace
{
    constexpr int W = 1040;
    constexpr int H = 540;

    const char* noteNames[15] = { "C", "C/#", "D", "D/#", "E", "F", "F/#", "G", "G/#", "A", "A/#", "B", "C", "", "" };

    juce::Colour cInk   { 0xff221f1c };
    juce::Colour cInk2  { 0xff5b5750 };
    juce::Colour cCyan  { 0xff35dfc6 };
    juce::Colour cKey1  { 0xffbab8b3 };
    juce::Colour cKey2  { 0xff9c9a95 };
}

//==============================================================================
Ss303AudioProcessorEditor::Ss303AudioProcessorEditor (Ss303AudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lookAndFeel);
    setSize (W, H);

    {
        juce::MemoryBlock pngData;
        juce::MemoryOutputStream mos (pngData, false);
        juce::Base64::convertFromBase64 (mos, juce::String::fromUTF8 (ssgui::pngBase64));
        mos.flush();
        if (pngData.getSize() > 0)
            artwork = juce::ImageFileFormat::loadFrom (pngData.getData(), pngData.getSize());
    }

    knobSpecs = {
        { "pitch",     "PITCH",      297,  86, 68, false, 30, 14, 247, 100 },
        { "cutoff",    "CUTOFF",     394,  86, 68, true,  30, 14, 344, 100 },
        { "resonance", "RESONANCE",  491,  86, 68, true,  30, 14, 436, 110 },
        { "envmod",    "ENV MOD",    588,  86, 68, true,  30, 14, 538, 100 },
        { "decay",     "DECAY",      684,  86, 68, true,  30, 14, 634, 100 },
        { "accent",    "ACCENT",     780,  86, 68, true,  30, 14, 730, 100 },

        { "octave",    "OCTAVE",     110, 235, 70, false, 176, 14,  62,  80 },
        { "subwave",   "WAVEFORM",   215, 235, 70, false, 186, 12, 168,  90 },
        { "subvolume", "VOLUME",     345, 235, 70, true,  186, 12, 298,  90 },
        { "vibspeed",  "SPEED",      465, 235, 70, false, 186, 12, 420,  90 },
        { "vibamount", "AMOUNT",     600, 235, 70, true,  186, 12, 555,  90 },
        { "drive",     "DRIVE",      760, 235, 70, false, 186, 12, 715,  90 },
        { "drywet",    "DRY / WET",  985, 235, 68, true,  186, 12, 940,  90 },
    };

    buildKnobs();

    // ---- waveform switch --------------------------------------------------
    waveSwitch = std::make_unique<WaveSwitch>();
    waveSwitch->isSquare = [this] { return processor.getParamValue ("waveform") > 0.5f; };
    waveSwitch->onChange = [this] (bool sq)
    {
        if (auto* par = processor.apvts.getParameter ("waveform"))
            par->setValueNotifyingHost (sq ? 1.0f : 0.0f);
    };
    addAndMakeVisible (*waveSwitch);

    // ---- distortion scope --------------------------------------------------
    scope = std::make_unique<LedScope>();
    addAndMakeVisible (*scope);

    // ---- pattern box -------------------------------------------------------
    patternBox = std::make_unique<PatternBox>();
    patternBox->getName = [this] { return processor.getPatternName(); };
    patternBox->onCycle = [this] (int d) { processor.cyclePattern (d); };
    addAndMakeVisible (*patternBox);

    // ---- hold --------------------------------------------------------------
    holdButton.setButtonText ("");
    holdButton.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    holdButton.onClick = [this]
    {
        if (auto* par = processor.apvts.getParameter ("hold"))
            par->setValueNotifyingHost (par->getValue() > 0.5f ? 0.0f : 1.0f);
        repaint();
    };
    addAndMakeVisible (holdButton);

    // ---- SEQ / ARP / EXT ----------------------------------------------------
    auto makeRotary = [this] (std::unique_ptr<MiniRotary>& c, const juce::String& id, bool isRed)
    {
        c = std::make_unique<MiniRotary>();
        c->red = isRed;
        c->getter = [this, id] { return processor.getParamValue (id) > 0.5f; };
        c->setter = [this, id] (bool v)
        {
            if (auto* par = processor.apvts.getParameter (id))
                par->setValueNotifyingHost (v ? 1.0f : 0.0f);
        };
        addAndMakeVisible (*c);
    };
    makeRotary (seqT, "seq", false);
    makeRotary (arpT, "arp", true);
    makeRotary (extT, "ext", false);

    // ---- SLIDE / ACCENT / VIBRATO ------------------------------------------
    auto makeStrip = [this] (std::unique_ptr<StripToggle>& c, const juce::String& id, bool isRed)
    {
        c = std::make_unique<StripToggle>();
        c->red = isRed;
        c->getter = [this, id] { return processor.getParamValue (id) > 0.5f; };
        c->setter = [this, id] (bool v)
        {
            if (auto* par = processor.apvts.getParameter (id))
                par->setValueNotifyingHost (v ? 1.0f : 0.0f);
        };
        addAndMakeVisible (*c);
    };
    makeStrip (slideT, "slide", false);
    makeStrip (accentT, "accseq", true);
    makeStrip (vibT, "vibseq", false);

    // ---- keys ---------------------------------------------------------------
    for (int i = 0; i < Ss303AudioProcessor::numKeys; ++i)
    {
        auto* k = keys.add (new PianoKey());
        k->index = i;
        k->active = processor.isStepActive (i);
        k->onToggle = [this] (int idx)
        {
            const bool state = ! processor.isStepActive (idx);
            processor.setStepActive (idx, state);
            if (auto* key = keys[idx])
            {
                key->active = state;
                key->repaint();
            }
            processor.noteOn (processor.getKeyNote (idx), false);
        };
        addAndMakeVisible (k);
    }

    for (auto* c : getChildren())
        c->setAlpha (0.0f);

    startTimerHz (30);
    setSize (W, H);
    resized();
}

Ss303AudioProcessorEditor::~Ss303AudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void Ss303AudioProcessorEditor::buildKnobs()
{
    for (auto& spec : knobSpecs)
    {
        auto* s = sliders.add (new juce::Slider());
        s->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s->setRotaryParameters (juce::MathConstants<float>::pi * 1.20f,
                                juce::MathConstants<float>::pi * 2.80f, true);
        s->setMouseDragSensitivity (180);
        s->setDoubleClickReturnValue (true, 0.5);
        if (spec.cyan) s->setComponentID ("cyan");
        addAndMakeVisible (s);
        attachments.add (new juce::AudioProcessorValueTreeState::SliderAttachment (
            processor.apvts, spec.paramId, *s));
    }
}

//==============================================================================
void Ss303AudioProcessorEditor::drawDivider (juce::Graphics& g, int x, int top, int bottom)
{
    g.setColour (juce::Colour (0xff807c75).withAlpha (0.9f));
    g.drawVerticalLine (x, (float) top, (float) bottom);
    g.setColour (juce::Colour (0xfffbfaf6).withAlpha (0.55f));
    g.drawVerticalLine (x + 1, (float) top, (float) bottom);
}

void Ss303AudioProcessorEditor::drawMetalPanel (juce::Graphics& g, juce::Rectangle<int> area,
                                                juce::Colour top, juce::Colour mid, juce::Colour bot)
{
    juce::ColourGradient grad (top, (float) area.getX(), (float) area.getY(),
                               bot, (float) area.getX(), (float) area.getBottom(), false);
    grad.addColour (0.10, top.brighter (0.10f));
    grad.addColour (0.22, mid);
    grad.addColour (0.75, mid.darker (0.06f));
    g.setGradientFill (grad);
    g.fillRect (area);

    // brushed streaks
    g.setColour (juce::Colours::black.withAlpha (0.012f));
    for (int y = area.getY() + 2; y < area.getBottom(); y += 2)
        g.drawHorizontalLine (y, (float) area.getX() + 1.0f, (float) area.getRight() - 1.0f);

    // frame
    g.setColour (juce::Colour (0xff1d1a16));
    g.drawRect (area, 1);
    g.setColour (juce::Colours::white.withAlpha (0.55f));
    g.drawHorizontalLine (area.getY() + 1, (float) area.getX() + 1.0f, (float) area.getRight() - 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawHorizontalLine (area.getBottom() - 1, (float) area.getX() + 1.0f, (float) area.getRight() - 1.0f);

    g.setColour (juce::Colours::black.withAlpha (0.10f));
    g.drawRect (area.expanded (1), 1);
}

//==============================================================================
void Ss303AudioProcessorEditor::paint (juce::Graphics& g)
{
    if (artwork.isValid())
    {
        g.drawImageAt (artwork, 0, 0, false);
        return;
    }

    g.fillAll (juce::Colour (0xfffbfaf7));

    drawMetalPanel (g, { 4, 8, 1032, 137 },
                    ss::panelTop, ss::panelMid, ss::panelBot);
    drawMetalPanel (g, { 4, 147, 1032, 162 },
                    ss::panelTop.darker (0.03f), ss::panelMid.darker (0.03f), ss::panelBot.darker (0.03f));
    drawMetalPanel (g, { 4, 311, 1032, 225 },
                    ss::panelTop, ss::panelMid.brighter (0.02f), ss::panelBot.brighter (0.02f));

    // =================== panel A ==============================================
    drawDivider (g, 213, 20, 132);
    drawDivider (g, 833, 20, 132);

    ss::drawSpacedText (g, "WAVEFORM", { 70.0f, 28.0f, 105.0f, 14.0f }, ss::labelFont (9.0f),
                        cInk, 0.5f, juce::Justification::centred);

    // wave icons flanking the selector
    {
        const bool sq = processor.getParamValue ("waveform") > 0.5f;

        g.setColour (sq ? cInk.withAlpha (0.35f) : cInk);
        juce::Path saw;
        saw.startNewSubPath (70.0f, 84.0f);
        saw.lineTo (81.0f, 70.0f);
        saw.lineTo (81.0f, 84.0f);
        saw.lineTo (92.0f, 70.0f);
        g.strokePath (saw, juce::PathStrokeType (1.5f));

        g.setColour (sq ? cInk : cInk.withAlpha (0.35f));
        juce::Path squ;
        squ.startNewSubPath (188.0f, 84.0f);
        squ.lineTo (188.0f, 70.0f);
        squ.lineTo (197.0f, 70.0f);
        squ.lineTo (197.0f, 84.0f);
        squ.lineTo (206.0f, 84.0f);
        squ.lineTo (206.0f, 70.0f);
        g.strokePath (squ, juce::PathStrokeType (1.5f));
    }

    for (const auto& spec : knobSpecs)
        if (spec.cy < 140)
            ss::drawSpacedText (g, spec.label,
                                { (float) spec.labelX, (float) spec.labelY, (float) spec.labelW, (float) spec.labelH },
                                ss::labelFont (9.2f), cInk, 0.5f, juce::Justification::centred);

    // logo
    {
        juce::Rectangle<float> badge (916.0f, 16.0f, 56.0f, 26.0f);
        g.setColour (juce::Colour (0xffd9d7d1));
        g.fillRoundedRectangle (badge, 3.0f);
        g.setColour (juce::Colour (0xff302c28));
        g.drawRoundedRectangle (badge.reduced (0.5f), 3.0f, 1.2f);

        juce::Path wave;
        const float x0 = badge.getX() + 12.0f;
        const float y0 = badge.getCentreY() + 4.0f;
        wave.startNewSubPath (x0, y0);
        wave.lineTo (x0 + 8.0f, y0 - 9.0f);
        wave.lineTo (x0 + 8.0f, y0);
        wave.lineTo (x0 + 16.0f, y0);
        wave.lineTo (x0 + 16.0f, y0 - 9.0f);
        wave.lineTo (x0 + 24.0f, y0);
        wave.lineTo (x0 + 24.0f, y0 - 9.0f);
        wave.lineTo (x0 + 32.0f, y0);
        g.setColour (juce::Colour (0xff302c28));
        g.strokePath (wave, juce::PathStrokeType (1.4f));

        ss::drawSpacedText (g, "ss303", { 886.0f, 48.0f, 140.0f, 28.0f }, ss::labelFont (20.0f),
                            cInk, 1.6f, juce::Justification::centred);
        ss::drawSpacedText (g, "SEATER SATURN", { 886.0f, 80.0f, 140.0f, 14.0f }, ss::labelFont (8.2f),
                            cInk2, 2.2f, juce::Justification::centred);
    }

    // =================== panel B ==============================================
    drawDivider (g, 415, 160, 300);
    drawDivider (g, 680, 160, 300);

    ss::drawSpacedText (g, "OCTAVE", { 62.0f, 176.0f, 80.0f, 14.0f }, ss::labelFont (9.2f),
                        cInk, 0.5f, juce::Justification::centred);
    ss::drawSpacedText (g, "SUB OSC", { 168.0f, 166.0f, 96.0f, 14.0f }, ss::labelFont (9.2f),
                        cInk, 0.5f, juce::Justification::centred);
    ss::drawSpacedText (g, "VIBRATO", { 480.0f, 166.0f, 120.0f, 14.0f }, ss::labelFont (9.2f),
                        cInk, 0.5f, juce::Justification::centred);
    ss::drawSpacedText (g, "DISTORTION", { 760.0f, 166.0f, 120.0f, 14.0f }, ss::labelFont (9.2f),
                        cInk, 0.5f, juce::Justification::centred);

    // octave scale
    {
        g.setColour (cInk);
        g.setFont (ss::labelFont (8.0f));
        g.drawText (".0",  136, 204, 30, 12, juce::Justification::centredLeft);
        g.drawText ("-1",  136, 231, 30, 12, juce::Justification::centredLeft);
        g.drawText ("-2",  136, 259, 30, 12, juce::Justification::centredLeft);
    }

    // sub oscillator wave icons
    {
        const float x = 252.0f;
        g.setColour (cInk.withAlpha (0.9f));

        juce::Path p1;
        p1.startNewSubPath (x, 216.0f);
        p1.lineTo (x + 13.0f, 204.0f);
        p1.lineTo (x + 13.0f, 216.0f);
        p1.lineTo (x + 26.0f, 204.0f);
        g.strokePath (p1, juce::PathStrokeType (1.1f));

        juce::Path p2;
        p2.startNewSubPath (x, 236.0f);
        p2.lineTo (x, 226.0f);
        p2.lineTo (x + 13.0f, 226.0f);
        p2.lineTo (x + 13.0f, 236.0f);
        p2.lineTo (x + 26.0f, 236.0f);
        p2.lineTo (x + 26.0f, 226.0f);
        g.strokePath (p2, juce::PathStrokeType (1.1f));

        juce::Path p3;
        for (int i = 0; i <= 14; ++i)
        {
            const float px = x + (float) i * 1.9f;
            const float py = 256.0f - std::sin ((float) i / 14.0f * juce::MathConstants<float>::twoPi) * 5.5f;
            if (i == 0) p3.startNewSubPath (px, py); else p3.lineTo (px, py);
        }
        g.strokePath (p3, juce::PathStrokeType (1.1f));
    }

    for (const auto& spec : knobSpecs)
        if (spec.cy >= 140 && spec.cy < 320)
            ss::drawSpacedText (g, spec.label,
                                { (float) spec.labelX, (float) spec.labelY, (float) spec.labelW, (float) spec.labelH },
                                ss::labelFont (9.0f), cInk, 0.5f, juce::Justification::centred);

    // germanium caption bar
    {
        g.setColour (juce::Colour (0xff191817));
        g.fillRoundedRectangle (800.0f, 210.0f, 140.0f, 20.0f, 2.0f);
        g.setColour (juce::Colour (0xff6d6a64));
        g.drawRoundedRectangle (800.5f, 210.5f, 139.0f, 19.0f, 2.0f, 1.0f);

        ss::drawSpacedText (g, "GERMANIUM", { 806.0f, 210.0f, 128.0f, 20.0f }, ss::labelFont (7.4f),
                            juce::Colour (0xffe9e7e2), 1.0f, juce::Justification::centred);
        g.setColour (juce::Colour (0xffd8d5d0));
        g.setFont (ss::labelFont (8.0f));
        g.drawText ("<", 803, 210, 14, 20, juce::Justification::centred);
        g.drawText (">", 923, 210, 14, 20, juce::Justification::centred);
    }

    // =================== panel C ==============================================
    {
        juce::Rectangle<int> bar (28, 318, 806, 34);
        g.setColour (juce::Colour (0xff191817));
        g.fillRect (bar);
        g.setColour (juce::Colour (0xff46433d));
        g.drawRect (bar, 1);

        ss::drawSpacedText (g, "PATTERN", { 40.0f, 318.0f, 140.0f, 34.0f }, ss::labelFont (8.6f),
                            juce::Colour (0xfff2f0ec), 1.2f, juce::Justification::centredLeft);

        g.setColour (juce::Colour (0xffdedbd6));
        g.setFont (ss::labelFont (7.6f));
        for (int i = 0; i < 15; ++i)
        {
            const int cx = 200 + i * 35;
            g.drawText (noteNames[i], cx - 4, 326, 38, 18, juce::Justification::centred);
        }
    }

    // pattern name + steps + hold
    {
        juce::Rectangle<int> stepBox (28, 388, 122, 20);
        g.setColour (juce::Colour (0xff191817));
        g.fillRect (stepBox);
        g.setColour (juce::Colour (0xff46433d));
        g.drawRect (stepBox, 1);

        g.setColour (juce::Colour (0xfff2f0ec));
        g.setFont (ss::labelFont (10.0f));
        g.drawText ("15", 33, 388, 24, 20, juce::Justification::centred);
        g.drawText ("16", 72, 388, 24, 20, juce::Justification::centred);

        g.setColour (juce::Colour (0xff8b8881));
        g.drawVerticalLine (59, 392.0f, 408.0f);
        g.drawVerticalLine (98, 392.0f, 408.0f);
        g.drawRect (106, 394, 12, 12, 1);
        for (int i = 0; i < 3; ++i)
            g.drawVerticalLine (109 + i, 397.0f + (float) i, 403.0f - (float) i);

        ss::drawSpacedText (g, "HOLD", { 30.0f, 424.0f, 140.0f, 14.0f }, ss::labelFont (9.0f),
                            cInk, 1.4f, juce::Justification::centred);

        const bool on = processor.getParamValue ("hold") > 0.5f;
        juce::Rectangle<float> led (104.0f, 446.0f, 9.0f, 9.0f);
        g.setColour (juce::Colour (0xff141312));
        g.fillEllipse (led);
        g.setColour (on ? juce::Colour (0xffff3b30) : juce::Colour (0xff4a2528));
        g.fillEllipse (led.reduced (1.0f));
        if (on)
        {
            g.setColour (juce::Colour (0xffff3b30).withAlpha (0.35f));
            g.fillEllipse (led.expanded (3.0f));
        }
    }

    // right hand labels
    {
        g.setColour (cInk);
        g.setFont (ss::labelFont (8.4f));
        g.drawText ("SEQ", 836, 330, 60, 14, juce::Justification::centred);
        g.drawText ("ARP", 910, 330, 60, 14, juce::Justification::centred);
        g.drawText ("EXT", 984, 330, 48, 14, juce::Justification::centred);

        juce::Rectangle<int> bar (832, 418, 200, 20);
        g.setColour (juce::Colour (0xff191817));
        g.fillRect (bar);
        g.setColour (juce::Colour (0xff46433d));
        g.drawRect (bar, 1);

        g.setColour (juce::Colour (0xffefede9));
        g.setFont (ss::labelFont (6.9f));
        g.drawText ("SLIDE",   836, 418, 60, 20, juce::Justification::centred);
        g.drawText ("ACCENT",  910, 418, 60, 20, juce::Justification::centred);
        g.drawText ("VIBRATO", 984, 418, 48, 20, juce::Justification::centred);
    }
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

    if (waveSwitch == nullptr) return;

    waveSwitch->setBounds (96, 66, 88, 26);
    scope->setBounds (800, 232, 140, 48);
    patternBox->setBounds (28, 356, 142, 27);
    holdButton.setBounds (48, 470, 112, 60);

    seqT->setBounds (836, 360, 60, 46);
    arpT->setBounds (910, 360, 60, 46);
    extT->setBounds (984, 360, 48, 46);

    slideT->setBounds (836, 448, 60, 86);
    accentT->setBounds (910, 448, 60, 86);
    vibT->setBounds (984, 448, 48, 86);

    for (int i = 0; i < keys.size(); ++i)
        keys[i]->setBounds (185 + i * 35, 356, 30, 178);
}

//==============================================================================
void Ss303AudioProcessorEditor::timerCallback()
{
    const int step = processor.getCurrentStep();
    if (step != lastStep)
    {
        lastStep = step;
        for (auto* k : keys)
        {
            k->highlighted = (k->index == step);
            k->repaint();
        }
    }

    scope->setLevel (processor.getScopeValue() * 1.6f);
}
