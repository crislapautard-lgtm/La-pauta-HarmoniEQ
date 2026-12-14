#pragma once
#include <JuceHeader.h>
#include <array>

class LaPautaHarmoniEQAudioProcessor final : public juce::AudioProcessor
{
public:
    LaPautaHarmoniEQAudioProcessor();
    ~LaPautaHarmoniEQAudioProcessor() override = default;
    void prepareToPlay(double, int) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorValueTreeState parameters;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
private:
    struct BandDSP {
        juce::dsp::IIR::Filter<float> filter;
        juce::dsp::IIR::Filter<float> bandPass;
        juce::dsp::IIR::Coefficients<float>::Ptr coefficients;
        juce::dsp::IIR::Coefficients<float>::Ptr bandPassCoefficients;
        float freq = -1.0f, gain = 999.0f, q = -1.0f;
    };
    std::array<std::array<BandDSP, 2>, 6> bands;
    double sampleRateHz = 44100.0;
    void updateFilters();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LaPautaHarmoniEQAudioProcessor)
};
