#pragma once
// Factory presets: 50 programs in 10 categories.
// Values: glow %, drift rate Hz, drift depth %, color %, diffusion %, width %,
//         layers, motion shape (0 Organic, 1 Sine, 2 Rounded Pulse), mix %,
//         space %, duck %, low cut Hz, high cut Hz.
#include <array>

struct Preset{
 const char* category;
 const char* name;
 std::array<float,13> values;
};

namespace PresetValue{
enum:int{glow,rate,depth,color,diffusion,width,layers,shape,mix,space,duck,lowCut,highCut};
}

inline constexpr Preset factory[]={
 // Signature
 {"Signature","PRISM - Six-Layer Drift",{65,.32f,68,58,48,82,6,0,55,15,0,60,16000}},
 {"Signature","Soft Light",            {38,.17f,29,44,65,57,4,0,36,20,0,80,12000}},
 {"Signature","Wide Spectrum",         {78,.48f,78,64,52,96,6,0,67,25,0,60,18000}},
 {"Signature","Aurora Borealis",       {70,.12f,85,70,70,100,6,0,60,55,10,120,15000}},
 {"Signature","Glass Prism",           {60,.26f,55,90,35,88,6,1,50,30,0,150,19000}},
 // Chorus & Ensemble
 {"Chorus & Ensemble","Classic Ensemble",{45,.65f,45,40,20,75,3,1,50,5,0,80,12000}},
 {"Chorus & Ensemble","Tri-Chorus",      {50,.90f,40,45,15,85,3,1,45,3,0,100,14000}},
 {"Chorus & Ensemble","Juno Air",        {40,.50f,50,50,10,90,2,1,50,0,0,60,13000}},
 {"Chorus & Ensemble","Silk Chorus",     {35,.35f,60,35,30,70,4,0,40,8,0,80,10000}},
 {"Chorus & Ensemble","String Machine",  {55,.75f,70,55,40,95,6,1,60,15,0,120,11000}},
 // Stereo & Width
 {"Stereo & Width","Stereo Maker",   {30,.20f,20,50,25,100,4,0,35,5,0,200,16000}},
 {"Stereo & Width","Haas Spread",    {25,.08f,10,55,5,100,2,1,40,0,0,250,18000}},
 {"Stereo & Width","Mid-Side Bloom", {50,.28f,45,60,45,95,6,0,45,20,0,150,17000}},
 {"Stereo & Width","Super Wide Pad", {60,.22f,65,55,60,100,6,0,65,40,0,100,15000}},
 {"Stereo & Width","Subtle Widener", {20,.15f,15,50,20,70,3,0,22,5,0,300,18000}},
 // Ambient & Pads
 {"Ambient & Pads","Cloud Bank",   {62,.10f,72,48,80,92,6,0,70,70,0,120,11000}},
 {"Ambient & Pads","Slow Nebula",  {58,.05f,90,52,75,100,6,0,75,80,0,90,9500}},
 {"Ambient & Pads","Ether Drift",  {66,.18f,80,62,70,96,6,0,68,60,0,140,13000}},
 {"Ambient & Pads","Deep Field",   {55,.07f,60,30,85,85,6,0,72,85,0,60,7000}},
 {"Ambient & Pads","Morning Haze", {48,.14f,50,42,65,80,5,0,55,50,0,100,10000}},
 // Shimmer & Glow
 {"Shimmer & Glow","Radiant",      {88,.30f,62,82,50,90,6,0,55,35,0,200,19500}},
 {"Shimmer & Glow","Crystal Halo", {80,.40f,50,95,40,92,6,1,50,45,0,300,20000}},
 {"Shimmer & Glow","Sunlit Glass", {72,.24f,58,88,55,86,5,0,48,30,0,250,19000}},
 {"Shimmer & Glow","Neon Bloom",   {95,.55f,70,75,45,100,6,2,60,25,0,150,18000}},
 {"Shimmer & Glow","Golden Hour",  {76,.16f,66,68,62,88,6,0,58,50,0,120,14000}},
 // Vocals
 {"Vocals","Vocal Doubler", {30,.45f,30,50,10,80,2,0,30,0,0,150,15000}},
 {"Vocals","Airy Vocal",    {55,.25f,40,78,35,75,4,0,28,25,40,250,19000}},
 {"Vocals","Backing Choir", {50,.38f,55,55,45,95,6,0,50,30,20,180,14000}},
 {"Vocals","Dream Pop Vox", {65,.20f,70,60,65,90,6,0,50,55,30,150,13000}},
 {"Vocals","Ad-lib Spread", {40,.60f,35,58,20,100,4,1,40,10,25,200,16000}},
 // Guitars & Keys
 {"Guitars & Keys","Clean Guitar Shimmer",{60,.30f,50,72,45,85,5,0,45,30,15,120,16000}},
 {"Guitars & Keys","Rhodes Drift",        {45,.42f,55,40,30,80,4,1,45,15,0,80,9000}},
 {"Guitars & Keys","Synth Lead Wide",     {50,.70f,35,55,20,95,3,0,35,10,35,150,16000}},
 {"Guitars & Keys","Ambient Guitar",      {64,.15f,68,60,72,92,6,0,60,65,20,120,12000}},
 {"Guitars & Keys","Piano Halo",          {52,.20f,32,58,55,78,5,0,35,40,15,100,14000}},
 // Drums & Rhythmic
 {"Drums & Rhythmic","Hat Spray",        {45,1.2f,40,85,25,100,4,1,35,10,0,600,20000}},
 {"Drums & Rhythmic","Snare Bloom",      {60,.50f,35,60,70,85,6,0,30,35,40,200,14000}},
 {"Drums & Rhythmic","Pulse Motion",     {50,1.0f,60,55,30,95,6,2,45,15,0,150,16000}},
 {"Drums & Rhythmic","Drum Room Glow",   {55,.35f,30,50,60,80,6,0,25,30,30,120,12000}},
 {"Drums & Rhythmic","Percussion Swirl", {52,1.6f,55,65,35,100,5,2,40,10,10,250,17000}},
 // Textures & Drones
 {"Textures & Drones","Infinite Wash",  {60,.08f,75,50,90,100,6,0,80,100,0,100,10000}},
 {"Textures & Drones","Drone Builder",  {58,.04f,85,40,95,95,6,0,85,95,0,60,8000}},
 {"Textures & Drones","Tape Wobble",    {42,1.4f,85,35,20,60,2,0,55,10,0,120,8000}},
 {"Textures & Drones","Seasick",        {50,2.0f,100,50,30,100,6,2,60,15,0,100,12000}},
 {"Textures & Drones","Spectral Smear", {70,.12f,95,100,85,100,6,0,75,75,0,250,18000}},
 // Subtle & Mix
 {"Subtle & Mix","Gentle Motion",  {30,.20f,30,50,30,65,4,0,20,10,0,100,15000}},
 {"Subtle & Mix","Bus Width",      {25,.12f,20,50,25,75,6,0,18,8,0,250,18000}},
 {"Subtle & Mix","Mastering Air",  {35,.10f,10,70,20,60,3,0,12,5,0,400,20000}},
 {"Subtle & Mix","Barely There",   {20,.25f,20,45,20,55,3,0,12,5,0,120,14000}},
 {"Subtle & Mix","Depth Enhancer", {40,.18f,35,45,55,70,6,0,25,35,20,150,12000}},
};
inline constexpr int numFactoryPresets=int(sizeof(factory)/sizeof(factory[0]));
static_assert(numFactoryPresets==50,"AURORA ships 50 factory presets");
