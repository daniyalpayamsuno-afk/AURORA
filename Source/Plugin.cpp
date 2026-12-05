#include "Plugin.h"
namespace {
using Attributes=juce::AudioParameterFloatAttributes;
juce::String percent(float v,int){return juce::String(juce::roundToInt(v))+" %";}
juce::String hertz(float v,int){return v>=1000?juce::String(v/1000,v>=10000?1:2)+" kHz":juce::String(juce::roundToInt(v))+" Hz";}
const char* shapeNames[]={"Organic","Sine","Rounded Pulse"};
}

Aurora::AP::ParameterLayout Aurora::parameters(){
    AP::ParameterLayout layout;
    const auto& init=factory[0].values;
    auto add=[&layout](int index,const char* name,juce::NormalisableRange<float> range,float initial,Attributes attributes,int version){
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ids[index],version},name,range,initial,attributes));
    };
    auto percentAttributes=[]{return Attributes().withStringFromValueFunction(percent).withLabel("%");};
    juce::NormalisableRange<float> pct(0.f,100.f,.01f);
    add(glow,"Glow",pct,init[PresetValue::glow],percentAttributes(),1);
    juce::NormalisableRange<float> rateRange(.02f,2.f,.01f);rateRange.setSkewForCentre(.32f);
    add(rate,"Drift Rate",rateRange,init[PresetValue::rate],
        Attributes().withStringFromValueFunction([](float v,int){return juce::String(v,2)+" Hz";}).withLabel("Hz"),1);
    add(depth,"Drift Depth",pct,init[PresetValue::depth],percentAttributes(),1);
    add(color,"Color",pct,init[PresetValue::color],percentAttributes(),1);
    add(diffusion,"Diffusion",pct,init[PresetValue::diffusion],percentAttributes(),1);
    add(width,"Width",pct,init[PresetValue::width],percentAttributes(),1);
    add(layers,"Layer Count",{1.f,6.f,1.f},init[PresetValue::layers],
        Attributes().withStringFromValueFunction([](float v,int){return juce::String(juce::roundToInt(v));})
                    .withValueFromStringFunction([](const juce::String& t){return juce::jlimit(1.f,6.f,(float)t.getIntValue());}),1);
    add(shape,"Motion Shape",{0.f,2.f,1.f},init[PresetValue::shape],
        Attributes().withStringFromValueFunction([](float v,int){return juce::String(shapeNames[juce::jlimit(0,2,juce::roundToInt(v))]);})
                    .withValueFromStringFunction([](const juce::String& t){
                        for(int i=0;i<3;++i)if(t.trim().equalsIgnoreCase(shapeNames[i]))return float(i);
                        return juce::jlimit(0.f,2.f,(float)t.getIntValue());}),1);
    add(mix,"Mix",pct,init[PresetValue::mix],percentAttributes(),1);
    // Freeze is a two-state choice rather than AudioParameterBool: the bool keeps
    // unsnapped values such as 0.45, which hosts then fail to restore from state.
    layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{ids[freeze],1},"Freeze",juce::StringArray{"Off","On"},0));
    layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{ids[bypass],1},"Bypass",false));
    add(space,"Space",pct,init[PresetValue::space],percentAttributes(),2);
    add(duck,"Duck",pct,init[PresetValue::duck],percentAttributes(),2);
    juce::NormalisableRange<float> low(20.f,1000.f,1.f);low.setSkewForCentre(150.f);
    add(lowCut,"Low Cut",low,init[PresetValue::lowCut],Attributes().withStringFromValueFunction(hertz).withLabel("Hz"),2);
    juce::NormalisableRange<float> high(1000.f,20000.f,1.f);high.setSkewForCentre(6000.f);
    add(highCut,"High Cut",high,init[PresetValue::highCut],Attributes().withStringFromValueFunction(hertz).withLabel("Hz"),2);
    return layout;
}

Aurora::Aurora():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),
                 state(*this,nullptr,"AuroraState",parameters()){
    for(auto& a:pan)a.store(0);
    for(auto& a:energy)a.store(0);
    for(size_t i=0;i<raw.size();i++)raw[i]=state.getRawParameterValue(ids[i]);
}

void Aurora::prepareToPlay(double rate,int){engine.prepare(rate);setLatencySamples(0);}

bool Aurora::isBusesLayoutSupported(const BusesLayout& l)const{
    auto s=l.getMainOutputChannelSet();
    return s==l.getMainInputChannelSet()&&(s==juce::AudioChannelSet::mono()||s==juce::AudioChannelSet::stereo());
}

void Aurora::run(juce::AudioBuffer<float>& b,bool forced){
    juce::ScopedNoDenormals guard;
    const int inputs=getTotalNumInputChannels(),outputs=getTotalNumOutputChannels(),samples=b.getNumSamples();
    for(int ch=inputs;ch<outputs&&ch<b.getNumChannels();++ch)b.clear(ch,0,samples);
    if(b.getNumChannels()==0||samples==0)return;
    Controls p;
    p.glow=value(glow)*.01f;p.rate=value(rate);p.depth=value(depth)*.01f;p.color=value(color)*.01f;
    p.diffusion=value(diffusion)*.01f;p.width=value(width)*.01f;p.mix=value(mix)*.01f;
    p.layers=juce::jlimit(1,6,juce::roundToInt(value(layers)));p.shape=juce::jlimit(0,2,juce::roundToInt(value(shape)));
    p.freeze=value(freeze)>.5f;p.space=value(space)*.01f;p.duck=value(duck)*.01f;
    p.lowCut=value(lowCut);p.highCut=value(highCut);
    const bool bypassed=forced||value(bypass)>.5f;
    auto* left=b.getWritePointer(0);
    auto* right=b.getNumChannels()>1&&inputs>1?b.getWritePointer(1):nullptr;
    for(int i=0;i<samples;++i){
        auto result=engine.tick(left[i],right?right[i]:left[i],p,bypassed);
        left[i]=right?result[0]:.5f*(result[0]+result[1]);
        if(right)right[i]=result[1];
    }
    for(size_t i=0;i<6;++i){pan[i].store(engine.pan[i],std::memory_order_relaxed);energy[i].store(engine.energy[i],std::memory_order_relaxed);}
}
void Aurora::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&){run(b,false);}
void Aurora::processBlockBypassed(juce::AudioBuffer<float>& b,juce::MidiBuffer&){run(b,true);}

const juce::String Aurora::getProgramName(int i){
    if(!juce::isPositiveAndBelow(i,numFactoryPresets))return {};
    return juce::String(factory[i].category)+" / "+factory[i].name;
}
void Aurora::setCurrentProgram(int i){applyProgram(i,false);}
void Aurora::selectProgram(int i){applyProgram(i,true);}
void Aurora::applyProgram(int i,bool fromEditor){
    if(!juce::isPositiveAndBelow(i,numFactoryPresets))return;
    program=i;
    auto set=[fromEditor](juce::RangedAudioParameter* p,float normalised){
        // Gestures only for user actions in the editor; host program changes
        // must not be recorded as automation of every parameter.
        if(fromEditor)p->beginChangeGesture();
        p->setValueNotifyingHost(normalised);
        if(fromEditor)p->endChangeGesture();
    };
    for(size_t k=0;k<factory[i].values.size();++k){
        auto* p=state.getParameter(ids[presetTarget[k]]);
        set(p,p->convertTo0to1(factory[i].values[k]));
    }
    set(state.getParameter(ids[freeze]),0.f);
    if(fromEditor)updateHostDisplay(ChangeDetails().withProgramChanged(true));
}

void Aurora::getStateInformation(juce::MemoryBlock& data){
    auto v=state.copyState();
    v.setProperty("program",program.load(),nullptr);
    if(auto x=v.createXml())copyXmlToBinary(*x,data);
}
void Aurora::setStateInformation(const void* ptr,int len){
    if(ptr==nullptr||len<=0)return;
    if(auto x=getXmlFromBinary(ptr,len)){
        auto v=juce::ValueTree::fromXml(*x);
        if(v.hasType(state.state.getType())){
            program=juce::jlimit(0,numFactoryPresets-1,int(v.getProperty("program",0)));
            v.removeProperty("program",nullptr);
            state.replaceState(v);
        }
    }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Aurora;}
