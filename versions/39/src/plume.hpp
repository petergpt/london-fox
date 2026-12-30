#pragma once
#include "geometry.hpp"

// The radial coordinate is attached to the sacrum. +y is the dorsal coat.
// Keep the skin topology unchanged so the existing muscle weights still fit.
namespace plume {
inline Point sample(float u,float t,V attach,float length,Skin links){
 float x=sinf(tau*u),y=cosf(tau*u);
 V q(x*3,y*3,t*length);
 float wave=noise(q*V(.71f,.63f,.26f));
 float streak=noise(q*V(1.42f,1.42f,.42f));
 float locks=noise(q*V(2.5f,2.7f,.71f));
 float end=smooth(.65f,.99f,t);
 float under=smooth(.14f,-.81f,y+.15f*streak);
 float side=1-y*y;
 float w=k(t,{{0,.88f},{.047f,2.75f},{.14f,3.31f},{.32f,3.75f},{.49f,3.95f},
              {.72f,3.49f},{.84f,2.84f},{.94f,1.78f},{.976f,1.03f},{1,.04f}});
 w*=1+.042f*wave+.028f*streak+end*(.108f*wave+.062f*streak);
 // The flank spreads across the leaf bed. In the free length, long
 // underside guards fall below a shallower oval of dense underfur.
 float depth=1.0f-.278f*bell((t-.466f)/.27f);
 // A low mantle of dense underfur supports longer upward-facing guard
 // hairs. Taper both ends to let it merge into the rump and the plume.
 float crown=smooth(.023f,.224f,t)*smooth(.49f,.29f,t);
 float dorsal=crown*smooth(-.16f,.79f,y+.08f*wave);
 float cap=crown*smooth(-.49f,.47f,y);
 depth+=.144f*dorsal;
 // Longer dorsal fur spans the bend between the sacrum and the mid-tail.
 // Share the load across these tangents so the outer coat can fan open.
 float fan=smooth(.081f,.244f,t)*smooth(.537f,.30f,t)*smooth(-.22f,.94f,y);
 // Over the widest part of the fan the skin follows the proximal
 // side of the arch a little longer. This lays the crest down over a
 // flat fold and allows it to rise across the outside of a sharp bend.
 float ridge=smooth(.108f,.23f,t)*smooth(.458f,.247f,t)*smooth(-.22f,.94f,y);
 float arc=clamp1((12*t-.39f-.360f*ridge)/6.f);
 links=blend(links,Skin(Brush0,Brush6,arc),.57f*fan+.250f*ridge);
 w*=1+.047f*cap;
 float split=cosf(2*tau*u+.79f);
 float tuft=smooth(.82f,1.f,t);
 V p=attach+V(x*w,y*w*depth,-length*t+1.83f*smooth(.101f,0,t)-.87f*tuft);
 float d=t+.022f*wave+.013f*streak+.008f*locks;
 float black=smooth(.28f,.87f,d+.041f*streak+.14f*under);
 V c=mix(V(143,86,54),V(139,73,41),smooth(-.2f,.66f,y)*.42f);
 c=mix(c,V(65,49,37),under);
 c=mix(c,mix(V(72,66,55),V(30,28,27),under),black);
 // A narrow dark patch runs across the upper root. Ash and warm bands
 // break up the colour farther down, following the grain of the locks.
 c=mix(c,V(37,32,28),.83f*bell((d-.14f)/.048f)*smooth(.43f,.94f,y));
 float saddle=smooth(.08f,.25f,t)*smooth(.9f,.65f,t);
 float ashband=smooth(-.83f,-.27f,y)*smooth(.81f,.24f,y);
 float silver=clamp1(.39f+.71f*streak+.55f*locks+.23f*wave)*ashband;
 c=mix(c,V(225,213,186),saddle*silver*.57f);
 // A copper field covers the left side of the fold. The far flank
 // shows lighter grey locks above a dark lower band.
 float copper=smooth(.05f,.62f,-x)*smooth(.07f,.23f,t)*smooth(.72f,.52f,t);
 copper*=1-.69f*smooth(.14f,.72f,y);
 float smoke=smooth(.32f,.65f,t)*smooth(.9f,.75f,t)*smooth(.41f,-.42f,y);
 c=mix(c,V(139,70,37),.82f*copper);
 c=mix(c,V(102,79,62),.48f*under*smooth(.08f,.57f,-x));
 c=mix(c,V(42,38,35),.54f*smoke);
 float frost=smooth(.829f,.918f,d+.038f*split+.022f*streak-.014f*y);
 c=mix(c,V(211,224,222),frost);
 float l=k(t,{{0,1.15f},{.12f,2.35f},{.51f,3.47f},{.74f,3.09f},
              {.84f,2.68f},{.93f,2.56f},{1,1.32f}});
 l*=1-.126f*under*smooth(.50f,.73f,t);
 l*=1+.091f*dorsal+.063f*cap;
 V flow=V(y*.08f+.12f*wave+end*(.14f*x+.105f*streak),
          -x*.11f-.123f+end*.09f*y,-1.f);
 float ash=.025f+.235f*side*smooth(-.72f,.17f,y)*(.95f-.26f*black);
 ash+=.124f*bell((t-.15f)/.17f)+.095f*ashband*saddle;
 ash+=.10f*bell((t-.19f)/.115f)*smooth(-.15f,.65f,y);
 ash*=(1-.76f*copper)*(1-.42f*smoke);
 float lift=.306f+.054f*wave-.01f*tuft-.086f*under*smooth(.46f,.76f,t);
 lift+=.073f*dorsal+.022f*cap;
 ash+=.11f*dorsal;
 float density=.98f+.34f*cap+.23f*smooth(.74f,.92f,t);
 return Point(p,c,links,Coat,Fur{flow,l,lift,density,.242f,ash*(1-frost)},
              (1-.18f*under*(1-.68f*frost))*(1-.05f*copper));
}
} // namespace plume
