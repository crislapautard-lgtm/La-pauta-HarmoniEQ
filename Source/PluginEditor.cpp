#include "PluginEditor.h"

namespace {
const juce::Colour bg(0xff0b1015), panel(0xff141e26), teal(0xff35e0c1), yellow(0xffffd166), muted(0xff8ca0ad);
juce::String param(int b,const juce::String& suffix) { return "B"+juce::String(b+1)+"_"+suffix; }
void styleKnob(juce::Slider& s)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,68,18);
    s.setColour(juce::Slider::rotarySliderFillColourId,teal);
    s.setColour(juce::Slider::rotarySliderOutlineColourId,juce::Colour(0xff30434d));
    s.setColour(juce::Slider::thumbColourId,yellow);
    s.setColour(juce::Slider::textBoxTextColourId,juce::Colours::white);
    s.setColour(juce::Slider::textBoxBackgroundColourId,juce::Colour(0xff101820));
    s.setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);
}
}

LaPautaHarmoniEQAudioProcessorEditor::BandCard::BandCard(LaPautaHarmoniEQAudioProcessor& p,int idx)
 : band(idx)
{
    title.setText("BAND 0"+juce::String(idx+1),juce::dontSendNotification);
    title.setColour(juce::Label::textColourId,yellow);
    title.setFont(juce::Font(14.0f,juce::Font::bold));
    addAndMakeVisible(title);
    mode.addItemList({"OFF","HARMONIC","EXCITER","SATURATION"},1);
    mode.setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff0d171e));
    mode.setColour(juce::ComboBox::textColourId,juce::Colours::white);
    mode.setColour(juce::ComboBox::outlineColourId,juce::Colour(0xff314550));
    addAndMakeVisible(mode);
    modeAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.parameters,param(idx,"MODE"),mode);

    const juce::String suffixes[5]={"FREQ","GAIN","Q","AMOUNT","MIX"};
    const juce::String names[5]={"FREQ","GAIN","Q","AMOUNT","MIX"};
    for(int i=0;i<5;++i) {
        labels[i].setText(names[i],juce::dontSendNotification);
        labels[i].setJustificationType(juce::Justification::centred);
        labels[i].setColour(juce::Label::textColourId,muted);
        labels[i].setFont(juce::Font(10.0f,juce::Font::bold));
        addAndMakeVisible(labels[i]);
        styleKnob(knobs[i]);
        addAndMakeVisible(knobs[i]);
        attachments[i]=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.parameters,param(idx,suffixes[i]),knobs[i]);
    }
}
void LaPautaHarmoniEQAudioProcessorEditor::BandCard::paint(juce::Graphics& g)
{
    auto r=getLocalBounds().toFloat();
    g.setColour(panel); g.fillRoundedRectangle(r,14.0f);
    g.setColour(juce::Colour(0xff263b45)); g.drawRoundedRectangle(r.reduced(0.5f),14.0f,1.0f);
    g.setColour(teal.withAlpha(0.75f)); g.fillRoundedRectangle(0,0,4.0f,getHeight(),2.0f);
}
void LaPautaHarmoniEQAudioProcessorEditor::BandCard::resized()
{
    auto area=getLocalBounds().reduced(13,10);
    auto top=area.removeFromTop(30);
    title.setBounds(top.removeFromLeft(100));
    mode.setBounds(top.removeFromRight(145).reduced(0,2));
    area.removeFromTop(5);
    const int gap=3, cellW=area.getWidth()/5;
    for(int i=0;i<5;++i) {
        auto cell=area.removeFromLeft(cellW);
        labels[i].setBounds(cell.removeFromTop(16));
        knobs[i].setBounds(cell.reduced(1,0));
    }
}

LaPautaHarmoniEQAudioProcessorEditor::LaPautaHarmoniEQAudioProcessorEditor(LaPautaHarmoniEQAudioProcessor& p)
 : AudioProcessorEditor(&p),processor(p)
{
    brand.setText("LA PAUTA  /  HARMONI EQ",juce::dontSendNotification);
    brand.setFont(juce::Font(25.0f,juce::Font::bold));
    brand.setColour(juce::Label::textColourId,juce::Colours::white);
    addAndMakeVisible(brand);
    subtitle.setText("HARMONIC COLOUR  •  EXCITER  •  SATURATION",juce::dontSendNotification);
    subtitle.setFont(juce::Font(10.5f,juce::Font::bold));
    subtitle.setColour(juce::Label::textColourId,teal);
    addAndMakeVisible(subtitle);
    for(int i=0;i<6;++i) { cards.add(new BandCard(processor,i)); addAndMakeVisible(cards.getLast()); }
    outputLabel.setText("OUTPUT",juce::dontSendNotification);
    outputLabel.setColour(juce::Label::textColourId,yellow);
    outputLabel.setFont(juce::Font(11.0f,juce::Font::bold));
    addAndMakeVisible(outputLabel);
    output.setSliderStyle(juce::Slider::LinearHorizontal);
    output.setTextBoxStyle(juce::Slider::TextBoxRight,false,58,20);
    output.setColour(juce::Slider::trackColourId,teal);
    output.setColour(juce::Slider::thumbColourId,yellow);
    output.setColour(juce::Slider::textBoxTextColourId,juce::Colours::white);
    output.setColour(juce::Slider::textBoxBackgroundColourId,panel);
    addAndMakeVisible(output);
    outputAttachment=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,"OUTPUT",output);
    setResizable(true,true);
    setResizeLimits(850,590,1600,1100);
    setSize(1120,760);
}
void LaPautaHarmoniEQAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(bg);
    auto bounds=getLocalBounds().toFloat();
    juce::ColourGradient gradient(juce::Colour(0xff14232b),0,0,bg,0,(float)getHeight(),false);
    g.setGradientFill(gradient); g.fillRect(bounds);
    g.setColour(teal.withAlpha(0.10f));
    for(int i=0;i<8;++i) g.drawLine(0.0f,juce::jmap((float)i,0.0f,7.0f,115.0f,150.0f),(float)getWidth(),juce::jmap((float)i,0.0f,7.0f,115.0f,150.0f),1.0f);
    g.setColour(yellow); g.fillRoundedRectangle(24.0f,24.0f,5.0f,48.0f,2.0f);
}
void LaPautaHarmoniEQAudioProcessorEditor::resized()
{
    auto area=getLocalBounds().reduced(24);
    auto header=area.removeFromTop(76);
    brand.setBounds(header.removeFromTop(37));
    subtitle.setBounds(header.removeFromTop(20));
    area.removeFromTop(12);
    auto footer=area.removeFromBottom(38);
    outputLabel.setBounds(0,footer.getY()+4,70,25);
    output.setBounds(75,footer.getY(),juce::jmin(300,getWidth()-150),30);
    const int gap=12;
    const int cardW=(area.getWidth()-gap*2)/3;
    const int cardH=(area.getHeight()-gap)/2;
    for(int i=0;i<6;++i) {
        const int col=i%3,row=i/3;
        cards[i]->setBounds(area.getX()+col*(cardW+gap),area.getY()+row*(cardH+gap),cardW,cardH);
    }
}
