#include "Engine.h"
#include <iostream>
int main(){
 for(int sr:{44100,48000,96000,192000}){
  Engine engine;engine.prepare(sr);Controls p;
  float side=0;
  for(int i=0;i<sr*3;++i){
   p.freeze=i>sr*2;
   float v=i<sr*2?.25f*std::sin(i*2764.6f/sr):0;
   auto output=engine.tick(v,v,p,false);
   if(!std::isfinite(output[0])||!std::isfinite(output[1])||std::abs(output[0])>1)return 1;
   side+=std::abs(output[0]-output[1]);
  }
  if(side<1||engine.energy[0]<.0001f)return 2;
  for(int i=0;i<sr;++i)if(i==sr-1 && engine.tick(.3f,.4f,p,true)[1]!=.4f)return 3;else if(i<sr-1)engine.tick(.3f,.4f,p,true);
  std::cout<<sr<<" Hz: stereo modulation, freeze and bypass passed\n";
 }
}
