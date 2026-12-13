#include "Eclipse.h"

using namespace galaxy;

namespace
{
const char* const kIds[EclipseProcessor::kNumParams] = { "wow", "flutter", "drive", "tone", "noise", "crackle", "bits", "rate", "mix", "output" };

struct Preset
{
    const char* name;
    float v[EclipseProcessor::kNumParams];   // wow, flutter, drive, tone, noise, crackle, bits, rate, mix, output
};

const Preset kPresets[EclipseProcessor::kNumPresets] = {
    { "Clean Tape",     { 8.0f,  6.0f,  20.0f, 14000.0f, 2.0f,  0.0f,  16.0f, 1.0f, 60.0f,  0.0f } },
    { "Old Cassette",   { 35.0f, 28.0f, 45.0f, 6500.0f,  18.0f, 4.0f,  12.0f, 1.0f, 80.0f, -1.0f } },
    { "Dusty Vinyl",    { 22.0f, 10.0f, 30.0f, 8500.0f,  8.0f,  45.0f, 14.0f, 1.0f, 85.0f,  0.0f } },
    { "Lo-Fi Beats",    { 40.0f, 20.0f, 40.0f, 5000.0f,  10.0f, 25.0f, 10.0f, 2.0f, 90.0f, -1.0f } },
    { "Broken Radio",   { 55.0f, 45.0f, 60.0f, 3200.0f,  25.0f, 30.0f, 8.0f,  3.0f, 100.0f, -2.0f } },
    { "Warm Reel",      { 15.0f, 8.0f,  55.0f, 10000.0f, 4.0f,  0.0f,  16.0f, 1.0f, 70.0f, -1.0f } },
    { "Crushed Dreams", { 30.0f, 25.0f, 50.0f, 7000.0f,  6.0f,  10.0f, 6.0f,  6.0f, 85.0f, -2.0f } },
    { "Telephone",      { 5.0f,  5.0f,  25.0f, 3000.0f,  12.0f, 5.0f,  9.0f,  3.0f, 100.0f, 1.0f } },
    { "Eclipse Total",  { 70.0f, 55.0f, 70.0f, 4200.0f,  30.0f, 40.0f, 7.0f,  4.0f, 100.0f, -3.0f } },
    { "Dream Tape",     { 50.0f, 15.0f, 25.0f, 9000.0f,  6.0f,  3.0f,  14.0f, 1.0f, 75.0f,  0.0f } },
};
} // namespace

//==============================================================================
// Editor: un eclipse y dos carretes de cinta girando
//==============================================================================
class EclipseEditor : public GalaxyEditor, private juce::Timer
{
public:
    explicit EclipseEditor (EclipseProcessor& p)
        : GalaxyEditor (p, p.apvts, makeTheme(), 5, 760, 540), proc (p)
    {
        const char* names[] = { "WOW", "FLUTTER", "DRIVE", "TONE", "NOISE", "CRACKLE", "BITS", "RATE", "MIX", "OUTPUT" };
        for (int i = 0; i < EclipseProcessor::kNumParams; ++i)
            addKnob (kIds[i], names[i]);

        presetBox.setLookAndFeel (&laf);
        presetBox.addItemList (EclipseProcessor::getPresetNames(), 1);
        presetBox.setSelectedItemIndex (p.getCurrentProgram(), juce::dontSendNotification);
        presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedItemIndex()); };
        addAndMakeVisible (presetBox);

        for (auto* b : { &prevBtn, &nextBtn })
        {
            b->setLookAndFeel (&laf);
            addAndMakeVisible (*b);
        }
        prevBtn.onClick = [this] { step (-1); };
        nextBtn.onClick = [this] { step (1); };

        resized();
        startTimerHz (30);
    }

    ~EclipseEditor() override
    {
        stopTimer();
        presetBox.setLookAndFeel (nullptr);
        prevBtn.setLookAndFeel (nullptr);
        nextBtn.setLookAndFeel (nullptr);
    }

    void resized() override
    {
        GalaxyEditor::resized();
        prevBtn.setBounds (getWidth() - 292, 20, 28, 28);
        presetBox.setBounds (getWidth() - 258, 20, 190, 28);
        nextBtn.setBounds (getWidth() - 62, 20, 28, 28);
    }

private:
    static Theme makeTheme()
    {
        Theme t;
        t.main     = juce::Colour (0xffff8a1f);
        t.light    = juce::Colour (0xffffd58a);
        t.deep1    = juce::Colour (0xff120600);
        t.deep2    = juce::Colour (0xff3a1200);
        t.title    = "ECLIPSE";
        t.subtitle = "LO-FI TAPE & VINYL  -  ASTRAL EDITION";
        return t;
    }

    juce::Rectangle<int> getKnobArea() const override
    {
        auto a = getLocalBounds().reduced (14, 0);
        a.removeFromTop (262);
        a.removeFromBottom (10);
        return a;
    }

    void step (int d)
    {
        const int n = EclipseProcessor::kNumPresets;
        const int idx = (presetBox.getSelectedItemIndex() + d + n) % n;
        presetBox.setSelectedItemIndex (idx, juce::sendNotification);
    }

    void timerCallback() override
    {
        angle += 0.06f;
        repaint (0, 80, getWidth(), 180);
    }

    void drawReel (juce::Graphics& g, float cx, float cy, float r, float ang)
    {
        g.setGradientFill (juce::ColourGradient (theme.deep2.brighter (0.4f), cx - r * 0.5f, cy - r * 0.5f, theme.deep1, cx + r, cy + r, true));
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour (theme.main.withAlpha (0.85f));
        g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 2.5f);
        g.setColour (theme.light.withAlpha (0.35f));
        g.drawEllipse (cx - r * 0.62f, cy - r * 0.62f, r * 1.24f, r * 1.24f, 1.2f);

        // cinta enrollada
        g.setColour (juce::Colour (0xff2a1408).withAlpha (0.9f));
        g.fillEllipse (cx - r * 0.55f, cy - r * 0.55f, r * 1.1f, r * 1.1f);

        // radios
        for (int i = 0; i < 6; ++i)
        {
            const float a = ang + (float) i * astral::kTwoPi / 6.0f;
            g.setColour (theme.light.withAlpha (0.85f));
            g.drawLine (cx + std::cos (a) * r * 0.16f, cy + std::sin (a) * r * 0.16f,
                        cx + std::cos (a) * r * 0.50f, cy + std::sin (a) * r * 0.50f, 3.0f);
        }
        g.setColour (theme.main);
        g.fillEllipse (cx - r * 0.14f, cy - r * 0.14f, r * 0.28f, r * 0.28f);
    }

    void drawScene (juce::Graphics& g) override
    {
        const float w = (float) getWidth(), h = (float) getHeight();
        drawBackdrop (g, w, h, theme, false, 4242, 170);

        // eclipse
        const float ex = w * 0.5f, ey = 150.0f, er = 62.0f;
        g.setGradientFill (juce::ColourGradient (theme.main.withAlpha (0.65f), ex, ey, theme.main.withAlpha (0.0f), ex + 170.0f, ey, true));
        g.fillEllipse (ex - 170.0f, ey - 170.0f, 340.0f, 340.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.9f), ex, ey, theme.light.withAlpha (0.0f), ex + er * 1.5f, ey, true));
        g.fillEllipse (ex - er * 1.5f, ey - er * 1.5f, er * 3.0f, er * 3.0f);
        g.setColour (juce::Colours::black);
        g.fillEllipse (ex - er, ey - er, er * 2.0f, er * 2.0f);
        g.setColour (theme.light.withAlpha (0.9f));
        g.drawEllipse (ex - er, ey - er, er * 2.0f, er * 2.0f, 2.0f);

        // rayos de la corona
        for (int i = 0; i < 24; ++i)
        {
            const float a = (float) i * astral::kTwoPi / 24.0f;
            const float len = (i % 2 == 0) ? 34.0f : 20.0f;
            g.setColour (theme.light.withAlpha (0.35f));
            g.drawLine (ex + std::cos (a) * (er + 6.0f), ey + std::sin (a) * (er + 6.0f),
                        ex + std::cos (a) * (er + 6.0f + len), ey + std::sin (a) * (er + 6.0f + len), 1.4f);
        }

        // carretes y cinta
        const float lx = w * 0.18f, rx = w * 0.82f, ry = 170.0f, rr = 54.0f;
        juce::Path tape;
        tape.startNewSubPath (lx, ry + rr * 0.55f);
        tape.quadraticTo ((lx + rx) * 0.5f, ry + 120.0f, rx, ry + rr * 0.55f);
        g.setColour (juce::Colour (0xff3a1d0c));
        g.strokePath (tape, juce::PathStrokeType (5.0f));
        g.setColour (theme.main.withAlpha (0.5f));
        g.strokePath (tape, juce::PathStrokeType (1.2f));
        drawReel (g, lx, ry, rr, angle);
        drawReel (g, rx, ry, rr, -angle * 1.15f);

    }

    EclipseProcessor& proc;
    juce::ComboBox presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" };
    float angle = 0.0f;
};

//==============================================================================
// Procesador
//==============================================================================
EclipseProcessor::EclipseProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout EclipseProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (makeFloat ("wow",     "Wow",     0.0f,   100.0f,   8.0f,     " %"));
    layout.add (makeFloat ("flutter", "Flutter", 0.0f,   100.0f,   6.0f,     " %"));
    layout.add (makeFloat ("drive",   "Drive",   0.0f,   100.0f,   20.0f,    " %"));
    layout.add (makeFloat ("tone",    "Tone",    800.0f, 20000.0f, 14000.0f, " Hz", 0, 0.4f));
    layout.add (makeFloat ("noise",   "Noise",   0.0f,   100.0f,   2.0f,     " %"));
    layout.add (makeFloat ("crackle", "Crackle", 0.0f,   100.0f,   0.0f,     " %"));
    layout.add (makeFloat ("bits",    "Bits",    4.0f,   16.0f,    16.0f,    " bit"));
    layout.add (makeFloat ("rate",    "Rate",    1.0f,   16.0f,    1.0f,     "x"));
    layout.add (makeFloat ("mix",     "Mix",     0.0f,   100.0f,   60.0f,    " %"));
    layout.add (makeFloat ("output",  "Output",  -18.0f, 6.0f,     0.0f,     " dB", 1));
    return layout;
}

juce::StringArray EclipseProcessor::getPresetNames()
{
    juce::StringArray names;
    for (auto& p : kPresets)
        names.add (p.name);
    return names;
}

const juce::String EclipseProcessor::getProgramName (int index)
{
    if (index >= 0 && index < kNumPresets)
        return kPresets[index].name;
    return {};
}

void EclipseProcessor::setCurrentProgram (int index)
{
    index = juce::jlimit (0, kNumPresets - 1, index);
    currentPreset = index;
    for (int i = 0; i < kNumParams; ++i)
        if (auto* prm = apvts.getParameter (kIds[i]))
        {
            const auto r = prm->getNormalisableRange();
            const float v = juce::jlimit (r.start, r.end, kPresets[index].v[i]);
            prm->setValueNotifyingHost (prm->convertTo0to1 (v));
        }
}

void EclipseProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    for (int c = 0; c < 2; ++c)
    {
        dl[(size_t) c].prepare ((int) (0.04 * sr));
        lp[(size_t) c].reset();
        hp[(size_t) c].reset();
        bump[(size_t) c].reset();
        hiss[(size_t) c].reset();
    }
    wowPhase = wowPhase2 = flutPhase = flutPhase2 = walk = 0.0f;
    crk = 0.0f;
    holdCount = 0;
    held[0] = held[1] = 0.0f;
    setLatencySamples ((int) (0.012 * sr));
}

bool EclipseProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void EclipseProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (buffer.getNumChannels() < 2 || dl[0].size < 16)
        return;

    using namespace astral;
    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    const float wow     = get ("wow") * 0.01f;
    const float flutter = get ("flutter") * 0.01f;
    const float drive   = get ("drive") * 0.01f;
    const float toneHz  = get ("tone");
    const float noise   = get ("noise") * 0.01f;
    const float crackle = get ("crackle") * 0.01f;
    const float bits    = get ("bits");
    const int   rateN   = juce::jmax (1, (int) get ("rate"));
    const float mix     = get ("mix") * 0.01f;
    const float outG    = dbToGain (get ("output"));

    const float sr = (float) sampleRate;
    const float baseDelay = 0.012f * sr;
    const float wowDepth = wow * 0.0035f * sr;
    const float flutDepth = flutter * 0.0004f * sr;
    const float wowInc = kTwoPi * 0.7f / sr, wowInc2 = kTwoPi * 0.23f / sr;
    const float flutInc = kTwoPi * 8.3f / sr, flutInc2 = kTwoPi * 13.7f / sr;

    const float satG = 1.0f + drive * 8.0f;
    const bool crushOn = bits < 15.5f || rateN > 1;
    const float levels = std::pow (2.0f, bits - 1.0f);
    const float hissAmp = noise * noise * 0.03f;
    const float crkProb = crackle * crackle * 0.0006f;
    const float dustProb = crackle * 0.004f;

    for (int c = 0; c < 2; ++c)
    {
        lp[(size_t) c].lowpass (sampleRate, toneHz, 0.707f);
        hp[(size_t) c].highpass (sampleRate, 35.0f, 0.707f);
        bump[(size_t) c].lowShelf (sampleRate, 90.0f, 1.0f + drive * 2.5f);
        hiss[(size_t) c].highpass (sampleRate, 3500.0f, 0.707f);
    }

    float* ch[2] = { buffer.getWritePointer (0), buffer.getWritePointer (1) };
    const int n = buffer.getNumSamples();

    for (int i = 0; i < n; ++i)
    {
        // modulacion de la velocidad de la cinta
        wowPhase += wowInc;    if (wowPhase > kTwoPi) wowPhase -= kTwoPi;
        wowPhase2 += wowInc2;  if (wowPhase2 > kTwoPi) wowPhase2 -= kTwoPi;
        flutPhase += flutInc;  if (flutPhase > kTwoPi) flutPhase -= kTwoPi;
        flutPhase2 += flutInc2; if (flutPhase2 > kTwoPi) flutPhase2 -= kTwoPi;
        walk += (rng.nextFloat() - 0.5f) * 0.002f;
        walk *= 0.9995f;

        const float mod = wowDepth * (0.7f * std::sin (wowPhase) + 0.3f * std::sin (wowPhase2))
                          + flutDepth * (std::sin (flutPhase) + 0.5f * std::sin (flutPhase2) + 40.0f * walk);
        const float readPos = juce::jmax (2.0f, baseDelay + mod);

        // chasquidos de vinilo (compartidos entre canales)
        if (crackle > 0.001f)
        {
            if (rng.nextFloat() < crkProb)
                crk = (rng.nextBool() ? 1.0f : -1.0f) * (0.25f + 0.6f * rng.nextFloat());
            else if (rng.nextFloat() < dustProb)
                crk = (rng.nextFloat() * 2.0f - 1.0f) * 0.05f;
        }
        const float crackNow = crk;
        crk *= 0.9f;

        bool doHold = false;
        if (crushOn)
        {
            if (holdCount <= 0)
            {
                doHold = true;
                holdCount = rateN;
            }
            --holdCount;
        }

        for (int c = 0; c < 2; ++c)
        {
            const float in = ch[c][i];
            dl[(size_t) c].push (in);

            const float dry = dl[(size_t) c].read (baseDelay);
            float wet = dl[(size_t) c].read (readPos);

            // saturacion de cinta (ganancia unitaria para senales pequenas)
            if (drive > 0.001f)
                wet = std::tanh (wet * satG) / satG;
            wet = bump[(size_t) c].process (wet);
            wet = hp[(size_t) c].process (wet);

            // bits y frecuencia de muestreo
            if (crushOn)
            {
                if (doHold)
                    held[c] = std::round (wet * levels) / levels;
                wet = held[c];
            }

            wet = lp[(size_t) c].process (wet);

            // ruido de cinta y chasquidos
            if (noise > 0.001f)
                wet += hiss[(size_t) c].process (rng.nextFloat() * 2.0f - 1.0f) * hissAmp * 4.0f;
            wet += crackNow * (c == 0 ? 1.0f : 0.8f);

            ch[c][i] = (dry * (1.0f - mix) + wet * mix) * outG;
        }
    }

    noiseLevel.store (noise);
}

juce::AudioProcessorEditor* EclipseProcessor::createEditor()
{
    return new EclipseEditor (*this);
}

void EclipseProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void EclipseProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

#ifndef ASTRAL_PREVIEW_BUILD
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new EclipseProcessor();
}
#endif
