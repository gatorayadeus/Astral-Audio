#pragma once

#include "../Common/Galaxy.h"
#include "../Common/Dsp.h"
#include <array>
#include <atomic>
#include <vector>

// Instrumento VST3: tololoche (contrabajo de la musica regional mexicana) por modelado fisico.
class ToloProcessor : public juce::AudioProcessor
{
public:
    ToloProcessor();
    ~ToloProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "TOLO"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> activity { 0.0f };   // para animar las cuerdas en la interfaz

private:
    static constexpr int kVoices = 8;

    struct Voice
    {
        bool active = false, releasing = false;
        int note = -1;
        juce::uint32 age = 0;
        std::vector<float> line;
        int N = 4, w = 0;
        float k = 0.5f, g = 0.999f, relG = 0.98f, prev = 0.0f;
        float apA = 0.0f, apX = 0.0f, apY = 0.0f;
        float amp = 0.0f, knock = 0.0f, knockLp = 0.0f;
    };

    void noteOn (int note, float velocity);
    void noteOff (int note);

    std::array<Voice, kVoices> voices;
    std::array<astral::Biquad, 5> body;
    astral::Biquad toneFilter;
    juce::Reverb reverb;
    juce::Random rng { 99 };
    double sampleRate = 44100.0;
    juce::uint32 counter = 0;

    // copia de parametros usada al iniciar notas
    float pTune = 0.0f, pDecay = 2.0f, pBright = 0.6f, pPluck = 0.15f, pHard = 0.5f, pKnock = 0.4f, pMute = 0.5f, pVel = 0.7f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ToloProcessor)
};
