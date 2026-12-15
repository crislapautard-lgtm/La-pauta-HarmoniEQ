#include "PluginEditor.h"

namespace {
const juce::Colour black(0xff080a0d), charcoal(0xff11161c), panel(0xff171e25);
const juce::Colour chrome(0xffd8e0e5), silver(0xff89969e), teal(0xff37dfc2);
const juce::Colour gold(0xffffc95c), muted(0xff9aa7ae);
juce::String param(int b,const juce::String& suffix) { return "B"+juce::String(b+1)+"_"+suffix; }
void styleKnob(juce::Slider& s)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,58,17);
    s.setColour(juce::Slider::rotarySliderFillColourId,teal);
    s.setColour(juce::Slider::rotarySliderOutlineColourId,juce::Colour(0xff35434a));
    s.setColour(juce::Slider::thumbColourId,gold);
    s.setColour(juce::Slider::textBoxTextColourId,chrome);
    s.setColour(juce::Slider::textBoxBackgroundColourId,juce::Colour(0xff0a0e12));
    s.setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);
}
}

LaPautaHarmoniEQAudioProcessorEditor::BandCard::BandCard(LaPautaHarmoniEQAudioProcessor& p,int idx)
{
    title.setText("BAND 0"+juce::String(idx+1),juce::dontSendNotification);
    title.setColour(juce::Label::textColourId,chrome);
    title.setFont(juce::Font(13.0f,juce::Font::bold));
    addAndMakeVisible(title);
    mode.addItemList({"OFF","HARMONIC","EXCITER","SATURATION"},1);
    mode.setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff090d11));
    mode.setColour(juce::ComboBox::textColourId,teal);
    mode.setColour(juce::ComboBox::outlineColourId,juce::Colour(0xff65727a));
    addAndMakeVisible(mode);
    modeAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.parameters,param(idx,"MODE"),mode);
    const juce::String suffixes[5]={"FREQ","GAIN","Q","AMOUNT","MIX"};
    const juce::String names[5]={"FREQ","GAIN","Q","DRIVE","MIX"};
    for(int i=0;i<5;++i) {
        labels[i].setText(names[i],juce::dontSendNotification);
        labels[i].setJustificationType(juce::Justification::centred);
        labels[i].setColour(juce::Label::textColourId,muted);
        labels[i].setFont(juce::Font(9.5f,juce::Font::bold));
        addAndMakeVisible(labels[i]);
        styleKnob(knobs[i]); addAndMakeVisible(knobs[i]);
        attachments[i]=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.parameters,param(idx,suffixes[i]),knobs[i]);
    }
}
void LaPautaHarmoniEQAudioProcessorEditor::BandCard::paint(juce::Graphics& g)
{
    auto r=getLocalBounds().toFloat();
    juce::ColourGradient fill(juce::Colour(0xff252d34),0,0,juce::Colour(0xff0b0f13),0,r.getBottom(),false);
    g.setGradientFill(fill); g.fillRoundedRectangle(r,9.0f);
    g.setColour(juce::Colour(0xff6d7980).withAlpha(0.55f)); g.drawRoundedRectangle(r.reduced(0.5f),9.0f,1.0f);
    g.setColour(juce::Colour(0xffdce4e8).withAlpha(0.10f)); g.drawLine(10,1,(float)getWidth()-10,1,1.0f);
    g.setColour(teal.withAlpha(0.75f)); g.fillRoundedRectangle(0,0,3.0f,(float)getHeight(),1.5f);
}
void LaPautaHarmoniEQAudioProcessorEditor::BandCard::resized()
{
    auto area=getLocalBounds().reduced(10,7);
    auto top=area.removeFromTop(25);
    title.setBounds(top.removeFromLeft(85));
    mode.setBounds(top.removeFromRight(juce::jmin(132,top.getWidth())).reduced(0,1));
    area.removeFromTop(3);
    const int cellW=area.getWidth()/5;
    for(int i=0;i<5;++i) {
        auto cell=area.removeFromLeft(cellW);
        labels[i].setBounds(cell.removeFromTop(14));
        knobs[i].setBounds(cell.reduced(0,0));
    }
}

LaPautaHarmoniEQAudioProcessorEditor::LaPautaHarmoniEQAudioProcessorEditor(LaPautaHarmoniEQAudioProcessor& p)
 : AudioProcessorEditor(&p),processor(p)
{
    brand.setText("LA PAUTA",juce::dontSendNotification);
    brand.setFont(juce::Font(27.0f,juce::Font::bold));
    brand.setColour(juce::Label::textColourId,juce::Colour(0xfff1f4f5));
    addAndMakeVisible(brand);
    subtitle.setText("H A R M O N I  E Q     /     HARMONIC PROCESSOR",juce::dontSendNotification);
    subtitle.setFont(juce::Font(10.0f,juce::Font::bold));
    subtitle.setColour(juce::Label::textColourId,teal);
    addAndMakeVisible(subtitle);
    status.setText("6-BAND  •  ANALOG CHARACTER",juce::dontSendNotification);
    status.setFont(juce::Font(10.0f,juce::Font::bold));
    status.setColour(juce::Label::textColourId,silver);
    status.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(status);
    for(int i=0;i<6;++i) { cards.add(new BandCard(processor,i)); addAndMakeVisible(cards.getLast()); }
    outputLabel.setText("MASTER OUTPUT",juce::dontSendNotification);
    outputLabel.setColour(juce::Label::textColourId,gold);
    outputLabel.setFont(juce::Font(10.5f,juce::Font::bold));
    addAndMakeVisible(outputLabel);
    output.setSliderStyle(juce::Slider::LinearHorizontal);
    output.setTextBoxStyle(juce::Slider::TextBoxRight,false,58,19);
    output.setColour(juce::Slider::trackColourId,teal);
    output.setColour(juce::Slider::thumbColourId,gold);
    output.setColour(juce::Slider::textBoxTextColourId,chrome);
    output.setColour(juce::Slider::textBoxBackgroundColourId,charcoal);
    addAndMakeVisible(output);
    outputAttachment=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,"OUTPUT",output);
    setResizable(true,true);
    setResizeLimits(900,650,1600,1100);
    setSize(1160,820);
    startTimerHz(20);
}
void LaPautaHarmoniEQAudioProcessorEditor::timerCallback() { repaint(); }

void LaPautaHarmoniEQAudioProcessorEditor::drawResponse(juce::Graphics& g,juce::Rectangle<float> r)
{
    juce::ColourGradient bg(juce::Colour(0xff151d24),r.getX(),r.getY(),juce::Colour(0xff070a0e),r.getX(),r.getBottom(),false);
    g.setGradientFill(bg); g.fillRoundedRectangle(r,10.0f);
    g.setColour(juce::Colour(0xff6d7980).withAlpha(0.5f)); g.drawRoundedRectangle(r,10.0f,1.0f);
    auto plot=r.reduced(48.0f,22.0f);
    const float dbZero=plot.getCentreY();
    for(int i=0;i<=4;++i) {
        float y=plot.getY()+plot.getHeight()*i/4.0f;
        g.setColour(juce::Colour(0xff8a969d).withAlpha(0.17f)); g.drawHorizontalLine((int)y,plot.getX(),plot.getRight());
        g.setColour(muted); g.setFont(9.0f);
        g.drawText(juce::String(12-i*6)+" dB",(int)r.getX()+5,(int)y-7,38,14,juce::Justification::centredLeft);
    }
    const float freqs[]={20,50,100,200,500,1000,2000,5000,10000,20000};
    for(float f:freqs) {
        float x=plot.getX()+plot.getWidth()*std::log(f/20.0f)/std::log(1000.0f);
        g.setColour(juce::Colour(0xff8a969d).withAlpha(0.13f)); g.drawVerticalLine((int)x,plot.getY(),plot.getBottom());
        g.setColour(muted); g.setFont(9.0f);
        g.drawText(f>=1000?juce::String(f/1000, f==1000?0:1)+"k":juce::String((int)f),(int)x-18,(int)plot.getBottom()+4,36,13,juce::Justification::centred);
    }
    juce::Path curve;
    for(int step=0;step<=240;++step) {
        const float hz=20.0f*std::pow(1000.0f,step/240.0f);
        float db=0.0f;
        for(int b=0;b<6;++b) {
            const float f=processor.parameters.getRawParameterValue(param(b,"FREQ"))->load();
            const float gain=processor.parameters.getRawParameterValue(param(b,"GAIN"))->load();
            const float q=processor.parameters.getRawParameterValue(param(b,"Q"))->load();
            const float oct=std::log2(hz/juce::jmax(20.0f,f));
            db+=gain*std::exp(-0.5f*oct*oct*juce::jmax(0.2f,q));
        }
        db=juce::jlimit(-12.0f,12.0f,db);
        const float x=plot.getX()+plot.getWidth()*step/240.0f;
        const float y=dbZero-db*(plot.getHeight()/24.0f);
        if(step==0) curve.startNewSubPath(x,y); else curve.lineTo(x,y);
    }
    g.setColour(teal.withAlpha(0.13f));
    juce::Path glow=curve; glow.applyTransform(juce::AffineTransform::scale(1.0f,1.0f));
    g.strokePath(glow,juce::PathStrokeType(7.0f));
    g.setColour(teal); g.strokePath(curve,juce::PathStrokeType(2.2f));
    for(int b=0;b<6;++b) {
        const float f=processor.parameters.getRawParameterValue(param(b,"FREQ"))->load();
        const float gain=processor.parameters.getRawParameterValue(param(b,"GAIN"))->load();
        const float x=plot.getX()+plot.getWidth()*std::log(f/20.0f)/std::log(1000.0f);
        const float y=dbZero-juce::jlimit(-12.0f,12.0f,gain)*(plot.getHeight()/24.0f);
        g.setColour(gold.withAlpha(0.22f)); g.fillEllipse(x-8,y-8,16,16);
        g.setColour(gold); g.fillEllipse(x-4,y-4,8,8);
        g.setColour(black); g.drawEllipse(x-4,y-4,8,8,1.0f);
    }
    g.setColour(chrome.withAlpha(0.85f)); g.setFont(10.0f);
    g.drawText("FREQUENCY RESPONSE  /  PARAMETRIC EQ",(int)r.getX()+14,(int)r.getY()+7,280,14,juce::Justification::left);
}
void LaPautaHarmoniEQAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(black);
    juce::ColourGradient shell(juce::Colour(0xffc7d0d5),0,0,juce::Colour(0xff10151a),0,(float)getHeight(),false);
    g.setGradientFill(shell); g.fillRoundedRectangle(getLocalBounds().toFloat(),13.0f);
    auto inner=getLocalBounds().toFloat().reduced(2.0f);
    juce::ColourGradient face(juce::Colour(0xff252e35),0,0,black,0,(float)getHeight(),false);
    g.setGradientFill(face); g.fillRoundedRectangle(inner,12.0f);
    auto header=juce::Rectangle<float>(18,15,(float)getWidth()-36,78);
    juce::ColourGradient metal(juce::Colour(0xffe0e6e9),header.getX(),header.getY(),juce::Colour(0xff11171c),header.getX(),header.getBottom(),false);
    g.setGradientFill(metal); g.fillRoundedRectangle(header,8.0f);
    g.setColour(juce::Colours::white.withAlpha(0.22f)); g.drawLine(header.getX()+8,header.getY()+1,header.getRight()-8,header.getY()+1,1.0f);
    g.setColour(juce::Colour(0xff050709).withAlpha(0.8f)); g.drawRoundedRectangle(header,8.0f,1.0f);
    if (!graphBounds.isEmpty()) drawResponse(g, graphBounds.toFloat());
}
void LaPautaHarmoniEQAudioProcessorEditor::resized()
{
    auto area=getLocalBounds().reduced(28,20);
    auto header=area.removeFromTop(68);
    brand.setBounds(header.removeFromTop(35));
    subtitle.setBounds(header.removeFromTop(20));
    status.setBounds(getWidth()-330,43,285,20);
    area.removeFromTop(10);
    auto graph=area.removeFromTop((int)(area.getHeight()*0.39f));
    graphBounds=graph;
    area.removeFromTop(12);
    const int gap=10, cardW=(area.getWidth()-gap*2)/3, cardH=(area.getHeight()-gap)/2;
    for(int i=0;i<6;++i) {
        int col=i%3,row=i/3;
        cards[i]->setBounds(area.getX()+col*(cardW+gap),area.getY()+row*(cardH+gap),cardW,cardH);
    }
    auto footer=getLocalBounds().reduced(32,0).removeFromBottom(32);
    outputLabel.setBounds(footer.removeFromLeft(112));
    output.setBounds(footer.removeFromLeft(360).reduced(0,3));
}
