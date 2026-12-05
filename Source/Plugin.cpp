#include "Plugin.h"
Aurora::AP::ParameterLayout Aurora::parameters(){
    AP::ParameterLayout layout;
    const char* labels[]={"Glow","Drift Rate","Drift Depth","Color","Diffusion","Width","Layer Count","Motion Shape","Mix"};
    for(int i=0;i<9;++i){
        juce::NormalisableRange<float> range(i==1?.02f:i==6?1.f:0.f,i==1?2.f:i==6?6.f:i==7?2.f:100.f,i>=6&&i<=7?1.f:.01f);
        if(i==1)range.setSkewForCentre(.32f);
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ids[i],1},labels[i],range,factory[0].values[i]));
    }
    for(int i=9;i<11;++i) layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{ids[i],1},i==9?"Freeze":"Bypass",false));
    return layout;
}
Aurora::Aurora():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),state(*this,nullptr,"AuroraState",parameters()){
    for(auto& a:pan)a.store(0);for(auto& a:energy)a.store(0);
    for(int i=0;i<11;i++)raw[i]=state.getRawParameterValue(ids[i]);
}
void Aurora::prepareToPlay(double rate,int){engine.prepare(rate);setLatencySamples(0);}
bool Aurora::isBusesLayoutSupported(const BusesLayout& l)const{
    auto s=l.getMainOutputChannelSet();return s==l.getMainInputChannelSet()&&(s==juce::AudioChannelSet::mono()||s==juce::AudioChannelSet::stereo());
}
void Aurora::run(juce::AudioBuffer<float>& b,bool forced){
    juce::ScopedNoDenormals guard;
    auto value=[this](int i){return raw[i]->load(std::memory_order_relaxed);};
    Controls p{value(0)*.01f,value(1),value(2)*.01f,value(3)*.01f,value(4)*.01f,value(5)*.01f,value(8)*.01f,int(value(6)),int(value(7)),value(9)>.5f};
    const bool bypass=forced||value(10)>.5f;
    auto* left=b.getWritePointer(0);
    auto* right=b.getNumChannels()>1?b.getWritePointer(1):nullptr;
    for(int i=0;i<b.getNumSamples();++i){
        auto result=engine.tick(left[i],right?right[i]:left[i],p,bypass);
        left[i]=right?result[0]:.5f*(result[0]+result[1]);
        if(right)right[i]=result[1];
    }
    for(int i=0;i<6;++i){pan[i].store(engine.pan[i],std::memory_order_relaxed);energy[i].store(engine.energy[i],std::memory_order_relaxed);}

}
void Aurora::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&){run(b,false);}
void Aurora::processBlockBypassed(juce::AudioBuffer<float>& b,juce::MidiBuffer&){run(b,true);}
void Aurora::setCurrentProgram(int i){
    if(!juce::isPositiveAndBelow(i,3))return;
    program=i;for(int k=0;k<10;++k){auto* p=state.getParameter(ids[k]);p->setValueNotifyingHost(k==9?0.f:p->convertTo0to1(factory[i].values[k]));}
}
void Aurora::getStateInformation(juce::MemoryBlock& data){auto v=state.copyState();v.setProperty("program",program.load(),nullptr);if(auto x=v.createXml())copyXmlToBinary(*x,data);}
void Aurora::setStateInformation(const void* ptr,int len){if(auto x=getXmlFromBinary(ptr,len)){auto v=juce::ValueTree::fromXml(*x);if(v.hasType(state.state.getType())){program=juce::jlimit(0,2,int(v.getProperty("program",0)));state.replaceState(v);}}}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Aurora;}

