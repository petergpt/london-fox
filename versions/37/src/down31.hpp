#pragma once
#include "lash30.hpp"
// Down in the shallow hollow above the eyes and over the bridge.
// Lay the roots independently on the final rest charts. No image or
// camera coordinates participate in either the growth or the pigment.
namespace down31 {
void grow(V eyes){
 int lidCount=0;
 for(auto& ch:charts){
  const bool mask=ch.name=="Mask";
  const bool lid=ch.name=="Eyes" && ch.u==84 && ch.v==39;
  if(!mask&&!lid)continue;
  auto at=[&](int i,int j)->Point&{return pts[ch.start+(ch.u+1)*j+i];};
  if(lid && (lidCount++%2))continue;
  auto add=[&](Point& A,Point& B,Point& C,int key){
   V mid=(A.p+B.p+C.p)/3.f-eyes;
   if(mask && (fabsf(mid.x)>4.55f||mid.z< -3.38f||mid.z>7.45f||mid.y< -2.63f||mid.y>3.72f))return;
   float area=.5f*len(cross(B.p-A.p,C.p-A.p));
   Random dice{hash32(key*10371u+0xc64ba631u)};
   int amount=int(area*groomQuality*(mask?1650.f:3320.f)+dice());
   for(int i=0;i<amount;i++){
    float x=dice(),y=dice();
    if(x+y>1){x=1-x;y=1-y;}
    const float z=1-x-y;
    const V a=x*A.p+y*B.p+z*C.p;
    V p=a-eyes;
    const float w=fabsf(p.x),s=sgn(p.x);
    const V n=norm(x*A.n+y*B.n+z*C.n);
    if(len2(n)<.5f)continue;
    const auto [u,v,d]=uvEye(p,s);
    float e=distEye(u,v);
    float lift=smooth(.015f,.575f,n.y+.431f*n.z);
    if(lift<.04f)continue;
    float belt=smooth(-1.6f,.05f,p.z)*smooth(7.37f,6.81f,p.z)*
               smooth(-2.88f,-1.81f,p.y)*smooth(2.93f,1.64f,p.y);
    float crown=smooth(2.18f,.97f,w)*belt;
    float line=smooth(2.77f,1.77f,w)*belt*smooth(.54f,1.27f,w);
    float brow=smooth(-1.09f,-.52f,d)*smooth(2.69f,1.69f,e)*
               smooth(.26f,.69f,v)*smooth(2.02f,1.37f,v)*
               smooth(2.01f,.88f,fabsf(u+.16f));
    brow*=lid?smooth(1.015f,1.206f,e):smooth(1.33f,1.57f,e);
    if(lid){line=0;crown=0;}
    float density=lift*max(brow,max(crown,.687f*line));
    if(density<dice())continue;
    Skin skin=rootSkin(A,B,C,x,y,z);
    V base=A.c*x+B.c*y+C.c*z;
    if(mask && (e<1.41f && d> -1.09f))continue;
    if(mask && skin.w[0]<.858f)continue;
    if(mask && skin.j[0]!=Skull)continue;
    float dark=smooth(1.03f,1.42f,w)*smooth(2.12f,1.51f,w);
    const float q=dice.pm(),r=dice.pm(),j=dice.pm();
    const float center=bell(p.x/.435f);
    const float grain=noise(p*V(3.9f,6.9f,3.3f));
    const float tuft=noise(p*V(12.f,15.f,7.f));
    const float fine=noise(p*21.6f);
    const float guide=noise(p*V(6.1f,4.4f,2.9f));
    const float turn=noise(p*V(2.4f,3.7f,3.7f));
    V flow=V(s*smooth(.05f,2.27f,w)*(.57f+.238f*dark)+grain*.36f+q*.196f+guide*.213f+turn*.227f-s*center*.106f,
             .39f-.112f*line,-1.f);
    V trail=eyeAcross(s)*(.87f+.361f*grain+.265f*q)+eyeUp()*(.22f-.16f*u+.25f*tuft+.211f*j);
    float arch=lid?1.f:clamp1(brow*1.12f);
    V axis=norm(proj(mix(flow,trail,arch),n));
    if(len2(axis)<.8f)continue;
    V side=cross(axis,n);
    float size=(.199f+grain*.039f+.035f*r+.023f*fine+.123f*dice()*dice())*(1.f-.17f*brow);
    size*=1.f-.244f*smooth(4.4f,6.35f,p.z);
    float height=.169f+.059f*j+.103f*tuft+.169f*arch;
    float curl=.145f*grain+.114f*tuft+.078f*q;
    V end=axis*size+n*(.020f+height*size)+side*curl*size;
    V bend=n*(.149f+.059f*fine)*size+side*(.061f*q-.034f*r)*size;
    float width=.00645f+.0031f*dice()+.00087f*q;
    float value=.968f+.314f*j+.125f*grain+.109f*fine+.061f*r+.065f*guide;
    if(lid)base=mix(base,V(149,84,48),.43f);
    if(dice()<.047f+.066f*brow)base=mix(base,V(207,178,149),.58f+.29f*dice());
    if(dice()<.056f+.082f*dark)value*=.606f;
    if(mask){
     float clear=smooth(114.f,198.f,base.y);
     value*=1.f-.096f*clear;
     float high=max(0.f,value-1.f);
     value-=.74f*high*clear;
    }
    float ao=(x*A.ao+y*B.ao+z*C.ao)*(.845f+.069f*j);
    if(lid){
     V radial=norm(p-eyeCenter(s));
     end+=radial*max(.0f,.012f-dot(end,radial));
     bend+=radial*max(.0f,.011f-dot(end*.5f+bend,radial));
    }
    Strand h{a-n*(lid?.003f:.005f),end,bend,n,capped(base*max(.17f,value)),skin,width,ao};
    if(!lash::atRisk(h,eyes) && len(h.root-eyes-eyeCenter(s))>1.391f)fur.push_back(h);
   }
  };
  for(int j=1;j<=ch.v;j++)for(int i=1;i<=ch.u;i++){
   int id=(ch.start+j*(ch.u+1)+i)*2;
   Point &A=at(i-1,j-1),&B=at(i,j-1),&C=at(i,j),&D=at(i-1,j);
   add(A,B,C,id);add(A,C,D,id+1);
  }
 }
}
}
