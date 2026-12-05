#include "Engine.h"
#include "Presets.h"
#include <chrono>
#include <iostream>
// Portable engine checks; return codes identify the failing property.
static int fail(int code,const char* what,int sr){std::cerr<<sr<<" Hz: "<<what<<" failed\n";return code;}
static bool bad(const std::array<float,2>& o,float limit=1.f){return !std::isfinite(o[0])||!std::isfinite(o[1])||std::abs(o[0])>limit||std::abs(o[1])>limit;}
static Controls fromPreset(const Preset& preset){
 using namespace PresetValue;const auto& v=preset.values;Controls p;
 p.glow=v[glow]/100;p.rate=v[rate];p.depth=v[depth]/100;p.color=v[color]/100;p.diffusion=v[diffusion]/100;p.width=v[width]/100;
 p.layers=int(v[layers]);p.shape=int(v[shape]);p.mix=v[mix]/100;p.space=v[space]/100;p.duck=v[duck]/100;p.lowCut=v[lowCut];p.highCut=v[highCut];
 return p;
}
static float tone(int i,int sr,float hz=440.f){return .25f*std::sin(6.2831853f*hz*float(i)/float(sr));}
int main(){
 for(int sr:{44100,48000,96000,192000}){
  Engine engine;engine.prepare(sr);Controls p;
  float side=0;
  for(int i=0;i<sr*3;++i){
   p.freeze=i>sr*2;
   const float v=i<sr*2?tone(i,sr):0;
   auto output=engine.tick(v,v,p,false);
   if(bad(output))return fail(1,"finite output",sr);
   side+=std::abs(output[0]-output[1]);
  }
  if(side<1||engine.energy[0]<.0001f)return fail(2,"stereo movement / frozen sustain",sr);
  std::array<float,2> last{};
  for(int i=0;i<sr;++i)last=engine.tick(.3f,.4f,p,true);
  if(last[0]!=.3f||last[1]!=.4f)return fail(3,"bypass",sr);
  std::cout<<sr<<" Hz: stereo modulation, freeze and bypass passed\n";
 }
 // Drift stays continuous for long sessions and across Motion Shape changes.
 for(int shape:{0,1,2}){
  const int sr=44100;
  Engine engine;engine.prepare(sr);Controls p;p.rate=2.f;p.depth=1.f;p.width=1.f;p.shape=shape;
  std::array<float,6> previous{};float worst=0;
  for(int i=0;i<sr*75;++i){
   if(i==sr*40)p.shape=(shape+1)%3;
   engine.tick(0,0,p,false);
   if(i>sr)for(int j=0;j<6;++j)worst=std::max(worst,std::abs(engine.pan[j]-previous[j]));
   previous=engine.pan;
  }
  if(worst>.005f)return fail(4,"continuous drift",sr);
 }
 std::cout<<"continuous drift across phase wrap and shape changes passed\n";
 // Changing the layer count, freeze toggling and extreme settings stay finite.
 {
  Engine engine;engine.prepare(22050);Controls p;p.glow=1;p.diffusion=1;p.color=1;p.mix=1;p.space=1;p.depth=1;p.rate=2;
  for(int i=0;i<22050*6;++i){
   p.layers=1+(i/4000)%6;p.freeze=(i/30000)%2;p.shape=(i/7000)%3;
   if(bad(engine.tick(i%2?1.f:-1.f,i%3?.8f:-.8f,p,false),1.0001f))return fail(5,"extreme settings",22050);
  }
 }
 std::cout<<"extreme settings passed\n";
 // Silence in, silence out (no self-noise or denormal garbage).
 {
  Engine engine;engine.prepare(48000);Controls p;float worst=0;
  for(int i=0;i<48000;++i){auto o=engine.tick(0,0,p,false);worst=std::max({worst,std::abs(o[0]),std::abs(o[1])});}
  if(worst>1e-7f)return fail(6,"silence",48000);
 }
 // Space lengthens the tail; Freeze sustains it for a long time without growing.
 {
  const int sr=48000;
  auto tail=[sr](float space,bool freeze,float seconds){
   Engine engine;engine.prepare(sr);Controls p;p.space=space;p.mix=1;
   for(int i=0;i<sr;++i)engine.tick(tone(i,sr),tone(i,sr,660.f),p,false);
   p.freeze=freeze;double sum=0;float peak=0;
   const int n=int(seconds*sr);
   for(int i=0;i<n;++i){auto o=engine.tick(0,0,p,false);if(i>n-sr/2){sum+=o[0]*o[0]+o[1]*o[1];}peak=std::max(peak,std::abs(o[0]));}
   return std::array<double,2>{std::sqrt(sum/(sr/2)),peak};
  };
  const auto shortTail=tail(.05f,false,1.5f),longTail=tail(.9f,false,1.5f);
  if(!(longTail[0]>20*shortTail[0]))return fail(7,"space controls decay",sr);
  const auto early=tail(.2f,true,3.f),late=tail(.2f,true,20.f);
  if(late[0]<.4*early[0]||late[0]>1.5*early[0]||late[1]>1)return fail(8,"stable freeze sustain",sr);
 }
 std::cout<<"silence, space and long freeze passed\n";
 // Width 0 collapses a mono source to mono; one layer stays centred.
 {
  const int sr=48000;Engine engine;engine.prepare(sr);Controls p;p.width=0;double diff=0;
  for(int i=0;i<sr*2;++i){auto o=engine.tick(tone(i,sr),tone(i,sr),p,false);if(i>sr)diff+=std::abs(o[0]-o[1]);}
  if(diff/sr>1e-4)return fail(9,"width zero is mono",sr);
  Engine single;single.prepare(sr);Controls q;q.layers=1;q.mix=1;double l=0,r=0;
  for(int i=0;i<sr*8;++i){auto o=single.tick(tone(i,sr),tone(i,sr),q,false);l+=o[0]*o[0];r+=o[1]*o[1];}
  const double balance=10*std::log10(r/l);
  if(std::abs(balance)>2)return fail(10,"single layer centred",sr);
 }
 std::cout<<"width and layer balance passed\n";
 // Every factory preset runs cleanly at two sample rates.
 for(int sr:{44100,96000}){
  for(int k=0;k<numFactoryPresets;++k){
   Engine engine;engine.prepare(sr);const Controls p=fromPreset(factory[k]);double energy=0;
   for(int i=0;i<sr*2;++i){
    const float v=i<sr?tone(i,sr,220.f)*2:0;auto o=engine.tick(v,-v*.5f+v,p,false);
    if(bad(o,1.25f))return fail(11,factory[k].name,sr);
    energy+=o[0]*o[0];
   }
   if(energy<1)return fail(12,factory[k].name,sr);
  }
 }
 std::cout<<numFactoryPresets<<" factory presets passed\n";
 // Rough CPU cost (informational).
 {
  Engine engine;engine.prepare(48000);Controls p;volatile float sink=0;
  const auto t0=std::chrono::steady_clock::now();
  for(int i=0;i<48000*10;++i){auto o=engine.tick(tone(i,48000),tone(i,48000),p,false);sink=sink+o[0];}
  const double s=std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count();
  std::cout<<"CPU: "<<s*10<<"% of one core at 48 kHz stereo\n";
 }
}
