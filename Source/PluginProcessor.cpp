#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
void storePeak (std::atomic<float>& dest, float value) noexcept
{
    if (value > dest.load (std::memory_order_relaxed))
        dest.store (value, std::memory_order_relaxed);
}

// Acerca 'value' a 'target' de forma exponencial; devuelve true si cambio.
bool glide (double& value, double target, double coeff, double snap) noexcept
{
    if (value == target) return false;
    value += (target - value) * coeff;
    if (std::abs (target - value) < snap) value = target;
    return true;
}

float ramp (float value, float target, float maxStep) noexcept
{
    return value < target ? juce::jmin (target, value + maxStep) : juce::jmax (target, value - maxStep);
}
}

LaPautaHarmoniEQAudioProcessor::LaPautaHarmoniEQAudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    for (int b = 0; b < hq::numBands; ++b)
    {
        const auto get = [this, b] (const char* s) { return parameters.getRawParameterValue (hq::paramID (b, s)); };
        bandParams[(size_t) b] = { get ("FREQ"), get ("GAIN"), get ("Q"), get ("MODE"),
                                   get ("AMOUNT"), get ("MIX"), get ("BYPASS") };
    }
    inputParam = parameters.getRawParameterValue ("INPUT");
    outputParam = parameters.getRawParameterValue ("OUTPUT");
}

juce::AudioProcessorValueTreeState::ParameterLayout LaPautaHarmoniEQAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    const float defaults[hq::numBands] = { 80, 250, 700, 1800, 5000, 12000 };

    // Los IDs, rangos y valores por defecto de la v1.0 no se cambian (presets y automatizacion).
    for (int b = 0; b < hq::numBands; ++b)
    {
        const auto id = [b] (const char* s) { return hq::paramID (b, s); };
        const auto label = "Band " + juce::String (b + 1) + " ";
        p.add (std::make_unique<juce::AudioParameterFloat> (id ("FREQ"), label + "Frequency",
            juce::NormalisableRange<float> (20, 20000, 1, 0.25f), defaults[b]));
        p.add (std::make_unique<juce::AudioParameterFloat> (id ("GAIN"), label + "Gain",
            juce::NormalisableRange<float> (-18, 18, 0.1f), 0.0f));
        p.add (std::make_unique<juce::AudioParameterFloat> (id ("Q"), label + "Q",
            juce::NormalisableRange<float> (0.2f, 8, 0.01f, 0.5f), 0.8f));
        p.add (std::make_unique<juce::AudioParameterChoice> (id ("MODE"), label + "Mode",
            juce::StringArray { "Off", "Harmonic", "Exciter", "Saturation" }, 0));
        p.add (std::make_unique<juce::AudioParameterFloat> (id ("AMOUNT"), label + "Amount",
            juce::NormalisableRange<float> (0, 100, 0.1f), 25.0f));
        p.add (std::make_unique<juce::AudioParameterFloat> (id ("MIX"), label + "Mix",
            juce::NormalisableRange<float> (0, 100, 0.1f), 100.0f));
    }
    p.add (std::make_unique<juce::AudioParameterFloat> ("OUTPUT", "Output",
        juce::NormalisableRange<float> (-18, 6, 0.1f), 0.0f));

    // Nuevos en v1.1
    for (int b = 0; b < hq::numBands; ++b)
        p.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { hq::paramID (b, "BYPASS"), 2 },
            "Band " + juce::String (b + 1) + " Bypass", false));
    p.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { "INPUT", 2 }, "Input",
        juce::NormalisableRange<float> (-18, 18, 0.1f), 0.0f));
    return p;
}

bool LaPautaHarmoniEQAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void LaPautaHarmoniEQAudioProcessor::prepareToPlay (double sr, int)
{
    sampleRateHz = sr > 0.0 ? sr : 44100.0;
    dcR = 1.0 - juce::MathConstants<double>::twoPi * 10.0 / sampleRateHz;

    for (size_t i = 0; i < bands.size(); ++i)
    {
        auto& b = bands[i];
        const auto& p = bandParams[i];
        b.freq = p.freq->load();
        b.gain = p.gain->load();
        b.q = p.q->load();
        b.mode = juce::roundToInt (p.mode->load());
        b.amount = p.amount->load() * 0.01f;
        b.active = p.bypass->load() > 0.5f ? 0.0f : 1.0f;
        b.wet = b.mode == 0 ? 0.0f : p.mix->load() * 0.01f;
        b.dirty = true;
        for (auto& c : b.ch) { c.peak.reset(); c.resetHarmonic(); }
    }
    inGain = juce::Decibels::decibelsToGain (inputParam->load());
    outGain = juce::Decibels::decibelsToGain (outputParam->load());
}

void LaPautaHarmoniEQAudioProcessor::processBand (Band& b, const BandParams& p, float* const* audio,
                                                  int numChannels, int num) noexcept
{
    const float activeTarget = p.bypass->load (std::memory_order_relaxed) > 0.5f ? 0.0f : 1.0f;
    const int wantedMode = juce::roundToInt (p.mode->load (std::memory_order_relaxed));

    const double smooth = 1.0 - std::exp (-num / (0.02 * sampleRateHz)); // 20 ms
    const float maxStep = (float) (num / (0.01 * sampleRateHz));         // rampa de 10 ms

    // Un cambio de modo apaga primero el armonico y despues entra el nuevo (sin clics).
    if (b.wet <= 0.0f && b.mode != wantedMode)
    {
        b.mode = wantedMode;
        for (auto& c : b.ch) c.resetHarmonic();
    }
    const float wetTarget = (b.mode == 0 || b.mode != wantedMode)
                              ? 0.0f : p.mix->load (std::memory_order_relaxed) * 0.01f;

    bool changed = b.dirty;
    changed |= glide (b.freq, p.freq->load (std::memory_order_relaxed), smooth, 0.05);
    changed |= glide (b.gain, p.gain->load (std::memory_order_relaxed), smooth, 0.005);
    changed |= glide (b.q, p.q->load (std::memory_order_relaxed), smooth, 0.002);
    if (changed)
    {
        b.peak = hq::Coeffs::peak (sampleRateHz, b.freq, b.q, b.gain);
        b.bandPass = hq::Coeffs::bandPass (sampleRateHz, b.freq, b.q);
        b.dirty = false;
    }

    const float activeStart = b.active, wetStart = b.wet;
    b.active = ramp (b.active, activeTarget, maxStep);
    b.wet = ramp (b.wet, wetTarget, maxStep);
    const float amountStart = b.amount;
    b.amount = ramp (b.amount, p.amount->load (std::memory_order_relaxed) * 0.01f, maxStep);

    // Banda apagada o plana: no gasta CPU.
    if (activeStart <= 0.0f && b.active <= 0.0f)
    {
        for (auto& c : b.ch) { c.peak.reset(); c.resetHarmonic(); }
        return;
    }
    const bool harmonic = wetStart > 0.0f || b.wet > 0.0f;
    if (! harmonic && b.gain == 0.0 && b.ch[0].peak.quiet() && b.ch[1].peak.quiet())
        return;

    const float amount = 0.5f * (amountStart + b.amount);
    const float drive = hq::driveFor (b.mode, amount);
    const float norm = 1.0f / std::tanh (drive);
    const float square = b.mode == 1 ? 0.65f * amount : (b.mode == 2 ? amount : 0.0f);
    const float step = 1.0f / (float) num;

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto& s = b.ch[(size_t) ch];
        float* x = audio[ch];
        for (int n = 0; n < num; ++n)
        {
            const float t = (float) (n + 1) * step;
            const double dry = x[n];
            double y = s.peak.process (b.peak, dry);

            if (harmonic)
            {
                const float f = (float) s.bandPass.process (b.bandPass, dry);
                const float shaped = std::tanh ((f + f * f * square) * drive) * norm;
                const double h = (double) (shaped - f);
                const double noDc = h - s.dcX + dcR * s.dcY; // los armonicos pares no dejan DC
                s.dcX = h;
                s.dcY = noDc;
                y += noDc * (wetStart + (b.wet - wetStart) * t);
            }

            const float active = activeStart + (b.active - activeStart) * t;
            x[n] = (float) (dry + (y - dry) * active);
        }

        if (! (s.peak.finite() && s.bandPass.finite() && std::isfinite (s.dcY)))
        {
            s.peak.reset();
            s.resetHarmonic();
        }
    }
}

void LaPautaHarmoniEQAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals guard;
    const int numChannels = juce::jmin (2, getTotalNumInputChannels(), buffer.getNumChannels());
    const int total = buffer.getNumSamples();

    for (int ch = numChannels; ch < getTotalNumOutputChannels() && ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, total);
    if (numChannels <= 0 || total <= 0) return;

    const float inTarget = juce::Decibels::decibelsToGain (inputParam->load (std::memory_order_relaxed));
    const float outTarget = juce::Decibels::decibelsToGain (outputParam->load (std::memory_order_relaxed));
    const bool analyse = analyzerActive.load (std::memory_order_relaxed);

    float inPeak = 0.0f, outPeak = 0.0f;
    float* audio[2] = {};

    for (int pos = 0; pos < total; pos += chunkSize)
    {
        const int num = juce::jmin (chunkSize, total - pos);
        const float maxGainStep = (float) (num / (0.02 * sampleRateHz));
        const float inStart = inGain, outStart = outGain;
        inGain = ramp (inGain, inTarget, maxGainStep * 8.0f);
        outGain = ramp (outGain, outTarget, maxGainStep * 8.0f);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            audio[ch] = buffer.getWritePointer (ch) + pos;
            buffer.applyGainRamp (ch, pos, num, inStart, inGain);
            inPeak = juce::jmax (inPeak, buffer.getMagnitude (ch, pos, num));
        }

        for (size_t b = 0; b < bands.size(); ++b)
            processBand (bands[b], bandParams[b], audio, numChannels, num);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            buffer.applyGainRamp (ch, pos, num, outStart, outGain);
            outPeak = juce::jmax (outPeak, buffer.getMagnitude (ch, pos, num));
        }

        if (analyse)
            analyzerFifo.push (audio[0], audio[numChannels - 1], num);
    }

    storePeak (inputPeak, inPeak);
    storePeak (outputPeak, outPeak);
}

juce::AudioProcessorEditor* LaPautaHarmoniEQAudioProcessor::createEditor()
{
    return new LaPautaHarmoniEQAudioProcessorEditor (*this);
}

void LaPautaHarmoniEQAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, dest);
}

void LaPautaHarmoniEQAudioProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, size));
    if (xml != nullptr && xml->hasTagName (parameters.state.getType()))
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LaPautaHarmoniEQAudioProcessor(); }
