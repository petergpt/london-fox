#pragma once
#include "geometry.hpp"

// Compact the free part of the four rays over the original pad centres.
// This pass runs on the dressed model after growth and tissue binding.
namespace digits23 {
struct Foot {
 float side,x0,z0,width;
 bool rear;
 Foot(V p):side(sgn(p.x)),x0(p.z<0?5.f:4.55f),z0(p.z<0?-19.78f:17.f),width(p.z<0?.91f:1.f),rear(p.z<0){}
 V local(V p)const{return V((side*p.x-x0)/width,p.y,p.z-z0);}
 V offset(V q)const{
  float x=q.x,y=q.y,z=q.z;
  if(y<=.38f||y>=3.80f||z<=.08f)return V();
  float front=smooth(.08f,1.82f,z);
  float arch=smooth(3.8f,2.90f,y);
  float sidewall=smooth(.38f,1.24f,y)*arch;
  float outer=smooth(.63f,1.6f,fabsf(x));
  float fan=front*sidewall;
  float squeeze=(rear?.198f:.181f)*fan*(1.f-.129f*outer);
  float slope=smooth(.83f,2.67f,y)*arch;
  float crown=bell((z-2.71f)/1.46f);
  float side=bell((z-2.25f)/1.18f);
  float drop=slope*front*((rear?.337f:.318f)*crown+.193f*outer*side+.101f);
  float tip=smooth(1.87f,4.18f,z)*smooth(.43f,1.42f,y);
  float tuck=tip*(.168f+.064f*outer)+.043f*front*slope;
  return {-x*squeeze,-drop,-tuck};
 }
 V delta(V p,float strength)const{
  V r=offset(local(p));
  return V(r.x*side*width,r.y,r.z)*strength;
 }
 void reshape(V& p,V& n,V& c,float& ao,float strength,V* tip=nullptr,V* bow=nullptr)const{
  V q=local(p);
  float x=q.x,y=q.y,z=q.z;
  if(z<=.08f||y<=.38f||y>=3.80f)return;
  V d=delta(p,strength);
  auto axis=[&](V t){
   constexpr float h=.009f;
   return t+(delta(p+t*h,strength)-delta(p-t*h,strength))/(2*h);
  };
  V A=axis({1,0,0}),B=axis({0,1,0}),C=axis({0,0,1});
  float reach=smooth(.1f,2.24f,z)*smooth(.4f,1.13f,y)*smooth(3.76f,2.72f,y);
  float outer=smooth(.68f,1.63f,fabsf(x));
  float pitch=.80f+.062f*bell((z-2.52f)/1.05f);
  float spacing=x/pitch;
  float seam=bell((spacing-roundf(spacing))/.21f)*smooth(1.76f,1.32f,fabsf(spacing));
  float cover=reach*smooth(4.19f,2.85f,z);
  // Short guard hairs lie over the web. Keep split tips at the cuticle.
  if(tip){
   float hair=reach*smooth(.66f,1.28f,y)*strength;
   float length=len(*tip);
   V sweep=norm(proj(V(.15f*side*x,-.63f-.45f*outer,1),n)+.115f*n);
   float blend=.423f*hair*smooth(.04f,.22f,length);
   float scale=1.f-hair*(.073f+.151f*outer-.213f*seam);
   *tip=norm(mix(norm(*tip),sweep,blend))*length*scale;
   *bow*=scale;
   // Carry the quadratic at root, middle and end through the same map.
   V end=delta(p+*tip,strength)-d;
   V mid=delta(p+.5f*(*tip+*bow),strength)-d;
   *tip+=end;*bow+=2*mid-end;
  }
  float soften=strength*(.251f*reach+.101f*cover);
  c=mix(c,V(22,22,23),soften);
  ao=mix(ao,1.f,.284f*seam*cover*strength);
  n=norm(cross(B,C)*n.x+cross(C,A)*n.y+cross(A,B)*n.z);
  p+=d;
 }
 void sheath(V& p,V& c,float strength)const{
  V q=local(p);
  if(q.y>1.72f||q.z<2.56f)return;
  // Translate each whole sheath deeper into its bed. Whole 1/256 cm
  // increments keep the fine tip and section intact after quantization.
  float o=sgn(q.x)*(fabsf(q.x)>.84f?1.5f:.5f);
  auto snap=[&](float x){return roundf(256.f*x*strength)/256.f;};
  p.x+=snap(-side*width*o*.101f);
  p.z+=snap(-(.204f+.022f*o+.014f*side*sgn(o)));
  c=mix(c,V(19,18,18),.349f*strength);
 }
};
template<class S,class H,class Range>void finish(S &surface,H &groom,const Range &r,float strength=1.f){
 for(size_t i=r.firstVertex;i<r.lastVertex;i++){
  auto &v=surface[i];
  if(v.part==Coat)Foot(v.p).reshape(v.p,v.n,v.c,v.ao,strength);
  if(v.part==Claw)Foot(v.p).sheath(v.p,v.c,strength);
 }
 for(size_t i=r.firstHair;i<r.lastHair;i++){
  auto &h=groom[i];
  Foot(h.root).reshape(h.root,h.n,h.c,h.ao,strength,&h.delta,&h.bow);
 }
}
}
