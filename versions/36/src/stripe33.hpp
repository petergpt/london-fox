#pragma once
#include "skull.hpp"
#include "coat.hpp"

namespace stripe33 {
// Work in centimetres on the undeformed coat. Sample each lock
// partway along its tangent so the markings follow the swept fur.
// Only the pigment of the existing strands is changed.
inline void refine(Strand& h,V eyes){
 if(h.skin.j[0]!=Skull)return;
 V root=h.root-eyes;
 if(fabsf(root.x)<1.8f||root.y< -4.8f||root.y>3.37f||root.z< -7.2f||root.z>3.74f)return;
 for(int i=1;i<4;i++)if(h.skin.w[i]>0){
  int j=h.skin.j[i];
  if(j!=Skull && j!=LipL && j!=LipR && j!=Nape)return;
 }
 V p=root+proj(.54f*h.delta+.36f*h.bow,h.n);
 float x=fabsf(p.x),y=p.y,z=p.z,s=sgn(p.x);
 auto [u,rise,d]=uvEye(p,s);
 float v=rise-.144f*u;
 float zone=smooth(1.85f,2.41f,x)*smooth(-6.3f,-4.8f,z)*smooth(3.25f,2.27f,z)
           *smooth(-4.71f,-3.97f,y)*smooth(2.95f,1.84f,y)
           *smooth(1.3f,1.61f,distEye(u,rise))*smooth(1.76f,2.31f,len(root-eyeCenter(s)))
           *smooth(1.56f,2.26f,len(root-earCenter(s)));
 if(zone<=.001f)return;
 // Distance back along each cheek, measured in the XZ plane.
 float arc=.482f*(x-3.6f)-.876f*z;
 V c=h.c;
 float pale=smooth(.29f,.118f,(c.x-c.z)/(c.x+c.z+12.f))*smooth(64,105,c.y);
 float tuft=noise(p*V(3.5f,7.3f,4.2f));
 float fine=noise(root*38.4f);
 float inner=smooth(1.88f,.11f,arc)*smooth(-2.6f,-1.83f,y);
 float skirt=smooth(.06f,-.81f,v)*smooth(2.54f,1.22f,u);
 float lower=skirt*smooth(-2.47f,-1.93f,y);
 float brow=smooth(.28f,1.17f,v)*smooth(1.94f,.37f,u);
 // The lower left orbit carries warmer copper guard hairs.
 // On the right, russet scallops into the leading edge of the white fan.
 float chestnut=(1.f-pale)*lower*(.68f+.32f*inner);
 V rich=s>0?V(.125f,.124f,.106f):V(.083f,.042f,.008f);
 c+=c*(chestnut*rich+.044f*brow*V(.96f,1.f,.94f));
 float scallop=skirt*bell((y+2.13f+.069f*tuft)/.258f)*bell((arc+.63f)/1.58f);
 if(s<0)c=mix(c,V(158,86,46)*(.97f+.15f*fine),scallop*pale*.258f);

 // Pale guard hairs sweep outward around the brow.
 float rim=smooth(.46f,1.42f,u)*smooth(4.41f,2.85f,u);
 float arch=v+.294f*(u-2.f);
 float spray=rim*bell((arch-1.086f+.12f*tuft)/1.20f)*smooth(-1.49f,-.69f,y);
 float cells=noise({u*5.08f,(v+.075f*u)*11.02f,5.91f*z});
 float sprayRoot=noise(root*V(7.78f,13.14f,8.19f));
 float cluster=smooth(.155f,.476f,cells+.29f*sprayRoot+.17f*fine);
 float length=len(h.delta);
 float guard=smooth(.102f,.243f,length)*smooth(.96f,.312f,length);
 float burst=.48f*spray;
 c*=1.f-.086f*burst*(1.f-cluster);
 c=mix(c,V(248,218,175)*(.98f+.109f*fine),burst*cluster*(.147f+.661f*guard));

 // The ivory fan is palest behind the cheek and has a few
 // broken rows of smoky tips, especially on the left side.
 float fan=smooth(-1.86f,-2.65f,y)*smooth(.06f,1.27f,arc)*smooth(5.24f,4.29f,arc);
 float drift=noise({p.x*3.75f,y*8.56f,z*3.44f});
 float mottling=noise({arc*3.96f,9.76f*(y-.094f*z),p.x*4.21f});
 float lowerRow=bell((y+3.33f+.09f*(z+1.18f)+.125f*tuft)/.186f)*bell((arc-.96f)/.66f);
 float backRow=bell((y+3.02f+.17f*(z+2.96f)+.164f*tuft)/.279f)*bell((arc-3.14f)/.95f);
 float band=bell((y+3.42f)/.88f)*bell((arc-2.92f)/2.1f);
 float ash=smooth(.061f,.467f,drift+.44f*mottling+.17f*tuft+.12f*fine);
 float dark=smooth(.116f,.49f,mottling+.16f*tuft-.21f*fine);
 constexpr float detail=.232f;
 float ticks=detail*fan*(ash*((s>0?.88f:.29f)*lowerRow+.85f*backRow)+.32f*band*dark);
 float rear=smooth(.74f,2.35f,arc);
 float fair=fan*pale*(.39f+.72f*rear)*(.94f+.43f*drift);
 // The right fan turns back to russet sooner at the heel of the jaw.
 if(s<0)fair*=smooth(4.66f,3.34f,arc);
 c+=(s>0?V(18,19,21):V(17,20,23))*fair;
 c=mix(c,V(54,55,49)*(.95f+.21f*fine),clamp1(ticks));
 h.c=capped(mix(h.c,c,zone));
}
}
