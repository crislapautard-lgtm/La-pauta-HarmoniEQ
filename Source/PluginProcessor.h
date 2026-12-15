#pragma once
#include <JuceHeader.h>
#include "Dsp.h"

class LaPautaHarmoniEQAudioProcessor final : public juce::AudioProcessor
{
public:
    LaPautaHarmoniEQAudioProcessor();
    ~LaPautaHarmoniEQAudioProcessor() override = default;

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // Comunicacion con la interfaz (lock-free)
    hq::AnalyzerFifo analyzerFifo;
    std::atomic<bool> analyzerActive { false };
    std::atomic<float> inputPeak { 0.0f }, outputPeak { 0.0f };

    struct BandParams
    {
        std::atomic<float> *freq, *gain, *q, *mode, *amount, *mix, *bypass;
    };
    std::array<BandParams, hq::numBands> bandParams {};

private:
    static constexpr int chunkSize = 32;

    struct Band
    {
        // Valores suavizados
        double freq = 1000.0, gain = 0.0, q = 0.8;
        float amount = 0.25f, wet = 0.0f, active = 1.0f;
        int mode = 0;
        bool dirty = true;
        hq::Coeffs peak, bandPass;
        struct Channel
        {
            hq::State peak, bandPass;
            double dcX = 0.0, dcY = 0.0;
            void resetHarmonic() noexcept { bandPass.reset(); dcX = dcY = 0.0; }
        };
        std::array<Channel, 2> ch;
    };

    void processBand (Band&, const BandParams&, float* const* audio, int numChannels, int num) noexcept;

    std::array<Band, hq::numBands> bands;
    std::atomic<float>* inputParam = nullptr;
    std::atomic<float>* outputParam = nullptr;
    double sampleRateHz = 44100.0, dcR = 0.999;
    float inGain = 1.0f, outGain = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LaPautaHarmoniEQAudioProcessor)
};
