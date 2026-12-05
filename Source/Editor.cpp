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
void title(Graphics& g,String text,Box box,float size,Colour ink=Colour(0xff171822),bool bold=true){
 g.setColour(ink);g.setFont(FontOptions(size,bold?Font::bold:Font::plain));g.drawFittedText(text,box.toNearestInt(),Justification::centred,1);
}
// Dark glass pill matching the approved preset / motion menus.
void pill(Graphics& g,Box r,bool highlighted){
 ColourGradient fill(Colour(0xff3d4149),r.getX(),r.getY(),Colour(0xff121419),r.getRight(),r.getBottom(),false);
 g.setGradientFill(fill);g.fillRoundedRectangle(r,r.getHeight()*.22f);
 g.setColour(Colours::white.withAlpha(highlighted?.12f:.05f));g.fillRoundedRectangle(r.withHeight(r.getHeight()*.5f).reduced(2,1),r.getHeight()*.2f);
 g.setColour(Colour(0xff8b8e97));g.drawRoundedRectangle(r.reduced(.5f),r.getHeight()*.22f,1.2f);
}

class PrismLook final:public LookAndFeel_V4{
public:
 PrismLook(){
  setColour(PopupMenu::backgroundColourId,Colour(0xff1a1c22));
  setColour(PopupMenu::textColourId,Colours::white);
  setColour(PopupMenu::headerTextColourId,Colour(0xffb985ff));
  setColour(PopupMenu::highlightedBackgroundColourId,Colour(0xff6b4aa8));
  setColour(PopupMenu::highlightedTextColourId,Colours::white);
  setColour(ComboBox::textColourId,Colours::white);
 }
 void drawComboBox(Graphics& g,int w,int h,bool,int,int,int,int,ComboBox& box)override{
  pill(g,{0,0,float(w),float(h)},box.isMouseOver(true));
  const float x=w-26.f,y=h*.5f;
  Path arrow;arrow.addTriangle(x-6,y-3,x+6,y-3,x,y+4);
  g.setColour(Colours::white.withAlpha(.9f));g.fillPath(arrow);
 }
 Font getComboBoxFont(ComboBox& box)override{return FontOptions(box.getHeight()*.48f);}
 void positionComboBoxText(ComboBox& box,Label& label)override{
  const int inset=box.getProperties().getWithDefault("inset",14);
  label.setBounds(inset,1,box.getWidth()-inset-36,box.getHeight()-2);
  label.setFont(getComboBoxFont(box));label.setJustificationType(Justification::centred);
 }
 Font getPopupMenuFont()override{return FontOptions(17.f);}
};

class Dial final:public Slider{
 Image cap=load("brushedcap_png"),pointer=load("pointer_png");
public:
 Colour accent;
 void paint(Graphics& g)override{
  auto bounds=getLocalBounds().toFloat().reduced(getWidth()*.054f);auto centre=bounds.getCentre();
  auto rad=bounds.getWidth()*.48f;
  auto p=float(valueToProportionOfLength(getValue()));
  float start=-2.44346f,end=2.44346f,angle=start+p*(end-start);
  const float scale=getWidth()/148.f;
  auto arc=[&](float stop,Colour ink,float stroke){
   Path path;path.addCentredArc(centre.x,centre.y,rad,rad,0,start,stop,true);
   g.setColour(ink);g.strokePath(path,PathStrokeType(stroke*scale,PathStrokeType::curved,PathStrokeType::rounded));
  };
  arc(end,Colour(0xff34343b),8);
  if(p>0){arc(angle,accent.withAlpha(.22f),15);arc(angle,accent,7);arc(angle,accent.brighter(.65f),2);}
  auto face=bounds.reduced(11*scale);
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
class Chevron final:public Button{
 bool forward;
public:
 explicit Chevron(bool next):Button(next?"Next preset":"Previous preset"),forward(next){setTooltip(getName());}
 void paintButton(Graphics& g,bool hovered,bool pressed)override{
  auto c=getLocalBounds().toFloat().getCentre();const float s=7;
  Path p;
  if(forward){p.startNewSubPath(c.x-s*.5f,c.y-s);p.lineTo(c.x+s*.5f,c.y);p.lineTo(c.x-s*.5f,c.y+s);}
  else{p.startNewSubPath(c.x+s*.5f,c.y-s);p.lineTo(c.x-s*.5f,c.y);p.lineTo(c.x+s*.5f,c.y+s);}
  g.setColour(Colours::white.withAlpha(pressed?1.f:hovered?.95f:.75f));
  g.strokePath(p,PathStrokeType(2.4f,PathStrokeType::curved,PathStrokeType::rounded));
 }
};

class Surface final:public Component,private Timer{
 static constexpr int dialCount=12;
 Aurora& processor;
 PrismLook look;
 Image housing=load("housing_png"),brand=load("wordmark_png"),edition=load("edition_png"),
       scope=load("scope_png"),collar=load("prismcollar_png");
 std::array<Dial,dialCount> dials;
 std::array<std::unique_ptr<Aurora::AP::SliderAttachment>,dialCount> links;
 ComboBox shape,preset;
 Chevron previous{false},next{true};
 Toggle freeze,bypass;
 std::unique_ptr<Aurora::AP::ButtonAttachment> freezeLink,bypassLink;
 std::unique_ptr<Aurora::AP::ComboBoxAttachment> shapeLink;
 static constexpr int scopeX=448,scopeY=108,scopeW=1048,scopeH=339;
 static constexpr int ids[dialCount]={Aurora::glow,Aurora::rate,Aurora::depth,Aurora::color,Aurora::diffusion,Aurora::width,
                                      Aurora::layers,Aurora::mix,Aurora::space,Aurora::duck,Aurora::lowCut,Aurora::highCut};
 static constexpr int xs[dialCount]={237,545,767,984,1193,1413,425,1340,88,218,88,218},
                      ys[dialCount]={380,584,584,584,584,584,826,826,714,714,866,866},
                      sizes[dialCount]={322,148,148,148,148,148,125,125,84,84,84,84};
 static constexpr const char* names[dialCount]={"GLOW","DRIFT RATE","DRIFT DEPTH","COLOR","DIFFUSION","WIDTH","LAYER COUNT","MIX",
                                                "SPACE","DUCK","LOW CUT","HIGH CUT"};
 std::array<std::array<float,160>,6> trail{};
 int offset=0,shownProgram=-1;
 static bool small(int i){return i>=8;}
 String readout(int i)const{
  const float v=processor.value(ids[i]);
  switch(ids[i]){
   case Aurora::rate:return String(v,2)+" Hz";
   case Aurora::layers:return String(roundToInt(v));
   case Aurora::lowCut:case Aurora::highCut:return v>=1000?String(v/1000,1)+" kHz":String(roundToInt(v))+" Hz";
   default:return String(roundToInt(v))+"%";
  }
 }
 void showProgram(){
  const int current=processor.getCurrentProgram();
  if(current==shownProgram)return;
  shownProgram=current;
  preset.setSelectedId(current+1,dontSendNotification);
  preset.setTooltip(processor.getProgramName(current));
  repaint(804,0,452,22);
 }
 void step(int delta){
  const int n=numFactoryPresets;
  processor.selectProgram((processor.getCurrentProgram()+delta+n)%n);
  showProgram();
 }
 void timerCallback()override{
  for(size_t j=0;j<6;++j)trail[j][size_t(offset)]=processor.pan[j].load(std::memory_order_relaxed);
  offset=(offset+1)%160;
  showProgram();
  // Only the scope animates; everything else repaints on change.
  repaint(scopeX,scopeY,scopeW,scopeH);
 }
public:
 explicit Surface(Aurora& p):processor(p){
  setLookAndFeel(&look);
  setSize(1536,960);
  constexpr uint32 colors[dialCount]={0xffbb79ff,0xffbb79ff,0xff32d9df,0xfff185d6,0xffffbf64,0xff798fff,0xffb779fb,0xffe691ff,
                                      0xff8fb3ff,0xffff9d7a,0xff6ce9b8,0xffffd36b};
  for(int i=0;i<dialCount;i++){
   auto& dial=dials[size_t(i)];const int w=sizes[i];
   dial.accent=Colour(colors[i]);dial.setName(names[i]);
   dial.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
   dial.setTextBoxStyle(Slider::NoTextBox,false,0,0);
   dial.setPopupDisplayEnabled(false,false,nullptr);
   addAndMakeVisible(dial);dial.setBounds(xs[i]-w/2,ys[i]-w/2,w,w);
   auto* param=p.state.getParameter(Aurora::ids[ids[i]]);
   links[size_t(i)]=std::make_unique<Aurora::AP::SliderAttachment>(p.state,Aurora::ids[ids[i]],dial);
   dial.setDoubleClickReturnValue(true,param->convertFrom0to1(param->getDefaultValue()));
   dial.setTooltip(param->getName(64));
   dial.onValueChange=[this,i]{repaint(xs[i]-110,ys[i]-sizes[i]/2-60,220,sizes[i]+130);};
  }
  auto setup=[this](Toggle& button,const char* name,const char* a,const char* b,Rectangle<int> r){
   button.setName(name);button.off=load(a);button.on=load(b);addAndMakeVisible(button);button.setBounds(r);
  };
  setup(freeze,"Freeze","freezeoff_png","freezeon_png",{965,804,166,54});
  setup(bypass,"Bypass","bypassoff_png","bypasson_png",{1304,22,182,46});
  freezeLink=std::make_unique<Aurora::AP::ButtonAttachment>(p.state,"freeze",freeze);
  bypassLink=std::make_unique<Aurora::AP::ButtonAttachment>(p.state,"bypass",bypass);
  addAndMakeVisible(shape);addAndMakeVisible(preset);
  shape.setBounds(613,805,250,52);shape.setName("Motion Shape");
  for(auto s:{"Organic","Sine","Rounded Pulse"})shape.addItem(s,shape.getNumItems()+1);
  shapeLink=std::make_unique<Aurora::AP::ComboBoxAttachment>(p.state,"shape",shape);
  // Preset browser: one sub-menu per category, plus previous / next arrows.
  preset.setBounds(804,22,452,46);preset.setName("Preset");
  preset.getProperties().set("inset",44);
  {
   auto* root=preset.getRootMenu();
   String category;PopupMenu group;
   for(int i=0;i<=numFactoryPresets;++i){
    if(i==numFactoryPresets||category!=factory[i].category){
     if(category.isNotEmpty())root->addSubMenu(category,group);
     if(i==numFactoryPresets)break;
     category=factory[i].category;group=PopupMenu{};
    }
    group.addItem(i+1,factory[i].name);
   }
  }
  preset.onChange=[this]{
   const int id=preset.getSelectedId();
   if(id>0&&id-1!=processor.getCurrentProgram())processor.selectProgram(id-1);
   shownProgram=-1;showProgram();
  };
  addAndMakeVisible(previous);addAndMakeVisible(next);
  previous.setBounds(808,24,36,42);next.setBounds(1180,24,36,42);
  previous.onClick=[this]{step(-1);};next.onClick=[this]{step(1);};
  showProgram();
  startTimerHz(30);
 }
 ~Surface()override{setLookAndFeel(nullptr);}
 void paint(Graphics& g)override{
  draw(g,housing,{0,0,1536,960});draw(g,brand,{43,13,545,57});
  draw(g,edition,{625,15,147,52});draw(g,scope,{float(scopeX),float(scopeY),float(scopeW),float(scopeH)});
  draw(g,collar,{13,139,446,490});
  // Category of the current preset, above the browser.
  title(g,String(factory[jlimit(0,numFactoryPresets-1,processor.getCurrentProgram())].category).toUpperCase(),
        {804,2,452,20},13,Colour(0xff4a4d57));
  title(g,"L",{517,122,40,25},17,Colours::white);
  title(g,"R",{1421,122,40,25},17,Colours::white);
  g.setColour(Colours::white.withAlpha(.2f));g.drawVerticalLine(990,123,435);
  constexpr uint32 colors[]={0xff52deff,0xffd877ff,0xffffc775,0xff6ce9b8,0xff6e93ff,0xffbd76ff};
  const int active=jlimit(1,6,roundToInt(processor.value(Aurora::layers)));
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
  // Space & tone section under the Glow collar.
  g.setColour(Colour(0xff797c85).withAlpha(.6f));g.drawHorizontalLine(652,30,276);
  for(int i=8;i<dialCount;++i){
   const float x=float(xs[i]),y=float(ys[i]);
   title(g,names[i],{x-64,y-66,128,22},16);
   g.setColour(Colour(0xff6d7078));g.drawRoundedRectangle({x-48,y+44,96,27},6,1);
  }
  title(g,"MOTION SHAPE",{613,750,250,31},22);title(g,"FREEZE",{965,750,166,31},22);
 }
 void paintOverChildren(Graphics& g)override{
  title(g,"GLOW",{158,317,158,46},27);
  for(int i=0;i<dialCount;++i){
   const float x=float(xs[i]),y=float(ys[i]);
   if(i==0)title(g,readout(i),{x-76,362,152,68},53);
   else if(small(i))title(g,readout(i),{x-48,y+44,96,27},17);
   else title(g,readout(i),{x-76,y+(i>=6?57.f:73.f),152,36},25);
  }
 }
};
class Editor final:public AudioProcessorEditor{
 Surface surface;
 TooltipWindow tips{this,600};
public:
 explicit Editor(Aurora& p):AudioProcessorEditor(p),surface(p){
  addAndMakeVisible(surface);setResizable(true,true);setResizeLimits(640,400,1920,1200);
  getConstrainer()->setFixedAspectRatio(1.6);setSize(960,600);
 }
 void resized()override{surface.setTransform(AffineTransform::scale(getWidth()/1536.f,getHeight()/960.f));}
};
}
juce::AudioProcessorEditor* Aurora::createEditor(){return new Editor(*this);}
