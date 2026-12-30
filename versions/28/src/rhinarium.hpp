#pragma once
#include "geometry.hpp"

// C0262, skull-local centimetres. Both vestibules, the lateral slits and the
// centre cleft are part of one surface. The seam lies under the bridge fur.
namespace nasal {
const V centre(0,-2.61f,7.55f);
// Tiny cells on the nose surface. The narrow boundary between nearby
// random seeds forms the shallow depression separating two cells.
float relief(V p){
 int x=floorf(p.x),y=floorf(p.y),z=floorf(p.z);
 float nearest=8.f,second=8.f;
 for(int dz=z-1;dz<=z+1;dz++)for(int dy=y-1;dy<=y+1;dy++)for(int dx=x-1;dx<=x+1;dx++){
  uint32_t key=hash32(dx*362503u+dy*195907u+dz*281237u);
  V cell=V(dx,dy,dz)+V(.11f)+V(hashf(key),hashf(key+1),hashf(key+2))*.78f;
  float d=len2(p-cell);
  second=min(second,max(d,nearest));nearest=min(nearest,d);
 }
 return smooth(.01f,.294f,second-nearest)-.5f;
}
Point skin(float u,float v){
 // Concentrate the mesh on the rolled edges of the two openings.
 float l=2*u-1,t=2*v-1;
 float theta=PI*abs(l)*(.46f+.54f*sq(sq(l)));
 float b=1.57065f*t*(.606f+.394f*t*t);
 float h=sinf(b), y=.893f*spow(h,.85f);
 theta=mix(theta,PI*abs(l),smooth(.62f,.93f,abs(h)));
 float a=(theta-.539f)/.295f;
 float axis=-.005f-.105f*a+.046f*sq(clamp(a,-1.f,1.f));
 float height=.226f-.013f*clamp(a,-1.f,1.f);
 float d=(y-axis)/height;
 // The hanging tip of the wing interrupts the lateral end of the oval.
 float fold=bell((a-.81f)/.64f)*bell((d-.38f)/.71f);
 float r=sqrtf(a*a+d*d)+.43f*fold;
 float entry=smooth(1.09f,.59f,r);
 float ridge=bell((r-1.17f)/.285f);
 float turn=.211f*bell((r-.58f)/.228f)-.112f*bell((r-.966f)/.173f);
 // A short narrow seam continues up and around the outside of the ala.
 float lateral=smooth(.51f,.84f,theta)*smooth(1.82f,1.39f,theta);
 float line=-.148f+.30f*smooth(.87f,1.76f,theta)-.027f*bell((theta-.87f)/.14f);
 float g=(y-line)/(.049f+.046f*bell((theta-.82f)/.32f));
 float slit=bell(g)*lateral;
 float wing=bell((g-1.72f)/1.67f)*lateral;
 float trough=max(entry,slit);
 float phi=theta+turn*(theta-.539f);
 y+=turn*(y+.005f);
 h=spow(y/.893f,1/.85f);
 float width=1.201f*(1+.083f*h-.044f*h*h-.092f*smooth(.38f,.96f,-h));
 float ring=sqrtf(max(1.e-8f,1.f-h*h));
 float x=width*sinf(phi)*ring;
 float z=.83f*spow(cosf(phi)*ring,.76f);
 // Lower the central pad into the philtrum. Preserve the crown at the
 // tongue's contact points and keep the forward contour of the septum.
 float front=smooth(-.15f,.45f,z);
 float groove=bell(x/.062f)*smooth(.285f,-.265f,y)*smooth(-.885f,-.78f,y)*front;
 float septum=bell((x-.178f)/.139f)*bell((y+.136f)/.238f)*front;
 z+=.041f*septum-.069f*groove;
 y+=.019f*groove;
 float inset=.354f*entry+.051f*bell(r/.54f)-mix(.036f,.009f,smooth(-.07f,.21f,y))*ridge-.021f*fold;
 x-=.231f*inset;
 z-=inset;
 float roll=.125f*slit*(1-entry)-.026f*wing;
 x-=roll*sinf(phi);z-=roll*cosf(phi);
 V p(sgn(l)*x,y,z);
 float grain=.85f*relief(p*10.6f)+.294f*noise(p*23.f);
 float light=smooth(-.29f,.74f,y);
 p+=norm(p)*(.0048f*grain*(1-trough));
 V c=mix(V(26,25,24),V(32,34,34),light);
 c*=1+.169f*grain+.055f*noise(p*7.f)-.24f*groove;
 float ao=.945f-.597f*trough-.118f*groove;
 ao-=.105f*smooth(.65f,.91f,y);
 // A satin transition towards the fur. Seen in profile the glossy patch
 // ends near the edge of the nostril, well before the bridge.
 ao-=.226f*smooth(.466f,.232f,z)*smooth(.06f,.32f,y);
 return Point(centre+p,c,Skull,Leather,{},ao);
}

// Under the nose, occlude the pale fibres beside the cleft. The central
// lip already has its own dark pigment. Only the mask receives this shadow.
void muzzleShade(){
 for(const auto& ch:charts)if(ch.name=="Mask"){
  for(int i=ch.start;i<ch.start+(ch.u+1)*(ch.v+1);i++){
   Point& a=pts[i];V p=a.p;
   if(p.z<7.11f || p.y> -2.76f)continue;
   float width=.501f+.245f*smooth(-4.08f,-3.14f,p.y);
   float shadow=bell(p.x/width)*smooth(7.11f,7.71f,p.z)*smooth(-2.76f,-3.34f,p.y);
   a.ao*=1-.928f*shadow*smooth(.05f,.158f,abs(p.x));
  }
 }
}

void philtrum(){
 // The muzzle narrows into the dark lip. Its thin central furrow rides
 // with the two lip controls and vanishes under the nose during a snarl.
 label="Philtrum";
 patch(20,18,[](float u,float v){
  float a=2*u-1,edge=a*a,w=.285f-.098f*v;
  float y=-3.18f-.78f*v+.046f*edge;
  float z=k(v,{{0,7.92f},{.35f,7.874f},{.62f,7.778f},{1,7.48f}});
  float groove=bell(a/.25f);
  z-=.039f*groove+.173f*edge;
  float rise=.594f*smooth(.05f,.69f,v);
  float left=rise*(.5f+.12f*a);
  V c=mix(V(34,28,26),V(121,104,84),smooth(.08f,.95f,edge));
  return Point(V(a*w,y,z),c,Skin(Skull,LipL,LipR,left,rise-left),Soft,{},.88f-.29f*groove);
 },-1);
}
}

void rhinarium(){
 label="Nose";
 patch(156,104,nasal::skin,1,true);
 nasal::muzzleShade();
 nasal::philtrum();
}

// The wet highlights reflect fixed sky openings. The recessed walls and the
// transition to fur are much less reflective. Input and output are display RGB.
V noseGloss(V c,V n,float ao,float px,Mat view){
 V ray=view.transpose()*refl({0,0,1},n);
 V h=norm(ray+V(0,0,1));
 float width=.245f/max(1.f,px);
 auto opening=[&](float x,float y,float dx,float dy){
  float a=sqrtf(dx*dx+width*width),b=sqrtf(dy*dy+width*width);
  return dx*dy/(a*b)*expf(-.5f*(sq(x/a)+sq(y/b)));
 };
 float sky=smooth(.012f,.198f,h.y);
 float bright=opening(h.x+.584f+.114f*(h.y-.175f),h.y-.18f,.093f,.145f);
 float soft=opening(h.x+.597f,h.y-.253f,.213f,.238f);
 float glint=opening(h.x-.49f,h.y-.135f,.034f,.048f);
 float wet=smooth(.693f,.947f,ao);
 return c*(1.15f-.23f*sky)+V(.81f,.946f,1.f)*(wet*(132*bright+52*soft+55*glint+5*sq(1-n.z))+15*sky*smooth(.48f,.93f,ao));
}
