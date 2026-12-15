#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

namespace hq
{
class ChromeLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    ChromeLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool, bool) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    float scale = 1.0f;
};

// Analizador de espectro, curva de EQ y los seis puntos.
class SpectrumGraph final : public juce::Component
{
public:
    explicit SpectrumGraph (LaPautaHarmoniEQAudioProcessor&);

    std::function<void (int)> onBandSelected;
    void setSelected (int band) { selected = band; repaint(); }
    void tick();   // ~15 veces por segundo
    void setUiScale (float s) { uiScale = s; rebuildBackground(); }

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    juce::Point<float> pointFor (int band) const;

private:
    static constexpr int fftOrder = 12, fftSize = 1 << fftOrder;
    static constexpr float maxDb = 18.0f, floorDb = -84.0f;

    float xFor (double hz) const;
    double hzFor (float x) const;
    float yFor (double db) const;
    int bandAt (juce::Point<float>) const;
    void rebuildBackground();
    bool updateSpectrum();
    double parameterHash() const;
    void setParam (const juce::String& id, float value);
    juce::RangedAudioParameter* param (int band, const char* suffix) const;

    LaPautaHarmoniEQAudioProcessor& processor;
    juce::dsp::FFT fft { fftOrder };
    juce::dsp::WindowingFunction<float> window { (size_t) fftSize, juce::dsp::WindowingFunction<float>::hann, false };
    std::array<float, fftSize * 2> fftData {};
    std::vector<float> levels;   // un valor 0..1 por columna
    uint32_t lastWritten = 0;
    bool spectrumVisible = false;
    double lastHash = 0.0;
    juce::Rectangle<float> plot;
    juce::Image background;
    float uiScale = 1.0f;
    int selected = 0, dragging = -1;
};

class LevelMeter final : public juce::Component
{
public:
    explicit LevelMeter (const juce::String& n) : name (n) {}
    void push (float peak);
    void paint (juce::Graphics&) override;
    float uiScale = 1.0f;
private:
    juce::String name;
    float level = -60.0f;
};
} // namespace hq

class LaPautaHarmoniEQAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                                   private juce::Timer
{
public:
    static constexpr int compactSize = 380; // ~10 x 10 cm con Windows al 100 % (96 DPI)

    explicit LaPautaHarmoniEQAudioProcessorEditor (LaPautaHarmoniEQAudioProcessor&);
    ~LaPautaHarmoniEQAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void parentHierarchyChanged() override;

    void selectBand (int);

private:
    void timerCallback() override;
    void useSoftwareRenderer();

    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    LaPautaHarmoniEQAudioProcessor& processor;
    hq::ChromeLookAndFeel look;
    hq::SpectrumGraph graph;
    hq::LevelMeter inMeter { "IN" }, outMeter { "OUT" };
    std::array<juce::TextButton, hq::numBands> tabs;
    juce::TextButton bypass { "BYPASS" };
    juce::ComboBox mode;
    std::array<juce::Slider, 5> knobs;   // FREQ GAIN Q AMOUNT MIX
    std::array<juce::Label, 5> knobLabels;
    juce::Slider input, output;
    juce::Label inputLabel, outputLabel;
    std::array<std::unique_ptr<SliderAttachment>, 5> knobAttachments;
    std::unique_ptr<SliderAttachment> inputAttachment, outputAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    juce::Rectangle<int> headerArea, eqArea, harmonicArea;
    float uiScale = 1.0f;
    int selected = 0;
    bool ready = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LaPautaHarmoniEQAudioProcessorEditor)
};
