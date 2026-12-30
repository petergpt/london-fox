#pragma once
#include "geometry.hpp"

// The coat and its follicles already exist. Sculpt the distal locks and
// their roots together, leaving rig, pressure arcs and plate order intact.
namespace digits21 {
struct Foot {
 bool rear;
 float side,width,x,y,z;
 Foot(V p):rear(p.z<0),side(sgn(p.x)),width(rear?.91f:1.f),
  x((fabsf(p.x)-(rear?5.f:4.55f))/width),y(p.y),z(p.z-(rear?-19.78f:17.f)){}
 bool contains()const{
  return y>.29f && y<4.32f && fabsf(x)<2.31f && z>-2.59f && z<4.98f;
 }
 // Follow the rays as they fan around the metapodial pad. The inner
 // digits project a little farther and their crowns rise a little later.
 struct Ray {
  float w,fold,cuticle,crest,dx;
 };
 float pitch()const{return .726f+.140f*smooth(1.21f,2.58f,z)-.052f*smooth(2.7f,4.45f,z);}
 Ray ray()const{
  float spread=pitch();
  float u=x/spread;
  float digit=clamp(floorf(u)+.5f,-1.5f,1.5f);
  float d=x-digit*spread;
  float outer=fabsf(digit)-.5f;
  float mouth=3.96f-.51f*outer-.091f*digit;
  float w=smooth(1.14f,2.83f,z)*smooth(.36f,1.f,y)*smooth(3.28f,2.54f,y);
  float fold=bell((fabsf(d)-.5f*spread)/.127f)*smooth(1.23f,.87f,fabsf(u)-.5f);
  float pocket=bell(d/.182f)*bell((y-.984f+.095f*outer)/.33f)*smooth(mouth-.42f,mouth+.22f,z);
  float crest=bell(d/.33f)*bell((z-mouth+.84f)/1.016f)*smooth(.76f,1.61f,y);
  return {w,fold,pocket,crest,d};
 }
 // Raise the proximal joint. Let the fold ease back over the short
 // middle phalanx, rounding out the transition into the nail.
 float dy()const{
  if(z<1.08f||y<1.08f||y>3.36f)return 0;
  float spread=pitch(),relief=0;
  for(int i=0;i<4;i++){
   float o=i-1.5f,d=x-o*spread;
   float outer=fabsf(o)-.5f;
   float crown=2.87f-.48f*outer-.093f*o;
   relief+=(.079f-.019f*outer-.009f*o)*bell(d/.302f)*bell((z-crown)/.67f);
   if(i<3)relief-=.054f*bell((d-.5f*spread)/.143f)*bell((z-2.70f)/.91f);
  }
  float peak=bell((z-2.18f)/1.01f)*bell((fabsf(x)-.55f)/.72f);
  return smooth(1.15f,1.89f,y)*(.046f*peak*smooth(3.24f,2.72f,y)*smooth(1.15f,1.92f,z)+smooth(1.14f,2.68f,z)*smooth(3.28f,2.54f,y)*relief);
 }
 void shape(V &p,V &n,V *v,V *b)const{
  if(z<1.14f||y<1.14f||y>3.3f)return;
  const float e=.016f;
  auto slope=[&](float Foot::*axis){
   Foot a=*this,b=*this;
   a.*axis+=e;b.*axis-=e;
   return (a.dy()-b.dy())/(2*e);
  };
  V grad(side/width*slope(&Foot::x),slope(&Foot::y),slope(&Foot::z));
  const float root=dy();
  if(v){
   // Follow the finite change in the curved tuft at t=0, 1/2 and 1.
   // A differential alone sends long guards above a convex knuckle.
   float end=Foot(p+*v).dy()-root;
   float mid=Foot(p+.5f*(*v+*b)).dy()-root;
   v->y+=end;b->y+=2*mid-end;
  }
  p.y+=root;
  n=norm(n-grad*(n.y/(1.f+grad.y)));
 }
 void dress(V &p,V &n,V &colour,float &ao,V *tip=nullptr,V *arc=nullptr)const{
  if(!contains())return;
  Ray a=ray();
  float w=smooth(.29f,.80f,y)*smooth(4.32f,2.51f,y)*smooth(-2.59f,-1.27f,z);
  float span=bell((z-1.28f)/1.64f)*smooth(2.63f,1.39f,y);
  float edge=smooth(.61f,1.58f,fabsf(x))*span;
  float arch=bell((z-.06f+.38f*(y-1.74f))/.86f)*bell((y-2.73f)/.97f);
  float outside=smooth(.84f,1.36f,fabsf(x));
  float seam=a.w*a.fold;
  float shaft=a.w*a.crest;
  float cut=a.cuticle;
  float wrap=smooth(.55f,1.49f,z)*smooth(3.1f,1.68f,y);
  float cuff=smooth(1.42f,.45f,z)*smooth(1.03f,2.13f,y);
  float awn=noise(p*4.65f);
  float mottling=noise(p*V(6.41f,1.92f,3.12f))+.31f*awn;
  float ridge=.48f*a.w+.55f*shaft+.36f*edge+.24f*arch+.14f*outside;
  float dust=w*(.19f+.54f*ridge+.21f*mottling)*smooth(1.7f,.29f,y);
  float root=1.f-w*(.31f*seam+.37f*cut+.11f*bell((z-.66f)/.48f)*span);
  float fleck=0;
  if(tip){
   const float fiber=noise(p*32.83f+*tip*3.63f);
   fleck=smooth(.17f,.86f,fiber+.24f*awn+.16f*mottling);
   float ease=smooth(.47f,1.18f,y);
   float hair=w*ease*smooth(.035f,.16f,len(*tip));
   float part=(a.dx+.075f*mottling)*(.86f+2.03f*cut)*a.w;
   // Part the short hair at the sheath, tuck the low fringe around
   // the heel pad and sweep the pastern guards over the metapodium.
   V groom(side*(part+.16f*x*wrap-.086f*x*edge),-.85f+.48f*wrap-.33f*outside,.18f+1.11f*wrap-.33f*cuff);
   V comb=norm(proj(groom,n)+.20f*n);
   float strength=hair*(.17f+.15f*a.w+.13f*cut+.12f*edge);
   float scale=1.f+hair*(.048f*shaft+.082f*arch+.116f*fleck-.282f*seam-.26f*cut-.18f*edge);
   V delta=norm(mix(norm(*tip),comb,strength))*len(*tip)*scale;
   delta=mix(*tip,delta,min(1.f,.186f/max(.01f,len(delta-*tip))));
   *arc=(*arc+.095f*hair*(delta-*tip))*scale;
   *tip=delta;
  }
  float sheen=w*ridge*(1.f+.52f*mottling+.32f*awn);
  float silver=w*(.14f+ridge*.91f)*fleck;
  V pigment=colour+V(12,11,10)*sheen+V(24,23,22)*silver+V(9,6,3)*dust;
  colour=capped(pigment*root);
  ao*=1.f-w*(.12f*seam+.19f*cut+.064f*edge);
  shape(p,n,tip,arc);
 }
};
template<class S,class H>void finish(S &points,H &coat){
 for(auto &v:points){
  if(v.part==Coat)Foot(v.p).dress(v.p,v.n,v.c,v.ao);
 }
 for(auto &h:coat)Foot(h.root).dress(h.root,h.n,h.c,h.ao,&h.delta,&h.bow);
}
}
