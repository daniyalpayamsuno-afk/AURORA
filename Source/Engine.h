#pragma once
// AURORA / Prism DSP engine (portable C++17, no JUCE dependency).
//
// Signal flow (per sample):
//   input ─┬─────────────────────────────────────────────── dry ──┐
//          └─ mid/side send ─► 6-voice modulated FDN ─► prism     │
//               ▲               (Hermite delays, allpass         filters ─► equal-power pan
//               │                diffusion, damping, DC block)   │
//               └──── Householder feedback (Space / Freeze) ◄────┘
//   wet bus ─► Glow (ADAA saturation + air exciter) ─► width / bass-mono
//           ─► low/high cut ─► ducking ─► safety limiter ─► equal-power mix
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

struct Controls{
 float glow=.65f,rate=.32f,depth=.68f,color=.58f,diffusion=.48f,width=.82f,mix=.55f;
 int layers=6,shape=0;            // shape: 0 Organic, 1 Sine, 2 Rounded Pulse
 bool freeze=false;
 float space=.35f,duck=0.f,lowCut=60.f,highCut=16000.f;   // 0..1, 0..1, Hz, Hz
};

namespace prism{
constexpr float pi=3.14159265358979f,tau=6.28318530717959f;
inline float expLerp(float a,float b,float t){return a*std::pow(b/a,t);}
inline float flush(float x){return std::abs(x)<1e-15f?0.f:x;}

struct Smoother{
 float value=0,coeff=1;
 void setTime(float seconds,float sr){coeff=1-std::exp(-1/(std::max(1e-4f,seconds)*sr));}
 float next(float target){value+=coeff*(target-value);return value;}
};

// Topology-preserving-transform state variable filter (Simper/Zavalishin).
struct SVF{
 float a1=1,a2=0,a3=0,k=1.414f,ic1=0,ic2=0;
 void set(float fc,float q,float sr){
  fc=std::clamp(fc,10.f,.47f*sr);
  const float g=std::tan(pi*fc/sr);k=1/q;
  a1=1/(1+g*(g+k));a2=g*a1;a3=g*a2;
 }
 struct Out{float low,band,high;};
 Out tick(float v0){
  const float v3=v0-ic2,v1=a1*ic1+a2*v3,v2=ic2+a2*ic1+a3*v3;
  ic1=flush(2*v1-ic1);ic2=flush(2*v2-ic2);
  return {v2,v1,v0-k*v1-v2};
 }
 void reset(){ic1=ic2=0;}
};

struct OnePole{
 float a=1,z=0;
 void set(float fc,float sr){a=1-std::exp(-tau*std::min(fc,.49f*sr)/sr);}
 float tick(float x){z=flush(z+a*(x-z));return z;}
};

struct DCBlocker{
 float r=.9995f,x1=0,y1=0;
 void set(float sr){r=1-tau*8/sr;}
 float tick(float x){const float y=x-x1+r*y1;x1=x;y1=flush(y);return y;}
};

// Power-of-two circular buffer; all indices are masked so reads can never leave it.
struct DelayLine{
 std::vector<float> buffer;int mask=0,write=0;
 void prepare(int maxDelay){int n=8;while(n<maxDelay+8)n<<=1;buffer.assign(size_t(n),0.f);mask=n-1;write=0;}
 void push(float x){buffer[size_t(write)]=x;write=(write+1)&mask;}
 // Fractional delay in samples (>=1) with 4-point cubic Hermite interpolation.
 float read(float delay)const{
  delay=std::clamp(delay,1.f,float(mask-4));
  const int whole=int(delay);const float t=delay-float(whole);
  const int p=write-1-whole;
  const float y0=buffer[size_t((p+1)&mask)],y1=buffer[size_t(p&mask)],
              y2=buffer[size_t((p-1)&mask)],y3=buffer[size_t((p-2)&mask)];
  const float c1=.5f*(y2-y0),c2=y0-2.5f*y1+2*y2-.5f*y3,c3=.5f*(y3-y0)+1.5f*(y1-y2);
  return ((c3*t+c2)*t+c1)*t+y1;
 }
};

// Lossless Schroeder allpass used for diffusion.
struct Allpass{
 std::vector<float> buffer;int index=0;
 void prepare(int length){buffer.assign(size_t(std::max(1,length)),0.f);index=0;}
 float tick(float x,float g){
  float& slot=buffer[size_t(index)];
  const float d=slot,v=x+g*d;
  slot=flush(v);
  if(++index>=int(buffer.size()))index=0;
  return d-g*v;
 }
};

// Band-limited random trajectory: Catmull-Rom through random points.
struct SmoothNoise{
 uint32_t state=1;float p0=0,p1=0,p2=0,p3=0,phase=0;
 float random(){state^=state<<13;state^=state>>17;state^=state<<5;return float(state>>8)*(1.f/8388608.f)-1.f;}
 void seed(uint32_t s){state=s?s:1;p0=random();p1=random();p2=random();p3=random();phase=0;}
 float tick(float increment){
  phase+=increment;
  while(phase>=1){phase-=1;p0=p1;p1=p2;p2=p3;p3=random();}
  const float t=phase;
  return .5f*(2*p1+(p2-p0)*t+(2*p0-5*p1+4*p2-p3)*t*t+(3*(p1-p2)+p3-p0)*t*t*t);
 }
};

// First-order antiderivative anti-aliased tanh.
struct SoftSaturator{
 float x1=0,f1=0;
 static float antiderivative(float x){const float a=std::abs(x);return a+std::log1p(std::exp(-2*a))-.693147181f;}
 float tick(float x){
  const float fx=antiderivative(x),d=x-x1;
  const float y=std::abs(d)>1e-4f?(fx-f1)/d:std::tanh(.5f*(x+x1));
  x1=x;f1=fx;return y;
 }
 void reset(){x1=f1=0;}
};
}

class Engine{
public:
 static constexpr int voices=6;
 std::array<float,voices> pan{},energy{};   // published for the editor scope

 void prepare(double sampleRate){
  using namespace prism;
  sr=float(sampleRate>0?sampleRate:48000);
  for(int i=0;i<voices;++i){
   auto& v=layer[size_t(i)];
   v=Voice{};
   v.line.prepare(int(.075f*sr)+8);
   v.ap1.prepare(int(ap1Ms[i]*.001f*sr));
   v.ap2.prepare(int(ap2Ms[i]*.001f*sr));
   v.dc.set(sr);
   v.noiseA.seed(0x9E3779B9u*uint32_t(i+1));
   v.noiseB.seed(0x85EBCA6Bu*uint32_t(i+7));
   v.phase=float(i)/voices;
  }
  for(auto& f:outHP)f.reset();
  for(auto& f:outLP)f.reset();
  for(auto& f:air)f.reset();
  for(auto& s:saturator)s.reset();
  sideLow=SVF{};
  const float fast=.02f,medium=.05f;
  for(auto* s:{&sGlow,&sDepth,&sColor,&sDiffusion,&sWidth,&sMix,&sSpace,&sDuck,&sLow,&sHigh})s->setTime(medium,sr);
  sRate.setTime(.15f,sr);sFreeze.setTime(.06f,sr);sBypass.setTime(fast,sr);
  driftCoeff=1-std::exp(-1/(.02f*sr));
  gainCoeff=1-std::exp(-1/(.06f*sr));
  meterCoeff=1-std::exp(-1/(.012f*sr));
  duckAttack=1-std::exp(-1/(.004f*sr));duckRelease=1-std::exp(-1/(.22f*sr));
  duckEnv=0;counter=0;fresh=true;
  pan.fill(0);energy.fill(0);
 }

 std::array<float,2> tick(float left,float right,const Controls& p,bool off){
  using namespace prism;
  if(!std::isfinite(left))left=0;
  if(!std::isfinite(right))right=0;
  if(fresh)snap(p,off);
  const float glow=sGlow.next(clamp01(p.glow)),rate=sRate.next(std::clamp(p.rate,.01f,4.f)),
              depth=sDepth.next(clamp01(p.depth)),color=sColor.next(clamp01(p.color)),
              diffusion=sDiffusion.next(clamp01(p.diffusion)),width=sWidth.next(clamp01(p.width)),
              mix=sMix.next(clamp01(p.mix)),space=sSpace.next(clamp01(p.space)),duck=sDuck.next(clamp01(p.duck)),
              lowCut=sLow.next(std::log(std::clamp(p.lowCut,10.f,2000.f))),
              highCut=sHigh.next(std::log(std::clamp(p.highCut,500.f,22000.f))),
              freeze=sFreeze.next(p.freeze?1.f:0.f),bypass=sBypass.next(off?1.f:0.f);
  const int layers=std::clamp(p.layers,1,voices),shape=std::clamp(p.shape,0,2);
  if(counter--<=0){counter=15;updateCoefficients(color,space,freeze,std::exp(lowCut),std::exp(highCut));}

  // Modulation depth: limited so the pitch deviation stays musical at any rate.
  const float excursion=depth*std::min(.0065f,.0105f/(tau*rate))*sr*(1-.85f*freeze);
  const float mid=.5f*(left+right),side=.5f*(left-right),send=1-freeze;
  const float apGain=.12f+.58f*diffusion;
  const float roundness=1/std::tanh(3.f);

  // Householder feedback: H = I - 2/N 11^T is orthogonal, so the loop is stable
  // for any per-line gain <= 1 and lossless when frozen.
  float sum=0;
  for(int i=0;i<voices;++i)sum+=layer[size_t(i)].loop*layer[size_t(i)].gain;
  const float householder=2.f/voices*sum;

  // With few layers the voices move around the centre instead of hard positions.
  spread+=gainCoeff*(std::min(1.f,float(layers-1)*.5f)-spread);
  float wetL=0,wetR=0,weight=0;
  for(int i=0;i<voices;++i){
   auto& v=layer[size_t(i)];
   v.gain+=gainCoeff*((i<layers?1.f:0.f)-v.gain);
   // Six independent drift trajectories.
   const float increment=rate*rateMul[i]/sr;
   v.phase+=increment;if(v.phase>=1)v.phase-=1;
   const float s=std::sin(tau*v.phase),c=std::cos(tau*v.phase);
   const float na=v.noiseA.tick(increment*1.7f),nb=v.noiseB.tick(increment*1.3f);
   float target=s,panTarget=c;
   if(shape==0){target=.62f*s+.45f*na;panTarget=.62f*c+.45f*nb;}
   else if(shape==2){target=std::tanh(3*s)*roundness;panTarget=std::tanh(3*c)*roundness;}
   v.drift+=driftCoeff*(std::clamp(target,-1.2f,1.2f)-v.drift);
   v.panDrift+=driftCoeff*(std::clamp(panTarget,-1.2f,1.2f)-v.panDrift);

   const float input=send*(mid+sendSide[i]*side)+v.gain*v.feedback*(v.loop*v.gain-householder);
   v.line.push(std::clamp(input,-8.f,8.f));
   const float tap=v.line.read(baseMs[i]*.001f*sr+excursion*v.drift);
   const float diffused=v.ap2.tick(v.ap1.tick(tap,apGain),-apGain);
   // Loop path: damping, DC removal and a gentle bounded saturation.
   const float damped=v.dc.tick(v.damp.tick(diffused));
   v.loop=damped/std::sqrt(1+.04f*damped*damped);

   // Prism colouring: each voice refracts into its own spectral band.
   const float band=v.lp.tick(v.hp.tick(diffused).high).low*v.makeup;
   const float voice=band*v.gain;
   energy[size_t(i)]=flush(energy[size_t(i)]+meterCoeff*(std::abs(voice)-energy[size_t(i)]));
   pan[size_t(i)]=std::clamp(width*(basePan[i]*spread+.55f*depth*v.panDrift),-1.f,1.f);
   const float angle=(pan[size_t(i)]+1)*(pi/4);
   wetL+=voice*std::cos(angle);wetR+=voice*std::sin(angle);
   weight+=v.gain;
  }
  const float norm=spaceComp/std::sqrt(std::max(1.f,weight));
  wetL*=norm;wetR*=norm;

  // Glow: anti-aliased saturation plus a high-band exciter.
  const float drive=1+4*glow*glow,level=.6f+1.15f*glow;
  float w[2]={wetL,wetR};
  for(int ch=0;ch<2;++ch){
   const float sat=saturator[ch].tick(w[ch]*drive)/drive;
   const float h=air[ch].tick(w[ch]).high;
   w[ch]=level*(sat+.3f*glow*std::tanh(3*h));
  }
  // Width with mono-compatible low end.
  float m=.5f*(w[0]+w[1]),sd=.5f*(w[0]-w[1]);
  sd-=sideLow.tick(sd).low;
  sd*=.6f+.8f*width;
  w[0]=m+sd;w[1]=m-sd;
  // Ducking: the wet bus dips while the dry signal is loud.
  const float peak=std::max(std::abs(left),std::abs(right));
  duckEnv+=(peak>duckEnv?duckAttack:duckRelease)*(peak-duckEnv);
  const float duckGain=1/(1+duck*7*duckEnv);
  const float dryGain=std::cos(mix*pi/2),wetGain=std::sin(mix*pi/2)*(1-bypass)*duckGain;
  float out[2]={left,right};
  for(int ch=0;ch<2;++ch){
   float y=outLP[ch].tick(outHP[ch].tick(w[ch]).high).low;
   y=limit(y);
   const float dry=ch?right:left;
   out[ch]=dry+(1-bypass)*(dryGain-1)*dry+wetGain*y;
  }
  if(off&&bypass>.9995f)return {left,right};
  return {out[0],out[1]};
 }

private:
 struct Voice{
  prism::DelayLine line;prism::Allpass ap1,ap2;prism::SVF hp,lp;prism::OnePole damp;prism::DCBlocker dc;
  prism::SmoothNoise noiseA,noiseB;
  float phase=0,drift=0,panDrift=0,gain=0,loop=0,feedback=0,makeup=1;
 };
 static constexpr float baseMs[voices]={11.3f,17.9f,23.7f,31.1f,38.9f,47.3f};
 static constexpr float rateMul[voices]={1.f,1.272f,.786f,1.618f,.618f,1.414f};
 static constexpr float basePan[voices]={-.55f,.55f,-.85f,.85f,-.25f,.25f};
 static constexpr float sendSide[voices]={.6f,-.6f,.45f,-.45f,.3f,-.3f};
 static constexpr float center[voices]={1100.f,3200.f,480.f,6500.f,1900.f,260.f};
 static constexpr float ap1Ms[voices]={1.31f,1.87f,2.41f,2.99f,3.53f,4.13f};
 static constexpr float ap2Ms[voices]={4.71f,5.39f,6.17f,6.83f,7.57f,8.29f};

 std::array<Voice,voices> layer;
 prism::SVF outHP[2],outLP[2],air[2],sideLow;
 prism::SoftSaturator saturator[2];
 prism::Smoother sGlow,sRate,sDepth,sColor,sDiffusion,sWidth,sMix,sSpace,sDuck,sLow,sHigh,sFreeze,sBypass;
 float sr=48000,driftCoeff=.001f,gainCoeff=.001f,meterCoeff=.002f,duckAttack=.01f,duckRelease=.001f,duckEnv=0,spread=1,spaceComp=1;
 int counter=0;bool fresh=true;

 static float clamp01(float x){return std::clamp(x,0.f,1.f);}
 static float limit(float x){
  const float a=std::abs(x);
  if(a<=.9f)return x;
  return std::copysign(.9f+.1f*std::tanh((a-.9f)*10),x);
 }
 void snap(const Controls& p,bool off){
  fresh=false;
  sGlow.value=clamp01(p.glow);sRate.value=std::clamp(p.rate,.01f,4.f);sDepth.value=clamp01(p.depth);
  sColor.value=clamp01(p.color);sDiffusion.value=clamp01(p.diffusion);sWidth.value=clamp01(p.width);
  sMix.value=clamp01(p.mix);sSpace.value=clamp01(p.space);sDuck.value=clamp01(p.duck);
  sLow.value=std::log(std::clamp(p.lowCut,10.f,2000.f));sHigh.value=std::log(std::clamp(p.highCut,500.f,22000.f));
  sFreeze.value=p.freeze?1.f:0.f;sBypass.value=off?1.f:0.f;
  for(int i=0;i<voices;++i)layer[size_t(i)].gain=i<std::clamp(p.layers,1,voices)?1.f:0.f;
  spread=std::min(1.f,float(std::clamp(p.layers,1,voices)-1)*.5f);
  counter=0;
 }
 void updateCoefficients(float color,float space,float freeze,float lowCut,float highCut){
  using namespace prism;
  // Space sets the RT60 of the feedback network; Freeze makes it lossless.
  const float rt60=.05f+6.f*space*space;
  const float dampHz=std::min(highCut*1.2f,expLerp(1500.f,18000.f,color));
  float energyGain=0;
  for(int i=0;i<voices;++i){
   auto& v=layer[size_t(i)];
   const float loopSeconds=(baseMs[i]+ap1Ms[i]+ap2Ms[i])*.001f;
   const float g=std::pow(10.f,-3*loopSeconds/rt60);
   v.feedback=g+(.99997f-g)*freeze;
   energyGain+=1/(1-g*g);
   v.damp.set(dampHz+(sr-dampHz)*freeze,sr);
   const float hpHz=expLerp(60.f,center[i]*.4f,color*color);
   const float lpHz=std::clamp(expLerp(1800.f*(1+.25f*float(i)),center[i]*2.8f,color),700.f,19000.f);
   v.hp.set(hpHz,.707f,sr);
   v.lp.set(lpHz,.707f+.6f*color,sr);
   v.makeup=1+1.1f*color;
  }
  // Loudness compensation for the feedback build-up (based on the unfrozen
  // decay so Freeze keeps the level it captured).
  spaceComp=std::pow(energyGain/voices,-.4f);
  for(int ch=0;ch<2;++ch){
   outHP[ch].set(lowCut,.707f,sr);
   outLP[ch].set(highCut,.707f,sr);
   air[ch].set(3500.f,.707f,sr);
  }
  sideLow.set(140.f,.707f,sr);
 }
};
