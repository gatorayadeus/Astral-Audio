#include "StutterVox.h"

using namespace galaxy;

//==============================================================================
// Editor (interfaz morada)
//==============================================================================
class StutterVoxEditor : public GalaxyEditor
{
public:
    explicit StutterVoxEditor (StutterVoxProcessor& p)
        : GalaxyEditor (p, p.apvts, makeTheme(), 5)
    {
        addKnob ("mix",     "MIX");
        addKnob ("rate",    "RATE");
        addKnob ("repeats", "REPEATS");
        addKnob ("chance",  "CHANCE");
        addKnob ("thresh",  "THRESHOLD");
        addKnob ("decay",   "DECAY");
        addKnob ("smooth",  "SMOOTH");
        addKnob ("tone",    "TONE");
        addKnob ("crush",   "CRUSH");
        addKnob ("output",  "OUTPUT");
    }

private:
    static Theme makeTheme()
    {
        Theme t;
        t.main     = juce::Colour (0xff9b4dff);
        t.light    = juce::Colour (0xffe0b3ff);
        t.deep1    = juce::Colour (0xff0e041c);
        t.deep2    = juce::Colour (0xff2e0c58);
        t.title    = "STUTTERVOX";
        t.subtitle = "VOCAL STUTTER  -  ASTRAL EDITION";
        return t;
    }
};

//==============================================================================
// Procesador
//==============================================================================
StutterVoxProcessor::StutterVoxProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout StutterVoxProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (makeFloat ("mix", "Mix", 0.0f, 100.0f, 100.0f, " %"));

    layout.add (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "rate", 1 }, "Rate",
        juce::StringArray { "1/2", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }, 2));

    layout.add (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { "repeats", 1 }, "Repeats", 1, 16, 4));

    layout.add (makeFloat ("chance", "Chance",    0.0f,   100.0f, 100.0f, " %"));
    layout.add (makeFloat ("thresh", "Threshold", -60.0f, 0.0f,   -45.0f, " dB", 0));
    layout.add (makeFloat ("decay",  "Decay",     0.0f,   100.0f, 0.0f,   " %"));
    layout.add (makeFloat ("smooth", "Smooth",    1.0f,   30.0f,  3.0f,   " ms", 1));
    layout.add (makeFloat ("tone",   "Tone",      500.0f, 20000.0f, 20000.0f, " Hz", 0, 0.4f));
    layout.add (makeFloat ("crush",  "Crush",     0.0f,   100.0f, 0.0f,   " %"));
    layout.add (makeFloat ("output", "Output",    -24.0f, 12.0f,  0.0f,   " dB", 1));
    return layout;
}

void StutterVoxProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    ringSize = (int) (4.0 * sr);

    for (int c = 0; c < 2; ++c)
    {
        ring[(size_t) c].assign ((size_t) ringSize, 0.0f);
        loop[(size_t) c].assign ((size_t) ringSize, 0.0f);
    }

    wp = 0;
    phase = 0.0;
    active = false;
    activeGain = 0.0f;
    peak = 0.0f;
    repGain = 1.0f;
    loopPos = 0;
    repeatIndex = 0;
    sliceLen = 1;
    holdCount = 0;
    lpL = lpR = heldL = heldR = 0.0f;
}

bool StutterVoxProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void StutterVoxProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (buffer.getNumChannels() < 2 || ringSize < 256)
        return;

    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    const float mix        = get ("mix") * 0.01f;
    const int   rateIdx    = (int) get ("rate");
    const int   repeats    = juce::jmax (1, (int) get ("repeats"));
    const float chance     = get ("chance");
    const float threshLin  = juce::Decibels::decibelsToGain (get ("thresh"));
    const float decayFac   = 1.0f - get ("decay") * 0.01f * 0.6f;
    const float smoothMs   = get ("smooth");
    const float toneHz     = get ("tone");
    const float crushAmt   = get ("crush") * 0.01f;
    const float outGain    = juce::Decibels::decibelsToGain (get ("output"));

    // tempo del DAW (si no hay, 120 BPM)
    double bpm = 120.0, ppq = 0.0;
    bool playing = false, havePpq = false;
    if (auto* ph = getPlayHead())
    {
        if (auto info = ph->getPosition())
        {
            if (auto b = info->getBpm())
                bpm = *b;
            playing = info->getIsPlaying();
            if (auto p = info->getPpqPosition())
            {
                ppq = *p;
                havePpq = true;
            }
        }
    }
    bpm = juce::jlimit (20.0, 400.0, bpm);

    static const double stepBeatsTable[] = { 2.0, 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
    const double beats = stepBeatsTable[juce::jlimit (0, 6, rateIdx)];
    const double stepLenD = beats * sampleRate * 60.0 / bpm;

    // sincroniza con la posicion del DAW cuando esta reproduciendo
    if (playing && havePpq)
    {
        double expected = std::fmod (ppq, beats) / beats * stepLenD;
        if (expected < 0.0)
            expected += stepLenD;
        double diff = expected - phase;
        if (diff > stepLenD * 0.5)  diff -= stepLenD;
        if (diff < -stepLenD * 0.5) diff += stepLenD;
        if (std::abs (diff) > 2.0)
            phase = expected;
    }

    const float rampStep = 1.0f / (0.002f * (float) sampleRate);
    const bool toneOn = toneHz < 19900.0f;
    const float toneCoef = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * toneHz / (float) sampleRate);
    const bool crushOn = crushAmt > 0.001f;
    const float levels = std::pow (2.0f, 16.0f - crushAmt * 12.0f - 1.0f);
    const int holdN = 1 + (int) (crushAmt * 15.0f);

    float* l = buffer.getWritePointer (0);
    float* r = buffer.getWritePointer (1);
    const int n = buffer.getNumSamples();

    for (int i = 0; i < n; ++i)
    {
        const float inL = l[i];
        const float inR = r[i];

        // historial de audio entrante
        ring[0][(size_t) wp] = inL;
        ring[1][(size_t) wp] = inR;
        if (++wp >= ringSize)
            wp = 0;

        peak = juce::jmax (peak, std::abs (inL), std::abs (inR));

        // inicio de un nuevo paso
        phase += 1.0;
        if (phase >= stepLenD)
        {
            phase -= stepLenD;
            if (phase >= stepLenD)
                phase = 0.0;

            const bool trigger = (peak > threshLin) && (rng.nextFloat() * 100.0f < chance);
            peak = 0.0f;

            if (trigger)
            {
                sliceLen = juce::jlimit (32, ringSize - 1, (int) (stepLenD / (double) repeats));
                for (int c = 0; c < 2; ++c)
                    for (int k = 0; k < sliceLen; ++k)
                    {
                        int idx = wp - sliceLen + k;
                        if (idx < 0)
                            idx += ringSize;
                        loop[(size_t) c][(size_t) k] = ring[(size_t) c][(size_t) idx];
                    }
                loopPos = 0;
                repeatIndex = 0;
                repGain = 1.0f;
                active = true;
            }
            else
            {
                active = false;
            }
        }

        // transicion suave entre seco y efecto
        const float target = active ? 1.0f : 0.0f;
        if (activeGain < target)       activeGain = juce::jmin (target, activeGain + rampStep);
        else if (activeGain > target)  activeGain = juce::jmax (target, activeGain - rampStep);

        float wetL = 0.0f, wetR = 0.0f;
        if (active)
        {
            const int fadeN = juce::jmax (1, juce::jmin ((int) (smoothMs * 0.001 * sampleRate), sliceLen / 2));
            const int edge = juce::jmin (loopPos, sliceLen - 1 - loopPos);
            const float env = edge < fadeN ? (float) edge / (float) fadeN : 1.0f;

            wetL = loop[0][(size_t) loopPos] * env * repGain;
            wetR = loop[1][(size_t) loopPos] * env * repGain;

            if (++loopPos >= sliceLen)
            {
                loopPos = 0;
                ++repeatIndex;
                repGain *= decayFac;
            }
        }

        // tono
        if (toneOn)
        {
            lpL += toneCoef * (wetL - lpL);
            lpR += toneCoef * (wetR - lpR);
            wetL = lpL;
            wetR = lpR;
        }

        // crush (bits + reduccion de muestras)
        if (crushOn)
        {
            if (holdCount <= 0)
            {
                heldL = std::round (wetL * levels) / levels;
                heldR = std::round (wetR * levels) / levels;
                holdCount = holdN;
            }
            --holdCount;
            wetL = heldL;
            wetR = heldR;
        }

        const float a = mix * activeGain;
        l[i] = (inL * (1.0f - a) + wetL * a) * outGain;
        r[i] = (inR * (1.0f - a) + wetR * a) * outGain;
    }
}

juce::AudioProcessorEditor* StutterVoxProcessor::createEditor()
{
    return new StutterVoxEditor (*this);
}

void StutterVoxProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void StutterVoxProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

#ifndef ASTRAL_NO_FACTORY
#ifndef ASTRAL_PREVIEW_BUILD
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new StutterVoxProcessor();
}
#endif
#endif
