#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "GebeqDSP.h"

class GebeqProcessor final : public juce::AudioProcessor
{
public:
    GebeqProcessor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlock (juce::AudioBuffer<double>&, juce::MidiBuffer&) override;
    bool supportsDoublePrecisionProcessing() const override { return true; }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "gebeq"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState state;

private:
    template <typename Sample> void process (juce::AudioBuffer<Sample>&);
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    std::array<std::atomic<float>*, 4> params {};
    std::atomic<float>* gainParam = nullptr;
    std::atomic<float>* hpfParam = nullptr;
    std::atomic<float>* autoParam = nullptr;
    std::array<juce::SmoothedValue<double>, 4> smoothed;
    juce::SmoothedValue<double> outputDb, hpfMix;
    std::array<double, 4> applied {};
    double autoDb = 0.0;
    gebeq::Equalizer eq;
    gebeq::Biquad hpf;
    std::array<gebeq::State, gebeq::kMaxChannels> hpfState {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GebeqProcessor)
};
