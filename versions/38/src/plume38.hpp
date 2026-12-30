#pragma once
#include "coat.hpp"
namespace plume38 {
inline void groom(Strand& h,V pivot){
 if(h.skin.j[0]<Brush0||h.skin.j[0]>Brush11)return;
 const V p=h.root-pivot;
 const float t=-p.z;
 if(t<=2.54f||t>=14.71f||p.y<=.86f||p.x<=-3.18f)return;
 const V n=h.n;
 V d=h.delta,b=h.bow;
 const float L=len(d);
 // Sweep the undercoat over the lifted bend. Use the undeformed
 // shaft coordinates in centimetres, leaving the ventral bed intact.
 const float lock=.96f+.095f*noise(.87f*p)+.08f*noise(2.83f*p);
 const float fall=smooth(2.54f,6.1f,t)*smooth(14.71f,10.65f,t)
                *smooth(.86f,2.62f,p.y)*smooth(1.26f,3.12f,L)*smooth(-3.18f,-2.1f,p.x)*lock;
 if(fall<=0.f)return;
 const float guard=smooth(3.51f,6.34f,L);
 // The two flanks fan by different amounts. Shorter fibres continue
 // under the guards, then fold back into the natural lay of the brush.
 const float cap=bell((p.x+.04f)/1.39f);
 const float right=bell((p.x+1.58f)/1.13f);
 const float left=bell((p.x-1.71f)/1.38f);
 const float crest=smooth(7.53f,11.71f,t);
 V lift=V(-1.61f,0.32f,-2.62f)*right
       +V(-0.64f,-0.42f,-1.46f)*cap
       +V(0.06f,0.32f,0.14f)*left;
 const V carry=V(-0.32f,0.44f,1.34f);
 lift=mix(lift,carry,crest)*fall*(1.f-.58f*guard);
 if(lift.x<0.f)lift.x*=smooth(-4.55f,-2.21f,p.x+d.x);
 // The longest ends follow an arch instead of pointing out of the coat.
 const float arc=fall*smooth(12.f,6.f,t)*guard;
 d+=lift;
 d.y-=arc*0.73f;
 b+=.11f*lift;
 b.y+=arc*0.88f;
 b.z+=arc*0.42f;
 b.x+=arc*0.12f;
 // Preserve outward departure at the root and along the chord.
 const float safe=min(.028f,min(dot(n,h.delta),dot(n,h.delta+2.f*h.bow)));
 d+=n*max(0.f,safe-min(dot(n,d),dot(n,d+2.f*b)));
 h.delta=d;h.bow=b;
}
}
