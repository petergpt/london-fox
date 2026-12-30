#pragma once
#include "geometry.hpp"
#include "union.hpp"
#include "pelage.hpp"
// Neutral bind pose. World space in centimetres, +Z towards the muzzle.
const V EYES{0,36.3f,36.41f};
const V PELVIS{0,31.3f,-16.7f},SCAP{0,30.3f,15.9f},BRUSH{0,32.2f,-22.7f};
const array<V,6> foreBind={V(4.2f,33.05f,13.0f),V(5.05f,26.55f,16.9f),V(5.2f,17.53f,11.52f),V(4.62f,4.58f,15.87f),V(4.55f,1.58f,17.f),V(4.55f,1.28f,19.14f)};
const array<V,5> rearBind={V(4.54f,31.3f,-16.7f),V(5.48f,21.84f,-9.46f),V(5.45f,10.98f,-20.85f),V(5.f,1.54f,-19.78f),V(5.f,1.27f,-17.76f)};
constexpr float tailLength=39.f;
V flipSide(V p,float s){p.x*=s;return p;}
void coatTone(Point &a,float scatter=1.f){
 float patches=noise(.55f*a.p), mottling=noise(1.23f*a.p),g=noise(3.24f*a.p);
 a.c*=1+(.107f*patches+.082f*mottling+.052f*g)*scatter;
 a.fur.length*=1+.11f*patches+.09f*mottling;
}
V copper(180,88,39),tawny(160,78,39),darkrusset(112,58,35),charcoal(33,30,28),pearl(212,210,197);
struct RibSection { float y,z,w,h,k,angle,t;};
const RibSection trunk[]={
 // Centre, transverse radius, dorsal/ventral radii, ring pitch, spine weights
 {29.7f,-24.3f,.14f,.2f,.23f,0,0},
 {29.69f,-23.88f,2.55f,2.77f,3.1f,0,0},
 {30.2f,-22.4f,4.23f,4.91f,5.65f,0,0},
 {30.8f,-20.02f,5.45f,6.42f,7.63f,0,0},
 {31.07f,-16.4f,6.f,6.91f,8.08f,0,0},
 {31.05f,-12.1f,5.71f,6.52f,7.61f,-2,.55f},
 {30.81f,-8.46f,5.72f,6.04f,7.19f,-4,1.12f},
 {30.04f,-4.34f,6.14f,6.19f,7.72f,-5,1.51f},
 {29.4f,0,6.67f,6.36f,8.74f,-5,1.9f},
 {29.07f,4.12f,6.95f,6.82f,9.48f,-1,2.25f},
 {29.07f,8.46f,6.83f,7.10f,9.92f,4,2.66f},
 {29.18f,12.f,6.49f,7.22f,9.77f,8,3.f},
 {29.58f,15.6f,6.08f,6.83f,9.38f,14,3.43f},
 {30.49f,18.16f,5.83f,6.35f,8.31f,20,4.f},
 {31.91f,20.72f,5.50f,5.81f,7.51f,24,4.67f},
 {33.17f,22.97f,5.14f,5.32f,6.38f,27,5.24f},
 {34.13f,25.49f,4.80f,4.92f,5.86f,27,5.88f},
 {35.f,28.55f,4.24f,4.43f,5.05f,13,6.64f},
 {35.66f,30.18f,2.52f,2.39f,3.51f,0,6.98f},
 {35.9f,31.3f,.01f,.01f,.02f,0,7}
};
Skin chainSkin(int start,int end,float t){
 t=clamp(t,0.f,float(end-start));int i=min(end-start-1,int(t));float u=t-i;
 return Skin(i+start,i+start+1,mix(u,u*u*(3-2*u),.46f));
}
void torso(){
 label="Torso";
 patch(96,144,[&](float u,float v){
  float ss=v*(size(trunk)-1);int i=min(int(ss),int(size(trunk))-2);
  float a=tau*u,dy=cosf(a),dx=sinf(a);
  auto ctrl=[&](int j){
   auto r=trunk[clamp(j,0,int(size(trunk))-1)];
   float y=(dy>0?r.h:r.k)*dy;
   float x=dx*r.w*(1-.119f*max(-dy,0.f)-.018f*dy);
   return V(x,r.y+cosf(r.angle*rad)*y,r.z-sinf(r.angle*rad)*y);
  };
  V p=cubic(ctrl(i-1),ctrl(i),ctrl(i+1),ctrl(i+2),ss-i);
  float t=mix(trunk[i].t,trunk[i+1].t,ss-i);
  float s=sgn(dx),ax=abs(dx),z=p.z,abx=abs(p.x);
  Skin w=chainSkin(Hips,Skull,t);
  float sleeve=smooth(2.9f,5.63f,abx)*bell((z-14.15f)/4.80f);
  float blade=smooth(24.4f,31.1f,p.y);
  if(sleeve>.001f)w=blend(w,Skin(s>0?FLArm:FRArm,s>0?FLBlade:FRBlade,blade),.52f*sleeve);
  float rear=smooth(2.78f,5.54f,abx)*bell((z+16.85f)/5.51f)*smooth(33,26,p.y);
  w=blend(w,s>0?HLThigh:HRThigh,.45f*rear);
  float saddle=smooth(8,-15,z),bib=smooth(12,25,z);
  float jit=.13f*noise(p*.73f)+.064f*noise(p*2.51f)+.033f*noise(p*6);
  float ruff=smooth(13.3f,22.74f,z);
  float cut=k(z,{{-24,-.85f},{-19,-.48f},{-11,-.47f},{-4,-.68f},{6,-.76f},{14,-.72f},{19,-.69f},{22,-.48f},{24.12f,-.18f},{28,.08f}});
  float white=smooth(.092f,-.07f,dy-cut+jit);
  float dorsal=smooth(.48f,1,dy);
  V coat=mix(copper,tawny,.43f*bell((z-4)/6.f)+.31f*dorsal);
  float grey=smooth(3,-12,z)*(.62f+.26f*dy)+.27f*bell((z-8)/3.8f)*smooth(.43f,.96f,dy);
  coat=mix(coat,V(145,99,74),grey);
  coat=mix(coat,V(131,64,33),.39f*bell((z-16.f)/1.81f)*smooth(.22f,.8f,dx*s));
  coat=mix(coat,V(154,75,40),.53f*smooth(18,26,z)*dorsal);
  V pale=mix(V(180,175,157),V(223,225,217),bib);
  pale=mix(pale,V(127,122,110),.38f*bell(abx/2.15f)*bib+.26f*bell((z+6)/4.3f));
  float silver=.033f+(.37f+.09f*noise(p*.55f))*saddle+.033f*dorsal;
  V c=mix(coat,pale,white);
  float l=1.08f+.49f*saddle+.19f*dorsal+.46f*white+ruff*(.41f+.76f*white);
  V flow=V(dx*(.64f-.21f*dy),-.58f*ax-.51f*white,-1);
  flow+=V(dx*.21f,-.28f,.41f)*smooth(11,18,z);
  flow+=V(-s*.34f,-.49f,-.05f)*white*ruff;
  flow+=V(s*.23f,-.24f,0)*bell((z+15.f)/3.47f)*ax;
  float ao=1-.24f*bell((z+16)/4.f)*smooth(.0f,-.43f,dy)-.21f*bell((z-13)/3.6f)*smooth(.0f,-.5f,dy);
  p.z+=2.71f*smooth(17.5f,27.36f,p.z);
  Point out(p,c,w,Coat,Fur{flow,l,.27f+.13f*ruff,.79f,.288f+.087f*grey,silver*(1-white)},ao);
  coatTone(out);return out;
 },-1,true);
}

struct Limb {float x,y,z,width,back,front,angle,t;};
// Muscle envelope sweeps down from scapular fan, kinks at the olecranon,
// narrows to the carpus and rolls forward onto a distinct set of toe pads.
const Limb front[]={
 {3.79f,35.51f,12.83f,.03f,.05f,.05f,0,0},
 {4.08f,34.43f,12.99f,1.78f,2.6f,2.89f,0,0},
 {4.40f,32.16f,13.68f,2.65f,4.1f,4.24f,0,.08f},
 {4.55f,29.01f,14.49f,3.02f,4.31f,5.06f,0,.40f},
 {4.87f,26.49f,14.91f,2.86f,4.47f,4.66f,-5,.86f},
 {5.1f,24.37f,14.32f,2.71f,4.19f,4.29f,-11,1},
 {5.15f,21.78f,13.07f,2.42f,3.09f,3.83f,-10,1.15f},
 {5.11f,19.01f,12.18f,2.21f,2.46f,3.17f,-3,1.31f},
 {5.2f,17.47f,11.98f,1.97f,2.38f,2.98f,3,1.56f},
 {5.25f,15.58f,12.56f,1.78f,2.18f,2.75f,7,1.89f},
 {5.04f,13.13f,13.54f,1.46f,1.72f,2.19f,13,2},
 {4.85f,10.27f,14.36f,1.20f,1.54f,1.59f,13,2},
 {4.72f,7.71f,15.10f,1.12f,1.39f,1.28f,10,2.09f},
 {4.67f,5.9f,15.58f,1.18f,1.32f,1.22f,7,2.26f},
 {4.62f,4.49f,15.91f,1.30f,1.47f,1.26f,12,2.54f},
 {4.58f,3.42f,16.28f,1.26f,1.39f,1.42f,20,2.96f},
 {4.53f,2.32f,16.96f,1.45f,1.54f,1.59f,29,3.26f},
 {4.56f,1.31f,17.67f,1.39f,1.15f,1.55f,19,3.84f},
 {4.55f,.81f,17.97f,.24f,.15f,.14f,1,4}
};
const Limb rear[]={
 {3.1f,36.78f,-17.55f,.05f,.05f,.05f,0,0},
 {3.54f,35.62f,-17.50f,1.76f,3.25f,3.56f,0,0},
 {4.17f,33.4f,-16.85f,2.83f,5.38f,4.72f,0,0},
 {4.42f,30.7f,-16.31f,3.22f,6.13f,5.28f,0,0},
 {4.61f,27.85f,-15.69f,3.37f,6.33f,6.61f,2,0},
 {4.99f,25.13f,-14.54f,3.05f,6.54f,6.83f,3,.04f},
 {5.21f,22.22f,-13.71f,2.75f,5.50f,6.16f,4,.29f},
 {5.45f,20.35f,-13.1f,2.60f,4.41f,4.17f,-5,.62f},
 {5.57f,18.48f,-13.65f,2.22f,3.24f,3.26f,-16,.93f},
 {5.57f,16.93f,-14.82f,2.05f,2.66f,2.68f,-27,1},
 {5.60f,14.87f,-16.86f,1.62f,2.22f,1.94f,-32,1.05f},
 {5.54f,12.46f,-19.05f,1.30f,1.75f,1.46f,-24,1.16f},
 {5.46f,10.80f,-20.53f,1.24f,1.85f,1.43f,-9,1.36f},
 {5.38f,9.52f,-20.86f,1.26f,1.63f,1.49f,-1,1.63f},
 {5.33f,8.27f,-20.71f,1.08f,1.18f,1.22f,1,1.87f},
 {5.28f,5.45f,-20.29f,.96f,1.16f,1.12f,4,2},
 {5.06f,3.44f,-20.06f,1.13f,1.25f,1.17f,9,2.20f},
 {5.f,2.12f,-19.56f,1.31f,1.37f,1.52f,22,2.54f},
 {5.02f,1.2f,-18.98f,1.26f,1.17f,1.5f,19,2.86f},
 {5.f,.77f,-18.82f,.25f,.1f,.14f,1,3}
};
void paw(float s,bool hind){
 int joint=hind?(s>0?HLFoot:HRFoot):(s>0?FLFoot:FRFoot),toe=joint+1;
 V p=flipSide(hind?rearBind[3]:foreBind[4],s);
 float wi=hind?.91f:1;
 label=string(hind?"Hind paw ":"Forepaw ")+(s>0?"L":"R");
 sphere(30,20,[&](V q){
  V a=p+V(q.x*wi*(1.59f+.22f*q.z),spow(q.y,.87f)*1.28f-.1f,1.06f+q.z*2.48f);
  a.y=max(.12f,a.y-.11f*q.z);
  float white=smooth(-.18f,-.71f,q.y);
  Point v(a,mix(V(39,32,29),V(58,46,41),white),Skin(joint,toe,.33f*smooth(.21f,.98f,q.z)),Coat,Fur{{q.x,-.73f,1.f},.36f,.24f,.9f,.19f});
  coatTone(v);return v;
 });
 blob(V(p.x,.39f,p.z+.99f),V(1.36f*wi,.38f,1.46f),V(44,33,30),joint,Leather,20,12);
 for(int i=0;i<4;i++){
  float o=i-1.5f,dk=fabs(o)/1.5f;
  V toeP=V(p.x+o*.91f*wi,1.03f,p.z+3.56f-.61f*dk-.075f*o*s);
  sphere(16,12,[&](V q){
   V a=toeP+V(q.x*.613f*wi,spow(q.y,.84f)*.875f,1.24f*q.z);
   a.x+=o*.083f*q.z;
   Point v(a,mix(V(26,23,23),V(51,40,32),q.y*.5f+.5f),toe,Coat,Fur{{q.x,-.6f,.89f},.24f,.24f,1,.19f});
   coatTone(v);return v;
  });
  blob(V(toeP.x,.331f,toeP.z+.11f),V(.487f*wi,.33f,.84f),V(57,43,43),toe,Leather,12,8);
  tube(9,8,[&](float t){
   V q=toeP+V(.123f*t*o,.06f-.67f*t*t,.83f+t*.903f);
   return make_pair(q,.169f*powf(1.0001f-t,.61f));
  },Claw,toe,V(64,51,39));
 }
 if(!hind){
  blob(V(p.x-s*1.07f,5.41f,p.z-1.37f),{.41f,.86f,.49f},charcoal,joint-1,Coat,12,9);
  tube(7,6,[&](float t){return make_pair(V(p.x-s*(1.31f+.21f*t),5.24f-.81f*t,p.z-1.53f+.26f*t*t),.14f*(1.06f-t));},Claw,joint-1,V(71,59,49),{1,0,0});
 }
}
template<size_t N>void leg(const Limb (&rings)[N],int side,bool hind){
 label=string(hind?"Hind leg ":"Foreleg ")+(side>0?"L":"R");
 int start=hind?(side>0?HLThigh:HRThigh):(side>0?FLBlade:FRBlade);
 float s=side;
 patch(45,96,[&](float a,float b){
  float g=b*(N-1);int i=min(int(N)-2,int(g));float t=g-i;
  float x=sinf(a*tau),z=cosf(a*tau);
  auto ctrl=[&](int j){
   auto r=rings[clamp(j,0,int(N)-1)];
   // The short black fur contributes to the visible thickness of the
   // pastern. At the carpus its measured width is ~3.5 proxy cm.
   float boot=hind?0.f:smooth(2.1f,5.6f,r.y)*smooth(16.6f,11.3f,r.y);
   float depth=z*(z>0?r.front:r.back)*(1+.135f*boot);
   float y=r.y+depth*sinf(r.angle*rad);
   float offset=hind?k(y,{{0,0},{2,0},{10.12f,.86f},{21.53f,.31f},{31.3f,0},{37,0}}):0.f;
   return V(s*(r.x+x*r.width*(1+.174f*boot)),y+offset,r.z+depth*cosf(r.angle*rad));
  };
  V p=cubic(ctrl(i-1),ctrl(i),ctrl(i+1),ctrl(i+2),t);
  float j=mix(rings[i].t,rings[i+1].t,t);
  Skin w=chainSkin(start,start+(hind?3:4),j);
  if(hind)w=blend(w,Hips,smooth(25,35,p.y)*.88f);
  else w=blend(w,Chest,smooth(29,35,p.y)*.72f);
  float y=p.y;
  float jitter=.21f*noise(p*1.9f)+.093f*noise(p*5.f);
  float inner=smooth(.06f,-.66f,x+.16f*z+.52f*jitter);
  float pale=inner*smooth(8,14,y);
  float dark=hind?smooth(16.f,7.f,y+2.8f*x+1.45f*z+jitter*5):smooth(22.f,11.f,y-2.9f*z+2.92f*x+jitter*4);
  float f=smooth(9.54f,5.f,y);
  V c=mix(mix(copper,darkrusset,smooth(25,14,y)),charcoal,max(dark,f));
  if(hind){
   c=mix(c,V(143,96,68),smooth(21,31,y));
   pale+=.63f*bell((x+.17f)/.62f)*smooth(.52f,.93f,z)*bell((y-20.5f)/5.7f);
  }else{
   pale+=smooth(.47f,.96f,z)*smooth(20,32,y)*.56f;
  }
  c=mix(c,mix(V(165,161,148),pearl,smooth(9,23,y)),clamp1(pale));
  float silver=hind?(.31f+.062f*jitter)*smooth(17,30,y):.042f*smooth(11,25,y);
  float l=hind?k(y,{{0,.22f},{8,.33f},{12,.44f},{17,.78f},{23,1.62f},{31,1.47f}}):k(y,{{0,.22f},{10,.32f},{15,.52f},{24,.82f},{31,1.37f}});
  V flow=V(x*s*.21f,-1.f,-.28f-.49f*smooth(19,29,y));
  if(hind)flow.z+=.29f*bell((y-29)/3.f);
  float ao=1-.22f*inner*smooth(7,20,y)-.058f*bell((y-10)/2.9f);
  Point out(p,c,w,Coat,Fur{flow,l,.246f+.051f*inner,.77f,.203f+.15f*silver,silver},ao);
  coatTone(out);return out;
 },-side,true);
 // Paws are added with the distal articulations below.
}
void brush(){
 label="Brush";
 patch(54,120,[&](float u,float t){
  float x=sinf(tau*u),y=cosf(tau*u);
  float w=k(t,{{0,.88f},{.047f,2.61f},{.14f,2.91f},{.32f,3.27f},{.49f,3.39f},{.72f,3.05f},{.84f,2.40f},{.94f,1.28f},{1,.03f}});
  V rest(x*3,y*3,t*39);
  float sway=noise(rest*V(.71f,.63f,.26f));
  float streak=noise(rest*V(1.42f,1.42f,.42f));
  float end=smooth(.68f,1.f,t);
  float under=smooth(.14f,-.81f,y+.15f*streak);
  float side=1.f-y*y;
  w*=1+.048f*sway+.029f*streak+end*(.134f*sway+.05f*streak);
  V p=BRUSH+V(x*w,y*w*1.024f,-tailLength*t+1.83f*smooth(.101f,0,t));
  // Dark wool underneath, grizzled sides. White rises in two fingers from
  // the distal end and breaks into individual locks.
  float d=t+.031f*sway+.016f*streak-.044f*y;
  float black=smooth(.28f,.87f,d+.057f*streak+.14f*under);
  V c=mix(V(125,78,46),V(107,61,34),smooth(-.2f,.66f,y)*.44f);
  c=mix(c,V(63,48,37),under);
  c=mix(c,mix(V(46,44,40),V(25,23,23),under),black);
  c=mix(c,V(37,32,28),.78f*bell((d-.14f)/.052f)*smooth(.43f,.94f,y));
  float frost=smooth(.844f,.898f,d+.046f*cosf(2*tau*u+.69f)+.032f*streak);
  c=mix(c,V(207,216,211),frost);
  float l=k(t,{{0,1.09f},{.12f,2.29f},{.51f,3.73f},{.76f,3.45f},{.92f,2.39f},{1,1.28f}});
  V flow=V(y*.12f+.14f*sway,-x*.11f-.149f,-1.f);
  float ash=.013f+.112f*side*smooth(-.71f,.15f,y)*(.93f-.54f*black)+.071f*bell((t-.075f)/.18f);
  Skin link=blend(Skin(Hips),chainSkin(Brush0,Brush11,12*t-.39f),smooth(.0f,.097f,t));
  Point out(p,c,link,Coat,Fur{flow,l,.339f+.065f*sway,.97f,.265f,ash*(1-frost)},1-.19f*under);
  coatTone(out);return out;
 },1,true);
}
void buildFox(){
 buildHead();pigment();faceMarkings();
 for(auto& v:pts){
  if(v.p.z<-6.5f && v.skin.j[0]==Skull){
   float w=smooth(-6.5f,-12.16f,v.p.z);
   v.skin=blend(v.skin,Nape,w*.53f);
  }
  v.p+=EYES;
 }
 for(int side:{1,-1}) {paw(side,false);paw(side,true);}
 brush();
 size_t surfaceStart=pts.size();
 muscle::build([]{
  torso();
  for(int s:{1,-1}){leg(front,s,false);leg(rear,s,true);}
 });
 for(size_t i=surfaceStart;i<pts.size();i++)pelage::body(pts[i]);
}

void readMuscles(const char* path){
 ifstream input(path,ios::binary);
 uint32_t header[4];
 input.read((char*)header,sizeof(header));
 if(!input||header[0]!=0x534b4e32 || header[1]!=pts.size() || header[2]>header[1] || header[3]>capacity)
  throw runtime_error("Soft tissue weights do not match this mesh");
 jointCount=header[3];
 for(size_t i=header[2];i<pts.size();i++){
  V test;Skin &s=pts[i].skin;
  input.read((char*)&test,sizeof(V));
  input.read((char*)s.j.data(),4);
  input.read((char*)s.w.data(),16);
  if(len2(test-pts[i].p)>1.e-8f)throw runtime_error("Rebuild the skin graph for this geometry");
  if(*max_element(s.j.begin(),s.j.end())>=jointCount)throw runtime_error("Invalid muscle index");
 }
 if(!input)throw runtime_error("Incomplete weights file");
}

