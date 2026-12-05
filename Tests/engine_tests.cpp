#include "Engine.h"
#include <iostream>
// Portable engine checks; return codes identify the failing property.
static int fail(int code,const char* what,int sr){std::cerr<<sr<<" Hz: "<<what<<" failed\n";return code;}
int main(){
 for(int sr:{44100,48000,96000,192000}){
  Engine engine;engine.prepare(sr);Controls p;
  float side=0;
  for(int i=0;i<sr*3;++i){
   p.freeze=i>sr*2;
   float v=i<sr*2?.25f*std::sin(i*2764.6f/sr):0;
   auto output=engine.tick(v,v,p,false);
   if(!std::isfinite(output[0])||!std::isfinite(output[1])||std::abs(output[0])>1)return fail(1,"finite output",sr);
   side+=std::abs(output[0]-output[1]);
  }
  if(side<1||engine.energy[0]<.0001f)return fail(2,"stereo movement / frozen sustain",sr);
  std::array<float,2> last{};
  for(int i=0;i<sr;++i)last=engine.tick(.3f,.4f,p,true);
  if(last[0]!=.3f||last[1]!=.4f)return fail(3,"bypass",sr);
  std::cout<<sr<<" Hz: stereo modulation, freeze and bypass passed\n";
 }
 // Drift must stay continuous for long sessions (no phase-wrap clicks) and when
 // switching Motion Shape while running.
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
 // Changing the layer count, silence and extreme settings stay finite.
 {
  Engine engine;engine.prepare(22050);Controls p;p.glow=1;p.diffusion=1;p.color=1;p.mix=1;
  for(int i=0;i<22050*4;++i){
   p.layers=1+(i/4000)%6;p.freeze=(i/30000)%2;
   auto o=engine.tick(i%2?1.f:-1.f,i%3?.8f:-.8f,p,false);
   if(!std::isfinite(o[0])||!std::isfinite(o[1])||std::abs(o[0])>1.0001f||std::abs(o[1])>1.0001f)return fail(5,"extreme settings",22050);
  }
 }
 std::cout<<"extreme settings passed\n";
}
