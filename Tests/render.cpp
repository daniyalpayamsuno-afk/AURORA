// Offline renderer for listening tests and tuning:
//   aurora_render in.wav out.wav [start_seconds length_seconds] [key=value ...]
// Keys: glow rate depth color diffusion width layers shape mix space duck lowcut highcut freeze
// (percent controls take 0..100, rate in Hz, cut-offs in Hz). Reads/writes 16-bit PCM WAV.
#include "Engine.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace {
struct Wav{int rate=44100,channels=2;std::vector<float> data;};
bool load(const char* path,Wav& wav){
 std::ifstream in(path,std::ios::binary);if(!in)return false;
 char id[4];uint32_t size=0;in.read(id,4);in.read(reinterpret_cast<char*>(&size),4);in.read(id,4);
 if(std::strncmp(id,"WAVE",4))return false;
 int bits=0;
 while(in.read(id,4)&&in.read(reinterpret_cast<char*>(&size),4)){
  if(!std::strncmp(id,"fmt ",4)){
   std::vector<char> f(size);in.read(f.data(),size);
   wav.channels=*reinterpret_cast<uint16_t*>(&f[2]);wav.rate=int(*reinterpret_cast<uint32_t*>(&f[4]));bits=*reinterpret_cast<uint16_t*>(&f[14]);
  }else if(!std::strncmp(id,"data",4)){
   if(bits!=16)return false;
   std::vector<int16_t> s(size/2);in.read(reinterpret_cast<char*>(s.data()),size);
   wav.data.resize(s.size());for(size_t i=0;i<s.size();++i)wav.data[i]=s[i]/32768.f;
   return true;
  }else in.seekg(size+(size&1),std::ios::cur);
 }
 return false;
}
bool save(const char* path,const Wav& wav){
 std::ofstream out(path,std::ios::binary);if(!out)return false;
 const uint32_t bytes=uint32_t(wav.data.size()*2),riff=36+bytes,fmt=16,rate=uint32_t(wav.rate),br=rate*4;
 const uint16_t pcm=1,ch=2,align=4,bits=16;
 out.write("RIFF",4);out.write(reinterpret_cast<const char*>(&riff),4);out.write("WAVEfmt ",8);
 out.write(reinterpret_cast<const char*>(&fmt),4);out.write(reinterpret_cast<const char*>(&pcm),2);out.write(reinterpret_cast<const char*>(&ch),2);
 out.write(reinterpret_cast<const char*>(&rate),4);out.write(reinterpret_cast<const char*>(&br),4);out.write(reinterpret_cast<const char*>(&align),2);
 out.write(reinterpret_cast<const char*>(&bits),2);out.write("data",4);out.write(reinterpret_cast<const char*>(&bytes),4);
 for(float v:wav.data){const int16_t s=int16_t(std::lround(std::clamp(v,-1.f,1.f)*32767));out.write(reinterpret_cast<const char*>(&s),2);}
 return true;
}
}
int main(int argc,char** argv){
 if(argc<3){std::cerr<<"usage: aurora_render in.wav out.wav [start length] [key=value ...]\n";return 1;}
 Wav in;if(!load(argv[1],in)){std::cerr<<"cannot read "<<argv[1]<<"\n";return 2;}
 int arg=3;double start=0,length=-1;
 if(argc>4&&!std::strchr(argv[3],'=')){start=std::atof(argv[3]);length=std::atof(argv[4]);arg=5;}
 Controls p;
 for(;arg<argc;++arg){
  std::string kv=argv[arg];auto eq=kv.find('=');if(eq==std::string::npos)continue;
  const std::string k=kv.substr(0,eq);const float v=std::stof(kv.substr(eq+1));
  if(k=="glow")p.glow=v/100;else if(k=="rate")p.rate=v;else if(k=="depth")p.depth=v/100;else if(k=="color")p.color=v/100;
  else if(k=="diffusion")p.diffusion=v/100;else if(k=="width")p.width=v/100;else if(k=="layers")p.layers=int(v);
  else if(k=="shape")p.shape=int(v);else if(k=="mix")p.mix=v/100;else if(k=="space")p.space=v/100;else if(k=="duck")p.duck=v/100;
  else if(k=="lowcut")p.lowCut=v;else if(k=="highcut")p.highCut=v;else if(k=="freeze")p.freeze=v>.5f;
 }
 const size_t frames=in.data.size()/size_t(in.channels);
 const size_t first=std::min(frames,size_t(start*in.rate));
 const size_t count=length<0?frames-first:std::min(frames-first,size_t(length*in.rate));
 Engine engine;engine.prepare(in.rate);
 Wav out;out.rate=in.rate;out.data.resize(count*2);
 for(size_t i=0;i<count;++i){
  const float l=in.data[(first+i)*size_t(in.channels)],r=in.channels>1?in.data[(first+i)*size_t(in.channels)+1]:l;
  auto y=engine.tick(l,r,p,false);out.data[2*i]=y[0];out.data[2*i+1]=y[1];
 }
 return save(argv[2],out)?0:3;
}
