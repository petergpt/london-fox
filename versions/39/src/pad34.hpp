#pragma once
#include "lip27.hpp"

namespace pad34 {
using lip27::Offset;
// Closed-mouth profiles measured relative to the eyes in model cm.
// The visible underside arches laterally around each canine socket.
float line(float z){
 return k(z,{{2.3f,-5.942f},{3.3f,-5.808f},{4.12f,-5.687f},{4.73f,-5.563f},
  {5.28f,-5.444f},{5.83f,-5.278f},{6.16f,-5.142f},{6.51f,-4.963f},
  {6.74f,-4.812f},{6.91f,-4.627f},{7.1f,-4.28f}});
}
V warp(V p,float turn){
 float x=fabsf(p.x),z=p.z,y=p.y;
 float butt=smooth(2.57f,4.29f,z)*smooth(7.01f,6.625f,z);
 float toe=smooth(5.77f,6.7f,z);
 float pad=smooth(.535f+.14f*toe,.755f+.117f*toe,turn)*smooth(-4.15f,-4.66f,y);
 float belly=line(z)+(.099f+.047f*toe)*x*x;
 float gap=belly-y;
 float corner=smooth(.90f,1.43f,x)*smooth(5.02f,4.35f,z)*smooth(2.53f,4.19f,z);
 float curved=mix(0.f,clamp(gap,-.084f,.315f),pad*butt);
 float taper=smooth(2.9f,4.16f,z)*smooth(6.26f,5.32f,z)*smooth(.59f,.734f,turn)*smooth(.965f,.721f,turn);
 float front=bell((z-6.84f)/.129f)*smooth(-4.34f,-4.749f,y);
 float pinch=-.032f*taper*p.x;
 // Preserve the final lip seam and the enamel clearance on both sides.
 float keep=smooth(6.896f,6.768f,z)*smooth(-4.483f,-4.839f,y)*smooth(.586f,.78f,turn);
 float side=smooth(6.54f,5.93f,z);
 float under=smooth(-4.845f,-5.36f,y);
 float shape=mix(keep,max(keep,under),side);
 constexpr float scale=.963f;
 V d=shape*scale*V(pinch,curved+.036f*front+.051f*corner*pad,-.011f*front);
 return d;
}
void shade(V p,bool jaw,V& c,float& ao){
 float x=fabsf(p.x),z=p.z,y=p.y;
 if(jaw){
  float hollow=smooth(5.9f,5.42f,z)*smooth(2.65f,4.4f,z)*smooth(-4.90f,-5.44f,y);
  float guard=bell((z-6.1f)/.7f)*smooth(-4.47f,-4.93f,y);
  float strip=bell((y+4.99f-.42f*(z-5.33f))/.174f)*smooth(4.2f,5.09f,z)*smooth(6.83f,6.33f,z);
  float lip=bell((y+4.721f-.195f*(z-6.7f))/.105f)*smooth(6.531f,6.793f,z);
  float lower=smooth(5.37f,6.42f,z)*smooth(-4.271f,-4.679f,y);
  float front=smooth(6.44f,6.87f,z)*smooth(-4.05f,-4.43f,y);
  float tip=smooth(6.51f,6.951f,z);
  float brown=smooth(5.71f,4.85f,z)*smooth(3.14f,4.2f,z);
  float adj=.059f*guard-.166f*hollow-.19f*strip-.13f*lip+.10f*lower-.31f*front;
  adj-=brown*.094f;
  c=mix(c,V(116,84,68),.36f*tip*(1-smooth(-4.42f,-4.79f,y)));
  ao=clamp1(ao*(1.f+adj));
  c=mix(c,c*V(1.053f,.947f,.874f),.55f*guard+.17f*hollow);
 }else{
  float under=smooth(-4.f,-4.409f,y)*smooth(.88f,1.34f,x)*smooth(4.23f,5.01f,z)*smooth(6.91f,5.97f,z);
  float black=smooth(6.71f,7.03f,z)*smooth(-3.60f,-4.23f,y)*bell(x/.25f);
  float zone=smooth(6.17f,6.842f,z)*smooth(-3.995f,-4.416f,y);
  float dip=smooth(-3.70f,-4.2f,y)*smooth(.42f,1.5f,x);
  ao=clamp1(ao*(1.f-.112f*under+.36f*black-.155f*zone*dip));
 }
}
void finish(V eyes){
 vector<Offset> offsets(pts.size());
 for(auto& chart:charts){
  bool jaw=chart.name=="Mandible";
  if(!jaw&&chart.name!="Mask")continue;
  const int row=chart.u+1;
  for(int j=0;j<=chart.v;j++)for(int i=0;i<row;i++){
   int id=chart.start+j*row+i;
   auto& a=pts[id];V p=a.p-eyes;
   if(p.z<2.09f||p.y> -3.39f||a.part==Interior)continue;
   if(a.part==Coat)shade(p,jaw,a.c,a.ao);
   if(!jaw||j==chart.v)continue;
   float u=fabsf(2.f*i/chart.u-1.f);
   V d=warp(p,u);
   offsets[id].step=d;a.p+=d;
  }
  if(!jaw)continue;
  for(int j=1;j<chart.v;j++)for(int i=0;i<row;i++){
   int id=chart.start+j*row+i;
   auto& a=pts[id];V p=a.p-eyes;
   if(p.z<2.35f||abs(2.f*i/chart.u-1.f)<.47f)continue;
   int k=id+(i==chart.u?1-chart.u:1),l=id+(i? -1:chart.u-1);
   V n=cross(pts[id+row].p-pts[id-row].p,pts[k].p-pts[l].p);
   if(len2(n)<1.e-14f)continue;
   n=norm(n);if(dot(n,a.n)<0)n=-n;
   float gain=smooth(.0f,.044f,len(offsets[id].step)+.29f*(len(offsets[k].step)+len(offsets[l].step)));
   offsets[id].turn=norm(mix(a.n,n,gain))-a.n;a.n+=offsets[id].turn;
  }
 }

 lip27::Attachment attach(offsets,eyes);
 for(auto& h:fur){
  if(h.root.z<eyes.z+1.98f||h.root.y>eyes.y-3.38f||fabsf(h.root.x)>3.8f)continue;
  int j=h.skin.j[0];
  bool jaw=j==Jaw||j==LowerLip||j==BuccalL||j==BuccalR;
  if(!jaw&&j!=Skull&&j!=LipL&&j!=LipR)continue;
  // Groom roots start 0.13 mm below the skin.
  V p=h.root-eyes+.013f*h.n;
  Offset d=attach(p);
  if(len2(d.step)>0.f){
   V n=norm(h.n+d.turn);
   h.root+=d.step+.013f*(h.n-n);
   h.n=n;
  }
  shade(p,jaw,h.c,h.ao);
  float x=fabsf(p.x),z=p.z,y=p.y;
  if(jaw){
   float lip=smooth(6.51f,6.909f,p.z)*smooth(-4.44f,-4.765f,p.y);
   h.delta.z-=.071f*lip;
   h.delta.y+=.041f*lip;
   float front=bell((z-6.799f)/.212f)*smooth(-4.53f,-4.86f,y);
   float side=bell((z-4.98f)/.676f)*smooth(-5.12f,-5.545f,y)*smooth(.619f,1.16f,x);
   h.delta*=1.f-.29f*front-.226f*side;
   h.bow*=1.f-.32f*front-.147f*side;
  }else{
   float edge=smooth(2.76f,3.89f,z)*smooth(6.9f,6.2f,z)*smooth(-3.952f,-4.33f,y)*smooth(1.38f,1.94f,x);
   float fringe=.67f*edge;
   h.delta+=fringe*V(.003f*sgn(p.x),-.069f-.056f*noise(p*19.f),-.082f);
   h.bow+=fringe*V(.028f*sgn(p.x),-.014f,.014f);
  }
 }
}

// Shorter hairs curl over the lip. The longer cream undercoat starts
// behind that fold and turns to run down the throat.
void grow(V eyes){
 for(const auto& ch:charts){
  bool jaw=ch.name=="Mandible";
  if(!jaw&&ch.name!="Mask")continue;
  int m=ch.u+1;
  auto add=[&](int a,int b,int c,int seed){
   auto &A=pts[a], &B=pts[b], &C=pts[c];
   V mid=(A.p+B.p+C.p)/3.f-eyes;
   if(mid.z<(jaw?3.31f:4.21f)||mid.y> -3.641f||fabsf(mid.x)>2.64f)return;
   if(jaw && mid.y> -4.228f)return;
   Random dice{hash32(367u*seed+126402571u)};
   float area=.50f*len(cross(B.p-A.p,C.p-A.p));
   int samples=int(area*groomQuality*(jaw?1560.f:1320.f)+dice());
   for(int i=0;i<samples;i++){
    float x=dice(),y=dice();
    if(x+y>1.f){x=1-x;y=1-y;}
    float z=1-x-y;
    V o=A.p*x+B.p*y+C.p*z;
    V p=o-eyes;
    V n=norm(A.n*x+B.n*y+C.n*z);
    float w=fabsf(p.x),s=sgn(p.x),f=noise(p*V(8,8,5)),t=noise(p*V(19,20,11));
    float lift=dot(V(.36f*s,-.774f,.71f),n);
    float fringe=smooth(-4.12f,-4.69f,p.y+.048f*f);
    float top=smooth(-3.829f,-4.291f,p.y+.039f*t);
    float back=smooth(5.89f,4.83f,p.z)*smooth(3.15f,4.19f,p.z);
    float pad=smooth(4.91f,5.97f,p.z)*smooth(7.40f,7.058f,p.z);
    float belly=smooth(-4.30f-.66f*back,-4.84f-.52f*back,p.y+.081f*t);
    float near=smooth(6.161f,6.761f,p.z);
    float density;
    if(jaw){
     density=clamp1((.912f*pad+.535f*back)*(.14f+.86f*belly)+.493f*near*fringe);
     density*=smooth(.06f,.53f,lift);
    }else{
     float side=smooth(4.23f,5.45f,p.z)*smooth(7.71f,7.30f,p.z);
     density=top*side*smooth(.17f,.68f,lift)*smooth(.04f,.35f,w);
     if(n.y>-.10f&&n.z<.60f)continue;
    }
    if(density<dice())continue;
    Skin skin=rootSkin(A,B,C,x,y,z);
    const int j=skin.j[0];
    if(jaw?!(j==Jaw||j==LowerLip||j==BuccalL||j==BuccalR):!(j==Skull||j==LipL||j==LipR))continue;
    float a1=dice.pm(),a2=dice.pm(),q=dice.pm();
    V axis=jaw?V(.153f*p.x+.451f*f+.176f*q,-.64f-.334f*near,-1.f):
               V(s*(.33f+.27f*f+.156f*q),-.73f+.176f*f,-.64f-.165f*a1);
    axis=norm(proj(axis,n));
    if(len2(axis)<.8f)continue;
    float l=.096f+.022f*a1+.024f*f+.013f*t+.074f*dice()*dice();
    float exposure=smooth(.24f,.94f,belly+.059f*f+.04f*q);
    l*=jaw?.77f+.49f*exposure:.871f;
    if(jaw){
     float travel=smooth(6.49f,6.814f,p.z)*smooth(-4.50f,-4.791f,p.y);
     float seat=bell((p.z-6.13f)/.46f);
     l*=1.f-.25f*travel+.22f*seat;
     V t0=V(.24f*p.x+.20f*q,-.31f,-1.18f);
     axis=norm(mix(axis,t0,.73f*travel));
    }
    float height=.017f+.009f*a1+.006f*t+.027f*exposure;
    V delta=axis*l+height*n;
    if(jaw){
     float g0=smooth(-4.61f,-4.845f,p.y)*smooth(6.81f,6.33f,p.z);
     height+=g0*(.017f+.014f*a1+.013f*t);
    }
    V bend=n*(.012f+.006f*a2)+cross(n,axis)*(.016f*q+.014f*f);
    V base=mix(A.c*x+B.c*y+C.c*z,V(196,175,159),.35f);
    float value=.905f+.215f*q+.146f*f+.063f*t;
    float ao=A.ao*x+B.ao*y+C.ao*z;
    if(jaw){
     base=mix(base,V(218,195,170),.46f*exposure);
     if(dice()<.13f)value*=.64f;
     if(dice()<.076f)value*=1.24f;
     ao*=.75f+.25f*exposure;
     {
      float cream=smooth(4.11f,5.56f,p.z)*smooth(7.05f,6.43f,p.z)*smooth(-4.16f,-4.93f,p.y);
      base=mix(base,V(222,209,195),.48f*cream);
      float roll=smooth(5.644f,6.471f,p.z)*smooth(7.121f,6.744f,p.z);
      ao*=1.f+.149f*cream-.081f*roll;
     }
    }else{
     base=mix(base,V(183,163,149),.118f);
     ao*=.905f-.172f*top;
    }
    if(dot(delta,n)<.012f)delta+=n*(.012f-dot(delta,n));
    float width=.00687f+.00157f*a1+.00065f*t;
    fur.push_back({o-.005f*n,delta,bend,n,capped(base*max(.23f,value)),skin,width,clamp1(ao)});
   }
  };
  for(int j=1;j<=ch.v;j++)for(int i=1;i<=ch.u;i++){
   int a=ch.start+(j-1)*m+i-1;
   if(jaw&&fabsf((2.f*i-1)/ch.u-1)<.517f)continue;
   add(a,a+1,a+1+m,a*2);
   add(a,a+1+m,a+m,a*2+1);
  }
 }
}
}
