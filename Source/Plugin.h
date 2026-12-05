#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
struct Preset {const char* name;std::array<float,9> values;};
inline constexpr Preset factory[]={
 {"PRISM - Six-Layer Drift",{65,.32f,68,58,48,82,6,0,55}},
 {"Soft Light",{38,.17f,29,44,65,57,4,0,36}},
 {"Wide Spectrum",{78,.48f,78,64,52,96,6,0,67}}};
class Aurora final : public juce::AudioProcessor {
public:
    using AP=juce::AudioProcessorValueTreeState;
    inline static constexpr const char* ids[]={"glow","rate","depth","color","diffusion","width","layers","shape","mix","freeze","bypass"};
    AP state;
    std::array<std::atomic<float>*,11> raw{};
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
    // Constant tail: hosts are never told when it changes, and a one-hour tail
    // while frozen made offline bounces render for an hour.
    double getTailLengthSeconds()const override{return 4.0;}
    int getNumPrograms()override{return 3;}
    int getCurrentProgram()override{return program.load();}
    void setCurrentProgram(int)override;
    void selectProgram(int);   // program change initiated from the editor
    const juce::String getProgramName(int i)override{return juce::isPositiveAndBelow(i,3)?factory[i].name:"";}
    void changeProgramName(int,const juce::String&)override{}
    void getStateInformation(juce::MemoryBlock&)override;
    void setStateInformation(const void*,int)override;
private:
    static AP::ParameterLayout parameters();
    void run(juce::AudioBuffer<float>&,bool);
    void applyProgram(int,bool);
    Engine engine;
};

