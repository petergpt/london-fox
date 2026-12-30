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
template<class V> inline void apply(V &p,V &normal,V *tip=nullptr,V *bow=nullptr){
 bool rear=p.z<0;
 if(p.y>=16.88f||p.y<=(rear?4.45f:5.52f)||std::fabs(p.z)<7.f)return;
 float x=std::fabs(p.x),side=p.x<0?-1.f:1.f;
 if(x<2.f||x>9.f)return;
 Section a=at(p.y,rear),lo=at(p.y-.015f,rear),hi=at(p.y+.015f,rear);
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
}
template<class Surface,class Groom> inline void finish(Surface &points,Groom &locks){
 // Material zero is the fur-bearing skin. Keep all leather pads and nails.
 for(auto &v:points)if(v.part==0)shank::apply(v.p,v.n);
 for(auto &h:locks)shank::apply(h.root,h.n,&h.delta,&h.bow);
}
}
