#pragma once
#include "coat.hpp"

// Calibrate the ridge and tip in the rest frame, in model centimetres.
// The dental arches, lining and mobile tongue receive the same translation
// as the pad. Their joint offsets are adjusted in rostrum.py.
namespace rostrum {
const V travel{0,-.072f,-.370f};
V change(V p){
 const float z=p.z,y=p.y;
 const float cap=smooth(2.35f,7.40f,z);
 const float high=mix(-2.04f,-1.44f,smooth(1.25f,3.41f,z));
 const float lining=smooth(high,-3.13f,y)*smooth(-8.30f,-2.81f,z);
 // Keep the midline full where the bridge turns down into the pad.
 const float arch=smooth(1.95f,5.62f,z)*smooth(7.94f,6.12f,z)
                  *smooth(-3.13f,-1.44f,y);
 return travel*(cap+(1.f-cap)*lining)+V(0,.207f*arch,0);
}
struct Warp{
 V d,cy,cz;
 explicit Warp(V p){
  d=change(p);
  constexpr float h=.003f;
  cy=V(0,1,0)+(change(p+V(0,h,0))-change(p-V(0,h,0)))*(.5f/h);
  cz=V(0,0,1)+(change(p+V(0,0,h))-change(p-V(0,0,h)))*(.5f/h);
  if(cy.y*cz.z-cy.z*cz.y<.48f)throw runtime_error("Nasal deformation lost orientation");
 }
 V normal(V n)const{
  return norm(V(n.x*(cy.y*cz.z-cy.z*cz.y),cz.z*n.y-cy.z*n.z,cy.y*n.z-cz.y*n.y));
 }
 V shaft(V v)const{
  V u=V(v.x,0,0)+cy*v.y+cz*v.z;
  return len(v)*norm(u);
 }
};
void finish(V eyes){
 for(const auto &ch:charts){
  const bool bridge=ch.name=="Mask";
  const bool whisker=ch.name=="Vibrissae";
  const bool mouth=ch.name=="Nose" || ch.name=="Philtrum" || ch.name=="Fleck" ||
   ch.name=="Mandible" || ch.name=="Cheeks" || ch.name=="Dentition" || ch.name=="Tongue";
  if(!bridge&&!mouth&&!whisker)continue;
  V phi=travel;
  if(whisker){
   V root{};
   for(int i=0;i<ch.u;i++)root+=pts[ch.start+ch.u+1+i].p;
   phi=change(root/float(ch.u)-eyes);
  }
  for(int i=ch.start;i<ch.start+(ch.u+1)*(ch.v+1);i++){
   auto &a=pts[i];
   if(bridge){
    V p=a.p-eyes;
    if(p.z<=-8.31f || (p.y>=-1.43f && p.z<1.94f))continue;
    Warp w(p);
    a.p+=w.d;
    a.n=w.normal(a.n);
   }else a.p+=phi;
  }
 }
 for(auto &h:fur){
  const V p=h.root-eyes;
  if(p.z<-9.f)continue;
  int j=h.skin.j[0];
  if(j==Jaw||j==BuccalL||j==BuccalR||j==LowerLip){
   h.root+=travel;
  }else if(j==Skull||j==LipL||j==LipR||j==Nape){
   if(p.z<=-8.31f || (p.y>=-1.43f && p.z<1.94f))continue;
   Warp w(p);
   h.root+=w.d;
   h.n=w.normal(h.n);
   h.delta=w.shaft(h.delta);
   h.bow=w.shaft(h.bow);
  }
 }
}
}

