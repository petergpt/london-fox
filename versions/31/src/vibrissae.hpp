#pragma once
#include "geometry.hpp"

// C0262. The left profile at 750 locates the rows in the muzzle. Views
// at 0, 706, 1040, 1115 and 1175 constrain the fan and its downcurved tips.
// The lateral component and much of the far side are inferred.
namespace whiskers {
// Root coordinates, lateral extent, backward sweep, initial rise,
// terminal drop and base radius in model cm. Bow and turn modify the
// lateral and backward slopes. Wave is a small vertical offset in cm.
struct Guide {
 float z,y,spread,sweep,rise,fall,radius;
 float bow=0,turn=0,wave=0;
};
constexpr Guide guides[]={
 // Upper fan, the dark group crossing the patch on the cheek.
 {5.04f,-2.54f,4.90f,2.16f,2.37f,0.64f,.0136f, 0.02f,-0.02f,0.f},
 {4.65f,-2.68f,4.59f,5.36f,2.49f,1.11f,.0204f, 0.06f,0.20f,0.02f},
 {5.13f,-2.81f,3.66f,6.66f,2.26f,0.96f,.0207f, -0.10f,-0.05f,0.02f},
 {5.85f,-2.60f,3.95f,2.90f,2.05f,0.51f,.0145f, 0.01f,-0.16f,0.f},
 // Middle row, the longest dark shafts. The tips lie behind the eyes.
 {4.50f,-3.03f,4.46f,6.60f,2.18f,1.53f,.0206f, -0.12f,-0.07f,0.03f},
 {4.96f,-3.02f,3.79f,6.06f,2.13f,1.56f,.0215f, -0.03f,0.10f,0.01f},
 {5.47f,-2.88f,4.10f,6.14f,1.82f,1.28f,.0223f, 0.08f,-0.02f,0.f},
 {5.97f,-2.88f,4.61f,2.70f,1.22f,0.49f,.0151f, 0.14f,-0.20f,0.02f},
 // Lower, sparser arcs.
 {4.99f,-3.43f,2.88f,5.64f,1.79f,1.94f,.0164f, -0.08f,0.06f,0.f},
 {5.70f,-3.35f,2.32f,3.84f,1.16f,0.92f,.0145f, 0.02f,-0.08f,-0.01f},
 {6.13f,-3.30f,2.09f,2.38f,.57f,1.28f,.0090f},
 {5.34f,-3.82f,1.74f,1.92f,.24f,1.06f,.0086f},
 // Short feelers by the nose.
 {6.50f,-2.99f,1.41f,1.12f,.34f,.63f,.0105f},
 {6.57f,-3.25f,1.20f,.95f,.21f,.60f,.0093f},
 {6.45f,-3.70f,1.08f,.72f,-.19f,.48f,.0086f}
};

// Use the deformed mask from oral::palate, including its exact blend of
// skull and lip. The muzzle is a graph in (y,z) on its outer surface.
Point anchor(const Chart& ch,float side,float z,float y,float x=0){
 float best=1.e8f;
 int k=-1;
 for(int i=ch.start;i<ch.start+(ch.u+1)*(ch.v+1);i++){
  const auto &a=pts[i];
  if(a.part!=Coat || a.n.x*side<.20f)continue;
  float d=sq(a.p.z-z)+sq(a.p.y-y)+(x?sq(a.p.x-side*x):0.f);
  if(d<best){best=d;k=i;}
 }
 if(k<0||best>.08f)throw runtime_error("Whisker anchor outside facial mask");
 return pts[k];
}

void fan(Chart mask,float s){
 Random random{s>0?5236u:8373u};
 vector<V> sites;
 for(int i=0;i<16;i++){
  const bool brow=i==15;
  const bool forward=i==0||i==3||i==7;
  const Guide g=brow?Guide{-1.18f,1.53f,1.62f,0,0,0,.0086f}:guides[i];
  float y=g.y,z=g.z;
  if(s<0){
   y+=.057f*random.pm();z+=.096f*random.pm();
   if(forward){y+=.069f;z+=.21f;}
  }
  Point a=anchor(mask,s,z,y,brow?3.46f:0.f);
  if(!brow)sites.push_back(a.p);
  float spread=g.spread*(s<0?.94f:1.f)*(1+.033f*random.pm());
  float rear=g.sweep*(1+.043f*random.pm());
  float rise=g.rise*(s<0?.92f:1.f)+.058f*random.pm();
  float drop=g.fall*(s<0?1.18f:1.f)*(1+.083f*random.pm());
  float curve=.15f+.13f*random.pm()+g.bow;
  float turn=.10f+.14f*random.pm()+g.turn+(forward?.32f:0.f)+.28f*smooth(5.58f,6.65f,z);
  float wave=random.pm()*.065f+g.wave;
  float pigment=.47f*random.pm()+.53f;
  float r=g.radius*(1+.072f*random.pm());
  V base=mix(V(52,50,49),V(72,70,69),pigment);
  if(i==11||i==14)base=V(133,126,113);
  if(i>8)base=mix(base,V(115,108,95),.65f);
  if(i==0||i==3)base=mix(base,V(145,139,125),.74f);
  if(brow)base=V(111,78,55);
  V tip=mix(V(78,76,71),V(97,95,88),pigment);
  // Work in the measured neutral muzzle plane, then return to the skull.
  const Mat align=rx(-27);
  int n=i<12?11:9;
  tube(i<12?5:4,n,[&](float u){
   // First ring is buried. The second is centred on the surface vertex.
   float t=(n*u-1)/(n-1);
   if(abs(t)<1.e-6f)t=0;
   V delta;
   if(t<0)t*=.80f/max(1.f,sqrtf(sq(spread)+sq(rear)));
   if(brow)delta=V(s*spread*t,1.24f*t-.35f*sq(t),1.55f*t-1.17f*sq(t));
   else{
    float x=spread*t*(1+curve*(1-t));
    float back=rear*t*(1-turn*(1-t));
    float up=t*(rise-drop*t*t)+wave*sinf(t*tau);
    delta=align*V(s*x,up,-back);
   }
   t=max(0.f,t);
   // A little of the lip's turn carries into the loose end as it lifts.
   float pull=forward?.46f*smooth(0,.48f,t):.42f*smooth(0,.73f,t);
   Skin skin=brow?a.skin:blend(a.skin,Skin(s>0?LipL:LipR),pull);
   V color=mix(base,tip,smooth(.32f,1.f,t));
   // The viewer stores the vertices on a 1/256 cm lattice.
   // This floor keeps opposing tip edges from rounding to one point.
   float radius=max(.0052f,r*(1-.83f*powf(t,1.22f)));
   return make_pair(Point(a.p+delta,color,skin,Whisker),radius);
  });
 }
 // Small dark pits extend onto the short fur via its inherited occlusion.
 // Include the last few pores whose shafts disappear into the pale pad.
 for(V p:{V(0,-3.3f,6.93f),V(0,-3.78f,5.97f),V(0,-2.65f,6.15f)})
  sites.push_back(anchor(mask,s,p.z,p.y).p);
 for(int j=mask.start;j<mask.start+(mask.u+1)*(mask.v+1);j++){
  auto &a=pts[j]; V p=a.p;
  if(a.part!=Coat || p.z<3.08f || p.y> -2.12f || p.y< -4.08f || s*p.x<1.32f)continue;
  float pore=0;
  for(V v:sites){
   V d=p-v;
   pore=max(pore,expf(-sq(d.x/.126f)-sq(d.y/.077f)-sq(d.z/.098f)));
  }
  float bed=bell((p.z-4.37f)/.96f)*bell((p.y+2.92f+.084f*(p.z-4.37f))/.295f);
  bed*=smooth(3.08f,3.57f,p.z)*(.87f+.22f*noise(5.f*p));
  a.ao*=1-.33f*pore-.36f*bed*(1-pore);
 }
}
}
void vibrissae(){
 label="Vibrissae";
 // Keep chart dimensions and triangle order, including the following body's
 // strand seeds and muscle binding. A copied chart survives vector growth.
 for(int side:{1,-1}){
  auto it=find_if(charts.begin(),charts.end(),[&](const Chart& ch){
   return ch.name=="Mask" && pts[ch.start+(ch.v/2)*(ch.u+1)+ch.u/2].p.x*side>0.f;
  });
  if(it==charts.end())throw runtime_error("Missing facial mask");
  whiskers::fan(*it,float(side));
 }
}
