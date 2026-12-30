#pragma once
#include "rostrum.hpp"

namespace fold37 {
// The fur-bearing cheek behind the hinge rides up as the jaw opens.
// A deeper fold on the animal's right clears the outside of the jaw.
// Keep the palate, lower lip, teeth and tongue on their own controls.
inline vector<float> field(V eyes){
 vector<float> weight;
 for(const auto &ch:charts)if(ch.name=="Mask"){
  int end=ch.start+(ch.u+1)*(ch.v+1);
  weight.resize(end);
  for(int i=ch.start;i<end;i++){
   V p=pts[i].p-eyes;
   p+=rostrum::change(p);
   float edge=fabsf(p.x)+1.48f*smooth(-4.71f,-6.85f,p.z)+.25f*smooth(-6.12f,-4.42f,p.y);
   float lift=smooth(-1.52f,-5.06f,p.y)*smooth(2.99f,3.89f,edge)
             *smooth(-10.72f,-6.04f,p.z)*smooth(-2.25f,-3.52f,p.z);
   lift*=(1.f-.36f*smooth(-4.73f,-6.76f,p.y));
   auto &s=pts[i].skin;
   for(int k=0;k<4;k++)if(s.j[k]==Skull)
    weight[i]=s.w[k]*(p.x<0?.286f:.15f)*lift;
  }
 }
 return weight;
}
// Apply the projected weights after grooming. Colour and the direction
// of the guards are evaluated with the unaltered rest skin.
inline void transfer(Skin& s,float w){
 if(w<.0001f||s.w[3]>0.f)return;
 for(int k=0;k<3;k++)if(s.j[k]==Skull){
  w=min(w,s.w[k]);
  s.w[k]-=w;
  s.j[3]=Jaw;
  s.w[3]=w;
  return;
 }
}
inline void finish(const vector<float>& weight){
 for(size_t i=0;i<weight.size();i++)transfer(pts[i].skin,weight[i]);
 for(auto &h:fur)transfer(h.skin,h.cheek);
}
}
