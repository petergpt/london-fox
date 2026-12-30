#pragma once
#include "geometry.hpp"
namespace socks {
// Rest-space colour around each forearm. +a is lateral, zero is the
// anterior ridge. Use the same field for the short coat and its fibres.
V tone(V p,V n,V delta,V c,bool hair){
 const float x=fabsf(p.x),y=p.y,z=p.z;
 if(y<1.32f||y>=19.1f||x<2.2f||x>7.8f||z<8.6f||z>20.3f)return c;
 const bool right=p.x<0.f;
 V q=p+proj(delta*.58f,n);
 float cx=k(y,{{1,4.55f},{5,4.63f},{10,4.84f},{15.5f,5.24f},{19,5.11f}});
 float cz=k(y,{{1,17.9f},{3,16.51f},{5,15.78f},{10,14.45f},{13,13.56f},{17.6f,11.98f},{19,12.18f}});
 float axis=k(y,{{1,1.1f},{6,1.05f},{10,1.21f},{14,1.43f},{18,1.54f}});
 float a=atan2f((x-cx)*axis,z-cz)/rad;
 // Small waviness in the edge breaks into fine streaks with the comb.
 float fine=noise(V(q.x*6.6f,q.y*1.8f,q.z*5.7f));
 float stripe=noise(V(p.x*1.57f,p.y*.65f,p.z*1.63f));
 float grain=hair?noise(q*28.4f):0;
 float jitter=.68f*stripe+.53f*fine+.56f*grain;
 float u=a+9.f*jitter*smooth(160,118,fabsf(a));
 float v=y+.99f*jitter;
 // A long dark tongue comes up the front of each pastern. The outer
 // edge is warm all the way to the wrist, strongest on the right.
 float level=k(u,{{-180,4},{-113,4.3f},{-69,7},{-10,11.2f},{19,11.95f},{42,10.6f},{64,6.9f},{92,3.5f},{125,3.1f},{180,4}});
 float warmth=smooth(level-3.9f,level+2.65f,v+(right?.38f:-.35f));
 float side=smooth(10,95,u)*smooth(175,128,u);
 V soot=mix(right?V(40,41,41):V(31,32,32),V(70,56,48),side);
 V copper=mix(right?V(149,88,50):V(146,91,60),right?V(172,96,52):V(163,103,67),side);
 copper=mix(copper,right?V(222,141,88):V(148,91,61),smooth(-12,-62,u)*smooth(-177,-104,u));
 V target=mix(soot,copper,warmth);
 // The ivory on the inside narrows before the elbow, with a slightly
 // longer point on the right and a russet seam in the left blaze.
 float tip=right?4.52f:6.34f;
 float outer=right?k(v,{{3,-96},{6,-47},{8,-19},{10,-6},{12,0},{16,-6},{19,-15}}):
                    k(v,{{3,-94},{6,-57},{8,-28},{10,0},{12,7},{14,1},{16,-8},{19,-15}});
 float inner=right?k(v,{{3,-100},{6,-114},{8,-110},{10,-80},{12,-53},{15,-24},{19,-28}}):
                    k(v,{{3,-90},{6,-99},{8,-96},{10,-88},{12,-66},{15,-49},{19,-29}});
 float blaze=smooth(tip-1,tip+1.35f,v)*smooth(inner-16,inner+15,u)*smooth(outer+17,outer-19,u);
 float seam=right?0.f:bell((u+37.f+.95f*(v-11.f))/7.4f)*smooth(8,11,v)*smooth(17,14,v);
 V cream=mix(V(276,278,261),V(254,206,160),smooth(right?10.f:11.8f,15.7f,v));
 cream=mix(cream,V(204,119,74),.92f*seam);
 target=mix(target,cream,blaze);
 float step=smooth(1.32f,4.1f,y)*smooth(19.1f,16.05f,y)*smooth(20.3f,18.f,z);
 float shade=smooth(24,70,u)*smooth(168,114,u);
 step*=1-(right?.50f:.29f)*shade*smooth(4.3f,7.2f,v);
 // The back faces are mostly hidden in the film. Fade to the existing
 // coat there, keeping the dark border around the carpal pads.
 step*=smooth(159,106,fabsf(a));
 float glint=.11f*stripe+.17f*fine+.254f*grain;
 if(hair){
  float tips=grain+.47f*fine;
  float pale=smooth(.51f,.74f,tips)*bell((v-12.6f)/4.1f);
  target=mix(target,V(236,203,165),.56f*pale*warmth*(1-blaze));
  glint-=.31f*smooth(-.48f,-.75f,tips);
 }
 return capped(mix(c,target*(1.f+glint),step*.91f));
}
}
