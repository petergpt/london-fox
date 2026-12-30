#pragma once
#include "coat.hpp"

// C0262. Work in the final neutral skull after the pad adjustment, dye
// and grooming. Only pigmentation changes. All distances in model cm.
namespace muzzle21 {
struct Root { V p; float tone; };
struct Pad {
 vector<Root> roots;
 void collect(const Chart& w,V eyes){
  // The centre of the second ring is the whisker's actual attachment.
  V a{};
  for(int k=0;k<w.u;k++)a+=pts[w.start+w.u+1+k].p;
  a=a/float(w.u)-eyes;
  if(a.y>0)return; // brow
  const unsigned j=roots.size();
  // Upper, middle, lower and short rows in vibrissae.hpp. The last
  // two rows have distinct dark pits in the 730–755 left profiles.
  constexpr float tone[]={.31f,.37f,.32f,.27f, .43f,.63f,.56f,.42f,
                          .57f,.77f,.62f,.59f, .44f,.65f,.53f};
  if(j>=size(tone))throw runtime_error("Unexpected muzzle whisker");
  roots.push_back({a,tone[j]});
  // Several fine hairs fade into the coat before the dark shafts.
  // Use the warmer pale group on the right. Keep the longest stems.
  float pale=(j==0||j==3||j==7)?.52f:j>=10?.75f:j>=8?.32f:.0f;
  if(a.x<0)pale+=j<8?.19f:.18f;
  float hue=hashf(j+(a.x<0?382:318));
  // Keep the secondary tips tawny. Charcoal tips on the fine
  // whiskers inherit the wide dark-stem coverage in the viewer.
  V straw=mix(V(167,164,148),V(204,201,190),hue);
  V distal=mix(V(63,61,57),V(133,126,114),pale);
  for(int i=0;i<=w.v;i++){
   float t=clamp1(float(i-1)/(w.v-1));
   float root=smooth(.0f,.22f,t);
   float end=smooth(.23f+.16f*hue,.89f,t);
   for(int k=0;k<=w.u;k++){
    V& c=pts[w.start+i*(w.u+1)+k].c;
    c=mix(c,straw,pale*(.57f+.38f*root)*(1-end));
    c=mix(c,distal,end*(.55f+.36f*pale));
   }
  }
 }
 float freckles(V p)const{
  if(p.z<4.04f||p.y> -2.16f||fabsf(p.x)<1.28f)return 0;
  float m=0;
  for(const auto& a:roots){
   const V d=p-a.p;
   // A compact centre and a short tail in the direction of the coat.
   const float q=sq(d.x/.143f)+sq((d.y-.088f*d.z)/.061f);
   const float fleck=expf(-q-sq((d.z+.085f)/.108f));
   m=max(m,1.22f*a.tone*fleck);
  }
  // Lesser marks between the lower roots and at the end of the pad.
  m=max(m,.71f*bell((p.y+3.82f)/.074f)*bell((p.z-5.78f)/.126f));
  m=max(m,.32f*bell((p.y+3.32f)/.087f)*bell((p.z-6.82f)/.118f));
  return m*(p.x>0?1.f:.40f);
 }
 V pigment(V p,V c)const{
  const float x=fabsf(p.x),y=p.y,z=p.z;
  float use=smooth(1.45f,2.56f,z)*smooth(7.53f,7.16f,z)*smooth(.22f,-.54f,y)
           *smooth(-4.19f,-3.86f,y)*smooth(2.98f,2.51f,x);
  if(use<=0)return c;
  const float grain=noise(p*V(11.8f,12.4f,6.5f));
  const float wisp=noise(p*V(19.6f,17.2f,10.4f));
  const float patch=noise(p*V(4.4f,4.1f,3.4f));
  const float broken=.66f*grain+.36f*wisp+.24f*patch;
  V base=c;
  // Peach-grey bridge hairs turn lighter towards the tip. Do not
  // carry the red neck colour up to the edge of the dark nose.
  float bridge=smooth(1.49f,1.06f,x)*smooth(-2.29f,-1.71f,y);
  float tip=smooth(3.1f,6.18f,z);
  V tint=mix(V(-12,1,16),V(1,22,42),tip);
  float flank=smooth(.48f,1.24f,x)*(1-tip);
  tint+=V(19,4,-8)*flank;
  c+=bridge*tint;
  float pale=smooth(.19f,.67f,broken);
  float pepper=smooth(-.28f,-.79f,broken);
  c*=1+bridge*(.07f*broken-.127f*pepper);
  c=mix(c,V(239,219,202),pale*bridge*.29f);
  // Broken rust-to-ivory edge just above the three rows. Two dark
  // marks interrupt that edge on the filmed left side near the tip.
  float hem=y+2.1f+.38f*bell((z-2.94f)/.96f);
  hem=mix(hem,1.32f-.116f*(z-5.58f)-x,smooth(4.60f,5.82f,z));
  float edge=bell(hem/.285f)*smooth(.94f,1.25f,x)*smooth(6.90f,6.08f,z);
  float red=smooth(-.03f,.22f,hem+.25f*broken);
  V amber=mix(V(119,78,52),V(152,99,64),tip);
  V boundary=mix(V(223,224,216),amber,red);
  c=mix(c,boundary,edge*(.16f+.51f*smooth(.06f,.56f,fabsf(broken))));
  // A rusty strip lies behind the doublet, broken by silver tips.
  float strip=bell((z-5.f)/.83f)*bell((x-1.26f)/.20f)*smooth(-2.42f,-2.03f,y);
  c=mix(c,V(153,88,49),strip*(.27f-.19f*broken));
  float silver=bell((z-6.04f)/.86f)*bell((x-1.47f)/.206f)*smooth(-2.66f,-2.29f,y);
  c=mix(c,V(229,226,215),silver*(.17f+.08f*broken));
  if(p.x>0){
   float v=y+2.14f;
   float pair=bell(v/.127f)*bell((z-5.77f-.42f*v)/.078f);
   pair+=.82f*bell((y+1.99f)/.086f)*bell((z-6.03f)/.083f);
   c=mix(c,V(57,46,41),.70f*pair);
  }
  // Light and dark fibres break up the grey patch below the rust.
  float pad=smooth(-2.14f,-2.66f,y)*smooth(1.10f,1.65f,x);
  float bed=bell((y+3.02f-.18f*(z-3.93f)+.04f*broken)/.352f)*bell((z-3.70f)/.71f);
  if(p.x<0)bed*=.31f;
  float chin=smooth(5.23f,6.27f,z);
  c*=1+pad*(.115f*broken-.17f*pepper-.015f*chin);
  c=mix(c,V(234,240,236),pad*(.18f*pale+.42f*(1-bed)*(1-chin)));
  c=mix(c,V(46,44,42),pad*(.63f-.19f*broken)*bed);
  c=mix(c,V(36,35,34),freckles(p));
  return capped(mix(base,c,use));
 }
};
void finish(V eyes){
 Pad side[2];
 for(const auto& w:charts)if(w.name=="Vibrissae")
  side[pts[w.start].p.x<0].collect(w,eyes);
 for(const auto& ch:charts)if(ch.name=="Mask"){
  for(int i=ch.start;i<ch.start+(ch.u+1)*(ch.v+1);i++){
   auto& a=pts[i];
   if(a.part==Coat)a.c=side[a.p.x<0].pigment(a.p-eyes,a.c);
  }
 }
 for(auto& h:fur){
  if(h.root.z<eyes.z+1.26f||fabsf(h.root.x)>3.1f)continue;
  const int j=h.skin.j[0];
  if(j!=Skull&&j!=LipL&&j!=LipR)continue;
  V p=h.root-eyes+.013f*h.n+proj(.44f*h.delta+.31f*h.bow,h.n);
  h.c=side[p.x<0].pigment(p,h.c);
 }
}
}
