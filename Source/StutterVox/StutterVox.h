#pragma once

#include "../Common/Galaxy.h"
#include <array>
#include <vector>

class StutterVoxProcessor : public juce::AudioProcessor
{
public:
    StutterVoxProcessor();
    ~StutterVoxProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "STUTTERVOX"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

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
    double phase = 0.0;
    int ringSize = 1, wp = 0, sliceLen = 1, loopPos = 0, repeatIndex = 0, holdCount = 0;
    bool active = false;
    float activeGain = 0.0f, peak = 0.0f, repGain = 1.0f;
    float lpL = 0.0f, lpR = 0.0f, heldL = 0.0f, heldR = 0.0f;
    std::array<std::vector<float>, 2> ring, loop;
    juce::Random rng;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StutterVoxProcessor)
};
