#pragma once

#include "../Common/Galaxy.h"
#include "../Common/Dsp.h"
#include <array>
#include <vector>

class VoMixProcessor : public juce::AudioProcessor
{
public:
    VoMixProcessor();
    ~VoMixProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "VO-MIX"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState apvts;

private:
    double sampleRate = 44100.0;
    astral::PitchDetector detector;
    std::array<astral::PitchShifter, 2> shifter;
    std::array<astral::Biquad, 2> hpf, low, mud, pres, air, ess;
    std::array<astral::DelayLine, 2> dly;
    astral::DelayLine dblLine, preLine;
    juce::Reverb reverb;

    float ratioSm = 1.0f, ratioTarget = 1.0f, env = 0.0f;
    float essEnv[2] = { 0.0f, 0.0f };
    float dfLpL = 0.0f, dfLpR = 0.0f, dSm = 0.0f;
    float lfoA = 0.0f, lfoB = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VoMixProcessor)
};
