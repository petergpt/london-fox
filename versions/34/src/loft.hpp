#pragma once
#include "imprint.hpp"
namespace loft {
// Correct each lock in neutral space before skinning. Keep the projection
// out of the model, including the unobserved side. Joint numbers from
// 71 onward are the flexible tissue of the torso and upper limbs.
inline V place(const Strand& h){
 return h.root+proj(.54f*h.delta+.36f*h.bow,h.n);
}
inline float gate(V p){
 float stop=smooth(13.f,17.f,p.z),side=smooth(2.72f,4.96f,fabsf(p.x)),chest=smooth(23.f,28.f,p.y);
 float front=(1.f-stop)*(1.f-smooth(11.f,13.f,p.z)*(1.f-side)*(1.f-chest));
 return smooth(13.f,18.3f,p.y)*smooth(39.f,36.f,p.y)*smooth(-23.f,-19.f,p.z)*front;
}
// Trilinearly accumulate a local pigment and height average before any
// strand changes. The 6.12 mm grid follows broad markings. Shorter
// variations separate the cinnamon undercoat and the silvery guard tips.
struct Moment{float lum=0,lift=0,red=0,weight=0;
 void add(Moment x,float f){
  lum+=x.lum*f;lift+=x.lift*f;red+=x.red*f;weight+=x.weight*f;
 }
};
struct Ground{
 static constexpr int X=47,Y=54,Z=80;
 vector<Moment> cells=vector<Moment>(size_t(X)*Y*Z);
 template<class Op> inline void gather(V p,Op fn){
  p=(p+V(14,-9,27))*(1.f/.612f);
  int a=int(p.x),b=int(p.y),c=int(p.z);
  if(a<0||a>=X-1||b<0||b>=Y-1||c<0||c>=Z-1)return;
  for(int i=0;i<2;i++)for(int j=0;j<2;j++)for(int k=0;k<2;k++){
    float w=(1.f-fabsf(p.x-a-i))*(1.f-fabsf(p.y-b-j))*(1.f-fabsf(p.z-c-k));
    fn(cells[((a+i)*Y+b+j)*Z+c+k],w);
  }
 }
 static inline Moment sample(const Strand& h){
  float y=dot(h.c,{.223f,.695f,.082f});
  float l=dot(.66f*h.delta+.365f*h.bow,h.n);
  return {y,l+.49f*h.ao,h.c.x-h.c.z,1};
 }
 void insert(const Strand& h){
  if(h.skin.j[0]<71)return;
  V p=place(h);
  if(gate(p)<=0.f)return;
  Moment raw=sample(h);
  gather(p,[&](Moment& at,float w){at.add(raw,w);});
 }
 inline Moment variation(const Strand& h,V p){
  Moment m=sample(h),mean;
  gather(p,[&](Moment& at,float w){mean.add(at,w);});
  if(mean.weight>.1f)m.add(mean,-1.f/mean.weight);
  else return {};
  return m;
 }
};
struct Settings{
 float silver=.222f,contrast=.15f,grit=21.f,flare=.22f,shape=.33f,tip=.177f;
};
inline void finish(imprint::Atlas& atlas,Settings s=Settings()){
 Ground g;
 for(auto& h:fur)g.insert(h);
 for(auto& h:fur){
  if(h.skin.j[0]<71)continue;
  const V p=place(h),n=h.n;
  float w=gate(p);
  if(w<=0.f)continue;
  V col=atlas.tone(p,h.c);
  auto d=g.variation(h,p);
  const V reach=proj(h.delta,n);
  float span=len(reach);
  if(span>.05f){
   V along=reach/span,across=cross(n,along);
   V q=h.root+.679f*h.delta+.393f*h.bow;
   const Guide lock=cell(q,.317f,along);
   const Guide hook=cell(q,.208f,along);
   float grain=noise(18.16f*h.root),bend=noise(4.41f*q);
   float wave=(noise(2.92f*q)-.466f*(noise(2.92f*q+across)+noise(2.92f*q-across)));
   float c=.85f*lock.pm(138)+.46f*hook.pm(441)+.69f*wave+.23f*bend+.31f*grain;
   float r=clamp(c,-1.15f,1.15f);
   float fleck=clamp(.23f+.56f*smooth(5.f,-8.f,p.z)+.35f*smooth(23.1f,32.4f,p.y),.13f,1.f);
   float pale=smooth(1.15f,.55f,(col.x-col.z)/(7.f+col.x));
   float op=(.73f+.27f*smooth(.2f,1.7f,span))*(.44f+.56f*fleck)*(.25f+.75f*pale);
   float edge=clamp(d.lum+26.5f*d.lift,-54.f,54.f);
   float lower=smooth(32.8f,26.4f,p.y)*smooth(-7.5f,-14.25f,p.z);
   float top=smooth(26.2f,35.f,p.y);
   float skirt=smooth(3.8f,5.5f,fabsf(p.x));
   float red=smooth(1.3f,9.3f,p.z);
   float amount=.79f+.24f*skirt+.76f*lower;
   float thigh=smooth(-5.2f,-11.6f,p.z);
   float crest=top*thigh;
   float L=(s.contrast*(edge-9.f-8.f*top)+s.grit*r)*amount+12.54f*lower-2.57f*top+.12f*skirt;
   float K=clamp(s.silver*(edge-(22.f+4.4f*top+3.f*fleck-5.5f*red))*(1.49f-.61f*fleck+.29f*red-.23f*crest)+2.4f*red-.60f*thigh+.052f*d.red+s.tip*s.grit*r,-27.f,32.f);
   float colour=10.84f*noise(p*11.73f)+7.67f*hook.pm(261)+10.24f*lock.pm(966)+4.46f*lower;
   // Achromatic guard tips among darker, cinnamon underfur.
   V tone=V(L)+V(-.66f,.093f,1.f)*K+V(.7f,-.307f,.611f)*colour;
   col=capped(col+op*tone+V(3.35f,-.54f,-1.56f)*lower);
   // Gather tapered groups of varying span around a shared axis.
   const float t=w*op*s.shape*(.91f+.51f*lower);
   const float side=.65f*dot(lock.offset,across)+.44f*dot(hook.offset,across);
   float turn=t*(1.67f*side+.135f*min(1.56f,span)*(.85f*lock.pm(281)+.36f*grain+.37f*bend));
   float rise=t*.117f*(.49f*r+.63f*hook.pm(123)+.17f*grain);
   float low=min(dot(n,h.delta),dot(n,h.delta+2.f*h.bow));
   rise=max(-max(0.f,low-.045f),rise);
   h.delta+=across*turn+n*rise+t*reach*(.11f*r+.05f*grain);
   h.bow+=across*(t*.044f*grain-.23f*turn);
   h.width*=1.f+t*(s.flare*r+.046f*hook.pm(322));
  }
  h.c=mix(h.c,col,w);
 }
}
void apply(const char* path){
 if(fur.empty()||!path||!*path||string(path)=="off")return;
 ifstream source(path,ios::binary);
 if(!source)throw runtime_error("Missing guard coat pigment atlas");
 imprint::Atlas atlas(source);
 finish(atlas);
}
}

