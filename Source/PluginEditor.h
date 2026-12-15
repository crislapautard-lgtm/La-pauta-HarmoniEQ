#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class LaPautaHarmoniEQAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                                   private juce::Timer
{
public:
    explicit LaPautaHarmoniEQAudioProcessorEditor(LaPautaHarmoniEQAudioProcessor&);
    ~LaPautaHarmoniEQAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void timerCallback() override;
    void drawResponse(juce::Graphics&, juce::Rectangle<float>);
    class BandCard final : public juce::Component
    {
    public:
        BandCard(LaPautaHarmoniEQAudioProcessor&, int index);
        void paint(juce::Graphics&) override;
        void resized() override;
    private:
        juce::Label title;
        juce::ComboBox mode;
        std::array<juce::Slider,5> knobs;
        std::array<juce::Label,5> labels;
        std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>,5> attachments;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAttachment;
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BandCard)
    };
    LaPautaHarmoniEQAudioProcessor& processor;
    juce::OwnedArray<BandCard> cards;
    juce::Slider output;
    juce::Label outputLabel, brand, subtitle, status;
    juce::Rectangle<int> graphBounds;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LaPautaHarmoniEQAudioProcessorEditor)
};
