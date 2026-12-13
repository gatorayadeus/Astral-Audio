#include "ChoirDrop.h"

using namespace galaxy;

//==============================================================================
// Dibujo de personajes tipo garabato
//==============================================================================
namespace
{
void wobble (juce::Path& p, juce::Point<float> a, juce::Point<float> b, juce::Random& rng, float amp)
{
    p.startNewSubPath (a);
    const int segs = 3;
    for (int i = 1; i < segs; ++i)
    {
        const float t = (float) i / (float) segs;
        p.lineTo (a.x + (b.x - a.x) * t + (rng.nextFloat() - 0.5f) * amp,
                  a.y + (b.y - a.y) * t + (rng.nextFloat() - 0.5f) * amp);
    }
    p.lineTo (b);
}

void drawDoodlePerson (juce::Graphics& g, juce::Point<float> feet, float s, int seed, float mouth, float bounce,
                       juce::Colour ink, juce::Colour robe)
{
    juce::Random rng (seed);
    const float headR = 11.0f * s;
    const float bodyH = 32.0f * s;
    const juce::Point<float> hip (feet.x, feet.y - 22.0f * s + bounce);
    const juce::Point<float> neck (feet.x, hip.y - bodyH);
    const juce::Point<float> headC (neck.x, neck.y - headR - 1.0f * s);
    const float lw = juce::jmax (1.3f, 2.0f * s);
    const juce::PathStrokeType stroke (lw, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    // tunica con rayitas
    juce::Path robePath;
    robePath.addTriangle (neck.x, neck.y + 2.0f * s, feet.x - 17.0f * s, feet.y + bounce, feet.x + 17.0f * s, feet.y + bounce);
    g.setColour (robe.withAlpha (0.35f));
    g.fillPath (robePath);

    juce::Path hatch;
    for (int i = -3; i <= 3; ++i)
    {
        const float x0 = feet.x + (float) i * 4.5f * s;
        wobble (hatch, { x0 * 0.7f + neck.x * 0.3f, neck.y + 12.0f * s }, { x0, feet.y - 2.0f * s + bounce }, rng, 1.2f * s);
    }
    g.setColour (robe.withAlpha (0.55f));
    g.strokePath (hatch, juce::PathStrokeType (juce::jmax (0.8f, 1.0f * s)));

    // contorno de la tunica, brazos y piernas
    juce::Path lines;
    wobble (lines, { neck.x, neck.y + 2.0f * s }, { feet.x - 17.0f * s, feet.y + bounce }, rng, 1.5f * s);
    wobble (lines, { neck.x, neck.y + 2.0f * s }, { feet.x + 17.0f * s, feet.y + bounce }, rng, 1.5f * s);
    wobble (lines, { feet.x - 17.0f * s, feet.y + bounce }, { feet.x + 17.0f * s, feet.y + bounce }, rng, 1.5f * s);

    const float armUp = 8.0f + 14.0f * (rng.nextFloat());
    wobble (lines, { neck.x, neck.y + 9.0f * s }, { neck.x - 20.0f * s, neck.y - armUp * s * 0.6f }, rng, 1.5f * s);
    wobble (lines, { neck.x, neck.y + 9.0f * s }, { neck.x + 20.0f * s, neck.y + (rng.nextBool() ? -armUp : 6.0f) * s * 0.6f }, rng, 1.5f * s);
    g.setColour (ink);
    g.strokePath (lines, stroke);

    // cabeza
    juce::Path head;
    const int pts = 18;
    for (int i = 0; i < pts; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * (float) i / (float) pts;
        const float r = headR + (rng.nextFloat() - 0.5f) * 1.6f * s;
        const float px = headC.x + std::cos (a) * r;
        const float py = headC.y + std::sin (a) * r;
        if (i == 0)
            head.startNewSubPath (px, py);
        else
            head.lineTo (px, py);
    }
    head.closeSubPath();
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.fillPath (head);
    g.setColour (ink);
    g.strokePath (head, stroke);

    // pelo (garabatos)
    juce::Path hair;
    for (int i = 0; i < 4; ++i)
    {
        const float hx = headC.x + ((float) i - 1.5f) * 4.0f * s;
        wobble (hair, { hx, headC.y - headR + 1.0f * s }, { hx + (rng.nextFloat() - 0.5f) * 5.0f * s, headC.y - headR - 5.0f * s }, rng, 1.0f * s);
    }
    g.strokePath (hair, juce::PathStrokeType (juce::jmax (0.9f, 1.4f * s)));

    // cara cantando
    g.setColour (ink);
    g.fillEllipse (headC.x - 4.5f * s, headC.y - 3.5f * s, 2.2f * s, 2.2f * s);
    g.fillEllipse (headC.x + 2.3f * s, headC.y - 3.5f * s, 2.2f * s, 2.2f * s);
    const float mh = (1.5f + 7.0f * mouth) * s;
    g.setColour (juce::Colour (0xff04140a));
    g.fillEllipse (headC.x - 2.8f * s, headC.y + 1.5f * s, 5.6f * s, mh);
    g.setColour (ink);
    g.drawEllipse (headC.x - 2.8f * s, headC.y + 1.5f * s, 5.6f * s, mh, 1.0f);

    // notas musicales
    g.setFont (symbolFont (15.0f * s));
    g.setColour (ink.withAlpha (0.35f + 0.55f * mouth));
    g.drawText (juce::String::charToString (static_cast<juce::juce_wchar> (rng.nextBool() ? 0x266A : 0x266B)),
                juce::Rectangle<float> (18.0f * s, 18.0f * s).withCentre ({ headC.x + 17.0f * s, headC.y - 14.0f * s }),
                juce::Justification::centred, false);
}
} // namespace

//==============================================================================
// Editor
//==============================================================================
class ChoirDropEditor : public GalaxyEditor,
                        public juce::FileDragAndDropTarget,
                        private juce::Timer
{
public:
    explicit ChoirDropEditor (ChoirDropProcessor& p)
        : GalaxyEditor (p, p.apvts, makeTheme(), 8, 900, 600), proc (p)
    {
        const char* ids[]   = { "voices", "detune", "spread", "human", "vibdepth", "vibrate", "harmony", "key",
                                "scale", "width", "tone", "rsize", "rmix", "dry", "choir", "output" };
        const char* names[] = { "VOICES", "DETUNE", "SPREAD", "HUMANIZE", "VIBRATO", "VIB RATE", "HARMONY", "KEY",
                                "SCALE", "WIDTH", "TONE", "ROOM", "ROOM MIX", "DRY", "CHOIR", "OUTPUT" };
        for (int i = 0; i < 16; ++i)
            addKnob (ids[i], names[i]);

        for (auto* b : { &recBtn, &playBtn, &clearBtn, &loadBtn })
        {
            b->setLookAndFeel (&laf);
            addAndMakeVisible (*b);
        }

        sourceBox.setLookAndFeel (&laf);
        sourceBox.addItemList (juce::StringArray { "LIVE", "CLIP" }, 1);
        addAndMakeVisible (sourceBox);
        sourceAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (p.apvts, "source", sourceBox);

        loopBtn.setLookAndFeel (&laf);
        addAndMakeVisible (loopBtn);
        loopAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "loop", loopBtn);

        recBtn.onClick = [this]
        {
            if (proc.isRecording())
            {
                proc.stopRecording();
                recBtn.setButtonText ("REC");
                if (auto* prm = proc.apvts.getParameter ("source"))
                    prm->setValueNotifyingHost (1.0f);
            }
            else
            {
                proc.startRecording();
                recBtn.setButtonText ("STOP");
            }
        };
        playBtn.onClick  = [this] { proc.setPreview (! proc.isPreviewing()); };
        clearBtn.onClick = [this] { proc.clearClip(); };
        loadBtn.onClick  = [this]
        {
            chooser = std::make_unique<juce::FileChooser> ("Elige una voz", juce::File(), "*.wav;*.mp3;*.flac;*.aif;*.aiff;*.ogg");
            juce::Component::SafePointer<ChoirDropEditor> safe (this);
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                                  [safe] (const juce::FileChooser& fc)
                                  {
                                      if (safe != nullptr && fc.getResult().existsAsFile())
                                          safe->loadFile (fc.getResult());
                                  });
        };

        resized();
        startTimerHz (30);
    }

    ~ChoirDropEditor() override
    {
        stopTimer();
        for (auto* b : { &recBtn, &playBtn, &clearBtn, &loadBtn })
            b->setLookAndFeel (nullptr);
        sourceBox.setLookAndFeel (nullptr);
        loopBtn.setLookAndFeel (nullptr);
    }

    // arrastrar archivos de audio sobre el plugin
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
        if (files.size() > 0)
            loadFile (juce::File (files[0]));
        dragOver = false;
        repaint();
    }

    void fileDragEnter (const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dragOver = false; repaint(); }

    void resized() override
    {
        GalaxyEditor::resized();
        recBtn.setBounds (34, 196, 62, 26);
        playBtn.setBounds (102, 196, 62, 26);
        clearBtn.setBounds (170, 196, 62, 26);
        loadBtn.setBounds (238, 196, 70, 26);
        sourceBox.setBounds (318, 196, 78, 26);
        loopBtn.setBounds (402, 196, 62, 26);
    }

private:
    static Theme makeTheme()
    {
        Theme t;
        t.main     = juce::Colour (0xff35d46b);
        t.light    = juce::Colour (0xffb4ffc8);
        t.deep1    = juce::Colour (0xff031a0c);
        t.deep2    = juce::Colour (0xff0b4d24);
        t.title    = "CHOIRDROP";
        t.subtitle = "STADIUM CHOIR GENERATOR  -  ASTRAL EDITION";
        return t;
    }

    juce::Rectangle<int> getKnobArea() const override
    {
        auto a = getLocalBounds().reduced (14, 0);
        a.removeFromTop (246);
        a.removeFromBottom (10);
        return a;
    }

    juce::Rectangle<int> zoneBounds() const { return { 24, 80, 450, 150 }; }
    juce::Rectangle<int> choirBounds() const { return { 484, 70, 400, 170 }; }

    void loadFile (const juce::File& f)
    {
        if (proc.loadClipFromFile (f))
        {
            if (auto* prm = proc.apvts.getParameter ("source"))
                prm->setValueNotifyingHost (1.0f);
        }
    }

    void timerCallback() override
    {
        const float target = proc.outLevel.load();
        level += (juce::jlimit (0.0f, 1.0f, target * 2.5f) - level) * 0.35f;
        phase += 0.22f;

        if (proc.clipVersion.load() != lastVersion)
        {
            lastVersion = proc.clipVersion.load();
            proc.getClipPeaks (peaks, 220);
        }

        if (wasRecording && ! proc.isRecording())
            proc.stopRecording();
        wasRecording = proc.isRecording();

        recBtn.setButtonText (proc.isRecording() ? "STOP" : "REC");
        playBtn.setButtonText (proc.isPreviewing() ? "STOP" : "PLAY");

        repaint (zoneBounds());
        repaint (choirBounds());
    }

    void drawScene (juce::Graphics& g) override
    {
        const float w = (float) getWidth(), h = (float) getHeight();
        drawBackdrop (g, w, h, theme, true);

        // zona para arrastrar la voz
        auto zone = zoneBounds().toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (zone, 14.0f);
        g.setColour (dragOver ? theme.light : theme.main.withAlpha (0.7f));
        {
            juce::Path outline;
            outline.addRoundedRectangle (zone.reduced (2.0f), 12.0f);
            juce::Path dashed;
            const float dashes[] = { 7.0f, 5.0f };
            juce::PathStrokeType (dragOver ? 2.5f : 1.6f).createDashedStroke (dashed, outline, dashes, 2);
            g.fillPath (dashed);
        }

        auto wave = zone.reduced (14.0f, 12.0f).withTrimmedBottom (40.0f);
        if (proc.getClipLength() > 0 && ! peaks.empty())
        {
            const float midY = wave.getCentreY();
            const int n = (int) peaks.size();
            juce::Path wf;
            for (int i = 0; i < n; ++i)
            {
                const float x = wave.getX() + wave.getWidth() * (float) i / (float) n;
                const float a = juce::jlimit (0.02f, 1.0f, peaks[(size_t) i]) * wave.getHeight() * 0.5f;
                wf.addRectangle (x, midY - a, wave.getWidth() / (float) n * 0.7f, a * 2.0f);
            }
            g.setGradientFill (juce::ColourGradient (theme.light, 0.0f, wave.getY(), theme.main, 0.0f, wave.getBottom(), false));
            g.fillPath (wf);
        }
        else
        {
            g.setColour (theme.light.withAlpha (0.9f));
            g.setFont (makeFont (17.0f, juce::Font::bold));
            g.drawText (juce::String::fromUTF8 ("ARRASTRA UNA VOZ AQU\xC3\x8D"), wave.withTrimmedBottom (26.0f).toNearestInt(), juce::Justification::centred);
            g.setFont (makeFont (12.0f));
            g.setColour (theme.light.withAlpha (0.65f));
            g.drawText (juce::String::fromUTF8 ("o graba desde tu DAW con REC (modo CLIP) \xE2\x80\x94 o usa LIVE con tu pista"),
                        wave.withTrimmedTop (30.0f).toNearestInt(), juce::Justification::centred);
        }

        // coro de garabatos
        auto cb = choirBounds();
        const float baseY = (float) cb.getBottom() - 6.0f;
        const float cx = (float) cb.getCentreX();
        struct P { float dx, dy, s; };
        const P people[] = { { -150, -34, 0.78f }, { -50, -40, 0.78f }, { 50, -40, 0.78f }, { 150, -34, 0.78f },
                             { -100, -10, 0.95f }, { 0, -14, 0.95f }, { 100, -10, 0.95f } };
        int idx = 0;
        for (auto& p : people)
        {
            const float bounce = -level * 5.0f * std::abs (std::sin (phase + (float) idx * 0.9f));
            const float mouth = juce::jlimit (0.1f, 1.0f, 0.2f + level * (0.6f + 0.4f * std::sin (phase * 1.7f + (float) idx)));
            drawDoodlePerson (g, { cx + p.dx, baseY + p.dy }, p.s, 100 + idx * 17, mouth, bounce,
                              theme.light, idx % 2 == 0 ? theme.main : juce::Colour (0xff7be8a0));
            ++idx;
        }
    }

    ChoirDropProcessor& proc;
    juce::TextButton recBtn { "REC" }, playBtn { "PLAY" }, clearBtn { "CLEAR" }, loadBtn { "CARGAR" };
    juce::ComboBox sourceBox;
    juce::ToggleButton loopBtn { "LOOP" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> sourceAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> loopAtt;
    std::unique_ptr<juce::FileChooser> chooser;

    std::vector<float> peaks;
    int lastVersion = -1;
    float level = 0.0f, phase = 0.0f;
    bool dragOver = false, wasRecording = false;
};

//==============================================================================
// Procesador
//==============================================================================
ChoirDropProcessor::ChoirDropProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout ChoirDropProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (makeInt   ("voices", "Voices", 2, 16, 8));
    layout.add (makeFloat ("detune", "Detune", 0.0f, 50.0f, 14.0f, " ct"));
    layout.add (makeFloat ("spread", "Spread", 0.0f, 80.0f, 30.0f, " ms"));
    layout.add (makeFloat ("human", "Humanize", 0.0f, 100.0f, 40.0f, " %"));
    layout.add (makeFloat ("vibdepth", "Vibrato", 0.0f, 40.0f, 8.0f, " ct"));
    layout.add (makeFloat ("vibrate", "Vib Rate", 2.0f, 8.0f, 5.0f, " Hz", 1));
    layout.add (makeChoice ("harmony", "Harmony", juce::StringArray { "Unison", "Octaves", "Power", "Triad", "Gospel" }, 3));
    layout.add (makeChoice ("key", "Key", juce::StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));
    layout.add (makeChoice ("scale", "Scale", juce::StringArray { "Free Maj", "Free Min", "Auto Maj", "Auto Min" }, 0));
    layout.add (makeFloat ("width", "Width", 0.0f, 100.0f, 90.0f, " %"));
    layout.add (makeFloat ("tone", "Tone", 1000.0f, 20000.0f, 12000.0f, " Hz", 0, 0.4f));
    layout.add (makeFloat ("rsize", "Room", 0.0f, 100.0f, 80.0f, " %"));
    layout.add (makeFloat ("rmix", "Room Mix", 0.0f, 100.0f, 30.0f, " %"));
    layout.add (makeFloat ("dry", "Dry", 0.0f, 100.0f, 60.0f, " %"));
    layout.add (makeFloat ("choir", "Choir", 0.0f, 150.0f, 100.0f, " %"));
    layout.add (makeFloat ("output", "Output", -24.0f, 12.0f, 0.0f, " dB", 1));
    layout.add (makeChoice ("source", "Source", juce::StringArray { "Live", "Clip" }, 0));
    layout.add (makeBool ("loop", "Loop", true));
    return layout;
}

void ChoirDropProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    ring.prepare ((int) (0.5 * sr));
    detector.prepare (sr);

    juce::Random seed (4242);
    for (auto& v : voices)
    {
        v.shifter.prepare ((int) (0.06 * sr));
        v.r1 = seed.nextFloat() * 2.0f - 1.0f;
        v.r2 = seed.nextFloat() * 2.0f - 1.0f;
        v.r3 = seed.nextFloat() * 2.0f - 1.0f;
        v.vibPhase = seed.nextFloat() * astral::kTwoPi;
        v.drift = 0.0f;
        v.ratio = v.ratioTarget = 1.0f;
    }

    reverb.setSampleRate (sr);
    reverb.reset();
    recBuf.assign ((size_t) (30.0 * sr), 0.0f);
    recPos = 0;
    lpL = lpR = lvl = 0.0f;
    clipPos = 0.0;
    wasPlaying = clipPlaying = false;
    lastMidi = 60.0f;
}

bool ChoirDropProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ChoirDropProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (buffer.getNumChannels() < 2 || ring.size < 16)
        return;

    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    const int   nVoices   = juce::jlimit (1, kMaxVoices, (int) get ("voices"));
    const float detune    = get ("detune");
    const float spreadMs  = get ("spread");
    const float human     = get ("human") * 0.01f;
    const float vibDepth  = get ("vibdepth");
    const float vibRate   = get ("vibrate");
    const int   harmony   = juce::jlimit (0, 4, (int) get ("harmony"));
    const int   keyIdx    = (int) get ("key");
    const int   scaleIdx  = (int) get ("scale");
    const float width     = get ("width") * 0.01f;
    const float toneHz    = get ("tone");
    const float rsize     = get ("rsize") * 0.01f;
    const float rmix      = get ("rmix") * 0.01f;
    const float dryG      = get ("dry") * 0.01f;
    const float choirG    = get ("choir") * 0.01f;
    const float outG      = astral::dbToGain (get ("output"));
    const bool  clipMode  = ((int) get ("source")) == 1;
    const bool  loopClip  = get ("loop") > 0.5f;

    // ---- estado del DAW
    bool hostPlaying = false;
    if (auto* ph = getPlayHead())
    {
        if (auto info = ph->getPosition())
            hostPlaying = info->getIsPlaying();
    }

    const bool wantPlay = hostPlaying || preview.load();
    if (wantPlay && ! wasPlaying)
    {
        clipPos = 0.0;
        clipPlaying = true;
    }
    if (! wantPlay)
        clipPlaying = false;
    wasPlaying = wantPlay;

    juce::SpinLock::ScopedTryLockType clipTry (clipLock);
    const bool haveClip = clipTry.isLocked() && ! clip.empty();
    const int clipSize = haveClip ? (int) clip.size() : 0;

    // ---- reparto de voces (grados e intervalos)
    static const int specDeg[5][6]  = { { 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0 }, { 0, 4, 0, 0, 0, 0 }, { 0, 2, 4, 0, 0, 0 }, { 0, 2, 4, 6, 1, 0 } };
    static const int specOct[5][6]  = { { 0, 0, 0, 0, 0, 0 }, { 0, -12, 12, 0, 0, 0 }, { 0, 0, -12, 0, 0, 0 }, { 0, 0, 0, -12, 0, 0 }, { 0, 0, 0, 0, 12, -12 } };
    static const int specCount[5]   = { 1, 3, 3, 4, 6 };

    const bool autoMode = scaleIdx >= 2;
    const int minor = (scaleIdx == 1 || scaleIdx == 3) ? 1 : 0;

    for (int v = 0; v < nVoices; ++v)
    {
        auto& vo = voices[(size_t) v];
        const int s = v % specCount[harmony];
        vo.degree = specDeg[harmony][s];
        vo.octSemis = specOct[harmony][s];

        const float pos = std::fmod ((float) v * 0.618034f, 1.0f) * 2.0f - 1.0f;
        const float pan = juce::jlimit (-1.0f, 1.0f, pos * width);
        const float ang = (pan + 1.0f) * astral::kPi * 0.25f;
        vo.gL = std::cos (ang);
        vo.gR = std::sin (ang);
    }

    auto updateTargets = [&]()
    {
        for (int v = 0; v < nVoices; ++v)
        {
            auto& vo = voices[(size_t) v];
            float semis;
            if (autoMode)
                semis = astral::harmonyShift (lastMidi, keyIdx, minor, vo.degree) + (float) vo.octSemis;
            else
                semis = astral::degreeToSemis (vo.degree, minor) + (float) vo.octSemis;
            semis += detune * vo.r1 * 0.01f;
            vo.ratioTarget = std::exp2 (semis / 12.0f);
        }
    };
    updateTargets();

    const float winS = (float) (0.04 * sampleRate);
    const float norm = choirG / std::sqrt ((float) nVoices);
    const float toneCoef = 1.0f - std::exp (-astral::kTwoPi * toneHz / (float) sampleRate);
    const float spreadSamples = spreadMs * 0.001f * (float) sampleRate;
    const float vibInc = astral::kTwoPi / (float) sampleRate;

    juce::Reverb::Parameters rp;
    rp.roomSize = rsize;
    rp.damping = 0.35f;
    rp.wetLevel = 1.0f;
    rp.dryLevel = 0.0f;
    rp.width = 1.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);

    float* l = buffer.getWritePointer (0);
    float* r = buffer.getWritePointer (1);
    const int n = buffer.getNumSamples();

    for (int i = 0; i < n; ++i)
    {
        const float monoIn = 0.5f * (l[i] + r[i]);

        if (recording.load())
        {
            const int rpos = recPos.load();
            if (rpos < (int) recBuf.size())
            {
                recBuf[(size_t) rpos] = monoIn;
                recPos.store (rpos + 1);
            }
            else
                recording.store (false);
        }

        // ---- fuente: pista en vivo o clip
        float src = monoIn;
        if (clipMode)
        {
            src = 0.0f;
            if (haveClip && clipPlaying)
            {
                const int ci = (int) clipPos;
                if (ci >= 0 && ci < clipSize)
                    src = clip[(size_t) ci];
                clipPos += 1.0;
                if (clipPos >= (double) clipSize)
                {
                    if (loopClip)
                        clipPos = 0.0;
                    else
                    {
                        clipPlaying = false;
                        preview.store (false);
                    }
                }
            }
        }

        ring.push (src);

        if (detector.push (src))
        {
            const float f = detector.getFrequency();
            if (f > 0.0f)
            {
                lastMidi += (astral::hzToMidi (f) - lastMidi) * 0.6f;
                updateTargets();
            }
            for (int v = 0; v < nVoices; ++v)
            {
                auto& vo = voices[(size_t) v];
                const float target = (rng.nextFloat() * 2.0f - 1.0f) * 18.0f * human;
                vo.drift += (target - vo.drift) * 0.25f;
            }
        }

        // ---- voces del coro
        float cL = 0.0f, cR = 0.0f;
        for (int v = 0; v < nVoices; ++v)
        {
            auto& vo = voices[(size_t) v];

            vo.vibPhase += vibInc * vibRate * (1.0f + 0.15f * vo.r2);
            if (vo.vibPhase > astral::kTwoPi)
                vo.vibPhase -= astral::kTwoPi;

            vo.ratio += (vo.ratioTarget - vo.ratio) * 0.003f;
            const float cents = vibDepth * std::sin (vo.vibPhase) + vo.drift;
            const float ratio = vo.ratio * std::exp2 (cents / 1200.0f);

            const float d = 2.0f + spreadSamples * (0.5f + 0.5f * vo.r3);
            const float x = ring.read (d);
            const float y = vo.shifter.process (x, ratio, winS);

            cL += y * vo.gL;
            cR += y * vo.gR;
        }

        cL *= norm;
        cR *= norm;

        lpL += toneCoef * (cL - lpL);
        lpR += toneCoef * (cR - lpR);
        cL = lpL;
        cR = lpR;

        float rl = 0.5f * (cL + cR);
        float rr = rl;
        reverb.processStereo (&rl, &rr, 1);

        const float outL = (src * dryG + cL + rl * rmix) * outG;
        const float outR = (src * dryG + cR + rr * rmix) * outG;
        l[i] = outL;
        r[i] = outR;

        lvl = juce::jmax (lvl * 0.9995f, std::abs (outL), std::abs (outR));
    }

    outLevel.store (lvl);
}

//==============================================================================
bool ChoirDropProcessor::loadClipFromFile (const juce::File& file)
{
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader (fm.createReaderFor (file));
    if (reader == nullptr || reader->lengthInSamples < 16)
        return false;

    const juce::int64 maxSrc = (juce::int64) (reader->sampleRate * 60.0);
    const int n = (int) juce::jmin (reader->lengthInSamples, maxSrc);
    const int chans = (int) juce::jmin (2u, reader->numChannels);

    juce::AudioBuffer<float> tmp (chans, n);
    reader->read (&tmp, 0, n, 0, true, true);

    std::vector<float> mono ((size_t) n, 0.0f);
    for (int c = 0; c < chans; ++c)
    {
        const float* src = tmp.getReadPointer (c);
        for (int i = 0; i < n; ++i)
            mono[(size_t) i] += src[i] / (float) chans;
    }

    const double ratio = reader->sampleRate / sampleRate;
    const int outLen = juce::jmax (16, (int) ((double) n / ratio));
    std::vector<float> out ((size_t) outLen, 0.0f);
    for (int i = 0; i < outLen; ++i)
    {
        const double p = (double) i * ratio;
        const int i0 = juce::jmin (n - 1, (int) p);
        const int i1 = juce::jmin (n - 1, i0 + 1);
        const float fr = (float) (p - (double) i0);
        out[(size_t) i] = mono[(size_t) i0] * (1.0f - fr) + mono[(size_t) i1] * fr;
    }

    {
        juce::SpinLock::ScopedLockType sl (clipLock);
        clip = std::move (out);
        clipLength.store ((int) clip.size());
    }
    clipVersion.fetch_add (1);
    return true;
}

void ChoirDropProcessor::clearClip()
{
    preview.store (false);
    {
        juce::SpinLock::ScopedLockType sl (clipLock);
        clip.clear();
        clipLength.store (0);
    }
    clipVersion.fetch_add (1);
}

void ChoirDropProcessor::startRecording()
{
    recPos.store (0);
    recording.store (true);
}

void ChoirDropProcessor::stopRecording()
{
    recording.store (false);
    const int n = juce::jmin (recPos.load(), (int) recBuf.size());
    if (n > 16)
    {
        {
            juce::SpinLock::ScopedLockType sl (clipLock);
            clip.assign (recBuf.begin(), recBuf.begin() + n);
            clipLength.store (n);
        }
        recPos.store (0);
        clipVersion.fetch_add (1);
    }
}

void ChoirDropProcessor::getClipPeaks (std::vector<float>& peaks, int bins)
{
    peaks.assign ((size_t) bins, 0.0f);
    juce::SpinLock::ScopedLockType sl (clipLock);
    const int n = (int) clip.size();
    if (n <= 0)
        return;

    for (int b = 0; b < bins; ++b)
    {
        const int s0 = (int) ((juce::int64) n * b / bins);
        const int s1 = juce::jmax (s0 + 1, (int) ((juce::int64) n * (b + 1) / bins));
        float m = 0.0f;
        for (int i = s0; i < s1 && i < n; ++i)
            m = juce::jmax (m, std::abs (clip[(size_t) i]));
        peaks[(size_t) b] = m;
    }
}

juce::AudioProcessorEditor* ChoirDropProcessor::createEditor()
{
    return new ChoirDropEditor (*this);
}

void ChoirDropProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void ChoirDropProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

#ifndef ASTRAL_PREVIEW_BUILD
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ChoirDropProcessor();
}
#endif
