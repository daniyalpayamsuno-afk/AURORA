#include "Plugin.h"
#include <BinaryData.h>
namespace {
using namespace juce;
using Box=Rectangle<float>;
Image load(const char* key){
 int bytes=0;auto data=BinaryData::getNamedResource(key,bytes);
 return data?ImageCache::getFromMemory(data,bytes):Image{};
}
void draw(Graphics& g,const Image& img,Box box){g.drawImage(img,box,RectanglePlacement::stretchToFit);}
void title(Graphics& g,String text,Box box,float size,Colour ink=Colour(0xff171822)){
 g.setColour(ink);g.setFont(FontOptions(size,Font::bold));g.drawFittedText(text,box.toNearestInt(),Justification::centred,1);
}
class Dial final:public Slider{
 Image cap=load("brushedcap_png"),pointer=load("pointer_png");
public:
 Colour accent;
 void paint(Graphics& g)override{
  auto bounds=getLocalBounds().toFloat().reduced(8);auto centre=bounds.getCentre();
  auto rad=bounds.getWidth()*.48f;
  auto p=float(valueToProportionOfLength(getValue()));
  float start=-2.44346f,end=2.44346f,angle=start+p*(end-start);
  auto arc=[&](float stop,Colour ink,float stroke){
   Path path;path.addCentredArc(centre.x,centre.y,rad,rad,0,start,stop,true);
   g.setColour(ink);g.strokePath(path,PathStrokeType(stroke,PathStrokeType::curved,PathStrokeType::rounded));
  };
  arc(end,Colour(0xff34343b),8);
  if(p>0){arc(angle,accent.withAlpha(.22f),15);arc(angle,accent,7);arc(angle,accent.brighter(.65f),2);}
  auto face=bounds.reduced(11);
  draw(g,cap,face);
  Graphics::ScopedSaveState keep(g);
  g.addTransform(AffineTransform::rotation(angle,centre.x,centre.y));draw(g,pointer,face);
 }
};
class Toggle final:public Button{
public:
 Toggle():Button("toggle"){setClickingTogglesState(true);}
 Image off,on;
 void paintButton(Graphics& g,bool hovered,bool pressed)override{
  draw(g,getToggleState()?on:off,getLocalBounds().toFloat());
  if(hovered||pressed||hasKeyboardFocus(false)){
   g.setColour(Colours::white.withAlpha(pressed?.22f:.12f));g.fillRoundedRectangle(getLocalBounds().toFloat(),9);
  }
 }
};
class Surface final:public Component,private Timer{
 Aurora& processor;
 Image housing=load("housing_png"),brand=load("wordmark_png"),edition=load("edition_png"),
       scope=load("scope_png"),collar=load("prismcollar_png");
 std::array<Dial,8> dials;
 std::array<std::unique_ptr<Aurora::AP::SliderAttachment>,8> links;
 ComboBox shape,preset;
 Toggle freeze,bypass;
 std::unique_ptr<Aurora::AP::ButtonAttachment> freezeLink,bypassLink;
 std::unique_ptr<Aurora::AP::ComboBoxAttachment> shapeLink;
 static constexpr int scopeX=448,scopeY=108,scopeW=1048,scopeH=339;
 static constexpr int ids[]={0,1,2,3,4,5,6,8};
 static constexpr int xs[]={237,545,767,984,1193,1413,425,1340},ys[]={380,584,584,584,584,584,826,826};
 static constexpr const char* names[]={"GLOW","DRIFT RATE","DRIFT DEPTH","COLOR","DIFFUSION","WIDTH","LAYER COUNT","MIX"};
 std::array<std::array<float,160>,6> trail{};
 int offset=0;
 void timerCallback()override{
  for(size_t j=0;j<6;++j)trail[j][size_t(offset)]=processor.pan[j].load(std::memory_order_relaxed);
  offset=(offset+1)%160;
  preset.setSelectedId(processor.getCurrentProgram()+1,dontSendNotification);
  // Only the scope animates; repainting the whole scaled housing 30 times a
  // second wasted a lot of CPU in hosts.
  repaint(scopeX,scopeY,scopeW,scopeH);
 }
public:
 explicit Surface(Aurora& p):processor(p){
  setSize(1536,960);
  constexpr uint32 colors[]={0xffbb79ff,0xffbb79ff,0xff32d9df,0xfff185d6,0xffffbf64,0xff798fff,0xffb779fb,0xffe691ff};
  for(int i=0;i<8;i++){
   auto& dial=dials[i];int w=i==0?322:i>=6?125:148;
   dial.accent=Colour(colors[i]);dial.setName(names[i]);
   dial.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
   dial.setTextBoxStyle(Slider::NoTextBox,false,0,0);
   addAndMakeVisible(dial);dial.setBounds(xs[i]-w/2,ys[i]-w/2,w,w);
   links[i]=std::make_unique<Aurora::AP::SliderAttachment>(p.state,Aurora::ids[ids[i]],dial);
   dial.setDoubleClickReturnValue(true,factory[0].values[ids[i]]);
   dial.onValueChange=[this]{repaint();};
  }
  auto setup=[this](Toggle& button,const char* name,const char* a,const char* b,Rectangle<int> r){
   button.setName(name);button.off=load(a);button.on=load(b);addAndMakeVisible(button);button.setBounds(r);
  };
  setup(freeze,"Freeze","freezeoff_png","freezeon_png",{965,804,166,54});
  setup(bypass,"Bypass","bypassoff_png","bypasson_png",{1304,22,182,46});
  freezeLink=std::make_unique<Aurora::AP::ButtonAttachment>(p.state,"freeze",freeze);
  bypassLink=std::make_unique<Aurora::AP::ButtonAttachment>(p.state,"bypass",bypass);
  for(auto* box:{&shape,&preset}){
   box->setColour(ComboBox::backgroundColourId,Colour(0xff22252c));
   box->setColour(ComboBox::textColourId,Colours::white);addAndMakeVisible(*box);
  }
  shape.setBounds(613,805,250,52);shape.setName("Motion Shape");
  for(auto s:{"Organic","Sine","Rounded Pulse"})shape.addItem(s,shape.getNumItems()+1);
  // Attachment keeps the menu in sync with host automation and records gestures.
  shapeLink=std::make_unique<Aurora::AP::ComboBoxAttachment>(p.state,"shape",shape);
  preset.setBounds(804,22,452,46);preset.setName("Preset");
  for(const auto& item:factory)preset.addItem(item.name,preset.getNumItems()+1);
  preset.setSelectedId(p.getCurrentProgram()+1,dontSendNotification);
  preset.onChange=[this]{processor.selectProgram(preset.getSelectedId()-1);};
  startTimerHz(30);
 }
 void paint(Graphics& g)override{
  draw(g,housing,{0,0,1536,960});draw(g,brand,{43,13,545,57});
  draw(g,edition,{625,15,147,52});draw(g,scope,{float(scopeX),float(scopeY),float(scopeW),float(scopeH)});
  draw(g,collar,{13,139,446,490});
  title(g,"L",{517,122,40,25},17,Colours::white);
  title(g,"R",{1421,122,40,25},17,Colours::white);
  g.setColour(Colours::white.withAlpha(.2f));g.drawVerticalLine(990,123,435);
  constexpr uint32 colors[]={0xff52deff,0xffd877ff,0xffffc775,0xff6ce9b8,0xff6e93ff,0xffbd76ff};
  const int active=jlimit(1,6,roundToInt(processor.raw[6]->load()));
  for(int j=0;j<active;++j){
   const float y=166.f+j*46;
   title(g,String(j+1),{471,y-10,38,24},18,Colours::white);
   auto color=Colour(colors[j]);
   float light=jlimit(0.f,1.f,processor.energy[size_t(j)].load(std::memory_order_relaxed)*15);
   // Reduce motion on silence: displacement scales with the layer's energy.
   const float travel=17.f*(.3f+.7f*light);
   for(int strand=0;strand<12;++strand){
    Path path;
    for(int i=0;i<160;++i){
     auto history=trail[size_t(j)][size_t((i+offset)%160)];
     float x=517.f+958.f*i/159;
     float height=y+history*travel+light*5*std::sin(i*.18f+strand*.46f);
     if(i==0)path.startNewSubPath(x,height);else path.lineTo(x,height);
    }
    g.setColour(color.withAlpha(.085f+light*.37f));g.strokePath(path,PathStrokeType(strand==6?1.8f:.9f));
   }
  }
  for(int i=1;i<8;++i){
   const float x=float(xs[i]),y=float(ys[i]);
   title(g,names[i],{x-104,y-111,208,27},22);
   g.setColour(Colour(0xff6d7078));g.drawRoundedRectangle({x-68,y+(i>=6?57.f:73.f),136,36},7,1);
  }
  title(g,"MOTION SHAPE",{613,750,250,31},22);title(g,"FREEZE",{965,750,166,31},22);
 }
 void paintOverChildren(Graphics& g)override{
  title(g,"GLOW",{158,317,158,46},27);
  for(int i=0;i<8;++i){
   float x=float(xs[i]),y=float(ys[i]),value=processor.raw[ids[i]]->load();
   auto readout=String(value,i==1?2:0)+(i==1?" Hz":i==6?"":"%");
   title(g,readout,{x-76,i==0?362.f:y+(i>=6?57.f:73.f),152,i==0?68.f:36.f},i==0?53.f:25.f);
  }
 }
};
class Editor final:public AudioProcessorEditor{
 Surface surface;
public:
 explicit Editor(Aurora& p):AudioProcessorEditor(p),surface(p){
  addAndMakeVisible(surface);setResizable(true,true);setResizeLimits(640,400,1920,1200);
  getConstrainer()->setFixedAspectRatio(1.6);setSize(960,600);
 }
 void resized()override{surface.setTransform(AffineTransform::scale(getWidth()/1536.f,getHeight()/960.f));}
};
}
juce::AudioProcessorEditor* Aurora::createEditor(){return new Editor(*this);}
