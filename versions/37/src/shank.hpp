#pragma once
#include <cmath>

// Apply once after the soft-tissue weights and the coat have been generated.
// Lengths are centimetres in the standing rest pose. The same leg profile
// serves both sides. A positive lateral bias is away from the midline.
namespace shank {
struct Band {
 float height, spread;
 float radiusX, radiusZ, lateral, forward;
};
constexpr Band fore[4]={
 {6.210f, 1.270f, 0.028f, 0.060f, -0.016f, -0.105f},
 {8.560f, 1.660f, 0.030f, 0.078f, 0.049f, -0.300f},
 {11.100f, 1.840f, 0.010f, 0.054f, 0.040f, -0.360f},
 {13.580f, 1.890f, -0.002f, 0.008f, 0.007f, -0.092f},
};
constexpr Band hind[4]={
 {6.250f, 1.650f, 0.030f, 0.005f, -0.093f, -0.025f},
 {8.050f, 1.320f, 0.025f, 0.000f, -0.026f, -0.072f},
 {10.520f, 1.250f, -0.065f, -0.031f, 0.066f, -0.021f},
 {12.780f, 1.830f, 0.014f, -0.018f, 0.040f, 0.079f},
};
inline float fade(float a,float b,float y){
 float t=(y-a)/(b-a);
 return t<=0?0.f:t>=1?1.f:t*t*(3.f-2.f*t);
}
struct Section {
 float ax,az,bx,bz;
 float dx(float x)const{return ax*x+bx;}
 float dz(float z)const{return az*z+bz;}
};
inline Section at(float y,bool rear){
 float gate=fade(16.88f,14.38f,y)*(rear?fade(4.45f,5.98f,y):fade(5.52f,6.70f,y));
 Section q{};
 for(const auto &b:rear?hind:fore){
  float d=(y-b.height)/b.spread;
  float w=gate*std::exp(-d*d);
  q.ax+=w*b.radiusX;q.az+=w*b.radiusZ;
  q.bx+=w*b.lateral;q.bz+=w*b.forward;
 }
 // Measured centre of each horizontal section before adjustment. The
 // back of the hock changes direction at the calcaneal prominence.
 float t=y-10.f,d=y-11.40f;
 float x=rear?5.37f+.0332f*t:4.84f+.059f*t+.0034f*t*t;
 float z=rear?-20.90f-.125f*t+.5925f*(d+std::sqrt(d*d+.25f)):14.40f-.246f*t;
 q.bx-=q.ax*x;q.bz-=q.az*z;
 return q;
}
// Lower metatarsal profile in the neutral skin. Carry the small side
// difference seen at the black socks only as far as the calf.
inline Section tarsus(float y,float side){
 const Band rings[]={
  {5.70f,1.70f,.026f+.050f*side,0.f,             -.055f,           -.012f-.004f*side},
  {7.60f,1.62f,.040f+.046f*side,.002f,           -.035f-.014f*side,-.040f-.005f*side},
  {9.90f,1.52f,-.008f+.035f*side,.015f,          -.010f+.005f*side,-.055f-.003f*side},
  {12.f, 1.75f,-.013f+.009f*side,.001f,           .004f+.004f*side, .011f},
  {14.4f,1.92f,.006f+.005f*side,0.f,              .012f+.011f*side, .025f}
 };
 const float gate=fade(4.45f,5.96f,y)*fade(16.38f,14.4f,y);
 Section q{};
 for(const auto &b:rings){
  float d=(y-b.height)/b.spread,w=gate*std::exp(-d*d);
  q.ax+=w*b.radiusX;q.az+=w*b.radiusZ;
  q.bx+=w*b.lateral;q.bz+=w*b.forward;
 }
 float d=y-11.4f;
 q.bx-=q.ax*(5.37f+.0332f*(y-10.f));
 q.bz-=q.az*(-20.90f-.125f*(y-10.f)+.5925f*(d+std::sqrt(d*d+.25f)));
 return q;
}

// Left metatarsal shaft in rest centimetres. The medial edge sits a
// little farther back than the outer one. Fade out at both articulations.
template<class V> inline void leftMetatarsus(V &p,V &normal,V *tip,V *bow){
 if(p.y<=4.45f||p.y>=11.f)return;
 auto profile=[](float x,float y){
  float u=x-(5.37f+.0332f*(y-10.f));
  float height=fade(4.45f,6.05f,y)*fade(11.f,8.70f,y);
  return height*(.44f*fade(-.14f,-1.17f,u)-.56f*(u+.05f));
 };
 constexpr float dx=-.044f,dz=-.253f,h=.002f;
 float fx=(profile(p.x+h,p.y)-profile(p.x-h,p.y))/(2.f*h);
 float fy=(profile(p.x,p.y+h)-profile(p.x,p.y-h))/(2.f*h);
 float amount=profile(p.x,p.y);
 p.x+=dx*amount;
 p.z+=dz*amount;
 // Apply the same local derivative to the comb and the bend. The
 // inverse transpose for the skin normal is a rank-one update.
 auto tangent=[&](V &v){
  float a=fx*v.x+fy*v.y;
  v.x+=dx*a;
  v.z+=dz*a;
 };
 if(tip)tangent(*tip);
 if(bow)tangent(*bow);
 float a=(dx*normal.x+dz*normal.z)/(1.f+dx*fx);
 normal.x-=a*fx;
 normal.y-=a*fy;
 float length=std::sqrt(normal.x*normal.x+normal.y*normal.y+normal.z*normal.z);
 if(length>1.e-8f){
  normal.x/=length;normal.y/=length;normal.z/=length;
 }
}

template<class V> inline void apply(V &p,V &normal,V *tip=nullptr,V *bow=nullptr,bool calf=false){
 bool rear=p.z<0;
 if(p.y>=16.88f||p.y<=(rear?4.45f:5.52f)||std::fabs(p.z)<7.f)return;
 float x=std::fabs(p.x),side=p.x<0?-1.f:1.f;
 if(x<2.f||x>9.f)return;
 if(calf&&(!rear||p.y>=16.38f||p.z<=-27.f))return;
 auto section=[&](float y){return calf?tarsus(y,side):at(y,rear);};
 Section a=section(p.y),lo=section(p.y-.015f),hi=section(p.y+.015f);
 float tx=side*(hi.dx(x)-lo.dx(x))/.030f;
 float tz=(hi.dz(p.z)-lo.dz(p.z))/.030f;
 p.x+=side*a.dx(x);
 p.z+=a.dz(p.z);
 // Tangent vectors follow the local Jacobian and normals its inverse
 // transpose. This keeps the original roots, comb and overlap together.
 auto tangent=[&](V &v){
  v.x+=a.ax*v.x+tx*v.y;
  v.z+=a.az*v.z+tz*v.y;
 };
 if(tip)tangent(*tip);
 if(bow)tangent(*bow);
 normal.x/=1.f+a.ax;
 normal.z/=1.f+a.az;
 normal.y-=tx*normal.x+tz*normal.z;
 float length=std::sqrt(normal.x*normal.x+normal.y*normal.y+normal.z*normal.z);
 if(length>1.e-8f){
  normal.x/=length;normal.y/=length;normal.z/=length;
 }
 if(calf&&side>0.f)leftMetatarsus(p,normal,tip,bow);
}
template<class Surface,class Groom> inline void tarsals(Surface &points,Groom &locks){
 for(auto &v:points)if(v.part==0&&v.p.z<0.f)
  apply<decltype(v.p)>(v.p,v.n,nullptr,nullptr,true);
 for(auto &h:locks)if(h.root.z<0.f)apply(h.root,h.n,&h.delta,&h.bow,true);
}
template<class Surface,class Groom> inline void finish(Surface &points,Groom &locks){
 // Material zero is the fur-bearing skin. Keep all leather pads and nails.
 for(auto &v:points)if(v.part==0)shank::apply(v.p,v.n);
 for(auto &h:locks)shank::apply(h.root,h.n,&h.delta,&h.bow);
}
}
