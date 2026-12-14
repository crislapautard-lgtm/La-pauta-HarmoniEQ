#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace {
juce::String key(int b, const juce::String& suffix) { return "B" + juce::String(b + 1) + "_" + suffix; }
float clipShape(float x, float drive) {
    const float d = juce::jmax(0.1f, drive);
    return std::tanh(x * d) / std::tanh(d);
}
}

LaPautaHarmoniEQAudioProcessor::LaPautaHarmoniEQAudioProcessor()
 : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                  .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
   parameters(*this, nullptr, "PARAMETERS", createParameterLayout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout LaPautaHarmoniEQAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    const float defaults[6] = {80, 250, 700, 1800, 5000, 12000};
    for (int b=0;b<6;++b) {
        const auto id=[b](const juce::String& s){ return key(b,s); };
        const auto label="Band "+juce::String(b+1)+" ";
        p.add(std::make_unique<juce::AudioParameterFloat>(id("FREQ"),label+"Frequency",
            juce::NormalisableRange<float>(20,20000,1,0.25f),defaults[b]));
        p.add(std::make_unique<juce::AudioParameterFloat>(id("GAIN"),label+"Gain",
            juce::NormalisableRange<float>(-18,18,0.1f),0));
        p.add(std::make_unique<juce::AudioParameterFloat>(id("Q"),label+"Q",
            juce::NormalisableRange<float>(0.2f,8,0.01f,0.5f),0.8f));
        p.add(std::make_unique<juce::AudioParameterChoice>(id("MODE"),label+"Mode",
            juce::StringArray{"Off","Harmonic","Exciter","Saturation"},0));
        p.add(std::make_unique<juce::AudioParameterFloat>(id("AMOUNT"),label+"Amount",
            juce::NormalisableRange<float>(0,100,0.1f),25));
        p.add(std::make_unique<juce::AudioParameterFloat>(id("MIX"),label+"Mix",
            juce::NormalisableRange<float>(0,100,0.1f),100));
    }
    p.add(std::make_unique<juce::AudioParameterFloat>("OUTPUT","Output",
        juce::NormalisableRange<float>(-18,6,0.1f),0));
    return p;
}

bool LaPautaHarmoniEQAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    const auto in=l.getMainInputChannelSet(), out=l.getMainOutputChannelSet();
    return in==out && (out==juce::AudioChannelSet::mono() || out==juce::AudioChannelSet::stereo());
}
void LaPautaHarmoniEQAudioProcessor::prepareToPlay(double sr,int)
{
    sampleRateHz=sr;
    for(auto& pair:bands) for(auto& b:pair) { b.filter.reset(); b.bandPass.reset(); b.freq=-1; }
    updateFilters();
}
void LaPautaHarmoniEQAudioProcessor::releaseResources() {}
void LaPautaHarmoniEQAudioProcessor::updateFilters()
{
    for(int i=0;i<6;++i) {
        const float f=parameters.getRawParameterValue(key(i,"FREQ"))->load();
        const float g=parameters.getRawParameterValue(key(i,"GAIN"))->load();
        const float qv=parameters.getRawParameterValue(key(i,"Q"))->load();
        for(auto& c:bands[i]) if(std::abs(c.freq-f)>0.5f || std::abs(c.gain-g)>0.01f || std::abs(c.q-qv)>0.01f) {
            c.coefficients=juce::dsp::IIR::Coefficients<float>::makePeakFilter(
                sampleRateHz,juce::jlimit(20.0f,(float)(sampleRateHz*0.45),f),qv,juce::Decibels::decibelsToGain(g));
            c.filter.coefficients=c.coefficients;
            c.bandPassCoefficients=juce::dsp::IIR::Coefficients<float>::makeBandPass(sampleRateHz,juce::jlimit(20.0f,(float)(sampleRateHz*0.45),f),qv);
            c.bandPass.coefficients=c.bandPassCoefficients;
            c.freq=f; c.gain=g; c.q=qv;
        }
    }
}
void LaPautaHarmoniEQAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,juce::MidiBuffer&)
{
    juce::ScopedNoDenormals guard;
    updateFilters();
    const int chans=juce::jmin(2,getTotalNumInputChannels()), count=buffer.getNumSamples();
    const float out=juce::Decibels::decibelsToGain(parameters.getRawParameterValue("OUTPUT")->load());
    for(int ch=0;ch<chans;++ch) {
        auto* x=buffer.getWritePointer(ch);
        for(int n=0;n<count;++n) {
            float y=x[n];
            for(int b=0;b<6;++b) {
                const int mode=(int)parameters.getRawParameterValue(key(b,"MODE"))->load();
                const float dry=y;
                const float equalized=bands[b][ch].filter.processSample(dry);
                if(mode==0) { y=equalized; continue; }
                const float filtered=bands[b][ch].bandPass.processSample(dry);
                const float a=parameters.getRawParameterValue(key(b,"AMOUNT"))->load()*0.01f;
                const float m=parameters.getRawParameterValue(key(b,"MIX"))->load()*0.01f;
                const float drive=1.0f+a*(mode==3?9.0f:3.5f);
                float shaped=filtered;
                if(mode==1) shaped=clipShape(filtered+filtered*filtered*0.65f*a,drive);
                else if(mode==2) shaped=clipShape(filtered+filtered*filtered*1.0f*a,1.0f+a*2.0f);
                else shaped=clipShape(filtered,drive);
                y = equalized + (shaped-filtered)*m;
            }
            x[n]=y*out;
        }
    }
    for(int ch=chans;ch<getTotalNumOutputChannels();++ch) buffer.clear(ch,0,count);
}
juce::AudioProcessorEditor* LaPautaHarmoniEQAudioProcessor::createEditor() { return new LaPautaHarmoniEQAudioProcessorEditor(*this); }
void LaPautaHarmoniEQAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state=parameters.copyState(); std::unique_ptr<juce::XmlElement> xml(state.createXml()); copyXmlToBinary(*xml,dest);
}
void LaPautaHarmoniEQAudioProcessor::setStateInformation(const void* data,int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data,size));
    if(xml && xml->hasTagName(parameters.state.getType())) parameters.replaceState(juce::ValueTree::fromXml(*xml));
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LaPautaHarmoniEQAudioProcessor(); }
