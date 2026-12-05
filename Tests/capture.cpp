#include "Plugin.h"
#include <iostream>
// Capture the actual editor after setting host parameters. This shares both
// audio processor and editor sources with the AU and VST3 targets.
int main(int argc,char** argv){
    juce::ScopedJuceInitialiser_GUI gui;
    if(argc!=2)return 1;
    juce::File output=juce::File::getCurrentWorkingDirectory().getChildFile(juce::String::fromUTF8(argv[1]));
    if(output.createDirectory().failed())return 2;
    Aurora processor;
    processor.prepareToPlay(48000,512);
    // Every factory program applies its values and survives a state round trip.
    if(processor.getNumPrograms()!=numFactoryPresets)return 6;
    for(int k=0;k<numFactoryPresets;++k){
        processor.setCurrentProgram(k);
        for(size_t v=0;v<factory[k].values.size();++v){
            const float expected=factory[k].values[v],actual=processor.value(Aurora::presetTarget[v]);
            if(std::abs(expected-actual)>.011f*std::max(1.f,std::abs(expected))){
                std::cerr<<factory[k].name<<": value "<<v<<" expected "<<expected<<" got "<<actual<<"\n";return 7;
            }
        }
        juce::MemoryBlock saved;processor.getStateInformation(saved);
        processor.setCurrentProgram((k+7)%numFactoryPresets);
        processor.setStateInformation(saved.getData(),int(saved.getSize()));
        if(processor.getCurrentProgram()!=k||std::abs(processor.value(Aurora::mix)-factory[k].values[PresetValue::mix])>.011f)return 8;
    }
    processor.setCurrentProgram(0);
    for(int state=0;state<2;++state){
        if(state)for(auto id:Aurora::ids)processor.state.getParameter(id)->setValueNotifyingHost(1.f);
        juce::AudioBuffer<float> audio(2,512);
        juce::MidiBuffer midi;
        for(int block=0;block<40;block++){
            for(int i=0;i<512;i++){
                double t=(block*512+i)/48000.0;
                float sample=0;
                for(int h=1;h<=18;++h)sample+=float(.26/h*std::sin(6.283185307*147*h*t));
                for(int ch=0;ch<2;ch++)audio.setSample(ch,i,sample);
            }
            processor.processBlock(audio,midi);
        }
        std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
        for(int w:{640,960,1536}){
            editor->setSize(w,w*5/8);
            float scale=w==1536?1.5f:1.f;
            auto image=editor->createComponentSnapshot(editor->getLocalBounds(),true,scale);
            if(!image.isValid()||image.getWidth()!=int(w*scale))return 3;
            auto file=output.getChildFile(juce::String(state?"extreme-":"default-")+juce::String(image.getWidth())+".png");
            auto stream=file.createOutputStream();
            if(!stream||!stream->setPosition(0)||!juce::PNGImageFormat().writeImageToStream(image,*stream))return 4;
            if(stream->truncate().failed())return 5;
        }
    }
    return 0;
}

