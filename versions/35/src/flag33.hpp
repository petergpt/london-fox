#pragma once
#include "coat.hpp"
namespace flag33 {
// Neutral centimetres. The shaft coefficients are smooth changes of
// guard height around six cross sections of the existing 39 cm brush.
// The first channel is a mean, the next two its angular first harmonic.
inline const array<V,6> shape{{
 {-.223f, .396f, -.076f},
 {.002f, .206f, .027f},
 {.02f, -.167f, .021f},
 {-.083f, -.039f, .148f},
 {-.037f, -.114f, .007f},
 {.02f, -.053f, .089f}
}};
inline void groom(Strand& h,V pivot){
 if(h.skin.j[0]<Brush0||h.skin.j[0]>Brush11)return;
 const V p=h.root-pivot,n=h.n;
 V d=h.delta,b=h.bow;
 float t=-p.z/39.f,L=len(d);
 if(t<.11f||L<.29f)return;
 V end=p+.78f*d+.31f*b;
 float s=-end.z/39.f;
 const V q=p+h.delta;
 const float bed=smooth(-2.71f,-3.89f,q.y+.115f*q.x);

 // Preserve the underside that rests on the bed at the seated pose.
 float shaft=smooth(.142f,.298f,s)*smooth(.921f,.807f,s)*smooth(.55f,1.57f,L)*smooth(.11f,.20f,t);
 if(shaft>0.f){
  V v=curve(shape,(s-.193f)/.663f);
  float r=1.f/sqrtf(.85f+sq(end.x)+sq(end.y));
  float a=(1.f-bed)*shaft*(v.x+r*(v.y*end.x+v.z*end.y));
  a=max(a,-max(0.f,min(dot(n,d)-.029f,(dot(n,d+2.f*b)-.029f)/1.52f)));
  d+=n*a;b+=n*(.26f*a);
 }
 float fade=smooth(.767f,.91f,t)*smooth(.45f,1.19f,L);
 if(fade>0.f){
  float taper=smooth(.856f,1.035f,t);
  V radial(p.x-.38f*taper,p.y+.29f*taper,0.f);
  radial=radial/sqrtf(.055f+len2(radial));
  V side(-radial.y,radial.x,0.f);
  auto bud=cell(p,.36f,norm(d));
  float group=bud.pm(17),grain=noise(7.8f*p),tuft=noise(1.15f*p);
  float white=smooth(103.f,199.f,h.c.z);
  float length=smooth(1.12f,2.72f,L);
  float silver=smooth(.35f,-.68f,radial.x);
  float under=smooth(.66f,.94f,-.12f*radial.x-.993f*radial.y+.042f*tuft+.018f*grain);
  float fold=smooth(.862f,.95f,t)*smooth(1.018f,.969f,t);
  float fringe=under*(.58f+.42f*silver)*white*fold;
  // Gather outliers in loose side-by-side bundles along the distal taper.
  float tang=dot(side,d);
  float align=.36f*dot(side,bud.offset)+.115f*group+.047f*grain+.058f*tuft;
  float move=1.16f*fade*(align-.38f*tang);
  d+=move*side;
  b+=side*(.082f*move-.084f*group*fade*1.16f);
  float gather=1.12f*fade*(.43f+.57f*(1.f-white))*(.03f+.084f*length)*(.79f+.21f*under);
  d*=1.f-gather;
  b*=1.f-gather;

  // Two trajectories diverge on the silver side of the tip.
  float f=fade*fringe*.24f;
  d+=f*V(-.67f-.12f*group,-.935f+.128f*grain,-.62f-.12f*tuft);
  b+=f*V(-.16f,.094f,-.015f);
  float notch=fade*silver*smooth(.60f,.13f,abs(radial.y+.54f));
  float down=1.f-length;
  float bloom=fade*.32f*white*silver*(.085f+.070f*down+.024f*group)*(1.f-.77f*under);
  d+=bloom*radial;
  b+=.51f*bloom*radial;
  d.y+=notch*.105f;
  b.y+=notch*.07f;
  float pole=smooth(.957f,1.012f,t);
  float squeeze=(1.f-.81f*pole)*fade*smooth(.75f,.99f,t)*(1.f-.20f*silver);
  d-=radial*(squeeze*(.125f+.106f*smooth(.937f,1.041f,-(p.z+d.z)/39.f)));
  b-=radial*(squeeze*.044f);

  // The copper edge leans over the shorter pale nap underneath.
  float tail=clamp1((s-.77f)/.25f);
  float ledge=1.71f*fade*sq(tail)*(1.f-.91f*pole);
  V pitch=(V(.11f,.281f,-.087f)-.217f*radial)*ledge;
  d+=pitch;b+=.225f*pitch;
  float edge=fade*under*smooth(.966f,.876f,t);
  d.y+=edge*.32f;
  b.y+=edge*.11f;
  float split=fade*(.25f+.75f*silver)*white;
  d.y-=split*.045f;
  // Spread the short end of the plume within the longer guard envelope.
  V tuftAxis(end.x-.395f,end.y+.408f,0.f);
  float thick=1.09f*(.52f+.48f*silver)*fade*(.38f+.62f*white)*smooth(.9f,1.006f,s);
  float radius2=len2(tuftAxis);
  V puff=tuftAxis*(thick*expf(-radius2*.68f));
  d+=puff;
  b+=.37f*puff;
  // A few short underhairs fill the narrowing sleeve under the fine ends.
  float endlock=white*smooth(.903f,.998f,t);
  // Where the rings close, release the side parting along the shaft.
  float turn=smooth(.981f,1.014f,t)*.68f;
  V comb=norm(V(.072f*group,-.16f+.064f*grain,-1.f));
  d=mix(d,comb*len(d),turn);
  b=mix(b,.073f*comb,turn);
  float tuck=endlock*smooth(.91f,-.16f,q.y)*smooth(.77f,-.08f,q.x);
  d.y-=.22f*tuck;
  d.z-=.095f*endlock+.22f*tuck;
  float a=1.12f*fade;
  float target=40.22f+.12f*endlock+.19f*tuck+.21f*tuft+.23f*group+.17f*grain+.17f*fringe;
  float past=-p.z-d.z-target;
  d.z+=a*.83f*min(.27f*L,.5f*(past+sqrtf(past*past+.05f)));
  // Long ventral guides at the white tip carry the load when standing.
  // They retain their rest reach and let the terrain pass act on it.
  const float toe=smooth(41.595f,42.165f,-q.z-q.y);
  float grade=fade*1.13f*(.104f*white*down+.143f*fringe-.178f*length*(1.f-white)+.048f*endlock);
  h.width*=1.f+(1.f-toe)*grade-.16f*toe-.118f*smooth(40.14f,41.5f,-q.z);
  // Keep hair growth outside the skin while bounding the total change.
  V diff=d-h.delta;
  float gain=(1.f-toe)/sqrtf(1.f+len2(diff)*.98f);
  d=h.delta+gain*diff;
  b=h.bow+gain*(b-h.bow);
  // Gather isolated long hairs transversely without lifting their tips.
  float longer=smooth(3.18f,4.76f,L)*smooth(.833f,.929f,t);
  float vein=longer*smooth(.81f,1.62f,abs(q.x-.19f))*smooth(38.4f,40.29f,-q.z);
  float tx=vein*(.19f-q.x)*.52f*smooth(41.12f,40.34f,-q.z);
  d.x+=tx;
  b.x+=.19f*tx;
  h.width*=1.f-.31f*vein;
 }
 float ratio=len(d)/L;
 if(ratio<.793f||ratio>1.144f)d=norm(d)*(clamp(ratio,.793f,1.144f)*L);
 float rise=min(dot(n,d),dot(n,d+2.f*b));
 d+=n*max(0.f,.021f-rise);
 h.delta=d;
 h.bow=b;
}
}
