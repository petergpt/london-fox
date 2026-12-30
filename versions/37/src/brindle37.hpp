#pragma once
#include "loft.hpp"
#include "roan21.hpp"
namespace brindle37 {
// Keep the base of the brush and outer haunch separate, including where
// they overlap in the neutral coat. All dimensions are in centimetres.
inline bool tail(const Strand& h){return h.skin.j[0]>=Brush0&&h.skin.j[0]<=Brush11;}
inline float gate(const Strand& h,V pivot){
 V p=h.root;
 if(tail(h)){
  float t=pivot.z-p.z;
  return smooth(.15f,2.15f,t)*smooth(16.74f,12.44f,t);
 }
 if(h.skin.j[0]<71||p.z>=-8.31f||p.z<=-23.15f||p.y<=15.45f||p.y>=35.24f||fabsf(p.x)<=3.44f)return 0.f;
 const float out=smooth(.1f,.53f,sgn(p.x)*h.n.x);
 return out*smooth(3.44f,5.23f,fabsf(p.x))*smooth(-8.31f,-10.84f,p.z)*smooth(-23.15f,-20.99f,p.z)*smooth(15.45f,19.24f,p.y)*smooth(35.24f,31.6f,p.y);
}
inline V center(const Strand& h){
 return h.root+proj(.62f*h.delta+.387f*h.bow,h.n);
}
// Accumulate RGB in the three moment channels on the 6.12 mm loft grid.
// Long exposed guards determine more of the shared pigment than the wool.
struct Local{
 loft::Ground field;
 void add(V p,const Strand& h,float exponent){
  V c=h.c;
  const float lift=dot(.67f*h.delta+.46f*h.bow,h.n);
  const float w=h.width*len(h.delta)*expf(exponent*clamp(lift,.0f,1.68f));
  const loft::Moment sample{w*c.x,w*c.y,w*c.z,w};
  field.gather(p,[&](loft::Moment& at,float t){at.add(sample,t);});
 }
 V read(V p,V fallback){
  loft::Moment m;
  field.gather(p,[&](loft::Moment& at,float t){m.add(at,t);});
  return m.weight>.00002f?V(m.lum,m.lift,m.red)/m.weight:fallback;
 }
};
inline void finish(V pivot){
 // Translate the brush grid to keep these roots inside the loft bounds.
 Local mantle,brush;
 for(const auto& h:fur)if(gate(h,pivot)>0.f){
  V p=center(h);
  if(tail(h))brush.add(p+V(0,0,25),h,3.41f);
  else mantle.add(p,h,2.24f);
 }
 for(auto& h:fur){
  const float w=gate(h,pivot);
  if(w<=0.f)continue;
  const bool brushRoot=tail(h);
  V p=center(h);
  V a=brushRoot?brush.read(p+V(0,0,25),h.c):mantle.read(p,h.c);
  V q=pivot-h.root;
  V axis=norm(proj(brushRoot?V(0,0,-1):V(0,-1,-.26f),h.n));
  V across=cross(h.n,axis);
  V end=h.root+.69f*h.delta+.431f*h.bow;
  V paint=mix(p,end,.18f);
  const float pitch=brushRoot?.214f:.174f;
  const V slant=norm(axis+.41f*across);
  const V span=cross(h.n,slant);
  // Break up parallel guards with overlapping tufts in the coat tangent plane.
  const float locks=roan21::flecks(paint*pitch,slant,span,h.n);
  const float patch=roan21::flecks(paint*(1.31f*pitch),norm(axis-.57f*across),across,h.n);
  float grain=clamp(.84f*locks+.54f*patch,-1.12f,1.12f);
  const float silver=smooth(.18f,.73f,grain);
  const float moss=grain+.34f*(silver-.29f);
  V drift{};
  float blend;
  V tint=V(.81f,1.f,1.17f)*moss;
  if(brushRoot){
   // Silvery dorsal patch, flanked by cinnamon and deeper brown.
   float upper=smooth(-1.91f,1.94f,-q.y);
   float side=bell((q.y-.64f+.19f*patch)/1.16f)*smooth(1.22f,2.93f,q.x);
   float dust=smooth(2.25f,6.13f,q.z)*smooth(13.77f,10.2f,q.z);
   float crown=smooth(1.84f,3.11f,-q.y)*bell((q.x-.32f+.25f*patch)/.98f)*bell((q.z-5.90f+.23f*locks)/2.43f);
   float wing=smooth(.19f,1.04f,-q.x)*bell((q.z-5.03f)/2.12f)*smooth(1.85f,2.89f,-q.y);
   float flank=smooth(.76f,-1.68f,-q.y);
   drift+=V(15.75f,10.22f,6.14f)*flank*dust;
   drift+=V(11.12f,9.44f,9.15f)*side*dust;
   drift+=1.22f*(V(37.15f,58.43f,59.01f)*crown-V(21.15f,17.84f,14.94f)*wing);
   float haze=smooth(2.14f,2.93f,-q.y)*bell((q.x-1.69f)/1.18f)*bell((q.z-7.1f)/2.39f);
   float root=smooth(1.4f,2.5f,q.x)*bell((q.z-4.6f)/1.53f)*smooth(1.38f,2.44f,-q.y);
   drift+=V(9.75f,11.24f,10.14f)*root-V(4.74f,9.1f,8.4f)*haze;
   float broad=.34f+.66f*upper;
   blend=.78f*broad*(.77f+.23f*smooth(2.8f,.41f,fabsf(q.x)));
   tint*=22.f*broad;
  }else{
   // Preserve the darker thigh crease beneath the flecked upper haunch.
   float lower=bell((p.y-22.8f)/3.45f)*bell((p.z+15.6f)/3.28f);
   float frost=bell((p.y-30.3f)/3.93f);
   float back=smooth(-12.67f,-18.74f,p.z);
   float fall=smooth(17.81f,22.47f,p.y);
   float crease=bell((p.z+13.26f+.22f*(p.y-27.f))/1.1f)*bell((p.y-27.6f)/2.39f);
   drift-=V(5.8f,3.8f,3.7f)*crease;
   blend=.213f*(.51f+.49f*fall);
   drift+=V(-5.3f,-3.35f,-4.15f)*lower;
   drift+=V(2.45f,5.96f,5.09f)*frost*.98f;
   drift+=V(-2.54f,1.73f,2.16f)*back;
   tint*=14.f*(.68f+.32f*fall);
  }
  h.c=capped(h.c+w*((a-h.c)*blend+tint+drift));
 }
}
}
