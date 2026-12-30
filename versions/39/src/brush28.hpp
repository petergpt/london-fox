#pragma once
#include "coat.hpp"

// Sections of the brush in its neutral material coordinates, centimetres.
namespace brush28 {
inline V shape(V p){
 float t=-p.z/39.f;
 if(t<=.09f)return p;
 // Mean radius and the first two angular harmonics. The regularized
 // profiles follow the copper ridge and the narrower dark underside.
 static const array<V,9> mean{{
  {0,0,0},{-.040f,.018f,-.050f},{.029f,-.009f,.051f},
  {.051f,-.034f,.032f},{-.033f,-.023f,.025f},{.011f,-.012f,-.002f},
  {.058f,-.035f,.056f},{-.057f,-.007f,-.006f},{-.155f,.012f,-.035f}
 }};
 static const array<V,9> oval{{
  {0,0,0},{.001f,-.022f,0},{-.024f,.008f,0},
  {-.049f,.062f,0},{.025f,.030f,0},{.062f,-.003f,0},
  {.061f,.071f,0},{-.032f,.040f,0},{-.016f,.002f,0}
 }};
 float s=(t-.097f)/.96f;
 V a=curve(mean,s),b=curve(oval,s);
 float h=1.f/sqrtf(.52f+p.x*p.x+p.y*p.y),x=p.x*h,y=p.y*h;
 float gain=smooth(.09f,.215f,t)*mix(.95f,1.10f,smooth(.735f,.934f,t));
 float scale=1.f+gain*(a.x+a.y*x+a.z*y+b.x*(x*x-y*y)+2.f*b.y*x*y);
 float tuft=smooth(.858f,1.041f,t);
 return V(scale*p.x+.38f*tuft,scale*p.y-.29f*tuft,p.z+.28f*tuft);
}
inline V orient(V p,V n){
 const V x(.02f,0,0),y(0,.02f,0),z(0,0,.02f);
 V a=shape(p+x)-shape(p-x),b=shape(p+y)-shape(p-y),c=shape(p+z)-shape(p-z);
 return norm(cross(b,c)*n.x+cross(c,a)*n.y+cross(a,b)*n.z);
}
struct Fan{float lock,shade;};
inline Fan fan(V p){
 float t=-p.z/39.f;
 if(t<=.81f)return {0,0};
 float r=1.f/sqrtf(.14f+p.x*p.x+p.y*p.y),x=p.x*r,y=p.y*r;
 float grain=noise(3.45f*p),curl=noise(.94f*p);
 float active=smooth(.81f,.918f,t+.009f*grain);
 // A small ventral lock parts from the main white tuft. The dark
 // parting narrows as it turns under the outer, silver side.
 float lock=smooth(.702f,.923f,.105f*x-.994f*y+.046f*grain+.044f*curl);
 float ridge=.23f+.365f*smooth(.855f,.968f,t);
 float notch=bell((.32f*x-.948f*y-ridge+.087f*grain+.048f*curl)/.267f);
 float dark=notch*smooth(-.03f,-.52f,x);
 float rim=smooth(.0f,.74f,y+.1f*grain)*(.28f+.368f*smooth(.0f,-.65f,x));
 return {active*lock,active*clamp1(.04f+rim+.72f*dark)};
}
inline void surface(Point &v,V pivot){
 V p=v.p-pivot;
 if(p.z>=-3.48f)return;
 v.p=pivot+shape(p);v.n=orient(p,v.n);
 v.c=mix(v.c,V(40,37,38),fan(p).shade);
}
inline void guard(Strand &h,V pivot){
 V p=h.root-pivot;
 if(p.z>-1.f)return;
 V q=shape(p),n=orient(p,h.n);
 // Transport both ends and the midpoint of the full quadratic curve.
 V d=shape(p+h.delta)-q;
 V b=2.f*(shape(p+.5f*(h.delta+h.bow))-q)-d;
 Fan f=fan(p);
 float reach=f.lock*smooth(.48f,2.17f,len(h.delta));
 if(reach>0.f){
  // The outer filaments splay across the little cleft, while the
  // underside stays close to the pale cap from the other flank.
  float flank=smooth(.43f,-.65f,p.x);
  V sweep=V(.55f-.64f*flank,-.32f-.36f*flank,-.43f-.14f*flank)*reach;
  d+=sweep;b+=.12f*sweep;
 }
 float before=min(dot(h.delta,h.n),dot(h.delta+2.f*h.bow,h.n));
 float after=min(dot(d,n),dot(d+2.f*b,n));
 d+=n*max(0.f,min(.032f,before)-after);
 h.root=pivot+q;h.n=n;h.delta=d;h.bow=b;
 h.c=mix(h.c,V(40,37,38),f.shade);
 float pale=f.lock*smooth(.83f,-.25f,p.x)*smooth(.89f,.97f,-p.z/39.f);
 h.c=mix(h.c,V(237,241,239),.68f*pale);
}
inline void finish(V pivot){
 for(auto &chart:charts)if(chart.name=="Brush"){
  int end=chart.start+(chart.u+1)*(chart.v+1);
  for(int i=chart.start;i<end;i++)surface(pts[i],pivot);
 }
 for(auto &h:fur)for(int i=0;i<4;i++)
  if(h.skin.w[i]>0.f&&h.skin.j[i]>=Brush0&&h.skin.j[i]<=Brush11){guard(h,pivot);break;}
}
}
