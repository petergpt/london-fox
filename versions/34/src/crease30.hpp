#pragma once
#include "coat.hpp"
// Final groom in the neutral skull, after rostrum::finish.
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
void nap(V eyes){
 unsigned id=0;
 for(auto& h:fur){
  ++id;
  if(h.root.z<eyes.z+4.5f||h.root.y>eyes.y-.65f||fabsf(h.root.x)>1.98f)continue;
  const int j=h.skin.j[0];
  if(j!=Skull&&j!=LipL&&j!=LipR)continue;
  V n=h.n,p=h.root-eyes+.013f*n;
  float x=fabsf(p.x),s=sgn(p.x),y=p.y,z=p.z;
  const float a=hashf(id+94361u),b=hashf(id+44281u)*2-1;
  const float grain=noise(p*V(8,9,6)),wave=noise(p*V(4,5,4));
  // The short hairs above the nose lie flatter than those in the long fan.
  float bridge=smooth(4.79f,5.63f,z)*smooth(-.77f,-1.31f,y)
              *smooth(-2.71f,-2.22f,y)*smooth(1.48f,.83f,x);
  if(bridge>0){
   V t=norm(proj(V(s*(.24f+.17f*x)+.22f*grain+.16f*b,.36f,-1),n));
   float l=.184f+.031f*b+.043f*grain+.067f*a*a;
   h.delta=mix(h.delta,l*t+(.040f+.019f*a)*n,bridge*.93f);
   h.bow=mix(h.bow,.011f*n+.009f*wave*cross(t,n),bridge);
   h.width*=1.f-bridge*(.35f+.10f*a);
   h.ao*=1.f-bridge*(.328f+.051f*grain+.049f*b);
  }
  // The rows fork at a shallow, oblique furrow under the nostril.
  // Continue a few longer hairs across from both sides of that parting.
  float tip=smooth(6.13f,6.72f,z)*smooth(-3.08f,-3.43f,y)
           *smooth(-4.58f,-4.28f,y)*smooth(1.81f,1.36f,x)*smooth(.07f,.26f,x);
  if(tip<=0)continue;
  float crease=y+3.63f+.59f*min(.91f,x)+.033f*grain;
  float upper=smooth(-.075f,.115f,crease+.032f*b);
  float center=bell((crease-.076f)/.27f);
  // Overlap the two banks without making an opposing ridge. The
  // longest hairs start above the oblique parting and lie across it.
  float down=smooth(-.15f,.105f,crease+.19f*b+.16f*grain);
  float scale=.94f+.185f*b+.152f*grain+.409f*a*a;
  float reach=.093f+.037f*upper+.110f*center;
  float dive=.36f-1.22f*down;
  float spread=.64f-.73f*upper+.33f*wave+.46f*b;
  V t=norm(proj(V(s*spread,dive+.14f*wave,-.32f),n));
  float lift=.046f+.016f*upper+.025f*a;
  h.delta=mix(h.delta,scale*reach*t+lift*n,tip);
  h.bow=mix(h.bow,(.014f+.014f*a)*n+.024f*grain*cross(t,n),tip);
  h.width=mix(h.width,.0082f+.0015f*b,tip);
  float dim=.124f+.143f*upper+.049f*b+.063f*grain;
  h.ao*=1.f-tip*dim;
 }
}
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
 nap(eyes);
}
}
