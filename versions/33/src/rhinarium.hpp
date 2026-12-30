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
 // The right opening is a little taller. Both rims pinch towards the slit.
 float hand=sgn(l)*smooth(.26f,.53f,theta)*smooth(.433f,.237f,y);
 float a=(theta-.539f-.006f*hand)/(.295f+.006f*hand);
 float axis=-.005f-.105f*a+.046f*sq(clamp(a,-1.f,1.f))+.011f*hand;
 float height=.226f-.013f*clamp(a,-1.f,1.f)-.011f*hand;
 float d=(y-axis)/height;
 // The hanging tip of the wing interrupts the lateral end of the oval.
 float fold=bell((a-.815f)/.608f)*bell((d-.331f)/.735f);
 float r=sqrtf(a*a+d*d)+(.447f-.023f*hand)*fold;
 float entry=smooth(1.09f,.59f,r);
 float ridge=bell((r-1.17f)/.285f);
 float turn=.211f*bell((r-.58f)/.228f)-.112f*bell((r-.966f)/.173f);
 // A short narrow seam continues up and around the outside of the ala.
 float lateral=smooth(.51f,.84f,theta)*smooth(1.82f,1.39f,theta);
 float hook=bell((theta-.945f)/.198f);
 float line=-.143f+.304f*smooth(.934f,1.711f,theta)-.049f*hook+.019f*hand;
 float g=(y-line)/(.057f+.005f*hand+.043f*bell((theta-.823f)/.29f));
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
 float roll=(.142f+.038f*hook)*slit*(1-entry)-.018f*wing;
 x-=roll*sinf(phi);z-=roll*cosf(phi);
 V p(sgn(l)*x,y,z);
 float grain=.85f*relief(p*10.6f)+.294f*noise(p*23.f);
 float light=smooth(-.29f,.74f,y);
 p+=norm(p)*(.0048f*grain*(1-trough));
 // Flatten the sidewalls below the broad upper pad. The ala curls back
 // into the crescent cut, with a small hollow above the lateral corner.
 float wall=smooth(.71f,1.19f,x)*smooth(-.44f,.19f,z);
 float notch=bell((y-line-.018f)/.211f)*bell((theta-1.31f)/.39f);
 p.x*=1.f-wall*(.019f*bell((y-.018f)/.322f)+.039f*notch);
 float shoulder=smooth(.325f,.71f,x)*smooth(.08f,.471f,z);
 float hollow=bell((y-.409f-.04f*sgn(l))/.199f)*bell((x-.727f)/.309f);
 p.z-=shoulder*((.024f+.006f*sgn(l))*hollow+.041f*notch
             +.046f*bell((y+.349f)/.225f)*smooth(.45f,1.f,x));
 // The outer wings hang slightly below the central shell.
 float flange=smooth(.328f,.891f,x)*smooth(-.35f,.219f,z);
 p.y-=flange*(.094f*bell((y+.337f)/.379f)+.036f*bell((y-.245f)/.39f));
 p.y-=.035f*bell((p.x+.356f)/.307f)*smooth(.556f,.808f,y)*smooth(-.078f,-.321f,p.x);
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
