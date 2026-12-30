#pragma once
#include "geometry.hpp"

// Pressed contour, in neutral centimetres. The metapodium and the
// overlapping limb sleeve use one smooth map above the fixed sole.
namespace load31 {
struct Pastern {
 float s,w,x0,z0;
 bool hind;
 explicit Pastern(V p):s(sgn(p.x)),w(p.z<0?.91f:1.f),x0(p.z<0?5.f:4.55f),z0(p.z<0?-19.78f:17.f),hind(p.z<0){}
 V local(V p)const{return {(s*p.x-x0)/w,p.y,p.z-z0};}
 static bool near(V u){
  return u.y>.74f&&u.y<4.38f&&fabsf(u.x)<2.31f&&u.z> -1.93f&&u.z<4.23f;
 }
 V offset(V u)const{
  if(!near(u))return V();
  const float x=u.x,y=u.y,z=u.z,a=fabsf(x);
  const float side=x/sqrtf(.052f+x*x);
  const float guard=smooth(.74f,1.44f,y)*smooth(4.38f,3.44f,y)*
     smooth(2.31f,1.74f,a)*smooth(-1.93f,-.50f,z)*smooth(4.23f,3.58f,z);
  // Roll the forefoot a little farther than the narrower hind paw.
  // The inner dewclaw and its mound stay with the wrist.
  const float upper=guard*smooth(2.11f,.93f,z)*smooth(1.36f,2.68f,y)*
     (1.f-smooth(-.71f,-1.06f,x)*smooth(2.89f,3.66f,y));
  const float tendon=bell((x-.10f*s)/.51f);
  const float bend=y-2.82f+.371f*z-.118f*x-.056f*s;
  const float fold=bell(bend/.327f)-.51f*bell((bend-.39f)/.343f);
  const float flank=smooth(.46f,1.17f,a);
  const float heel=upper*(hind?.71f:1.f);
  float dx=heel*(.049f*s-.064f*x*fold-.031f*x);
  float dy=heel*(-.182f+.051f*flank+.029f*x*s);
  float dz=heel*(-.108f-.066f*fold+.059f*tendon);
  // The two leading rays bulge sideways under pressure. Feather the
  // pull out before reaching the cuticles, keeping the four nails rigid.
  const float outside=smooth(.67f,1.22f,a);
  const float bed=smooth(2.24f,3.18f,z+.42f*outside+.071f*x);
  const float fan=guard*smooth(.92f,2.35f,z)*smooth(3.32f,2.49f,y)*
     smooth(.84f+.47f*bed,1.56f+.34f*bed,y);
  const float centre=bell((a-.39f)/.344f);
  const float knuckle=2.63f-.42f*outside-.10f*x+.091f*side*s;
  const float crown=bell((z-knuckle)/.65f);
  const float distal=bell((z-knuckle-.61f)/.398f);
  const float spread=fan*(hind?.81f:1.f);
  dx+=spread*side*(.046f+.032f*centre-.024f*outside)*smooth(3.75f,2.97f,z);
  dy+=fan*(-.129f+.029f*outside+.031f*centre*crown
     -.022f*distal-.046f*side*(1.f-.34f*outside)+.024f*s*x);
  dz+=fan*(-.078f*side+.008f*centre-.057f*outside+.034f*s);
  return V(s*w*dx,dy,dz);
 }
 void fit(V& p,V& n,V& c,float& ao,float amount,V* tip=nullptr,V* bow=nullptr)const{
  const V u=local(p);
  if(!near(u))return;
  const float x=u.x,y=u.y,z=u.z;
  auto warp=[&](V point){return amount*offset(local(point));};
  V d=warp(p);
  auto axis=[&](V a){
   const float h=.009f;
   return a+(warp(p+h*a)-warp(p-h*a))/(2*h);
  };
  const V A=axis({1,0,0}),B=axis({0,1,0}),C=axis({0,0,1});
  n=norm(cross(B,C)*n.x+cross(C,A)*n.y+cross(A,B)*n.z);
  const float front=smooth(.74f,1.34f,y)*smooth(3.89f,2.51f,y)*
     smooth(.15f,2.14f,z)*smooth(4.13f,3.23f,z)*smooth(2.18f,1.51f,fabsf(x));
  const float phase=(x+.026f*s+.051f*noise(p*2.11f))/(.790f+.056f*bell((z-2.49f)/.91f));
  const float part=sinf(tau*phase);
  const float ridge=.5f-.5f*cosf(tau*phase);
  const float root=bell((z-2.63f+.27f*x)/.813f);
  float glint=0;
  if(tip){
   V v=*tip;
   float hair=amount*front*smooth(.084f,.235f,len(v))*smooth(.22f,.63f,y+v.y);
   float grain=noise(p*8.37f+v*4.1f);
   V comb=norm(proj(V(s*(-.36f*part+.19f*x+.35f*grain),-.87f+.24f*root,1),n)+.086f*n);
   float length=len(v)*(1.f+hair*(.106f*ridge+.18f*grain-.076f));
   v=norm(mix(norm(v),comb,.39f*hair))*length;
   *bow+=.087f*hair*(v-*tip);
   const V end=warp(p+v)-d,mid=warp(p+.5f*(v+*bow))-d;
   *tip=v+end;*bow+=2*mid-end;
   // At the side of a folded paw, the short guards bridge the
   // metacarpal knuckle. Let their tips stand clear of the skin.
   const float wall=amount*smooth(.76f,1.28f,fabsf(x))*smooth(2.13f,1.78f,fabsf(x))*
      bell((y-1.78f)/.78f)*bell((z-1.85f)/.87f)*smooth(.74f,1.23f,y);
   float L=len(*tip);
   const float rise=wall*max(.0f,(.462f+.116f*grain)*L-dot(n,*tip));
   *tip=norm(*tip+n*rise)*L*(1.f+.064f*wall);
   *bow+=n*(wall*.093f*L);
   glint=smooth(.19f,.79f,grain+.36f*noise(p*30.f));
  }
  c=capped(c+amount*front*(V(5,5,4)*ridge*(.34f+.66f*root)+V(16,15,13)*glint));
  ao*=1.f-.074f*amount*front*(1.f-ridge)*root;
  p+=d;
 }
};
template<class S,class H,class Span>void finish(S &surface,H &groom,const Span &run,float amount=1.f){
 for(size_t i=run.firstVertex;i<surface.size();i++){
  auto& v=surface[i];
  if(v.part==Coat&&v.p.y<4.38f)Pastern(v.p).fit(v.p,v.n,v.c,v.ao,amount);
 }
 // Eyelash grooming can compact the strand table after growth.
 for(auto& h:groom){
  if(h.root.y<4.38f)Pastern(h.root).fit(h.root,h.n,h.c,h.ao,amount,&h.delta,&h.bow);
 }
}
}
