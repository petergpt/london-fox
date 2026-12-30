#pragma once
#include "loft.hpp"
namespace guard35 {
inline float gate(const Strand& h){
 V p=h.root;
 if(h.skin.j[0]<71||p.z<=5.6f||p.z>=27.8f||p.y<=23.85f||p.y>=39.f)return 0.f;
 for(int k=0;k<4;k++)if(h.skin.j[k]>=8&&h.skin.j[k]<71&&h.skin.w[k]>0.f)return 0.f;
 return smooth(5.6f,8.3f,p.z)*smooth(27.8f,25.8f,p.z)*smooth(23.85f,25.92f,p.y)*smooth(39.f,36.1f,p.y);
}
// Rostral edge of the russet mantle and unequal cream tufts beneath it.
// Coordinates are centimetres in the rest coat.
inline V border(const Strand& h,V mid){
 V p=h.root;
 const float x=fabsf(p.x),y=p.y,z=p.z;
 const float side=smooth(1.72f,4.23f,x);
 const float left=smooth(-1.f,1.f,p.x);
 const float ragged=.16f*noise(mid*2.06f)+.12f*noise(p*7.63f);
 const float shoulder=bell((y-32.f)/3.18f)*bell((z-9.24f)/3.38f);
 const float band=bell((y-29.24f-.31f*(z-23.f)+ragged)/2.24f)*smooth(15.7f,20.f,z);
 const float notch=bell((y-28.91f-.08f*(z-25.f)+ragged)/1.27f)*smooth(21.5f,24.3f,z);
 const float ridge=bell((y-30.99f-.105f*(z-23.f)+ragged)/1.31f)*bell((z-23.f)/3.41f);
 const float corner=bell((y-28.14f+ragged)/1.66f)*bell((z-20.14f)/1.87f);
 const float ash=bell((y-26.77f+ragged)/1.79f)*bell((z-22.6f)/2.38f);
 const float saddle=bell((y-26.f)/1.72f)*bell((z-16.25f)/2.68f);
 const float upper=bell((y-33.f)/2.31f)*bell((z-19.35f)/2.61f);
 V d=V(7.32f,-.40f,-6.0f)*band;
 d+=V(3.6f,2.4f,1.8f)*upper;
 d+=V(1.54f,4.94f,6.84f)*shoulder*left;
 d+=V(-12.18f,-13.1f,-13.53f)*notch*left;
 d+=V(15.72f,11.13f,7.02f)*ridge*left;
 d+=V(6.24f,2.55f,-1.12f)*corner*left;
 d+=V(5.89f,4.25f,3.91f)*saddle*left;
 d+=mix(V(18.41f,15.54f,12.24f),V(7.73f,6.96f,6.48f),left)*ash;
 return d*side;
}
// Use the existing 6.12 mm trilinear field with its depth origin moved
// up to the collar. Its three moment channels hold squared R, G and B.
// This keeps a pale guard among darker fibres from greying the whole lock.
inline void finish(){
 loft::Ground collar;
 for(const auto& h:fur)if(gate(h)>0.f){
  V c=h.c*h.c;
  const loft::Moment m{c.x,c.y,c.z,1.f};
  collar.gather(loft::place(h)-V(0,0,9.5f),[&](loft::Moment& t,float a){t.add(m,a);});
 }
 for(auto& h:fur){
  float w=gate(h);
  if(w<=0.f)continue;
  V p=loft::place(h);
  loft::Moment m;
  collar.gather(p-V(0,0,9.5f),[&](loft::Moment& t,float a){m.add(t,a);});
  if(m.weight<=.01f)continue;
  V v=V(m.lum,m.lift,m.red)/m.weight;
  V local=V(sqrtf(v.x),sqrtf(v.y),sqrtf(v.z));
  // Vary the streak across the lock while preserving individual tips.
  V axis=norm(proj(h.delta,h.n)),across=cross(h.n,axis);
  Guide lock=cell(p,.33f,axis);
  float f=2.85f;
  float crest=noise(f*p)-.5f*(noise(f*p+across)+noise(f*p-across));
  float mark=clamp(.88f*lock.pm(351)+.68f*crest,-1.12f,1.12f);
  float charcoal=smooth(113.f,51.f,h.c.y)*smooth(139.f,193.f,local.y);
  float grade=1.f-smooth(14.5f,24.6f,p.z)*.43f;
  float scale=1.f-.36f*charcoal;
  V coherent=(local-h.c)*.358f+V(grade*(17.f*mark+1.06f));
  V target=coherent*scale+border(h,p);
  h.c=capped(h.c+target*w);
 }
}
}
