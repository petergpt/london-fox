#pragma once
#include "coat.hpp"
// Angles in the local tangent plane, derived from repeated observations
// of the same regions of the animal. All coordinates are neutral cm.
namespace comb20 {
void refine(Strand& h) {
 const V p=h.root,n=h.n;
 const float x=fabsf(p.x),y=p.y,z=p.z,s=sgn(p.x);
 if(z<=-18.f||z>=27.85f||y<=17.25f||y>=37.7f)return;
 for(int k=0;k<4;k++)if(h.skin.w[k]>0) {
  auto j=h.skin.j[k];
  if((j>=Skull&&j<=EarTipR)||(j>=Brush0&&j<=NasalBridge))return;
 }
 const float side=smooth(2.35f,4.57f,x)*smooth(-.04f,.36f,s*n.x);
 const float front=smooth(12.4f,17.f,z);
 const float bib=front*smooth(-.27f,.095f,n.z)*smooth(35.f,31.6f,y);
 const float apron=smooth(-5.f,-9.f,z);
 float use=max(side*smooth(21.15f-3.9f*apron,24.66f-3.7f*apron,y),bib);
 use*=smooth(-18.f,-15.f,z)*smooth(27.85f,25.22f,z)*smooth(17.25f,20.3f,y)*smooth(37.7f,34.1f,y);
 if(use<.001f)return;
 // The white centre falls more steeply than the copper at either side.
 float bibCentre=bell((x-3.02f)/2.64f)*smooth(17.24f,19.78f,z)*smooth(30.24f,27.8f,y);
 float low=smooth(31.61f,27.75f,y);
 float wing=smooth(3.86f,11.7f,z)*smooth(21.f,16.9f,z)*side;
 float shoulder=wing*(8.5f+25.6f*low);
 shoulder=max(shoulder,25.42f*smooth(11.5f,16.f,z)*smooth(26.f,21.7f,z)*smooth(26.7f,30.8f,y)*side);
 float turn=29.6f*front*smooth(19.91f,17.45f,z)*smooth(25.f,21.f,y)*smooth(2.7f,4.6f,x);
 shoulder=max(shoulder,turn)-27.3f*bibCentre;
 float ribs=bell((z+2.f)/7.29f)*(6.f*bell((y-28.45f)/1.87f)-17.2f*smooth(29.36f,34.17f,y));
 float crease=-18.2f*bell((z+5.7f)/3.26f)*bell((y-25.28f)/1.86f);
 float knee=14.f*apron*smooth(23.48f,20.7f,y);
 float haunch=-17.6f*bell((z+11.54f)/3.98f)*bell((y-26.34f)/4.3f);
 // The grey ridge breaks at the forward lip of the thigh.
 float hipTurn=-15.8f*s*bell((z+10.4f)/3.61f)*bell((y-22.96f)/2.26f);
 hipTurn-=13.1f*bell((z+9.24f)/2.64f)*bell((y-27.86f)/1.58f);
 hipTurn-=11.8f*s*bell((z+6.82f)/4.06f)*bell((y-34.72f)/2.35f);
 hipTurn+=8.81f*s*bell((z+8.14f)/2.71f)*bell((y-19.93f)/1.32f);
 if(p.x<0.f){
  hipTurn-=35.5f*bell((z+13.96f)/1.29f)*bell((y-32.71f)/1.78f);
  hipTurn+=19.6f*bell((z+15.28f)/1.72f)*bell((y-30.47f)/1.43f);
  hipTurn-=23.8f*bell((z+16.68f)/1.53f)*bell((y-24.48f)/2.66f);
 }
 shoulder+=28.f*bell((x-4.42f)/1.55f)*bell((z-16.10f)/2.18f)*bell((y-20.23f)/2.01f);
 shoulder+=6.5f*bell((y-30.45f)/2.81f)*bell((z-20.82f)/3.36f);
 shoulder-=6.1f*bell((y-30.78f)/2.37f)*bell((z-8.16f)/4.2f);
 float a=(s*smooth(.03f,1.74f,x)*(shoulder+ribs+crease+knee)+haunch+hipTurn)*rad;
 // Break up the smooth sheets of fur at the breast and thigh. A lock
 // turns together near its root, then opens into smaller groups.
 V base=proj(h.delta,n);
 const float span=len(base);
 if(span<.055f)return;
 V dir=base/span;
 float hip=smooth(-4.26f,-11.14f,z),thigh=hip*smooth(32.5f,28.61f,y);
 float breast=front*smooth(6.21f,2.14f,x);
 float strength=.151f+.139f*hip+.124f*thigh+.073f*breast+.021f*wing;
 Guide bud=cell(p,.201f,dir);
 Guide patch=cell(p,.386f,dir);
 float hair=noise(17.29f*p);
 Guide pinch=cell(p+.713f*base+.35f*h.bow,.213f+.074f*hip+.093f*front,dir);
 float toe=dot(cross(n,dir),pinch.offset)/max(.37f,.66f*span);
 float arc=.49f*patch.pm(414)+.99f*bud.pm(214)+.47f*hair;
 float bound=min(.742f,1.59f/max(.25f,span));
 const float phi=clamp((a+strength*arc+1.15f*toe)*use,-bound,bound);
 const float ca=cosf(phi),sa=sinf(phi);
 auto turnInPlane=[&](V v){return v*ca+cross(n,v)*sa+n*((1.f-ca)*dot(n,v));};
 h.delta=turnInPlane(h.delta);
 h.bow=turnInPlane(h.bow);
 // Short pale and dark groups share the exposed layer unevenly.
 // The hinge tilts chord and bend together without changing arc length.
 V lead=norm(proj(h.delta,n));
 V outer=p+lead*(.69f*span);
 Guide tuft=cell(outer,.208f+.086f*hip+.121f*front,lead);
 float rank=clamp(2.78f*tuft.pm(52)+.97f*noise(4.15f*outer),-1.f,1.f);
 float silver=smooth(148.f,211.f,h.c.y);
 float pepper=smooth(142.f+15.f*front,64.f+30.f*front,h.c.y);
 float crest=.094f+.079f*hip+.108f*thigh+.079f*front+.192f*breast;
 float lift=crest*(rank*(silver-pepper)+.38f*max(silver,pepper)+.18f*tuft.pm(11)+.11f*hair);
 float gap=min(.325f,.426f/max(span,.24f));
 float change=use*clamp(lift,-gap,gap);
 V start=h.delta+2.f*h.bow;
 float safe=min(atan2f(dot(n,h.delta),span),atan2f(dot(n,start),dot(lead,start)));
 if(safe<=.017f)return;
 change=max(change,.016f-safe);
 float c=cosf(change),r=sinf(change);
 auto tip=[&](V v){
  float u=dot(v,lead),w=dot(v,n);
  return v+lead*((c-1.f)*u-r*w)+n*(r*u+(c-1.f)*w);
 };
 h.delta=tip(h.delta);h.bow=tip(h.bow);
}
}
