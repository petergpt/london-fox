#pragma once
#include "coat.hpp"
// The original charts still seed the fur and anchor the lip weights.
// Finish them after the neutral muzzle warp. All distances in cm.
// Positive X is anatomical left, Z is measured towards the cheek.
namespace vibrissa31 {
struct Guide {
 // Lateral span, sweep, vertical arc, two horizontal bends and ripple.
 float x,z,rise,drop,curve,turn,flex,radius;
 int charcoal,tip;
 float follow; // Fraction of the upper lip rotation at the free end.
};
constexpr Guide leftFan[]={
 // The pale forward feelers are staggered above two much darker bundles.
 { 4.590f, 2.850f, 2.856f, 1.120f, 0.037f,-0.167f, 0.041f,0.0102f,144,180,0.560f},
 { 4.584f, 5.206f, 2.506f, 1.186f, 0.104f, 0.310f, 0.007f,0.0163f, 83,130,0.310f},
 { 4.434f, 6.702f, 2.302f, 1.024f, 0.190f, 0.105f,-0.010f,0.0197f, 60,128,0.353f},
 { 3.500f, 3.120f, 1.877f, 0.776f, 0.260f, 0.230f, 0.053f,0.0087f,139,186,0.650f},
 { 3.865f, 6.970f, 2.205f, 1.191f, 0.135f, 0.013f, 0.032f,0.0148f,105,140,0.470f},
 { 3.827f, 6.078f, 2.243f, 1.588f, 0.188f, 0.179f,-0.029f,0.0233f, 48,113,0.377f},
 { 4.094f, 6.072f, 1.858f, 1.367f, 0.129f, 0.036f, 0.013f,0.0224f, 57,129,0.354f},
 { 3.040f, 3.050f, 1.418f, 0.930f, 0.190f, 0.250f, 0.046f,0.0100f,122,164,0.710f},
 // Shorter, more flexible hairs on the ventral pad.
 { 3.350f, 5.450f, 1.726f, 1.430f, 0.296f, 0.128f, 0.018f,0.0155f, 80,142,0.744f},
 { 2.980f, 4.120f, 1.405f, 1.570f, 0.194f, 0.305f, 0.024f,0.0124f, 99,163,0.807f},
 { 1.860f, 2.460f, 0.800f, 1.030f, 0.220f, 0.370f, 0.023f,0.0084f,140,184,0.820f},
 { 1.490f, 1.840f, 0.270f, 0.920f, 0.230f, 0.290f, 0.016f,0.0070f,131,183,0.920f},
 { 1.490f, 1.620f, 0.370f, 0.630f, 0.174f, 0.170f, 0.014f,0.0068f,156,195,0.720f},
 { 1.080f, 1.190f, 0.060f, 0.680f, 0.211f, 0.236f, 0.016f,0.0056f,166,194,0.780f},
 { 0.910f, 0.790f,-0.220f, 0.580f, 0.227f, 0.190f, 0.012f,0.0065f,155,180,0.890f},
 // The last chart is the feeler above the eye.
 { 1.850f,-1.130f, 1.990f, 0.850f, 0.240f, 0.110f, 0.023f,0.0104f, 86,124,0.000f}
};
constexpr Guide rightFan[]={
 { 3.150f, 2.690f, 2.960f, 1.230f, 0.132f,-0.054f, 0.042f,0.0103f,127,145,0.585f},
 { 4.098f, 5.928f, 2.611f, 1.666f, 0.224f, 0.165f, 0.025f,0.0143f, 96,133,0.603f},
 { 3.909f, 6.578f, 2.544f, 2.124f, 0.145f, 0.031f, 0.042f,0.0173f, 77,119,0.704f},
 { 2.770f, 3.510f, 1.806f, 0.860f, 0.137f, 0.120f, 0.031f,0.0078f,127,146,0.668f},
 { 4.196f, 6.279f, 2.197f, 2.217f, 0.142f, 0.117f, 0.029f,0.0162f, 86,129,0.694f},
 { 3.927f, 5.420f, 2.077f, 1.971f, 0.211f, 0.112f, 0.006f,0.0208f, 61,106,0.732f},
 { 3.965f, 5.855f, 1.850f, 1.866f, 0.120f, 0.064f, 0.042f,0.0190f, 74,117,0.747f},
 { 2.470f, 2.580f, 1.330f, 1.080f, 0.120f, 0.204f, 0.032f,0.0085f,105,142,0.722f},
 { 2.340f, 5.280f, 1.228f, 2.063f, 0.216f, 0.045f, 0.047f,0.0131f, 79,146,0.825f},
 { 1.920f, 3.560f, 0.950f, 1.510f, 0.153f, 0.117f, 0.020f,0.0094f,117,155,0.858f},
 { 1.620f, 2.680f, 0.650f, 1.160f, 0.227f, 0.313f, 0.014f,0.0082f,137,159,0.791f},
 { 1.510f, 1.770f, 0.200f, 0.980f, 0.102f, 0.151f, 0.014f,0.0066f,141,176,0.945f},
 { 1.160f, 1.290f, 0.250f, 0.680f, 0.197f, 0.186f, 0.018f,0.0061f,141,174,0.757f},
 { 1.110f, 1.170f, 0.065f, 0.620f, 0.200f, 0.236f, 0.013f,0.0062f,145,184,0.801f},
 { 0.730f, 0.690f,-0.164f, 0.580f, 0.151f, 0.290f, 0.011f,0.0057f,158,177,0.849f},
 { 1.520f,-1.680f, 1.756f, 0.710f, 0.265f, 0.142f, 0.024f,0.0088f,104,142,0.000f}
};
struct Bed {
 vector<V> roots[2];
 bool includes(V q)const{
  return fabsf(q.x)>1.28f && fabsf(q.x)<2.89f && q.y< -2.16f && q.y> -4.13f && q.z>3.27f && q.z<6.70f;
 }
 float gate(V q)const{
  return smooth(1.28f,1.62f,fabsf(q.x))*smooth(2.89f,2.53f,fabsf(q.x))
        *smooth(-2.16f,-2.61f,q.y)*smooth(-4.13f,-3.78f,q.y)
        *smooth(3.27f,4.05f,q.z)*smooth(6.70f,6.21f,q.z);
 }
 // The pad swells outward. Each follicle has a shallow dimple and
 // a slightly longer, raised trailing edge where the short fur parts.
 V shift(V q,float* dark=nullptr,V* part=nullptr)const{
  if(!includes(q))return {};
  float rim=0,core=0;
  for(V a:roots[q.x<0]){
   V d=q-a;
   if(fabsf(d.z)>.66f||fabsf(d.y)>.32f)continue;
   float y=d.y-.035f*d.z;
   float g=sq(d.x/.31f)+sq(y/.134f)+sq((d.z+.037f)/.209f);
   float h=expf(-g);
   if(part&&h>rim)*part=h*V(0.f,9.f*y,5.6f*d.z);
   rim=max(rim,h);
   core=max(core,expf(-sq(d.x/.184f)-sq(y/.061f)-sq(d.z/.083f)));
  }
  float mound=bell((q.y+3.13f)/.81f)*bell((q.z-5.32f)/1.48f);
  float amount=gate(q);
  if(dark)*dark=core*amount;
  float rise=amount*(.033f*mound+.032f*rim-.022f*core);
  return rise*V(sgn(q.x),.13f*(q.y+3.19f),.12f*(q.z-4.65f));
 }
 V normal(V q,V n)const{
  V u=tangent(n),v=cross(n,u);
  auto slope=[&](V b){return b+100.f*(shift(q+.005f*b)-shift(q-.005f*b));};
  return norm(cross(slope(u),slope(v)));
 }
};
V attachment(const Chart& c){
 V a;
 for(int j=0;j<c.u;j++)a+=pts[c.start+c.u+1+j].p;
 return a/float(c.u);
}
void shaft(const Chart& c,V anchor,const Guide& g,float s,int id){
 const int stride=c.u+1;
 const Mat rest=rx(-27);
 const Skin skin=pts[c.start+stride].skin;
 auto bend=[&](float t){
  float x=g.x*t*(1.f+g.curve*(1.f-t));
  float z=-g.z*t*(1.f-g.turn*(1.f-t));
  float wave=g.flex*sinf(t*tau+id*.68f)*4.f*t*(1.f-t);
  float up=t*(g.rise-g.drop*powf(t,1.83f))+wave;
  return rest*V(s*x,up,z);
 };
 const V tangent0=norm(bend(.001f));
 for(int i=0;i<=c.v;i++){
  float t=max(0.f,float(i-1)/(c.v-1));
  // Concentrate the available cross sections near the curling tips.
  t+=0.280f*t*(1.f-t);
  V p=anchor+(i==0?-.145f*tangent0:bend(t));
  // Seat the underside of the cap inside the papilla even at full lift.
  if(i==0&&id!=15)p.x-=.022f*s;
  V tangent=norm(bend(min(1.f,t+.001f))-bend(max(0.f,t-.001f)));
  V u=norm(cross(V(0,1,0),tangent)),v=cross(tangent,u);
  // Studio stores the fine position residuals. A tapered tip can now
  // finish far below the old 1/256 cm lattice without collapsing.
  float tip=.00120f+.00046f*hashf(id+814);
  float r=mix(g.radius,tip,t*(.76f+.24f*t))*(1.f+.036f*bell(t/.10f));
  if(i==0)r*=.72f;
  float pale=smooth(.26f+.19f*hashf(id+918),1.f,t);
  float hue=mix(float(g.charcoal),float(g.tip),pale)+13.f*bell(t/.108f);
  float streak=.067f*sinf(12.3f*t+id*1.62f)*smooth(.09f,.65f,t);
  V col=hue*(1.f+streak)*V(1.02f,1.f,.955f);
  for(int k=0;k<=c.u;k++){
   float a=tau*float(k%c.u)/c.u;
   auto& pt=pts[c.start+i*stride+k];
   pt.n=u*cosf(a)+v*sinf(a);
   pt.p=p+r*pt.n;
   pt.c=col;
   // Leave the buried and anchor rings bound exactly like their skin.
   // The upper pad rolls far more than the long, stiff shafts during a
   // lick. The shorter ventral feelers travel further with the lip.
   if(id!=15&&i>1){
    Skin freeEnd(Skull,s>0?LipL:LipR,g.follow);
    pt.skin=blend(skin,freeEnd,smooth(0.f,.70f,t));
   }
  }
 }
}
void finish(V eyes){
 Bed bed;
 for(const auto& c:charts)if(c.name=="Vibrissae"){
  V q=attachment(c)-eyes;
  if(q.y<0)bed.roots[q.x<0].push_back(q);
 }
 int count[2]={};
 for(const auto& c:charts)if(c.name=="Vibrissae"){
  V a=attachment(c);int side=a.x<0;
  int id=count[side]++;
  if(id>=16)throw runtime_error("Unexpected whisker count");
  shaft(c,a+bed.shift(a-eyes),side?rightFan[id]:leftFan[id],side?-1.f:1.f,id);
 }
 for(const auto& c:charts)if(c.name=="Mask"){
  for(int i=c.start;i<c.start+(c.u+1)*(c.v+1);++i){
   auto& a=pts[i];
   V q=a.p-eyes;
   if(a.part!=Coat||!bed.includes(q))continue;
   a.n=bed.normal(q,a.n);
   float pit=0;
   a.p+=bed.shift(q,&pit);
   // Keep the irregular pale breaks between small ventral follicles.
   float rim=smooth(-3.04f,-3.42f,q.y)*smooth(4.50f,5.60f,q.z);
   a.ao+=.36f*rim*sqrtf(pit)*(1.f-a.ao);
   a.ao*=1.f-.074f*pit*(1.f-rim);
  }
 }
 for(auto& h:fur){
  V q=h.root-eyes;
  if(!bed.includes(q))continue;
  const int j=h.skin.j[0];
  if(j!=Skull&&j!=LipL&&j!=LipR)continue;
  V p=q+.013f*h.n;
  float pit=0;
  V part;
  h.root+=bed.shift(p,&pit,&part);
  h.n=bed.normal(p,h.n);
  h.delta*=1.f-.31f*pit;
  h.bow*=1.f-.22f*pit;
  // Sweep the local short coat away from each follicle.
  V away=proj(part,h.n)*bed.gate(p);
  h.delta+=.055f*away;
  h.bow+=.019f*away;
  float rim=smooth(-3.04f,-3.42f,p.y)*smooth(4.50f,5.60f,p.z);
  h.ao+=.29f*rim*sqrtf(pit)*(1.f-h.ao);
  h.ao*=1.f-.185f*sq(pit);
 }
}
}
