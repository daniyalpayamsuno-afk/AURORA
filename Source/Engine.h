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
  float phase=0,low=0,feedbackTone=0,gain=0,delay=0;
 };
 std::array<Layer,6> lines;
 Controls smooth;
 float rate=48000,step=.001f,freeze=0,bypass=0;
 static constexpr float tau=6.283185307f;
public:
 std::array<float,6> pan{},energy{};
 void prepare(double sr){
  rate=float(sr);step=1-std::exp(-1/(.045f*rate));
  smooth={};freeze=bypass=0;pan.fill(0);energy.fill(0);
  for(int i=0;i<6;++i){
   auto& l=lines[i];l={};l.buffer.assign(int(.24f*rate)+4,0);
   l.phase=.133f*i;l.delay=(.043f+.017f*i)*rate;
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
  float wetL=0,wetR=0,weight=0;
  for(int i=0;i<6;++i){
   auto& l=lines[i];
   l.phase+=smooth.rate*(.55f+.153f*i)/rate;
   if(l.phase>=64)l.phase-=64;
   float a=tau*l.phase;
   float drift=std::sin(a);
   if(p.shape==0)drift=.62f*drift+.25f*std::sin(a*(.618f+.027f*i)+i)+.13f*std::sin(a*1.713f+2*i);
   if(p.shape==2)drift=std::tanh(2.4f*drift);
   ease(l.delay,(.043f+.017f*i+.017f*smooth.depth*drift*(1-freeze))*rate);
   ease(l.gain,i<p.layers?1.f:0.f);
   float read=l.write-l.delay;
   const int count=int(l.buffer.size());
   if(read<0)read+=count;
   const int index=int(read);
   float tap=l.buffer[index]+(read-index)*(l.buffer[(index+1)%count]-l.buffer[index]);
   l.feedbackTone+=.12f*(tap-l.feedbackTone);
   float feedback=(.13f+.67f*smooth.diffusion)*(1-freeze)+.9995f*freeze;
   l.buffer[l.write]=std::clamp((1-freeze)*(.5f*(left+right)+.17f*(left-right)*(i%2?1.f:-1.f))+feedback*(l.feedbackTone*(1-freeze)+tap*freeze),-4.f,4.f);
   l.write=(l.write+1)%count;
   float coefficient=std::min(.8f,tau*(350.f+295*i)*(1+2*smooth.color)/rate);
   l.low+=coefficient*(tap-l.low);
   float colored=(1-smooth.color)*l.low+smooth.color*(tap-.38f*l.low);
   pan[i]=smooth.width*std::clamp(.24f*(i%2?1.f:-1.f)+1.15f*drift*smooth.depth,-1.f,1.f);
   float voice=colored*l.gain;
   energy[i]+=.003f*(std::abs(voice)-energy[i]);
   wetL+=voice*std::sqrt(.5f*(1-pan[i]));wetR+=voice*std::sqrt(.5f*(1+pan[i]));weight+=l.gain;
  }
  float blend=smooth.mix*(1-bypass),level=1.35f*smooth.glow/std::sqrt(std::max(1.f,weight));
  if(off&&bypass>.9995f)return {left,right};
  return {left+blend*(std::tanh(wetL*level)-left),right+blend*(std::tanh(wetR*level)-right)};
 }
};
