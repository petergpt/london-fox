#pragma once
#include "coat.hpp"

namespace socket36 {
inline void groom(Strand& h,V pivot){
 if(h.skin.j[0]<Brush0||h.skin.j[0]>Brush11)return;
 const V p=h.root-pivot;
 float t=-p.z;
 if(t<0.f||t>18.f)return;
 V n=h.n,d=h.delta,b=h.bow;
 float length=len(d);
 float coarse=smooth(.57f,2.08f,length);
 float lock=.94f+.11f*noise(.83f*p)+.086f*noise(3.27f*p);
 // A fringe of ventral locks bends toward the longer underside. The
 // exposed tips turn farther than the roots, avoiding a sharp cut edge.
 float ventral=smooth(.0f,2.6f,t)*smooth(14.f,7.6f,t)*smooth(.23f,-2.36f,p.y)*coarse*lock*1.099f;
 // Keep all long basal guards that reach the bed when seated.
 ventral*=smooth(-3.94f,-3.02f,p.y+d.y);
 if(ventral>0.f){
  float rise=smooth(2.15f,8.6f,t);
  float wing=smooth(.76f,2.38f,fabsf(p.x));
  float fluff=(.46f+.11f*noise(2.21f*p))*wing;
  float pull=.5f+.24f*rise+.07f*noise(5.11f*p);
  float gather=ventral*(1.f-.92f*wing);
  float room=max(.0f,min(dot(n,d),dot(n,d+2.f*b))-.135f);
  float amount=room*min(.86f,gather*pull);
  d-=n*amount;
  d.z+=gather*.32f*(1.f-rise);
  V across=V(.24f*p.x,-.61f,-.62f)*(ventral*fluff);
  V turn=V(-.44f*noise(.87f*p),.12f,.11f)*(gather*.86f);
  d+=across+turn;
  b-=.37f*across+.24f*turn;
 }
 // The soft crest on the far side of the turn continues in longer
 // dorsal guards. Taper along the shaft and into either side.
 float crest=smooth(2.f,6.4f,t)*smooth(18.f,12.f,t)*smooth(.08f,2.48f,p.y)*coarse*lock;
 if(crest>0.f){
  const V loftLow(-0.069f,0.051f,-0.905f);
  const V loftHigh(0.175f,0.35f,-0.408f);
  const V loftRight(-0.734f,-0.137f,0.028f);
  const V loftLeft(0.145f,-0.135f,-0.458f);
  V lift=mix(loftLow,loftHigh,smooth(6.f,11.f,t));
  lift+=loftLeft*smooth(-.24f,-2.73f,p.x)+loftRight*smooth(.24f,2.73f,p.x);
  d+=lift*crest;b+=.114f*lift*crest;
  // The ascending guard bends over the crown. The midpoint remains
  // high, then the free end turns with the falling side of the brush.
  float bend=crest*smooth(12.2f,7.3f,t)*smooth(1.82f,3.07f,length);
  V q=V(.048f*p.x,.53f,-.48f)*bend;
  d-=.33f*q;
  b+=q;
 }
 if(ventral<=0.f&&crest<=0.f)return;
 // Keep the initial tangent and the chord facing out of the skin.
 float safe=min(.028f,min(dot(n,h.delta),dot(n,h.delta+2.f*h.bow)));
 d+=n*max(0.f,safe-min(dot(n,d),dot(n,d+2.f*b)));
 h.delta=d;h.bow=b;
}
}
