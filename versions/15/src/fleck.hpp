#pragma once
#include "geometry.hpp"

// C0262. A small, pale fragment with an upstanding fibre, visible against
// the dark muzzle after the search through the leaves. Sizes in cm. Keep
// the rest mesh inside the upper muzzle so static portraits are clean.
namespace nasal {
void fleck(int bone=61){
 label="Fleck";
 const V bind(0,-2.61f,6.18f);  // FLECK_BIND in fleck.py, before the eye offset
 const Skin skin(bone);
 const array<V,8> mid={
  V(-.515f,.047f,.156f),V(-.453f,.047f,.119f),V(-.338f,.041f,.084f),
  V(-.235f,.032f,.045f),V(-.109f,.021f,.012f),V(.032f,.002f,.001f),
  V(.159f,-.021f,-.028f),V(.233f,-.044f,-.067f)};
 const array<V,8> radii={
  V(0,.006f,.006f),V(0,.056f,.052f),V(0,.045f,.067f),V(0,.048f,.086f),
  V(0,.079f,.122f),V(0,.105f,.142f),V(0,.079f,.119f),V(0,.007f,.008f)};
 patch(18,28,[&](float u,float v){
  float a=tau*u,q=cosf(a),s=sinf(a);
  float rib=.117f*sinf(5*a+.71f*sinf(v*11))+.068f*sinf(9*a-v*3);
  V p=curve(mid,v)+curve(radii,v)*V(0,spow(q,.79f),spow(s,.74f))*(1+rib);
  p.y+=.008f*noise(p*15.f);
  float tone=smooth(.016f,.726f,q-.115f*s-.08f*sinf(4*a));
  V shade=mix(V(79,55,39),V(191,166,142),tone);
  shade=mix(shade,V(227,201,186),.69f*bell((v-.16f)/.14f));
  shade*=1+.12f*noise(p*31.f)+.054f*sinf(7*a+v*5);
  return Point(bind+p,shade,skin,Soft);
 },1,true);
 auto strand=[&](V start,V elbow,V end,float radius,V color){
  tube(7,14,[&](float t){
   V p=bez(start,elbow,end,t);
   float w=radius*(1-.83f*sq(t));
   return make_pair(Point(bind+p,color*(.87f+.25f*t),skin,Soft),w);
  },{1,0,0});
 };
 // Narrow torn edge, smaller fibres and the fine straw-coloured filament.
 strand({.162f,-.058f,-.013f},{.036f,-.113f,.104f},{-.157f,-.104f,.164f},.041f,{122,86,53});
 strand({-.081f,.064f,.016f},{-.075f,.422f,-.20f},{-.197f,.515f,-.623f},.022f,{209,210,194});
 strand({-.064f,.038f,.031f},{-.023f,.203f,-.039f},{-.082f,.317f,-.216f},.01f,{152,139,116});
 strand({-.393f,.034f,.099f},{-.470f,.041f,.126f},{-.565f,.019f,.213f},.011f,{206,186,160});
}
}
