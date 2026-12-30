#pragma once
#include "skull.hpp"
#include "coat.hpp"

// Cheek fans on the two sides of the head. All distances are cm in
// the undeformed coat. a runs out and back across the cheek. Keep
// the eye margin, the brow above it, and the lower lip clear.
namespace fan38 {
inline void refine(Strand& h,V eyes){
 const V p=h.root-eyes;
 float x=fabsf(p.x),y=p.y,z=p.z;
 if(x<=2.16f||x>=5.91f||y>=-.42f||y<=-4.61f||z>=2.34f||z<=-5.82f)return;
 float s=sgn(p.x);
 auto [u,v,d]=uvEye(p,s);
 float a=.482f*(x-3.6f)-.876f*z;
 float gate=smooth(2.16f,2.68f,x)*smooth(5.91f,5.57f,x)*smooth(-.42f,-.99f,y)*
            smooth(-4.61f,-3.99f,y)*smooth(-5.82f,-4.43f,z)*smooth(2.34f,1.11f,z)*
            smooth(1.63f,2.14f,distEye(u,v))*smooth(1.95f,2.42f,len(p-eyeCenter(s)))*
            smooth(.73f,.24f,v)*smooth(4.94f,4.39f,a)*smooth(-2.76f,-1.96f,a);
 gate*=1.f-smooth(-3.58f,-4.27f,y)*smooth(3.27f,2.93f,x);
 if(gate<=.002f)return;
 V c=h.c;
 float pale=smooth(.29f,.104f,(c.x-c.z)/(c.x+c.z+12.f))*smooth(78,128,c.y);
 // Correlate adjacent hairs along the grain and break up the pale edge.
 float small=noise(p*V(11.3f,18.2f,13.7f));
 float grain=noise(p*2.67f);
 float flow=noise({a*3.7f,8.5f*(y-.135f*a),3.26f*p.x});
 float guard=smooth(-.19f,.41f,flow+.39f*small+.18f*grain);
 float edge=y+.073f*flow+.13f*grain+.047f*small;
 auto band=[&](float arc,float lift,float width,float depth){
  return bell((a-arc)/width)*bell((edge-lift)/depth);
 };
 if(s<0.f){
  // Animal right. A high ivory fan turns down behind the copper point.
  float ash=band(3.251f,-1.146f,1.232f,.921f)*smooth(4.213f,3.622f,a);
  V ivory=V(237,225,215)*(.969f+.091f*small);
  c=mix(c,ivory,ash*(.391f+.254f*guard+.04f*grain+.048f*small));
  float feather=band(2.04f,-2.091f,1.37f,.33f);
  c=mix(c,V(176,90,51)*(1.f+.106f*small),feather*(.26f+.217f*guard));
  float tip=band(-.771f,-1.972f,.536f,.311f);
  c*=1.f-(.124f+.165f*guard)*tip;
  float rim=band(.702f,-1.97f,.793f,.317f);
  c+=V(4,11,16)*rim+V(1,8,15)*band(-1.57f,-2.09f,.91f,.242f);
  float fan=band(3.02f,-3.114f,1.789f,.736f);
  c+=V(10,17,21)*fan*pale*(.79f+.46f*guard);
  c*=1.f-.067f*band(-.23f,-2.84f,.563f,.421f)*pale;
 }else{
  // Animal left. The copper notch sits lower on a narrow pale rim.
  float side=band(1.39f,-1.672f,.719f,.403f);
  c+=V(16,12,7)*side*(.66f+.72f*guard);
  float russet=band(-.47f,-2.044f,1.25f,.35f);
  c*=1.f-.072f*russet;
  float scallop=band(1.821f,-2.389f,.607f,.253f);
  c*=1.f-(.078f+.121f*guard)*scallop;
  float point=band(2.4f,-2.3f,.793f,.274f);
  c=mix(c,V(153,86,53)*(1.f+.12f*small),point*(.082f+.217f*guard));
  float fan=band(2.93f,-2.841f,1.135f,.469f);
  float rim=band(-.92f,-3.17f,1.11f,.58f);
  float fleck=band(1.574f,-3.093f,.678f,.296f);
  c+=(V(17,19,21)*fan+V(8,9,8)*rim+V(13,15,14)*fleck)*pale*(.76f+.51f*guard);
  // Short broken groups of grey hairs in the white ruff.
  auto dash=[&](float arc,float lift,float slope,float span,float depth){
   float row=edge-lift+slope*(a-arc);
   return bell((a-arc)/span)*bell(row/depth);
  };
  float stripe=dash(1.965f,-3.816f,.27f,1.146f,.272f)
              +.48f*dash(3.696f,-3.557f,.45f,.796f,.161f)
              +.75f*dash(.471f,-3.218f,.37f,.528f,.21f);
  float streak=smooth(-.23f,.413f,noise({a*3.29f,12.3f*(y+.32f*a),p.x*4.17f})-.4f*small);
  c=mix(c,V(71,73,70),clamp1(pale*stripe*(.082f+.442f*streak)));
 }
 h.c=capped(mix(h.c,c,gate));
}
}
