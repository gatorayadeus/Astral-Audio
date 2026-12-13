#include "BackVerb.h"

using namespace galaxy;

//==============================================================================
// Editor (interfaz azul)
//==============================================================================
class BackVerbEditor : public GalaxyEditor
{
public:
    explicit BackVerbEditor (BackVerbProcessor& p)
        : GalaxyEditor (p, p.apvts, makeTheme(), 4)
    {
        addKnob ("mix",      "MIX");
        addKnob ("time",     "REVERSE TIME");
        addKnob ("size",     "SIZE");
        addKnob ("damp",     "DAMPING");
        addKnob ("predelay", "PRE-DELAY");
        addKnob ("tone",     "TONE");
        addKnob ("width",    "WIDTH");
        addKnob ("output",   "OUTPUT");
    }

private:
    static Theme makeTheme()
    {
        Theme t;
        t.main     = juce::Colour (0xff3d7bff);
        t.light    = juce::Colour (0xff9bd4ff);
        t.deep1    = juce::Colour (0xff040a22);
        t.deep2    = juce::Colour (0xff0b2160);
        t.title    = "BACKVERB";
        t.subtitle = "REVERSE REVERB  -  ASTRAL EDITION";
        return t;
    }
};

//==============================================================================
// Procesador
//==============================================================================
BackVerbProcessor::BackVerbProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout BackVerbProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (makeFloat ("mix",      "Mix",          0.0f,   100.0f, 50.0f,   " %"));
    layout.add (makeFloat ("time",     "Reverse Time", 100.0f, 2000.0f, 700.0f, " ms"));
    layout.add (makeFloat ("size",     "Size",         0.0f,   100.0f, 70.0f,   " %"));
    layout.add (makeFloat ("damp",     "Damping",      0.0f,   100.0f, 40.0f,   " %"));
    layout.add (makeFloat ("predelay", "Pre-Delay",    0.0f,   200.0f, 0.0f,    " ms"));
    layout.add (makeFloat ("tone",     "Tone",         500.0f, 20000.0f, 8000.0f, " Hz", 0, 0.4f));
    layout.add (makeFloat ("width",    "Width",        0.0f,   100.0f, 100.0f,  " %"));
    layout.add (makeFloat ("output",   "Output",       -24.0f, 12.0f,  0.0f,    " dB", 1));
    return layout;
}

void BackVerbProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    maxLen = (int) (2.05 * sr);
    pdSize = (int) (0.25 * sr) + 2;

    for (int c = 0; c < 2; ++c)
    {
        rec[(size_t) c].assign ((size_t) maxLen, 0.0f);
        play[(size_t) c].assign ((size_t) maxLen, 0.0f);
        pdl[(size_t) c].assign ((size_t) pdSize, 0.0f);
    }

    pos = 0;
    pdWrite = 0;
    lpL = lpR = 0.0f;
    reverb.setSampleRate (sr);
    reverb.reset();
}

bool BackVerbProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void BackVerbProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (buffer.getNumChannels() < 2 || maxLen < 64)
        return;

    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    const float mix      = get ("mix") * 0.01f;
    const float timeMs   = get ("time");
    const float size     = get ("size") * 0.01f;
    const float damp     = get ("damp") * 0.01f;
    const float preMs    = get ("predelay");
    const float toneHz   = get ("tone");
    const float width    = get ("width") * 0.01f;
    const float outGain  = juce::Decibels::decibelsToGain (get ("output"));

    const int len = juce::jlimit (64, maxLen, (int) (timeMs * 0.001 * sampleRate));
    if (pos >= len)
        pos = 0;

    juce::Reverb::Parameters rp;
    rp.roomSize   = size;
    rp.damping    = damp;
    rp.wetLevel   = 1.0f;
    rp.dryLevel   = 0.0f;
    rp.width      = 1.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);

    const int pd = juce::jlimit (0, pdSize - 1, (int) (preMs * 0.001 * sampleRate));
    const float lpCoef = 1.0f - std::exp (-juce::MathConstants<float>::twoPi * toneHz / (float) sampleRate);
    const int fadeIn  = juce::jmax (1, (int) (0.004 * sampleRate));
    const int fadeOut = juce::jmax (1, (int) (len * 0.04));

    float* l = buffer.getWritePointer (0);
    float* r = buffer.getWritePointer (1);
    const int n = buffer.getNumSamples();

    for (int i = 0; i < n; ++i)
    {
        const float dryL = l[i];
        const float dryR = r[i];

        // pre-delay
        pdl[0][(size_t) pdWrite] = dryL;
        pdl[1][(size_t) pdWrite] = dryR;
        int rd = pdWrite - pd;
        if (rd < 0)
            rd += pdSize;
        float wl = pdl[0][(size_t) rd];
        float wr = pdl[1][(size_t) rd];
        if (++pdWrite >= pdSize)
            pdWrite = 0;

        // reverb normal -> se graba en el bloque actual
        reverb.processStereo (&wl, &wr, 1);
        rec[0][(size_t) pos] = wl;
        rec[1][(size_t) pos] = wr;

        // se reproduce el bloque anterior al reves, con fundidos suaves
        const int ri = len - 1 - pos;
        float env = 1.0f;
        if (pos < fadeIn)
            env = (float) pos / (float) fadeIn;
        const int toEnd = len - pos;
        if (toEnd < fadeOut)
            env *= (float) toEnd / (float) fadeOut;

        float outL = play[0][(size_t) ri] * env;
        float outR = play[1][(size_t) ri] * env;

        // tono
        lpL += lpCoef * (outL - lpL);
        lpR += lpCoef * (outR - lpR);
        outL = lpL;
        outR = lpR;

        // ancho estereo
        const float m = 0.5f * (outL + outR);
        const float s = 0.5f * (outL - outR) * width;
        outL = m + s;
        outR = m - s;

        l[i] = (dryL * (1.0f - mix) + outL * mix) * outGain;
        r[i] = (dryR * (1.0f - mix) + outR * mix) * outGain;

        if (++pos >= len)
        {
            std::swap (rec[0], play[0]);
            std::swap (rec[1], play[1]);
            pos = 0;
        }
    }
}

juce::AudioProcessorEditor* BackVerbProcessor::createEditor()
{
    return new BackVerbEditor (*this);
}

void BackVerbProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void BackVerbProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

#ifndef ASTRAL_NO_FACTORY
#ifndef ASTRAL_PREVIEW_BUILD
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BackVerbProcessor();
}
#endif
#endif
