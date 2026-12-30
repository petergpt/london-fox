#pragma once
#include "geometry.hpp"

// The lower sleeve and the paw overlap around the metapodial pad.
// Give both skins the same inward turn behind the toe fan. Positions
// are neutral centimetres. The central tendon and sole remain fixed.
namespace digits27 {
inline float shift(V p){
 const bool hind=p.z<0.f;
 const float y=p.y,z=p.z-(hind?-19.78f:17.f);
 const float top=hind?4.27f:3.58f;
 if(y<=.79f||y>=top||z<=-2.32f||z>=.89f)return 0;
 const float x=fabsf(p.x)-(hind?5.f:4.55f);
 if(fabsf(x)<=.45f||fabsf(x)>=2.21f)return 0;
 const float height=smooth(.79f,1.57f,y)*smooth(top,hind?2.34f:1.87f,y);
 const float heel=smooth(-2.32f,-1.18f,z)*smooth(.89f,-.59f,z);
 const float flank=smooth(.45f,1.39f,fabsf(x))*smooth(2.21f,1.75f,fabsf(x));
 float side=x<0.f?.58f:1.f;
 if(!hind&&x<0.f)side*=smooth(3.16f,2.46f,y);
 return -(hind?.223f:.205f)*sgn(p.x)*sgn(x)*flank*height*heel*side;
}
inline void settle(V &p,V &n,float scale,V *tip=nullptr,V *bend=nullptr){
 const float delta=scale*shift(p);
 if(!delta)return;
 constexpr float e=.009f;
 auto partial=[&](V d){return scale*(shift(p+d)-shift(p-d))/(2*e);};
 const V gradient(partial({e,0,0}),partial({0,e,0}),partial({0,0,e}));
 n=norm(n-gradient*(n.x/(1.f+gradient.x)));
 if(tip){
  const float end=scale*shift(p+*tip)-delta;
  const float middle=scale*shift(p+.5f*(*tip+*bend))-delta;
  tip->x+=end;
  bend->x+=2*middle-end;
 }
 p.x+=delta;
}
template<class S,class H,class Span>void finish(S &surface,H &groom,const Span &run,float scale=1.f){
 for(size_t i=run.firstVertex;i<surface.size();i++){
  auto &v=surface[i];
  if(v.part==Coat)settle(v.p,v.n,scale);
 }
 for(size_t i=run.firstHair;i<groom.size();i++){
  auto &h=groom[i];
  settle(h.root,h.n,scale,&h.delta,&h.bow);
 }
}
}
