#pragma once
#include "geometry.hpp"
#include "oral.hpp"
// Hair direction and pigment across the moving cheek / neck boundary.
// Coordinates are local to the face, before the translation to EYES.
namespace junction {
void finish(){
 for(const auto &c:charts){
  bool skull=c.name=="Mask";
  if(!skull&&c.name!="Mandible")continue;
  for(int j=0;j<=c.v;j++)for(int i=0;i<=c.u;i++){
   auto &a=pts[c.start+j*(c.u+1)+i];
   const V p=a.p;
   float x=fabsf(p.x),s=sgn(p.x),y=p.y,z=p.z;
   float u=float(i)/c.u;
   float pile=noise(V(x*2.32f,y*1.19f,z*1.73f));
   float tuft=noise(p*.827f);
   float meas=.6f*pile+.4f*tuft;
   float fuzz=1.f+.12f*meas+.074f*noise(p*4.1f);
   auto &f=a.fur;
   if(skull&&a.part==Interior&&f.density==0.f)continue;
   // Both sides of this fold face outwards past the commissure. There
   // is a continuous pale cheek here even when the real jaw opens.
   float side=smooth(2.68f,3.45f,x+meas*.18f);
   float corner=smooth(-.91f,-2.3f,z+.16f*tuft)*smooth(-4.03f,-5.07f,y);
   float external=skull?smooth(.86f,.785f,u):smooth(.365f,.472f,abs(2.f*u-1.f));
   float closed=side*corner*external;
   if(closed>.0001f){
    V shadowed=mix(V(157,151,141),V(182,180,165),smooth(-5.13f,-3.7f,y));
    a.c=mix(a.c,shadowed*fuzz,closed);
    a.ao=mix(a.ao,.938f,closed);
    float curl=(skull?.72f:.53f)*(1+.18f*pile);
    f.length=mix(f.length,max(f.length,curl),closed);
    f.dir=mix(f.dir,V(.42f*s,-.62f+.23f*tuft,-1.f),closed);
    f.variation=mix(f.variation,.19f,closed);
    f.lift=mix(f.lift,.263f,closed);
    if(closed>.45f)a.part=Coat;
   }
   if(!skull){
    float chin=smooth(1.84f,5.38f,z)*smooth(.51f,.8f,fabsf(2*u-1.f));
    a.c*=1-.33f*chin;
    a.ao*=1-.165f*chin;
    continue;
   }
   if(a.part!=Coat)continue;
   // Behind the ear the orange merges with the cool upper shoulders.
   // Stagger the boundary and comb the locks across the interleaved seam.
   float mane=smooth(-5.02f,-9.65f,z+.62f*tuft+.21f*pile)*smooth(-3.84f,-1.37f,y);
   float fall=smooth(.1f,3.1f,y);
   float belly=smooth(-1.f,-2.54f,y+.13f*tuft);
   if(mane>.001f){
    V c=mix(V(130,78,46),V(153,91,53),.18f+.81f*fall);
    a.c=mix(a.c,c*fuzz,mane*.88f);
    f.dir=mix(f.dir,V(.18f*s+.08f*tuft,-.23f-.52f*belly+.11f*pile,-1.f),mane*.93f);
    f.length=mix(f.length,1.52f+.28f*tuft+.16f*pile,mane);
    f.lift=mix(f.lift,.215f+.034f*tuft,mane);
    f.silver=mix(f.silver,.028f,mane);
    f.variation=mix(f.variation,.168f,mane);
    // Locks laid back from the crown lie close to the occipital turn.
    // Their roots are forward of the neck seam by a full guard length.
    float along=z+.12f*tuft+.08f*pile+.42f*smooth(.89f,0.f,x);
    float lay=smooth(-8.13f,-10.78f,along)*smooth(4.41f,2.14f,x)
              *smooth(1.13f,2.21f,y);
    if(lay>0.f){
     float spill=smooth(.08f,1.72f,x);
     f.dir=mix(f.dir,V(.37f*s*spill+.15f*tuft,-.42f+.12f*pile,-1.11f),lay);
     // On the descending side retain some soft overlap with the
     // throat. A uniformly cropped nape exposes the seam from above.
     float drape=smooth(-11.72f,-12.16f,z);
     f.length*=1.f-(.435f-.117f*drape)*lay;
     f.lift=mix(f.lift,.199f+.076f*drape,lay);
    }
   }
  }
  // Ease the upper rear mask into the lower cervical surface. The
  // interleaved roots overlap during head turns and the ear sockets
  // sit ahead of the falloff on the sides of the skull.
  if(skull){
   const int stride=c.u+1;
   for(int j=0;j<=c.v;j++)for(int i=0;i<=c.u;i++){
    auto &p=pts[c.start+j*stride+i].p;
    const float side=smooth(1.36f,3.45f,fabsf(p.x));
    const float fade=smooth(4.94f,3.16f,fabsf(p.x))*smooth(-1.97f,2.46f,p.y);
    const float arc=smooth(-8.81f,-12.45f,p.z-1.32f*side);
    p.y-=(.86f+.43f*side)*arc*fade;
   }
   oral::normals(c,-int(sgn(pts[c.start+c.v/2*stride+c.u/2].p.x)));
  }
 }
}
}
