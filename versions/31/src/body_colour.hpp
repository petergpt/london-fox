#pragma once
#include "geometry.hpp"
#include "pile.hpp"

// Use the same rest-space locks as the groom, with no extra random draws.
// Refine the body chord and pigment together after guard selection.
namespace body_colour {
V hair(V p,V n,V &delta,V base,V col,float small,float large,bool guard,bool wool){
 float x=fabsf(p.x),y=p.y,z=p.z,s=sgn(p.x);
 if(y<12.f)return col;
 float red=(base.x-base.z)/(base.x+1.f);
 float side=smooth(.21f,.86f,s*n.x);
 float mott=noise(p*.88f);
 // Adjacent long guards from different roots converge here in the rest pose.
 V q=p+.69f*proj(delta,n);
 // The central grey fur under the chin breaks into pale and black locks.
 // Roots on the outer fans, and between the dark locks, carry most white.
 if(z>13.2f&&y>17.f&&y<34.3f){
  float mask=smooth(.33f,.067f,red)*smooth(13.2f,16.1f,z)*smooth(17.f,20.1f,y)*smooth(34.3f,31.2f,y);
  if(mask>.001f){
   float r=.723f*(y-21.6f)+.69f*(z-18.f);
   float t=.723f*(q.y-21.6f)+.69f*(q.z-18.f);
   float v=fabsf(q.x)+.069f*mott+.063f*s;
   float stem=1.36f+.205f*(7.2f-t)+.11f*noise(q*.81f);
   float vein=noise(V((v+.28f*t)*2.93f,t*1.36f,.48f*q.x));
   float fork=noise(V((v+.83f*t)*2.76f,t*1.21f,.81f*q.x));
   float pattern=.92f*vein+.41f*fork+.052f*small;
   float centre=bell(x/1.65f)*smooth(4.3f,8.1f,r);
   float rim=smooth(2.94f,4.36f,v)*smooth(.4f,3.4f,r);
   float fan=smooth(-1.43f,3.1f,r);
   float dark=bell((v-stem)/.95f)*smooth(-.62f,1.3f,t)*smooth(9.4f,7.24f,t);
   float ink=smooth(-.192f,-.37f,pattern-.10f*dark+.22f*rim+.08f*centre)*(1-.74f*rim);
   float pale=smooth(-.27f,-.013f,pattern+.18f*rim);
   float milk=.48f+.46f*pale+.08f*small+.11f*guard-.18f*wool;
   milk*=smooth(-2.6f,1.25f,r)*(1-.76f*centre);
   milk=mix(milk,.91f+.12f*small,rim);
   V ice=V(249,255,252);
   V patch=mix(col,ice,clamp1(milk));
   col=mix(col,mix(patch,V(10,14,13),ink*(.44f+.56f*fan)),mask);
  }
 }
 if(z<18.f&&y>18.f){
  // Cool broken guard tips over the upper ribs and haunch. The ridge
  // and the narrow line under the silver are warm, with a darker fold.
  float top=33.6f+2.3f*smooth(2,-13,z);
  float low=26.95f+1.19f*smooth(-3,9,z)-1.6f*smooth(-12,-18,z);
  float b=y+1.05f*mott+.42f*large;
  float saddle=smooth(12.4f,1.6f,z+1.31f*mott)*smooth(-23,-17,z)*smooth(2.4f,5.4f,x);
  float ash=smooth(top+1.46f,top-1.f,b)*smooth(low-1.45f,low+1.44f,b)*saddle;
  ash=clamp1(ash+.26f*side*smooth(24.4f,29.4f,b)*smooth(37.f,32.5f,b)*smooth(16,9,z));
  float thigh=smooth(-7.f,-13.f,z)*side*smooth(32,25,y)*smooth(20,24,y)*smooth(.1f,.27f,red);
  float crest=smooth(31.9f,35.8f,y)*smooth(17,8,z);
  float russet=side*smooth(20.5f,23.3f,y)*smooth(29,24,y)*smooth(-13,-6,z)*smooth(15,10,z);
  float seam=side*bell((y-26.77f+.25f*mott)/1.32f)*bell((z+5.28f)/3.83f);
  float spread=noise(V((q.y-.53f*q.z+.23f*mott)*3.64f,q.z*1.75f,q.x*1.1f));
  float key=.52f*small+.20f*large+.90f*spread;
  V ground=mix(V(144,104,82),V(128,81,58),thigh);
  float pale=smooth(-.11f,.47f,key+.05f*guard-.13f*thigh);
  float dark=smooth(-.22f,-.75f,key-.07f*guard);
  V mixcoat=mix(mix(ground,V(213,211,201),pale),V(29,24,24),dark);
  col=mix(col,V(106,73,56)*(1+.43f*key),.56f*crest);
  col=mix(col,V(213,137,89)*(1+.24f*key),.42f*russet);
  col=mix(col,mixcoat,clamp1(.59f*ash+.36f*thigh));
  col=mix(col,V(72,44,30)*(1+.34f*key),.81f*seam);
  float croup=side*bell((y-30.45f)/2.17f)*bell((z+16.73f)/2.4f);
  col=mix(col,V(48,33,28),.83f*croup*smooth(.09f,-.4f,key));
 }
 if(z>9.1f&&y>22.8f){
  float rufous=smooth(.22f,.54f,red)*smooth(9.1f,17.f,z)*smooth(22.8f,31.f,y);
  float blade=side*bell((z-12.39f-.21f*(y-27.f))/1.09f)*bell((y-28.f)/5.5f);
  float sprinkle=smooth(.34f,.92f,.76f*small+.3f*large+.25f*mott);
  col=mix(col,V(111,82,61)*(1+.48f*small+.25f*large),.47f*rufous);
  col=mix(col,V(235,218,191),.58f*rufous*sprinkle);
  col=mix(col,V(86,53,35)*(1+.32f*small),.27f*blade);
 }
 // Pale guard tips continue from the front of the stifle toward the hock.
 if(z< -6.f&&y<25.f&&y>12.f){
  float knee=smooth(.31f,.065f,red)*smooth(.11f,.66f,n.z)*smooth(25,22,y)*smooth(12,18,y);
  col=mix(col,V(242,251,248),knee*(.77f+.22f*small));
 }
 return pile::hair(p,n,delta,col,small,large,guard,wool);
}
}
