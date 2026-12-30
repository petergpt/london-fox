#pragma once
#include "geometry.hpp"
// C0262. Coordinates are relative to the line through the pupils.
// Point pairs describe one side of a coronal section, from ridge to palate.
struct Section{float z,top,bx,by,wx,wy,cx,cy,lx,ly,floor;};
const Section skullSection[]={
 {-12.65f,.12f,.09f,0,.12f,-.1f,.08f,-.4f,.05f,-.7f,-.8f},
 {-12,2.35f,1.6f,1.9f,2.4f,.1f,2,-2.8f,1.6f,-4.4f,-4.8f},
 {-10.5f,3.45f,3.13f,2.7f,4.39f,.13f,4.32f,-3.3f,3.07f,-5.5f,-6.45f},
 {-8.4f,4.13f,3.2f,3.35f,5.03f,.42f,5.19f,-3.23f,3.8f,-5.76f,-6.83f},
 {-6.1f,4.39f,3.7f,3.44f,5.43f,.69f,5.65f,-2.33f,4.1f,-5.26f,-6.48f},
 {-4.1f,4.24f,3.61f,3.37f,5.46f,1.05f,5.48f,-2.18f,4.18f,-4.63f,-5.88f},
 {-2.7f,3.78f,3.59f,2.81f,5.20f,.47f,5.01f,-1.94f,3.71f,-4.26f,-5.13f},
 {-1.4f,3.05f,3.14f,2.02f,4.67f,.0f,4.47f,-1.7f,3.4f,-4.28f,-4.59f},
 {-.38f,2.18f,2.58f,1.36f,3.78f,-.32f,3.95f,-1.89f,3.13f,-4.35f,-4.45f},
 {.53f,1.25f,1.7f,.73f,2.74f,-.63f,3.47f,-2.16f,2.94f,-4.25f,-4.39f},
 {1.32f,.53f,1.31f,.02f,2.09f,-.91f,2.96f,-2.47f,2.72f,-4.16f,-4.34f},
 {2.1f,-.13f,1.16f,-.47f,1.79f,-1.23f,2.53f,-2.6f,2.51f,-4.1f,-4.26f},
 {3.12f,-.72f,1.12f,-1.03f,1.61f,-1.78f,2.37f,-2.72f,2.28f,-4.23f,-4.38f},
 {4.36f,-1.1f,1.05f,-1.37f,1.52f,-2.09f,2.29f,-2.98f,2.18f,-4.55f,-4.56f},
 {5.70f,-1.51f,1.0f,-1.73f,1.49f,-2.28f,2.22f,-3.21f,1.97f,-4.43f,-4.5f},
 {6.63f,-1.86f,1.01f,-2.14f,1.44f,-2.42f,1.99f,-3.28f,1.74f,-4.18f,-4.24f},
 {7.14f,-2.15f,1.f,-2.42f,1.42f,-2.67f,1.69f,-3.3f,1.48f,-4.03f,-4.19f},
 {7.5f,-2.34f,.73f,-2.54f,1.17f,-2.95f,1.26f,-3.41f,1.02f,-3.92f,-4.02f},
 {7.72f,-2.54f,.53f,-2.67f,.74f,-3.04f,.81f,-3.33f,.56f,-3.71f,-3.73f},
 {7.79f,-3.05f,.14f,-3.08f,.21f,-3.22f,.14f,-3.36f,.1f,-3.51f,-3.56f}
};
constexpr float eyeDist=2.855f, eyeR=1.29f;
V eyePole(float s){return {s*eyeDist,0,0};}
const Mat eyeFlat=rx(-27);
V eyeFront(float s){return eyeFlat*V(.54f*s,0,.841665f);}
V eyeAcross(float s){return eyeFlat*V(.841665f*s,0,-.54f);}
V eyeUp(){return eyeFlat*V(0,1,0);}
V eyeCenter(float s){return eyePole(s)-eyeFront(s)*eyeR;}
const V hinge(0,-2.43f,-2.7f);
V earCenter(float s){return {4.10f*s,2.46f,-4.81f};}
V earFlex(float s){return {6.16f*s,6.85f,-4.95f};}
struct EyeCoords{float u,v,d;};
EyeCoords uvEye(V p,float s){
 V d=p-eyePole(s);
 return {dot(d,eyeAcross(s)),dot(d,eyeUp()),dot(d,eyeFront(s))};
}
float distEye(float u,float v){return sqrtf(sq(u/1.22f)+sq((v-.144f*u)/.79f));}
V fromEye(float s,float u,float v,float d){
 return eyePole(s)+u*eyeAcross(s)+v*eyeUp()+d*eyeFront(s);
}
float orbit(float u,float v){
 float r=distEye(u,v);
 return -.05f-.37f*min(r*r,1.4f)+.34f*smooth(1.f,1.86f,r)-.095f*u+.12f*smooth(0,.6f,v);
}
// Markings in the alignment of the first frame. A second projection from the
// left cheek keeps the white ruff on the same anatomical line in profile.
struct Pelt {V color;Fur fur;float ao=1;};
Pelt face(V p){
 float s=sgn(p.x),x=fabs(p.x),z=p.z;
 V front=rx(27)*V(x,p.y,z);
 float y=front.y;
 auto [u,v,d]=uvEye(p,s);
 float r=distEye(u,v),socket=smooth(-1.6f,-.2f,d);

 float jit=.17f*noise(p*1.3f)+.083f*noise(p*4.7f)+.04f*noise(p*11.5f);
 float border=k(x,{{0,-5.3f},{1.21f,-4.35f},{1.82f,-3.74f},{2.25f,-2.8f},{2.77f,-2.05f},{4.2f,-1.36f},{5.45f,-.42f},{6.2f,.32f}});
 float sideBorder=k(z,{{-12,-2.1f},{-8,-1.76f},{-5,-1.51f},{-3,-1.81f},{-1,-1.85f},{.7f,-1.91f},{2.3f,-2.37f},{4.1f,-2.39f},{7.4f,-2.19f}});
 float dd=mix(y+.0f-border-.26f,p.y-sideBorder,smooth(.5f,-3.7f,z)*smooth(3.3f,4.9f,x));
 dd=mix(dd,p.y+2.f,smooth(-4.6f,-8.8f,z));
 float white=smooth(.21f,-.24f,dd+jit);
 float red=smooth(.24f,3.8f,x)*.52f+.43f*smooth(-.5f,-4.f,z);
 V coat=mix(V(155,78,40),V(185,92,46),red);
 coat=mix(coat,V(120,58,32),bell(x/2.03f)*bell((y-1.9f)/3));
 coat=mix(coat,V(117,68,44),.51f*bell((x-4.5f)/1.55f)*bell((y-.36f)/1.31f));
 coat=mix(coat,V(212,154,114),.82f*smooth(.1f,5.8f,z)*smooth(1.71f,.38f,x));
 coat=mix(coat,V(219,167,129),.45f*bell(x/.73f)*smooth(.19f,-3.5f,y));
 coat=mix(coat,V(109,60,35),.88f*bell((x-1.69f-.11f*(y+3))/ .48f)*bell((y+2.16f)/1.73f));
 coat=mix(coat,V(89,45,27),.68f*bell((x-2.87f)/1.38f)*bell((y-.06f)/1.05f)*smooth(-2,.1f,d));
 coat=mix(coat,V(42,28,24),smooth(1.48f,.8f,r)*socket);
 coat=mix(coat,V(187,122,80),.42f*bell((v-1.34f)/.49f)*bell((u-.55f)/1.87f)*socket);
 V cream=mix(V(237,237,231),V(204,206,196),smooth(3,-7,z)*.56f);
 cream=mix(cream,V(84,78,68),.65f*bell((z-3.6f)/1.45f)*bell((p.y+3.0f)/.37f)*smooth(1.56f,2.28f,x));
 cream=mix(cream,V(130,122,106),.5f*bell((x-3.9f)/.48f)*bell((y+2.55f)/.73f)*smooth(-4,-1,z));
 V c=mix(coat,cream,white);
 float freckles=noise(p*V(2.5f,6.f,2.f));
 c*=1+.065f*noise(p*.62f)+.059f*noise(p*1.72f)+.055f*noise(p*6.6f);
 c*=1.f-.42f*smooth(.44f,.77f,freckles)*smooth(2,4,z)*smooth(1.51f,2.03f,x)*white;
 float longhair=smooth(1.49f,-5.95f,z);
 float l=.165f+.232f*smooth(6.9f,1.f,z)+longhair*(.58f+.74f*white)+.238f*bell((x-4.56f)/1.1f);
 l*=1-.82f*smooth(1.65f,1.04f,r)*socket;
 l*=1-.67f*smooth(7.38f,7.8f,z);
 float tanOut=bell((z+1.f)/3.37f);
 V flow=V(s*smooth(.3f,3.f,x)*(.51f+.46f*tanOut),mix(.59f,-.54f,smooth(1.7f,4.9f,x))-.56f*white,-1.f);
 if(z>3)flow.y=.21f*bell(x/1.52f)-.22f*white;
 if(v<.05f && v>-1.8f)flow.y-=.32f*bell(u);
 float silver=.021f+.172f*bell((x-4.35f)/1.57f)*bell(y/2.31f)+.033f*smooth(.2f,4.f,y);
 Fur fur={flow,l,.28f+white*.08f,1.72f,.262f,silver*(1-white)};
 return {c,fur,1.f-.17f*bell((r-1.28f)/.54f)*socket};
}
V cranial(float t,float u){
 float q=t*(size(skullSection)-1);
 int i=min(int(size(skullSection))-2,int(q));
 auto sample=[&](int j){
  Section f=skullSection[clamp(j,0,int(size(skullSection))-1)];
  array<V,11> a={V(-f.lx,f.ly,f.z),V(-f.cx,f.cy,f.z),V(-f.wx,f.wy,f.z),V(-f.bx,f.by,f.z),V(0,f.top,f.z),V(f.bx,f.by,f.z),V(f.wx,f.wy,f.z),V(f.cx,f.cy,f.z),V(f.lx,f.ly,f.z),V(f.lx*.68f,f.floor,f.z),V(0,f.floor,f.z)};
  return curve(a,.40f+.6f*u);
 };
 V p=cubic(sample(i-1),sample(i),sample(i+1),sample(i+2),q-i);
 p.x*=sgn(u);
 return p;
}
void skull(){
 label="Mask";
 for(int side:{1,-1}){
  float s=side;
  patch(80,154,[&](float u,float t){
   V p=cranial(t,u);
   p.x*=s;
   auto [a,b,d]=uvEye(p,s);
   float e=distEye(a,b);
   float f=smooth(2.26f,1.25f,e)*smooth(-2.05f,-.68f,d)*smooth(.6f,1.84f,fabs(p.x));
   p+=eyeFront(s)*((orbit(a,b)-.20f-.68f*smooth(1.21f,.50f,e)-d)*f);
   p.y+=.21f*bell(p.x/.68f)*bell((p.z-6.6f)/1.2f)*smooth(-2.48f,-1.38f,p.y);
   p.x+=s*.14f*bell((p.z-5.42f)/1.72f)*bell((p.y+3.31f)/.66f)*smooth(1.5f,2.f,abs(p.x));
   float lip=smooth(.608f,.68f,u)*smooth(-2.5f,.25f,p.z);
   Skin skin(Skull,s>0?LipL:LipR,smooth(.417f,.675f,u)*smooth(-2.41f,2.2f,p.z));
   if(u>.85f)skin=blend(skin,Skin(Skull,s>0?LipR:LipL,skin.w[1]),.5f*smooth(.85f,1.f,u));
   Pelt a1=face(p); a1.color=mix(a1.color,V(55,33,28),smooth(.669f,.724f,u)*smooth(-2.3f,.14f,p.z));
   a1.fur.length*=1-lip;
   float cavity=smooth(.67f,.814f,u)*smooth(-6.51f,-3.31f,p.z);
   a1.fur.length*=1-cavity;
   a1.color=mix(a1.color,V(48,23,20),cavity);
   if(p.z<-2.8f && u>.688f){
    a1.fur.length*=smooth(-2.99f,-7.f,p.z);
    a1.color=mix(a1.color,V(68,31,29),smooth(.685f,.82f,u)*smooth(-6,-4,p.z));
   }
   a1.ao*=1-.25f*lip;
   return Point(p,a1.color,skin,Coat,a1.fur,a1.ao);
  },-side);
 }
}

#include "ocular.hpp"
void rhinarium(){
 label="Nose";
 sphere(80,48,[&](V a){
  V p=a*V(1.147f,.88f,.83f);
  p.x*=1+.097f*a.y-.08f*sq(a.y);
  p.y=spow(a.y,.85f)*.893f;
  p.z=spow(a.z,.76f)*.83f;
  float groove=bell(p.x/.068f)*smooth(-.04f,-.5f,p.y);
  float x=fabs(p.x),y=p.y;
  float h=y+.143f-(x-.46f)*.26f;
  float r=sqrt(sq((x-.56f)/.301f)+sq(h/.181f));
  float nare=smooth(1.06f,.62f,r)*smooth(0,.36f,a.z);
  float crease=bell((y+.14f-(x-.53f)*.51f)/.096f)*smooth(.6f,.83f,x)*smooth(-.1f,.64f,a.z);
  float bead=noise(p*24.f)*.013f+noise(p*47.f)*.005f;
  p*=1+bead;
  p.z+=(-.36f*nare+.06f*bell((r-1.21f)/.26f)-.085f*groove-.12f*crease)*smooth(-.1f,.25f,a.z);
  p.x+=.101f*sgn(a.x)*nare;
  V c=mix(V(26,23,21),V(38,36,34),smooth(0,.71f,y));
  c*=1+bead*17;
  c*=1.f-.84f*max(nare,crease)-.29f*groove;
  return Point(p+V(0,-2.61f,7.55f),c,Skull,Leather);
 });
 // Philtrum
 tube(8,9,[&](float t){return make_pair(V(0,-3.05f-.71f*t,7.758f+.056f*sinf(PI*t)),.077f-.039f*t);},Rim,Skull,V(76,52,40),{1,0,0});
}
#include "pinnae.hpp"
