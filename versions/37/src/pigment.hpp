#pragma once
#include "geometry.hpp"
#include <png.h>
struct Observations{
 int w,h;
 vector<uint8_t> rgb;
 Observations(const char* path){
  png_image img{};img.version=PNG_IMAGE_VERSION;
  if(!png_image_begin_read_from_file(&img,path))throw runtime_error("Missing palette. Run src/pigment.py.");
  w=img.width;h=img.height;
  img.format=PNG_FORMAT_RGB;
  rgb.resize(w*h*3);
  if(!png_image_finish_read(&img,nullptr,rgb.data(),0,nullptr))throw runtime_error(img.message);
 }
 V sample(int t,V position) const{
  int x=clamp(int((position.x+10)*h/20),0,h-1)+t*h;
  int y=clamp(int((13-position.y)*h/20),0,h-1);
  uint8_t const *p=rgb.data()+3*(y*w+x);
  return V(p[0],p[1],p[2]);
 }
};
void pigment(){
 Observations maps("study/observations.png");
 const Mat front=rz(2.96f)*ry(1.7f)*rx(29.f),side=ry(-81.f)*rx(27.f),quarter=rz(2.67f)*ry(-21.9f)*rx(23.f);
 for(auto ch:charts){
  bool ear=ch.name=="Pinnae";
  if(!ear&&ch.name!="Mask")continue;
  for(int i=0;i<(ch.u+1)*(ch.v+1);i++){
   auto &a=pts[ch.start+i];
   V p=a.p,n=a.n;
   V mirrored(fabs(p.x),p.y,p.z),nm(n.x*sgn(p.x),n.y,n.z);
   if(a.fur.length<.01f)continue;
   float x=fabs(p.x),y=p.y,z=p.z;
   V fp=front*p,sp=side*mirrored,qp=quarter*mirrored;
   V face=maps.sample(0,fp),cheek=maps.sample(1,sp),temple=maps.sample(2,qp);
   auto valid=[](V c){return smooth(36,83,c.x)*smooth(-21,-1,c.x-c.y);};
   if(ear){
    float f=smooth(-.04f,.48f,(front*n).z);
    if(f>.01f){
      // Preserve the visible pale edge. Avoid baked-in dark background.
      float w=f*smooth(32,75,face.x)*smooth(3.94f,5.72f,fp.y);
      V col=mix(a.c,face*1.14f,w*.84f);
      a.c=col+V(8,12,12)*smooth(.5f,1.f,a.fur.length);
      float rim=smooth(.57f,.03f,abs(cosf(tau*(i%(ch.u+1))/ch.u)))*smooth(1.f,.74f,(i/(ch.u+1))/float(ch.v));
      a.c=mix(a.c,V(215,210,189),rim*.72f);
    }
    continue;
   }
   auto [hu,hv,hd]=uvEye(p,sgn(p.x));
   float rim=smooth(.95f,1.60f,distEye(hu,hv))*smooth(-2.f,-.46f,hd)+smooth(-.46f,-2.f,hd);
   float eligible=rim*smooth(7.61f,6.08f,z)*smooth(-4.45f,-3.5f,y);
   if(eligible<=0)continue;
   float wf=smooth(.15f,.78f,(front*n).z)*valid(face)*smooth(-5.1f,-2.9f,z)*smooth(7.35f,5.24f,fp.y);
   float ws=smooth(.27f,.89f,(side*nm).z)*valid(cheek)*smooth(5.27f,3.f,sp.y)*smooth(9.6f,6.f,sp.x)*smooth(-5.15f,-3.61f,sp.y);
   float wq=smooth(.33f,.82f,(quarter*nm).z)*valid(temple)*smooth(-5.89f,-3.26f,z)*smooth(6.33f,3.51f,qp.y);
   wq*=.72f*smooth(.28f,2.41f,x);
   ws*=.9f*smooth(.74f,2.48f,x);
   float total=wf+ws+wq;
   if(total<.02f)continue;
   // Tone balance between the sunlit portrait and darker cheek.
   V c=(wf*face*(1.034f+.065f*(p.x>0))+ws*cheek*1.148f+wq*temple*.98f)/total;
   a.c=mix(a.c,c,.90f*eligible*smooth(.08f,.70f,total));
   float white=smooth(.52f,.86f,a.c.z/(a.c.x+1));
   a.c=mix(a.c,mix(a.c,V(231,235,232),.47f),white);
   if(z>3.f) a.c=mix(a.c,V(222,217,203),.84f*smooth(1.2f,1.67f,x)*smooth(-1.7f,-2.54f,y));
   float flecks=.19f*noise(p*3.1f)+.13f*noise(p*6.25f);
   float wedge=smooth(3.35f,5.18f,x)*smooth(.27f,-.33f,fp.y-.68f*(x-5.72f)+flecks)*smooth(-5.03f,-2.10f,z);
   a.c=mix(a.c,V(222,228,226),wedge);
   a.c=mix(a.c,V(217,165,127),.64f*smooth(3.72f,6.4f,z)*smooth(1.41f,.37f,x));
   a.c*=1-.31f*bell(p.x/2.1f)*bell((fp.y-3.69f)/2.01f);
   a.c*=1+.16f*bell((x-4.6f)/1.55f)*bell((fp.y-1.68f)/1.21f);
   float stripe=smooth(1.64f,2.16f,x)*bell((y+2.98f+.15f*(z-4.3f)+flecks*.63f)/.34f)*bell((z-3.91f)/1.62f);
   a.c=mix(a.c,V(57,56,53),stripe*.89f);
   a.fur.variation*=1-.53f*smooth(.6f,3.9f,z);
  }
 }
}
