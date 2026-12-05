#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
struct Controls{
 float glow=.65f,rate=.32f,depth=.68f,color=.58f,diffusion=.48f,width=.82f,mix=.55f;
 int layers=6,shape=0;
 bool freeze=false;
};
class Engine{
 struct Layer{
  std::vector<float> buffer;
  int write=0;
  // Each oscillator component has its own wrapped phase so the organic shape
  // never jumps when the accumulator wraps (the previous shared phase wrapped
  // at 64 cycles and multiplied it by irrational ratios, causing clicks).
  std::array<float,3> phase{};
  float low=0,feedbackTone=0,gain=0,delay=0,drift=0;
 };
 std::array<Layer,6> lines;
 Controls smooth;
 float rate=48000,step=.001f,meter=.003f,freeze=0,bypass=0;
 static constexpr float tau=6.283185307f;
 static float wrap(float x){return x>=1.f?x-std::floor(x):x;}
public:
 std::array<float,6> pan{},energy{};
 void prepare(double sr){
  rate=float(sr>0?sr:48000);
  step=1-std::exp(-1/(.045f*rate));
  meter=1-std::exp(-1/(.0075f*rate));   // ~7.5 ms, independent of sample rate
  smooth={};freeze=bypass=0;pan.fill(0);energy.fill(0);
  for(int i=0;i<6;++i){
   auto& l=lines[i];l={};l.buffer.assign(size_t(.24f*rate)+4,0.f);
   l.phase={.133f*i,.133f*i*(.618f+.027f*i)+i/tau,.133f*i*1.713f+2*i/tau};
   for(auto& ph:l.phase)ph=wrap(ph);
   l.delay=(.043f+.017f*i)*rate;
  }
 }
 std::array<float,2> tick(float left,float right,const Controls& p,bool off){
  if(!std::isfinite(left))left=0;
  if(!std::isfinite(right))right=0;
  auto ease=[this](float& a,float b){a+=step*(b-a);};
  ease(smooth.glow,p.glow);ease(smooth.rate,p.rate);ease(smooth.depth,p.depth);
  ease(smooth.color,p.color);ease(smooth.diffusion,p.diffusion);
  ease(smooth.width,p.width);ease(smooth.mix,p.mix);
  ease(freeze,p.freeze?1.f:0.f);ease(bypass,off?1.f:0.f);
  const int layers=std::clamp(p.layers,1,6);
  float wetL=0,wetR=0,weight=0;
  for(int i=0;i<6;++i){
   auto& l=lines[i];
   const float increment=smooth.rate*(.55f+.153f*i)/rate;
   l.phase[0]=wrap(l.phase[0]+increment);
   l.phase[1]=wrap(l.phase[1]+increment*(.618f+.027f*i));
   l.phase[2]=wrap(l.phase[2]+increment*1.713f);
   float target=std::sin(tau*l.phase[0]);
   if(p.shape==0)target=.62f*target+.25f*std::sin(tau*l.phase[1])+.13f*std::sin(tau*l.phase[2]);
   else if(p.shape==2)target=std::tanh(2.4f*target);
   // Smooth shape changes so switching Motion Shape cannot step the delay time.
   ease(l.drift,target);
   const float drift=l.drift;
   ease(l.delay,(.043f+.017f*i+.017f*smooth.depth*drift*(1-freeze))*rate);
   ease(l.gain,i<layers?1.f:0.f);
   const int count=int(l.buffer.size());
   float read=float(l.write)-l.delay;
   while(read<0)read+=float(count);
   int index=int(read);
   const float fraction=read-float(index);
   // Float rounding can produce read==count (e.g. -1e-5 + count); wrap it.
   if(index>=count)index-=count;
   const int next=index+1<count?index+1:0;
   const float tap=l.buffer[size_t(index)]+fraction*(l.buffer[size_t(next)]-l.buffer[size_t(index)]);
   l.feedbackTone+=.12f*(tap-l.feedbackTone);
   const float feedback=(.13f+.67f*smooth.diffusion)*(1-freeze)+.9995f*freeze;
   l.buffer[size_t(l.write)]=std::clamp((1-freeze)*(.5f*(left+right)+.17f*(left-right)*(i%2?1.f:-1.f))+feedback*(l.feedbackTone*(1-freeze)+tap*freeze),-4.f,4.f);
   l.write=l.write+1<count?l.write+1:0;
   const float coefficient=std::min(.8f,tau*(350.f+295*i)*(1+2*smooth.color)/rate);
   l.low+=coefficient*(tap-l.low);
   const float colored=(1-smooth.color)*l.low+smooth.color*(tap-.38f*l.low);
   pan[i]=smooth.width*std::clamp(.24f*(i%2?1.f:-1.f)+1.15f*drift*smooth.depth,-1.f,1.f);
   const float voice=colored*l.gain;
   energy[i]+=meter*(std::abs(voice)-energy[i]);
   wetL+=voice*std::sqrt(.5f*(1-pan[i]));wetR+=voice*std::sqrt(.5f*(1+pan[i]));weight+=l.gain;
  }
  // Flush denormals that the slowly decaying feedback paths can create.
  for(auto& l:lines){if(std::abs(l.feedbackTone)<1e-20f)l.feedbackTone=0;if(std::abs(l.low)<1e-20f)l.low=0;}
  for(auto& e:energy)if(e<1e-20f)e=0;
  const float blend=smooth.mix*(1-bypass),level=1.35f*smooth.glow/std::sqrt(std::max(1.f,weight));
  if(off&&bypass>.9995f)return {left,right};
  return {left+blend*(std::tanh(wetL*level)-left),right+blend*(std::tanh(wetR*level)-right)};
 }
};
