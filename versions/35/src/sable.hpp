#pragma once
#include "oral.hpp"

// C0262 facial proportions. Work in the skull rest frame, after painting
// the coat and before translating to the rig. The eyes, nose, rolled lip,
// inner cheek and bite stay on their original vertices.
namespace sable {
inline V adjust(V p,float u) {
 const float x=fabsf(p.x), y=p.y, z=p.z, s=sgn(p.x);
 const float safeEye=smooth(2.62f,3.14f,len(p-eyePole(s)));
 const float safeEar=smooth(2.07f,2.73f,len(p-earCenter(s)));
 const float side=safeEye*safeEar*smooth(2.01f,3.18f,x)*smooth(-5.35f,-4.11f,z)
                  *smooth(1.96f,.78f,z)*smooth(.641f,.495f,u);
 const float temple=bell((z+2.28f)/1.89f)*bell((y-.55f)/1.39f);
 const float pad=smooth(.294f,.481f,u)*smooth(.649f,.523f,u)
                 *smooth(1.65f,3.55f,z)*smooth(7.27f,6.205f,z)
                 *(.28f+.72f*smooth(3.46f,5.21f,z));
 const float bridge=bell((z-2.78f)/2.31f)*smooth(6.5f,5.27f,z)*smooth(-1.27f,.33f,z)
                    *smooth(2.04f,1.20f,x)*smooth(.25f,.125f,u);
 p.x-=s*(side*.104f*temple+.224f*pad);
 p.y+=(.143f*bell(x/.74f)-.035f)*safeEye*bridge;
 return p;
}
void shape() {
 for(const auto& c:charts)if(c.name=="Mask"){
  const int stride=c.u+1, end=c.start+(c.v+1)*stride;
  const int side=int(sgn(pts[c.start+c.v/2*stride+c.u/2].p.x));
  auto move=[&](int i) {
   const auto& a=pts[i];
   return a.part==Coat?adjust(a.p,float((i-c.start)%stride)/c.u):a.p;
  };
  // The second ring of each shaft was built around its anchor vertex.
  // Translate the entire shaft by that anchor's displacement. The same
  // skin weights continue to close the ring over its original pore.
  for(const auto& w:charts)if(w.name=="Vibrissae"){
   V root{};
   for(int i=0;i<w.u;i++)root+=pts[w.start+w.u+1+i].p;
   root=root/float(w.u);
   if(side*root.x<0)continue;
   float best=1e-8f;int anchor=-1;
   for(int i=c.start;i<end;i++){
    const float d=len2(pts[i].p-root);
    if(d<best){best=d;anchor=i;}
   }
   if(anchor<0)throw runtime_error("Missing upper whisker anchor");
   const V delta=move(anchor)-pts[anchor].p;
   for(int i=w.start;i<w.start+(w.u+1)*(w.v+1);i++)pts[i].p+=delta;
  }
  for(int i=c.start;i<end;i++)pts[i].p=move(i);
  oral::normals(c,-side);
 }
}
}
