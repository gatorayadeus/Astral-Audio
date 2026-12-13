#include "VoMix.h"
#include "Assistant.h"
#include "Analyzer.h"

using namespace galaxy;

//==============================================================================
// Editor
//==============================================================================
class VoMixEditor : public GalaxyEditor,
                    public juce::FileDragAndDropTarget
{
public:
    explicit VoMixEditor (VoMixProcessor& p)
        : GalaxyEditor (p, p.apvts, makeTheme(), 9, 900, 640)
    {
        struct KDef { const char* id; const char* name; };
        struct GDef { const char* name; int row; std::vector<KDef> k; };
        const std::vector<GDef> defs = {
            { "TUNE",       0, { { "tune", "AMOUNT" }, { "key", "KEY" }, { "scale", "SCALE" } } },
            { "EQ",         0, { { "hpf", "HPF" }, { "low", "LOW" }, { "mud", "MUD" }, { "pres", "PRESENCE" }, { "air", "AIR" } } },
            { "DE-ESS",     0, { { "deess", "AMOUNT" } } },
            { "COMPRESSOR", 1, { { "thresh", "THRESH" }, { "ratio", "RATIO" }, { "attack", "ATTACK" }, { "release", "RELEASE" }, { "makeup", "MAKEUP" } } },
            { "SATURATION", 1, { { "drive", "DRIVE" } } },
            { "DOUBLER",    1, { { "dbl", "AMOUNT" } } },
            { "DELAY",      2, { { "dtime", "TIME" }, { "dfeed", "FEEDBACK" }, { "dmix", "MIX" } } },
            { "REVERB",     2, { { "rsize", "SIZE" }, { "rpre", "PRE-DLY" }, { "rmix", "MIX" } } },
            { "OUTPUT",     2, { { "output", "OUTPUT" }, { "mix", "DRY/WET" } } },
        };

        for (auto& gd : defs)
        {
            Group grp;
            grp.name = gd.name;
            grp.row = gd.row;
            for (auto& kd : gd.k)
            {
                auto& kh = addKnob (kd.id, kd.name);
                grp.knobs.push_back (&kh);
            }
            groups.push_back (std::move (grp));
        }

        int id = 1;
        for (auto& st : vomix::styles())
            styleBox.addItem (st.name, id++);
        styleBox.setTextWhenNothingSelected (juce::String::fromUTF8 ("ESTILO / ARTISTA..."));
        styleBox.setLookAndFeel (&laf);
        styleBox.onChange = [this]
        {
            const int idx = styleBox.getSelectedItemIndex();
            if (idx >= 0)
            {
                vomix::applyStyle (state, idx);
                setReply (juce::String::fromUTF8 ("Estilo ") + styleBox.getText()
                          + juce::String::fromUTF8 (" cargado (aproximación). Ahora puedes pedirme ajustes: \"más aire\", \"menos reverb\"..."));
            }
        };
        addAndMakeVisible (styleBox);

        input.setLookAndFeel (&laf);
        input.setTextToShowWhenEmpty (juce::String::fromUTF8 ("Escríbeme: hazme sonar como Junior H, más aire, autotune re menor..."),
                                      theme.light.withAlpha (0.5f));
        input.setFont (makeFont (14.0f));
        input.onReturnKey = [this] { runCommand(); };
        addAndMakeVisible (input);

        sendBtn.setLookAndFeel (&laf);
        sendBtn.onClick = [this] { runCommand(); };
        addAndMakeVisible (sendBtn);

        refBtn.setLookAndFeel (&laf);
        refBtn.onClick = [this]
        {
            chooser = std::make_unique<juce::FileChooser> ("Elige una canción o voz de referencia", juce::File(),
                                                           "*.wav;*.mp3;*.flac;*.aif;*.aiff;*.ogg");
            juce::Component::SafePointer<VoMixEditor> safe (this);
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                  [safe] (const juce::FileChooser& fc)
                                  {
                                      if (safe != nullptr && fc.getResult().existsAsFile())
                                          safe->analyseAndApply (fc.getResult());
                                  });
        };
        addAndMakeVisible (refBtn);

        replyLabel.setFont (makeFont (13.5f));
        replyLabel.setColour (juce::Label::textColourId, theme.light);
        replyLabel.setJustificationType (juce::Justification::topLeft);
        setReply (juce::String::fromUTF8 ("Hola, soy VO-MIX. Elige un estilo, escríbeme lo que quieres, o suelta aquí una canción de referencia "
                                          "(\"steal a mix\") para acercar el tono y la tonalidad."));
        addAndMakeVisible (replyLabel);

        resized();
    }

    ~VoMixEditor() override
    {
        styleBox.setLookAndFeel (nullptr);
        input.setLookAndFeel (nullptr);
        sendBtn.setLookAndFeel (nullptr);
        refBtn.setLookAndFeel (nullptr);
    }

    bool isInterestedInFileDrag (const juce::StringArray& files) override
    {
        for (auto& f : files)
            if (f.endsWithIgnoreCase (".wav") || f.endsWithIgnoreCase (".mp3") || f.endsWithIgnoreCase (".flac")
                || f.endsWithIgnoreCase (".aif") || f.endsWithIgnoreCase (".aiff") || f.endsWithIgnoreCase (".ogg"))
                return true;
        return false;
    }

    void filesDropped (const juce::StringArray& files, int, int) override
    {
        dragOver = false;
        if (files.size() > 0)
            analyseAndApply (juce::File (files[0]));
        repaint();
    }

    void fileDragEnter (const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dragOver = false; repaint(); }

    void resized() override
    {
        panels.clear();

        const int cell = 92, rowH = 142, top = 204, gapX = 8;
        int x = 24, y = top, currentRow = -1;

        for (auto& grp : groups)
        {
            if (grp.row != currentRow)
            {
                currentRow = grp.row;
                x = 24;
                y = top + grp.row * rowH;
            }

            const int n = (int) grp.knobs.size();
            const int pw = n * cell + 8;
            panels.push_back ({ grp.name, juce::Rectangle<int> (x, y, pw, rowH - 6) });

            for (int k = 0; k < n; ++k)
            {
                auto* kh = grp.knobs[(size_t) k];
                kh->label.setBounds (x + 4 + k * cell, y + 22, cell, 14);
                kh->slider.setBounds (x + 4 + k * cell, y + 36, cell, rowH - 6 - 36 - 4);
            }
            x += pw + gapX;
        }

        styleBox.setBounds (24, 84, 220, 30);
        input.setBounds (254, 84, 450, 30);
        sendBtn.setBounds (712, 84, 80, 30);
        refBtn.setBounds (800, 84, 76, 30);
        replyLabel.setBounds (30, 122, 840, 70);
    }

private:
    struct Group
    {
        juce::String name;
        int row = 0;
        std::vector<KnobHolder*> knobs;
    };

    static Theme makeTheme()
    {
        Theme t;
        t.main     = juce::Colour (0xffff4fa3);
        t.light    = juce::Colour (0xffffb3d9);
        t.deep1    = juce::Colour (0xff14031a);
        t.deep2    = juce::Colour (0xff3d0b3f);
        t.title    = "VO-MIX";
        t.subtitle = "VOCAL CHAIN ASSISTANT  -  ASTRAL EDITION";
        return t;
    }

    void setReply (const juce::String& text) { replyLabel.setText (juce::String::fromUTF8 ("> ") + text, juce::dontSendNotification); }

    void runCommand()
    {
        const auto text = input.getText().trim();
        if (text.isEmpty())
            return;
        setReply (vomix::runAssistant (state, text));
        input.clear();
    }

    void analyseAndApply (const juce::File& f)
    {
        const auto r = vomix::analyseFile (f);
        if (! r.ok)
        {
            setReply (juce::String::fromUTF8 ("No pude leer ese archivo. Prueba con WAV, MP3, FLAC o AIFF de más de unos segundos."));
            return;
        }

        static const char* const names[12] = { "Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si" };
        vomix::setVal (state, "low", r.low);
        vomix::setVal (state, "mud", r.mud);
        vomix::setVal (state, "pres", r.pres);
        vomix::setVal (state, "air", r.air);
        vomix::setVal (state, "key", (float) r.key);
        vomix::setVal (state, "scale", r.minor ? 2.0f : 1.0f);
        if (vomix::getVal (state, "tune") < 40.0f)
            vomix::setVal (state, "tune", 55.0f);

        setReply (juce::String::fromUTF8 ("Referencia analizada: tonalidad ") + names[r.key] + (r.minor ? " menor" : " mayor")
                  + juce::String::fromUTF8 (". Ajusté el EQ (graves ") + juce::String (r.low, 1) + ", lodo " + juce::String (r.mud, 1)
                  + ", presencia " + juce::String (r.pres, 1) + ", aire " + juce::String (r.air, 1)
                  + juce::String::fromUTF8 (" dB) y activé el autotune en esa tonalidad. Es una aproximación, afínalo a tu gusto."));
    }

    void drawScene (juce::Graphics& g) override
    {
        const float w = (float) getWidth(), h = (float) getHeight();
        drawBackdrop (g, w, h, theme, false);
        drawPlanet (g, w - 72.0f, 40.0f, 18.0f, theme);

        // panel del asistente
        auto chat = juce::Rectangle<float> (16.0f, 76.0f, w - 32.0f, 122.0f);
        g.setColour (juce::Colours::black.withAlpha (0.40f));
        g.fillRoundedRectangle (chat, 14.0f);
        g.setColour (dragOver ? theme.light : theme.main.withAlpha (0.65f));
        g.drawRoundedRectangle (chat, 14.0f, dragOver ? 2.5f : 1.4f);

        // paneles de la cadena
        for (auto& pnl : panels)
        {
            auto r = pnl.second.toFloat();
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.fillRoundedRectangle (r, 10.0f);
            g.setColour (theme.main.withAlpha (0.40f));
            g.drawRoundedRectangle (r, 10.0f, 1.2f);
            g.setColour (theme.light);
            g.setFont (makeFont (11.5f, juce::Font::bold));
            g.drawText (pnl.first, (int) r.getX() + 10, (int) r.getY() + 4, (int) r.getWidth() - 14, 16, juce::Justification::centredLeft);
        }
    }

    std::vector<Group> groups;
    std::vector<std::pair<juce::String, juce::Rectangle<int>>> panels;
    juce::ComboBox styleBox;
    juce::TextEditor input;
    juce::TextButton sendBtn { "HABLAR" }, refBtn { "REFERENCIA" };
    juce::Label replyLabel;
    std::unique_ptr<juce::FileChooser> chooser;
    bool dragOver = false;
};

//==============================================================================
// Procesador
//==============================================================================
VoMixProcessor::VoMixProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout VoMixProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (makeFloat ("tune", "Tune", 0.0f, 100.0f, 0.0f, " %"));
    layout.add (makeChoice ("key", "Key", juce::StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    layout.add (makeChoice ("scale", "Scale", juce::StringArray { "Chrom", "Major", "Minor" }, 0));
    layout.add (makeFloat ("hpf", "HPF", 20.0f, 400.0f, 100.0f, " Hz", 0, 0.5f));
    layout.add (makeFloat ("low", "Low", -12.0f, 12.0f, 0.0f, " dB", 1));
    layout.add (makeFloat ("mud", "Mud", -12.0f, 6.0f, 0.0f, " dB", 1));
    layout.add (makeFloat ("pres", "Presence", -6.0f, 12.0f, 0.0f, " dB", 1));
    layout.add (makeFloat ("air", "Air", -6.0f, 12.0f, 0.0f, " dB", 1));
    layout.add (makeFloat ("deess", "De-Ess", 0.0f, 100.0f, 30.0f, " %"));
    layout.add (makeFloat ("thresh", "Threshold", -40.0f, 0.0f, -18.0f, " dB", 1));
    layout.add (makeFloat ("ratio", "Ratio", 1.0f, 10.0f, 3.0f, ":1", 1));
    layout.add (makeFloat ("attack", "Attack", 1.0f, 60.0f, 10.0f, " ms", 1));
    layout.add (makeFloat ("release", "Release", 20.0f, 500.0f, 120.0f, " ms"));
    layout.add (makeFloat ("makeup", "Makeup", 0.0f, 15.0f, 3.0f, " dB", 1));
    layout.add (makeFloat ("drive", "Drive", 0.0f, 100.0f, 10.0f, " %"));
    layout.add (makeFloat ("dbl", "Doubler", 0.0f, 100.0f, 0.0f, " %"));
    layout.add (makeChoice ("dtime", "Delay Time", juce::StringArray { "1/4", "1/8", "1/8T", "1/16", "Slap" }, 1));
    layout.add (makeFloat ("dfeed", "Feedback", 0.0f, 90.0f, 25.0f, " %"));
    layout.add (makeFloat ("dmix", "Delay Mix", 0.0f, 100.0f, 0.0f, " %"));
    layout.add (makeFloat ("rsize", "Size", 0.0f, 100.0f, 35.0f, " %"));
    layout.add (makeFloat ("rpre", "Pre-Delay", 0.0f, 120.0f, 15.0f, " ms"));
    layout.add (makeFloat ("rmix", "Reverb Mix", 0.0f, 100.0f, 10.0f, " %"));
    layout.add (makeFloat ("output", "Output", -24.0f, 12.0f, 0.0f, " dB", 1));
    layout.add (makeFloat ("mix", "Dry/Wet", 0.0f, 100.0f, 100.0f, " %"));
    return layout;
}

void VoMixProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    detector.prepare (sr);
    for (int c = 0; c < 2; ++c)
    {
        shifter[(size_t) c].prepare ((int) (0.05 * sr));
        dly[(size_t) c].prepare ((int) (2.1 * sr));
        hpf[(size_t) c].reset();
        low[(size_t) c].reset();
        mud[(size_t) c].reset();
        pres[(size_t) c].reset();
        air[(size_t) c].reset();
        ess[(size_t) c].reset();
    }
    dblLine.prepare ((int) (0.1 * sr));
    preLine.prepare ((int) (0.25 * sr));
    reverb.setSampleRate (sr);
    reverb.reset();

    ratioSm = ratioTarget = 1.0f;
    env = 0.0f;
    essEnv[0] = essEnv[1] = 0.0f;
    dfLpL = dfLpR = 0.0f;
    dSm = (float) (0.25 * sr);
    lfoA = lfoB = 0.0f;
}

bool VoMixProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void VoMixProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (buffer.getNumChannels() < 2 || dly[0].size < 16)
        return;

    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    using namespace astral;

    const float tune    = get ("tune") * 0.01f;
    const int   key     = (int) get ("key");
    const int   scaleT  = (int) get ("scale");
    const float hpfHz   = get ("hpf");
    const float lowDb   = get ("low");
    const float mudDb   = get ("mud");
    const float presDb  = get ("pres");
    const float airDb   = get ("air");
    const float deess   = get ("deess") * 0.01f;
    const float thresh  = get ("thresh");
    const float ratio   = juce::jmax (1.0f, get ("ratio"));
    const float atk     = msCoef (get ("attack"), sampleRate);
    const float rel     = msCoef (get ("release"), sampleRate);
    const float makeup  = get ("makeup");
    const float drive   = get ("drive") * 0.01f;
    const float dbl     = get ("dbl") * 0.01f;
    const int   dtimeI  = (int) get ("dtime");
    const float dfeed   = get ("dfeed") * 0.01f;
    const float dmix    = get ("dmix") * 0.01f;
    const float rsize   = get ("rsize") * 0.01f;
    const float rpre    = get ("rpre");
    const float rmix    = get ("rmix") * 0.01f;
    const float outG    = dbToGain (get ("output"));
    const float mix     = get ("mix") * 0.01f;

    // tempo del DAW (si no hay, 120 BPM)
    double bpm = 120.0;
    if (auto* ph = getPlayHead())
    {
        if (auto info = ph->getPosition())
        {
            if (auto b = info->getBpm())
                bpm = *b;
        }
    }
    bpm = juce::jlimit (30.0, 300.0, bpm);

    static const double beatsTable[4] = { 1.0, 0.5, 1.0 / 3.0, 0.25 };
    float delayTarget = (dtimeI >= 0 && dtimeI < 4)
                            ? (float) (beatsTable[dtimeI] * 60.0 / bpm * sampleRate)
                            : (float) (0.09 * sampleRate);
    delayTarget = juce::jlimit (16.0f, (float) (1.9 * sampleRate), delayTarget);

    for (int c = 0; c < 2; ++c)
    {
        hpf[(size_t) c].highpass (sampleRate, hpfHz, 0.707f);
        low[(size_t) c].lowShelf (sampleRate, 110.0f, lowDb);
        mud[(size_t) c].peak (sampleRate, 320.0f, mudDb, 1.0f);
        pres[(size_t) c].peak (sampleRate, 3500.0f, presDb, 0.9f);
        air[(size_t) c].highShelf (sampleRate, 11000.0f, airDb);
        ess[(size_t) c].highpass (sampleRate, 5500.0f, 0.707f);
    }

    juce::Reverb::Parameters rp;
    rp.roomSize = rsize;
    rp.damping = 0.5f;
    rp.wetLevel = 1.0f;
    rp.dryLevel = 0.0f;
    rp.width = 1.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);

    const bool tuneOn = tune > 0.005f;
    const float winS = (float) (0.025 * sampleRate);
    const float tuneCoef = msCoef (60.0f - 55.0f * tune, sampleRate);
    const float satG = 1.0f + drive * 6.0f;
    const float satComp = 1.0f / std::sqrt (satG);
    const float satAmt = juce::jmin (1.0f, drive * 3.0f);
    const float preSamples = rpre * 0.001f * (float) sampleRate;
    const float lfoIncA = kTwoPi * 0.35f / (float) sampleRate;
    const float lfoIncB = kTwoPi * 0.27f / (float) sampleRate;

    float* ch[2] = { buffer.getWritePointer (0), buffer.getWritePointer (1) };
    const int n = buffer.getNumSamples();

    for (int i = 0; i < n; ++i)
    {
        const float in[2] = { ch[0][i], ch[1][i] };
        float x[2] = { in[0], in[1] };

        // ---- afinacion
        if (tuneOn)
        {
            if (detector.push (0.5f * (in[0] + in[1])))
            {
                const float f = detector.getFrequency();
                if (f > 0.0f)
                {
                    const float m = hzToMidi (f);
                    const float snapped = snapToScale (m, key, scaleT);
                    ratioTarget = std::exp2 ((snapped - m) * tune / 12.0f);
                }
                else
                    ratioTarget = 1.0f;
            }
            ratioSm += (ratioTarget - ratioSm) * tuneCoef;
            for (int c = 0; c < 2; ++c)
                x[c] = shifter[(size_t) c].process (x[c], ratioSm, winS);
        }

        // ---- EQ y de-esser
        for (int c = 0; c < 2; ++c)
        {
            float v = x[c];
            v = hpf[(size_t) c].process (v);
            v = low[(size_t) c].process (v);
            v = mud[(size_t) c].process (v);
            v = pres[(size_t) c].process (v);
            v = air[(size_t) c].process (v);

            if (deess > 0.001f)
            {
                const float s = ess[(size_t) c].process (v);
                const float as = std::abs (s);
                essEnv[c] += (as > essEnv[c] ? 0.2f : 0.004f) * (as - essEnv[c]);
                const float red = juce::jlimit (0.0f, 1.0f, (gainToDb (essEnv[c]) + 38.0f) / 10.0f) * deess;
                v -= s * red * 0.85f;
            }
            x[c] = v;
        }

        // ---- compresor (enlazado)
        const float level = juce::jmax (std::abs (x[0]), std::abs (x[1]));
        env += (level > env ? atk : rel) * (level - env);
        const float over = gainToDb (env) - thresh;
        const float grDb = over > 0.0f ? over * (1.0f - 1.0f / ratio) : 0.0f;
        const float gain = dbToGain (makeup - grDb);
        x[0] *= gain;
        x[1] *= gain;

        // ---- saturacion
        if (drive > 0.001f)
            for (int c = 0; c < 2; ++c)
                x[c] = x[c] * (1.0f - satAmt) + std::tanh (satG * x[c]) * satComp * satAmt;

        // ---- doblaje
        dblLine.push (0.5f * (x[0] + x[1]));
        if (dbl > 0.001f)
        {
            lfoA += lfoIncA;
            lfoB += lfoIncB;
            if (lfoA > kTwoPi) lfoA -= kTwoPi;
            if (lfoB > kTwoPi) lfoB -= kTwoPi;
            const float dA = dblLine.read ((float) (0.017 * sampleRate) + std::sin (lfoA) * 0.0012f * (float) sampleRate);
            const float dB = dblLine.read ((float) (0.024 * sampleRate) + std::sin (lfoB) * 0.0015f * (float) sampleRate);
            x[0] += dA * dbl * 0.8f;
            x[1] += dB * dbl * 0.8f;
        }

        // ---- delay estereo (ping-pong)
        const float send = 0.5f * (x[0] + x[1]);
        dSm += (delayTarget - dSm) * 0.0008f;
        const float dOutL = dly[0].read (dSm);
        const float dOutR = dly[1].read (dSm);
        dfLpL += 0.35f * (dOutL - dfLpL);
        dfLpR += 0.35f * (dOutR - dfLpR);
        dly[0].push (send + dfLpR * dfeed);
        dly[1].push (dfLpL * dfeed);

        float wetL = x[0] + dOutL * dmix * 0.7f;
        float wetR = x[1] + dOutR * dmix * 0.7f;

        // ---- reverb
        preLine.push (send + (dOutL + dOutR) * 0.15f * dmix);
        const float rin = preLine.read (preSamples);
        float rl = rin, rr = rin;
        reverb.processStereo (&rl, &rr, 1);
        wetL += rl * rmix * 0.7f;
        wetR += rr * rmix * 0.7f;

        ch[0][i] = (in[0] * (1.0f - mix) + wetL * mix) * outG;
        ch[1][i] = (in[1] * (1.0f - mix) + wetR * mix) * outG;
    }
}

juce::AudioProcessorEditor* VoMixProcessor::createEditor()
{
    return new VoMixEditor (*this);
}

void VoMixProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void VoMixProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

#ifndef ASTRAL_PREVIEW_BUILD
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VoMixProcessor();
}
#endif
