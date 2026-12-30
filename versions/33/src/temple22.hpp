#pragma once
#include "skull.hpp"
#include "coat.hpp"

// All dimensions in neutral model cm from the midpoint between the eyes.
// Adjust existing guards only. No albedo, root, skin or width edits.
namespace temple22 {
inline void refine(Strand& h,V eye) {
 if(h.skin.j[0]!=Skull)return;
 for(int i=1;i<4;i++)if(h.skin.w[i]>0&&h.skin.j[i]!=Skull&&h.skin.j[i]!=Nape&&h.skin.j[i]!=LipL&&h.skin.j[i]!=LipR)return;
 const V p=h.root-eye;
 const float x=fabsf(p.x),y=p.y,z=p.z,s=sgn(p.x);
 if(z<=-8.34f||z>=1.96f||y<=-5.23f)return;
 const float L=len(h.delta);
 if(L<.091f)return;
 const float tuft=noise(3.7f*p),fibre=noise(18.6f*p);
 const float scatter=1.f+.15f*tuft+.16f*fibre;
 const float guard=.39f+.61f*smooth(.23f,.83f,L);
 V d{},b{};
 // Rounded crown beneath the ear bases. The rear guard row still
 // turns down before the moving nape.
 if(y>2.15f&&z<-.95f&&x<3.66f){
  float cap=smooth(2.15f,3.38f,y)*smooth(-8.34f,-6.46f,z)*smooth(-.95f,-4.15f,z)
           *smooth(3.66f,2.39f,x)*smooth(.40f,.78f,h.n.y);
  float ridge=.391f+.504f*bell((x-2.31f)/1.49f);
  float lift=cap*ridge*(.43f+.57f*guard)*scatter;
  d+=V(.076f*s*smooth(0,.86f,x),1.f,.04f)*lift;
  b+=V(0,.14f,.01f)*lift;
 }
 // Short central forehead guards fill the break over the bridge.
 if(x<1.9f&&z> -2.32f&&y>0){
  float front=smooth(1.9f,.83f,x)*smooth(0,1.29f,y)
             *smooth(-2.32f,-.8f,z)*smooth(1.96f,.54f,z);
  d+=h.n*(.179f*front*scatter*smooth(.19f,.46f,L));
 }
 if(x>2.56f&&z> -6.74f&&y<2.21f){
  float flank=smooth(2.56f,3.24f,x)*smooth(-6.74f,-4.74f,z)*smooth(1.96f,1.06f,z)
              *smooth(2.21f,1.08f,y)*smooth(-5.23f,-4.09f,y)*smooth(.09f,.56f,s*h.n.x);
  flank*=smooth(1.40f,1.91f,len(p-eyePole(s)))*smooth(1.34f,2.03f,len(p-earCenter(s)));
  const float warmth=(h.c.x-h.c.z)/(h.c.x+h.c.z+8.f);
  const float pale=smooth(.279f,.152f,warmth)*smooth(69.f,136.f,h.c.y);
  const float edge=bell((y+2.25f)/.89f);
  const float rear=smooth(-.75f,-3.57f,z);
  // Outer cream locks spread laterally. The leading fringe turns
  // upwards beneath the eye and lays back behind the muzzle.
  float fringe=flank*scatter*(.37f+.63f*guard)*pale;
  float fan=fringe*(.08f+.92f*edge);
  const float ruff=fringe*bell((y+3.39f)/1.63f)*bell((z+4.12f)/2.39f);
  d+=V(s*(.001f+.136f*rear),.353f-.422f*rear,-.56f+.485f*rear)*fan;
  b+=V(s*.111f,.121f-.114f*rear,-.101f+.092f*rear)*fan;
  d+=V(s*.227f,.065f,-.138f)*ruff;
  b+=V(s*.052f,.041f,-.025f)*ruff;
  // The overlying copper rolls away along the crest.
  float ridge=flank*(1.f-pale)*bell((y+1.81f)/.59f)*smooth(-4.87f,-2.43f,z)*guard;
  d+=V(-s*.113f,.039f,-.073f)*ridge;
  b+=V(-s*.047f,.031f,-.025f)*ridge;
 }
 // The two silver sprays sweep out from the ridge, one above the orbit
 // and another immediately behind its outer corner.
 if(x>1.39f&&z>-4.86f&&z<.18f&&y> -1.84f){
  const float warmth=(h.c.x-h.c.z)/(h.c.x+h.c.z+8.f);
  const float frost=smooth(.298f,.117f,warmth)*smooth(105.f,171.f,h.c.y);
  float brow=smooth(1.39f,2.46f,x)*smooth(-4.86f,-3.15f,z)*smooth(.18f,-.83f,z)
            *smooth(1.52f,1.97f,len(p-eyePole(s)))*smooth(1.41f,2.06f,len(p-earCenter(s)));
  float height=.891f*y-.454f*z;
  float arch=bell((height-2.24f+.35f*(x-2.48f)+.11f*tuft)/1.02f);
  arch=max(arch,.79f*bell((height-.36f)/.83f)*smooth(3.71f,4.98f,x));
  float strength=brow*arch*scatter*smooth(.129f,.457f,L);
  float side=smooth(2.67f,5.35f,x);
  float sweep=strength*(.091f+.909f*frost)*(1.27f-.463f*side);
  d+=(V(s*(.54f-.255f*side),.09f-.343f*side,-.172f-.347f*side)+h.n*.163f)*sweep;
  b+=(V(.11f*s,.058f+.075f*fibre,.04f)+h.n*.057f)*sweep;
 }
 if(len2(d)+len2(b)<1.e-6f)return;
 // Keep all roots emerging outwards, including those at the lip.
 float limit=min(1.f,1.30f*L/(len(d)+.001f));
 limit*=smooth(1.49f,1.80f,len(p-eyePole(s)))*smooth(1.55f,1.83f,len(p-eyeCenter(s)));
 if(limit<.002f)return;
 d*=limit;b*=limit;
 // The lip turns up to 42.5 degrees relative to the skull. For a
 // two-joint blend, the smallest squared stretch is 1 - loss. Keep
 // both ends above the blended normal with a 47 degree allowance.
 float w=h.skin.w[0],loss=.64f*w*(1.f-w);
 auto rise=[&](V q){
  float depth=dot(h.n,q);
  return (.014f+.5f*loss*(len(q)+depth)-depth)/(1.f-loss);
 };
 V span=h.delta+d;
 d+=h.n*max(0.f,max(rise(span),rise(span+(h.bow+b)*2.f)));
 h.delta+=d;
 h.bow+=b;
}
}
