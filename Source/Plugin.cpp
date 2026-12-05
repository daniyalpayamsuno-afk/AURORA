#include "Plugin.h"
Aurora::AP::ParameterLayout Aurora::parameters(){
    AP::ParameterLayout layout;
    const char* labels[]={"Glow","Drift Rate","Drift Depth","Color","Diffusion","Width","Layer Count","Motion Shape","Mix"};
    for(int i=0;i<9;++i){
        juce::NormalisableRange<float> range(i==1?.02f:i==6?1.f:0.f,i==1?2.f:i==6?6.f:i==7?2.f:100.f,i>=6&&i<=7?1.f:.01f);
        if(i==1)range.setSkewForCentre(.32f);
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ids[i],1},labels[i],range,factory[0].values[i]));
    }
    // Freeze is a two-state choice rather than AudioParameterBool: the bool keeps
    // unsnapped values such as 0.45, which hosts then fail to restore from state
    // (caught by pluginval). Stored state is identical (0 or 1).
    layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{ids[9],1},"Freeze",juce::StringArray{"Off","On"},0));
    layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{ids[10],1},"Bypass",false));
    return layout;
}
Aurora::Aurora():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),state(*this,nullptr,"AuroraState",parameters()){
    for(auto& a:pan)a.store(0);
    for(auto& a:energy)a.store(0);
    for(int i=0;i<11;i++)raw[i]=state.getRawParameterValue(ids[i]);
}
void Aurora::prepareToPlay(double rate,int){engine.prepare(rate);setLatencySamples(0);}
bool Aurora::isBusesLayoutSupported(const BusesLayout& l)const{
    auto s=l.getMainOutputChannelSet();return s==l.getMainInputChannelSet()&&(s==juce::AudioChannelSet::mono()||s==juce::AudioChannelSet::stereo());
}
void Aurora::run(juce::AudioBuffer<float>& b,bool forced){
    juce::ScopedNoDenormals guard;
    const int inputs=getTotalNumInputChannels(),outputs=getTotalNumOutputChannels(),samples=b.getNumSamples();
    for(int ch=inputs;ch<outputs&&ch<b.getNumChannels();++ch)b.clear(ch,0,samples);
    if(b.getNumChannels()==0||samples==0)return;
    auto value=[this](int i){return raw[size_t(i)]->load(std::memory_order_relaxed);};
    Controls p{value(0)*.01f,value(1),value(2)*.01f,value(3)*.01f,value(4)*.01f,value(5)*.01f,value(8)*.01f,
               juce::jlimit(1,6,juce::roundToInt(value(6))),juce::jlimit(0,2,juce::roundToInt(value(7))),value(9)>.5f};
    const bool bypass=forced||value(10)>.5f;
    auto* left=b.getWritePointer(0);
    auto* right=b.getNumChannels()>1?b.getWritePointer(1):nullptr;
    for(int i=0;i<samples;++i){
        auto result=engine.tick(left[i],right?right[i]:left[i],p,bypass);
        left[i]=right?result[0]:.5f*(result[0]+result[1]);
        if(right)right[i]=result[1];
    }
    for(size_t i=0;i<6;++i){pan[i].store(engine.pan[i],std::memory_order_relaxed);energy[i].store(engine.energy[i],std::memory_order_relaxed);}
}
void Aurora::processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer&){run(b,false);}
void Aurora::processBlockBypassed(juce::AudioBuffer<float>& b,juce::MidiBuffer&){run(b,true);}
void Aurora::setCurrentProgram(int i){applyProgram(i,false);}
void Aurora::selectProgram(int i){applyProgram(i,true);}
void Aurora::applyProgram(int i,bool fromEditor){
    if(!juce::isPositiveAndBelow(i,3))return;
    program=i;
    for(int k=0;k<10;++k){
        auto* p=state.getParameter(ids[k]);
        const float target=k==9?0.f:p->convertTo0to1(factory[i].values[size_t(k)]);
        // Gestures only for user actions in the editor; host program changes
        // must not be recorded as automation of every parameter.
        if(fromEditor)p->beginChangeGesture();
        p->setValueNotifyingHost(target);
        if(fromEditor)p->endChangeGesture();
    }
    if(fromEditor)updateHostDisplay(ChangeDetails().withProgramChanged(true));
}
void Aurora::getStateInformation(juce::MemoryBlock& data){auto v=state.copyState();v.setProperty("program",program.load(),nullptr);if(auto x=v.createXml())copyXmlToBinary(*x,data);}
void Aurora::setStateInformation(const void* ptr,int len){
    if(ptr==nullptr||len<=0)return;
    if(auto x=getXmlFromBinary(ptr,len)){
        auto v=juce::ValueTree::fromXml(*x);
        if(v.hasType(state.state.getType())){
            program=juce::jlimit(0,2,int(v.getProperty("program",0)));
            v.removeProperty("program",nullptr);
            state.replaceState(v);
        }
    }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Aurora;}

