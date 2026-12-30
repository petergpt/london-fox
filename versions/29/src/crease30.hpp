#pragma once
#include "coat.hpp"
// Final groom in the posed-neutral skull, after rostrum::finish.
namespace crease30 {
struct Sites {
 vector<V> side[2];
 void collect(V eyes){
  for(const Chart& ch:charts)if(ch.name=="Vibrissae"){
   V a;
   for(int k=0;k<ch.u;k++)a+=pts[ch.start+ch.u+1+k].p;
   a=a/float(ch.u)-eyes;
   if(a.y<0.f)side[a.x<0].push_back(a);
  }
 }
 float proximity(V p)const{
  if(p.z<3.74f||p.z>6.59f||p.y> -2.13f||p.y< -4.33f||fabsf(p.x)<1.19f)return 0;
  float r=30.f;
  for(V a:side[p.x<0]){
   V d=p-a;
   r=min(r,sq(d.x/.172f)+sq(d.y/.098f)+sq((d.z+.044f)/.164f));
  }
  return expf(-r);
 }
};
void finish(V eyes){
 Sites sites;sites.collect(eyes);
 for(const Chart& ch:charts)if(ch.name=="Mask"){
  for(int i=ch.start;i<ch.start+(ch.u+1)*(ch.v+1);i++){
   auto& a=pts[i];
   if(a.part!=Coat)continue;
   V p=a.p-eyes;
   float pit=sites.proximity(p);
   if(pit>0)a.ao+=.35f*pit*(1.f-a.ao);
  }
 }
 unsigned id=0;
 for(auto& h:fur){
  ++id;
  if(h.root.z<eyes.z+1.9f||h.root.y>eyes.y-1.28f||fabsf(h.root.x)>3.15f)continue;
  const int j=h.skin.j[0];
  bool chin=j==Jaw||j==BuccalL||j==BuccalR||j==LowerLip;
  if(!chin&&j!=Skull&&j!=LipL&&j!=LipR)continue;
  V p=h.root-eyes+.013f*h.n;
  float x=fabsf(p.x),y=p.y,z=p.z,s=sgn(p.x);
  V n=h.n;
  const float guard=hashf(id+1281),wisp=hashf(id+5782)*2-1;
  const float tuft=noise(p*V(7,8,5)),grain=noise(p*14.4f);
  float lenFactor=.91f+.34f*wisp+.26f*tuft+.52f*sq(sq(guard));
  if(!chin){
   float cuff=smooth(5.78f,6.60f,z)*smooth(-1.43f,-2.19f,y)*smooth(-4.56f,-4.04f,y)*smooth(.13f,.52f,x);
   float cheek=smooth(2.24f,4.63f,z)*smooth(7.11f,6.02f,z)*smooth(-1.89f,-2.65f,y)
              *smooth(-4.81f,-4.14f,y)*smooth(1.22f,1.64f,x);
   float side=max(cuff,cheek);
   if(side<.0001f)continue;
   float pit=sites.proximity(p);
   float collar=bell((y+3.66f)/.65f)*smooth(.9f,.4f,x);
   float lower=smooth(-3.49f,-4.13f,y);
   V sweep=proj(V(s*(.77f-.28f*lower),-.42f+.49f*tuft+.55f*lower,-.93f+.21f*grain),n);
   V flow=norm(sweep+proj(V(.11f*s,.38f*wisp,.22f*grain),n));
   float vol=(.036f*cuff+.060f*cheek)*(1.f-.44f*pit);
   h.delta+=lenFactor*(vol*n+flow*(.062f*cuff+.058f*cheek));
   h.bow+=lenFactor*vol*(.21f*n-.14f*flow);
   h.width*=1-.184f*side;
   h.delta+=cuff*lower*V(-.021f*s,-.015f*wisp,.006f);
   h.ao*=1.f-side*(.037f+.045f*cuff);
   h.ao+=clamp1(.34f*pit+.23f*cuff+.13f*collar)*(1.f-h.ao);
  }else{
   float under=smooth(-4.63f,-5.08f,y)*smooth(3.10f,4.26f,z)*smooth(6.99f,6.62f,z);
   if(under<.0001f)continue;
   float peak=bell((z-5.02f)/.41f)*smooth(.66f,1.23f,x);
   float fill=bell((z-5.79f)/.68f)*smooth(1.51f,.83f,x);
   float base=bell((z-4.58f)/.53f)*smooth(.70f,1.24f,x);
   V flow=norm(proj(V(.49f*s,-.06f+.3f*grain,-.98f),n)+.09f*n);
   float up=.017f+.064f*fill+.024f*base;
   float sweep=.032f+.078f*base+.041f*fill;
   h.delta+=under*lenFactor*(n*up+flow*sweep);
   h.bow+=under*lenFactor*(.24f*up*n-.012f*flow);
   h.delta+=peak*under*V(.004f*s,.019f,-.045f);
   h.width*=1.f-.071f*under;
   h.ao*=1.f+under*(.053f*fill-.093f*peak);
  }
 }
}
}
