#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
#include "Presets.h"

class Aurora final : public juce::AudioProcessor {
public:
    using AP=juce::AudioProcessorValueTreeState;
    // Parameter IDs. Indices 0-10 are the original (version 1) parameters and
    // must keep their IDs for session compatibility; 11-14 were added in 0.2.
    enum Param:int{glow,rate,depth,color,diffusion,width,layers,shape,mix,freeze,bypass,space,duck,lowCut,highCut,count};
    inline static constexpr const char* ids[]={"glow","rate","depth","color","diffusion","width","layers","shape","mix","freeze","bypass",
                                               "space","duck","lowcut","highcut"};
    // Parameter index for each preset value (see Presets.h).
    inline static constexpr int presetTarget[13]={glow,rate,depth,color,diffusion,width,layers,shape,mix,space,duck,lowCut,highCut};
    AP state;
    std::array<std::atomic<float>*,count> raw{};
    std::array<std::atomic<float>,6> pan{},energy{};
    std::atomic<int> program{0};
    Aurora();
    void prepareToPlay(double,int) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    juce::AudioProcessorParameter* getBypassParameter()const override{return state.getParameter("bypass");}
    bool hasEditor()const override{return true;}
    juce::AudioProcessorEditor* createEditor()override;
    const juce::String getName()const override{return "AURORA";}
    bool acceptsMidi()const override{return false;}
    bool producesMidi()const override{return false;}
    bool isMidiEffect()const override{return false;}
    // Constant tail covering the longest Space setting (RT60 ~6 s).
    double getTailLengthSeconds()const override{return 8.0;}
    int getNumPrograms()override{return numFactoryPresets;}
    int getCurrentProgram()override{return program.load();}
    void setCurrentProgram(int)override;
    void selectProgram(int);   // program change initiated from the editor
    const juce::String getProgramName(int i)override;
    void changeProgramName(int,const juce::String&)override{}
    void getStateInformation(juce::MemoryBlock&)override;
    void setStateInformation(const void*,int)override;
    float value(int index)const{return raw[size_t(index)]->load(std::memory_order_relaxed);}
private:
    static AP::ParameterLayout parameters();
    void run(juce::AudioBuffer<float>&,bool);
    void applyProgram(int,bool);
    Engine engine;
};
