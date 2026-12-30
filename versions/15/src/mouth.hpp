#pragma once
#include "skull.hpp"
float occlusal(float z){return k(z,{{-5,-5.33f},{-2,-4.45f},{-.2f,-4.43f},{2.2f,-4.19f},{4.65f,-4.59f},{5.90f,-4.43f},{7.2f,-4.11f},{7.53f,-4.01f}});}
float jawWidth(float z){return k(z,{{-7,.032f},{-5,2.91f},{-2,3.36f},{-.2f,2.89f},{1.63f,2.36f},{4.1f,1.82f},{5.6f,1.55f},{6.86f,1.14f},{7.24f,.75f},{7.42f,.025f}});}
void jaw(){
 label="Mandible";
 patch(64,90,[&](float u,float v){
  float a=tau*(u-.5f),z=mix(-7.f,7.42f,v),w=jawWidth(z);
  float base=k(z,{{-7,-5.8f},{-5,-7.02f},{-2,-6.68f},{0,-6.23f},{3.4f,-5.79f},{5.1f,-5.53f},{6.49f,-5.04f},{7.19f,-4.68f},{7.42f,-4.23f}});
  float top=occlusal(z)+.107f+smooth(3,-3,z)*.96f;
  float h=spow(cosf(a),.61f),x=spow(sinf(a),.71f)*w;
  V p(x,mix(base,top,.5f+.5f*h),z);
  float mouth=smooth(.148f,.38f,h+.11f*smooth(3,-2,z));
  V c=mix(V(194,187,170),V(221,214,201),smooth(-1,5,z));
  c=mix(c,V(54,36,27),mouth);
  c=mix(c,V(128,61,53),smooth(.4f,.77f,h));
  float weight=smooth(-6,-2,z);
  return Point(p,c,Skin(Skull,Jaw,weight),h>.21?Interior:Coat,Fur{{sgn(x)*.44f,-.67f,-1},(.25f+.51f*smooth(5,-2,z))*(1-mouth),.27f,1.1f,.17f},.68f+.19f*smooth(-2,6,z));
 },-1,true);
 // The cheek membrane spans the ramus and the maxilla.
 for(int side:{-1,1}){
  float s=side;
  patch(40,18,[&](float u,float v){
   float z=mix(-5.41f,2.02f,u);
   float r=mix(jawWidth(z)*.80f,3.45f-1.08f*u,v)+.27f*sinf(v*PI);
   V p(s*r,mix(occlusal(z)-.34f,occlusal(z)+.78f,v),z-.94f*sinf(PI*v)*u);
   float lip=smooth(.63f,.88f,u);
   return Point(p,mix(V(180,172,151),V(52,29,24),lip),Skin(Jaw,Skull,v),Coat,Fur{{s*.15f,-.5f,-1},.5f*(1-lip)},.75f);
  },-side);
 }
 // Replace the open gap between the posterior arcades with a deep buccal cavity.
 patch(48,20,[&](float u,float v){
  float x=2*u-1,z=.69f+1.04f*powf(abs(x),3);
  V p(x*2.14f,-4.51f+1.03f*v,z-.18f*sinf(v*PI));
  return Point(p,V(67,29,27)*(.83f+.27f*noise(p*4.05f)),Skin(Jaw,Skull,v),Interior);
 });
}
void dentition(){
 label="Dentition";
 for(int lo:{0,1}){
  float e=lo?1.f:-1.f;
  int j=lo?LowerArcade:UpperArcade;
  // Soft palate and gum ridges cover the tooth roots through the full gape.
  if(!lo)patch(36,55,[&](float u,float v){
   float z=mix(-2.1f,7.51f,v),a=2*u-1;
   float x=a*k(z,{{-2,2.95f},{2,2.4f},{5.68f,1.95f},{7.f,1.39f},{7.51f,.5f}});
   float y=occlusal(z)+.054f+.29f*(1-a*a)+.057f*sinf(9*z);
   return Point(V(x,y,z),V(83,37,30),Skull,Interior);
  });
  for(int side:{-1,1}){
   tube(12,44,[&](float t){
    float z=mix(-1.3f,7.30f-lo*.20f,t);
    float width=k(z,{{-1.3f,2.35f},{1.04f,2.03f},{4.1f,1.63f},{5.9f,1.43f},{6.66f,1.22f},{7.15f,.88f},{7.43f,.12f}});
    V p(side*max(.06f,width-lo*.395f),occlusal(z)-e*.011f,z);
    return make_pair(Point(p,(lo?V(149,67,61):V(72,36,31))*(1.f+.105f*noise(p*4.f)),lo?LowerArcade:UpperArcade,Tongue),.191f+.019f*sinf(z*8));
   });
  }
  for(int side:{-1,1}){
   float s=side;
   auto tooth=[&](float x,float z,float h,float r,float curveZ){
    V start(x*s,occlusal(z)-e*(lo?.072f:.175f),z);
    tube(12,8,[&](float t){
      V p=start+V(s*(.055f*t+.035f*sinf(PI*t)),e*h*t,-curveZ*t*t);
      float radius=r*powf(1.f-t+.0003f,h>1?.74f:.43f);
      return make_pair(Point(p,mix(V(187,153,118),V(247,240,221),smooth(.04f,.49f,t)),j,Teeth),radius);
    },{1,0,0});
   };
   for(int i=0;i<3;i++)tooth(.13f+.253f*i,7.39f-.07f*sq(i)-.23f*lo,.505f+.024f*i,.133f,.055f);
   tooth(lo?.958f:1.338f,lo?6.39f:6.21f,lo?1.24f:1.70f,lo?.187f:.190f,.29f);
   for(int i=0;i<7;i++){
     float z=5.14f-.79f*i;
     tooth((lo?1.22f:1.50f)+.115f*i,z,(lo?.561f:.328f)+.169f*bell((i-4)/1.23f),.173f+.112f*bell((i-4)/1.76f),.088f);
   }
  }
 }
 label="Tongue";
 patch(42,52,[&](float u,float v){
  float a=tau*u,z=mix(-4.f,6.75f,v);
  float w=k(v,{{0,.37f},{.13f,1.78f},{.45f,1.44f},{.77f,1.07f},{.93f,.863f},{.99f,.41f},{1,.01f}});
  float x=spow(sinf(a),.91f)*w;
  float f=cosf(a);
  V p(x,occlusal(z)+.105f+.049f*bell((z-1)/2)+.424f*f-.142f*bell(x/.071f)*max(0.f,f)+.028f*noise({x*3,0,z*4}),z);
  auto skin=blend(Skin(TongueBase,TongueMid,smooth(.12f,.61f,v)),Skin(TongueTip),smooth(.57f,.9f,v));
  V c=mix(V(93,35,37),V(193,90,92),smooth(-2,6,z));
  c*=1-.40f*bell(x/.093f)+.176f*noise(p*6.1f)+.092f*noise(p*11);
  return Point(p,c,skin,Tongue);
 },-1,true);
}
void vibrissae(){
 label="Vibrissae";
 Random rng{74001};
 for(int side:{1,-1}){
  float s=side;
  for(int i=0;i<12;i++){
   float f=rng(),r=rng(),z=4.16f+f*2.5f;
   V p((2.13f-.405f*f*f)*s,-2.734f-r*.92f,z);
   float l=2.61f+rng()*3.84f;
   V mid=p+V(s*l*.51f,1.16f-1.01f*r,-l*(.44f-.53f*f));
   V end=p+V(s*l,(1.51f-3.49f*r)+rng.pm()*.57f,-l*(1.01f-.89f*f));
   V c=i%6==4?V(176,163,142):V(51,41,32);
   tube(5,11,[&](float u){return make_pair(bez(p,mid,end,u),.015f*(1-u*.91f));},Whisker,Skin(Skull,s>0?LipL:LipR,.74f),c);
  }
  for(int i=0;i<4;i++){
   float r=rng();
   V p(3.34f*s,1.f+r*.62f,-1.f);
   tube(4,9,[&](float u){return make_pair(p+V(s*(1.7f+2*r)*u,2.46f*u-.53f*u*u,2.7f*u-2*u*u),.011f*(1-.96f*u));},Whisker,Skull,V(67,43,27));
  }
 }
}
void buildHead(){skull();eyes();rhinarium();pinnae();jaw();dentition();vibrissae();}
Pose testHead(float yaw,float pitch,float roll,float opening=0,float blink=0){
 Pose pose;
 Xf head{rz(roll)*ry(yaw)*rx(pitch),{}};
 for(auto &x:pose)x=head;
 auto jawOpen=about(hinge,rx(opening));
 pose[Jaw]=head*jawOpen;
 float tuck=1-smooth(1,22,opening);
 pose[UpperArcade]=head*Xf{Mat{},V(0,1.51f*tuck,-.28f*tuck)};
 pose[LowerArcade]=pose[Jaw]*Xf{Mat{},V(0,-.25f*tuck,-.79f*tuck)};
 for(int i=TongueBase;i<=TongueTip;i++)pose[i]=pose[Jaw];
 for(int side:{-1,1}){
  float s=side;
  pose[s>0?LipL:LipR]=head*Xf{{},V(.174f*s,.377f,-.08f)*smooth(4,57,opening)};
  for(int up:{1,-1}){
   int j=up>0?(s>0?LidUL:LidUR):(s>0?LidLL:LidLR);
   Mat basis=eyeFlat*ry(s*32.684f);
   pose[j]=head*about(eyeCenter(s),basis*rx(blink*up*23.35f)*basis.transpose());
  }
 }
 return pose;
}
