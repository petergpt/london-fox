#pragma once
#include "lash30.hpp"
// A short coat on the return of the nasal fold. Keep the free margin,
// tear line and ocular surfaces clear. Coordinates are in the rest skin.
namespace eyedown32 {
void grow(V eyes){
 int count=0;
 for(const auto &ch:charts){
  if(ch.name!="Eyes"||ch.u!=84||ch.v!=39)continue;
  // The paired charts start with the upper lid on each side.
  if(count++%2)continue;
  auto at=[&](int i,int j)->const Point&{return pts[ch.start+85*j+i];};
  auto fill=[&](const Point& a,const Point& b,const Point& c,int key){
   float area=.5f*len(cross(b.p-a.p,c.p-a.p));
   Random r{hash32(0x219d7e37u+key*18391u)};
   int amount=int(area*groomQuality*3170.f+r());
   for(int i=0;i<amount;i++){
    float x=r(),y=r();
    if(x+y>1){x=1-x;y=1-y;}
    float z=1-x-y;
    V root=x*a.p+y*b.p+z*c.p,p=root-eyes;
    float s=sgn(p.x);
    auto [u,v,d]=uvEye(p,s);
    float density=smooth(-.935f,-1.157f,u)*smooth(-1.67f,-1.44f,u)*
                  smooth(-1.06f,-.64f,v)*smooth(.69f,.305f,v)*
                  smooth(.043f,-.184f,d)*smooth(-.745f,-.481f,d);
    if(density<=r())continue;
    V n=norm(x*a.n+y*b.n+z*c.n);
    V radial=norm(p-eyeCenter(s));
    if(dot(radial,n)<.03f)continue;
    float tuft=noise(p*V(6.8f,5.4f,4.6f)),fine=noise(p*16.5f),q=r.pm(),jitter=r.pm();
    float roll=noise(p*V(3.1f,4.4f,3.8f)),guard=smooth(.846f,1.f,r());
    // The nap fans away from the duct, then turns back up the bridge.
    float fan=smooth(-1.087f,-1.44f,u);
    float turn=.52f*tuft+.273f*fine+.27f*q+.39f*v+.312f*roll-.462f+.828f*fan;
    V axis=norm(proj(eyeUp()+turn*eyeAcross(s),n));
    if(len2(axis)<.9f)continue;
    V side=cross(n,axis);
    float size=.14f+.039f*r.pm()+.026f*tuft+.018f*fine+.035f*r()+.076f*guard;
    V end=(axis+n*(.322f+.127f*jitter+.156f*guard)+side*(.142f*tuft+.107f*q-.066f*roll))*size+n*.012f;
    V mid=end*.5f+(n*(.132f+.042f*fine)+side*(.073f*q-.059f*jitter))*size;
    V base=x*a.c+y*b.c+z*c.c;
    // Retain the darker hairs in the shadowed fold. Every fibre
    // takes its hue from the three corners of its own skin triangle.
    float value=.901f+.179f*smooth(61.f,86.f,base.y);
    V tint=base*(value+.341f*r.pm()+.092f*tuft+.106f*fine+.069f*q+.202f*guard);
    float ao=(x*a.ao+y*b.ao+z*c.ao)*(.958f+.041f*jitter);
    float width=.00457f+.00246f*r()+.00054f*q+.00068f*guard;
    Skin skin=rootSkin(a,b,c,x,y,z);
    Strand h{root-.003f*n,end,mid-end*.5f,n,capped(tint),skin,width,ao};
    // Protect the convex hull of the quadratic at maximum lid travel,
    // including both ribbon edges and the portable export's root lift.
    float support=dot(radial,h.root-eyes-eyeCenter(s))+min(0.f,min(dot(radial,end),dot(radial,mid)));
    if(support*lash::distanceScale(skin)>eyeR*ocular::globeScale+.029f+2.5f*width)fur.push_back(h);
   }
  };
  // Only the nasal third of the folded skin, at least 16 rings from
  // the wet rim. Reuse the mesh diagonal for exact root attachments.
  for(int j=17;j<=34;j++)for(int i=1;i<=27;i++){
   int key=2*(ch.start+85*j+i);
   const auto &a=at(i-1,j-1),&b=at(i,j-1),&c=at(i,j),&e=at(i-1,j);
   fill(a,b,c,key);fill(a,c,e,key+1);
  }
 }
}
}
