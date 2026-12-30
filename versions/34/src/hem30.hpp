#pragma once
#include "coat.hpp"
namespace hem30 {
// Amber grades to pearl on the right underside at the last ribs.
// Work on the lengths and pigment of the neutral coat before it moves.
inline void refine(Strand& h){
 const V p=h.root,n=h.n;
 if(h.skin.j[0]<71||p.z<=-6.5f||p.z>=6.4f||p.y<=18.f||
    p.y>=25.f||n.y>=-.55f||p.x>=1.9f)return;
 const float zone=smooth(-6.5f,-3.7f,p.z)*smooth(6.4f,3.1f,p.z)
                 *smooth(18.f,19.5f,p.y)*smooth(25.f,23.4f,p.y);
 const float skirt=zone*smooth(-.55f,-.788f,n.y)*smooth(1.9f,-1.64f,p.x);
 const float guard=smooth(.60f,1.58f,len(h.delta));
 const float pearl=smooth(3.1f,-3.5f,p.z)*smooth(-.625f,-.79f,n.y);
 const float tone=skirt*(.30f+.70f*guard)*(.20f+.83f*pearl);
 // Keep dark hairs and the gold along the oblique side of the abdomen.
 h.c=capped(h.c+V(49.f,65.f,68.f)*(tone*smooth(84.f,192.f,h.c.x)));
 // Gently align the wisps into a softer rim without flattening the down.
 const float tip=dot(h.delta,n),base=dot(h.delta+2.f*h.bow,n);
 const float loft=skirt*(.33f+.33f*guard)*(.39f-tip);
 const float lift=max(-max(0.f,min(tip,base)-.045f),loft);
 const float stray=skirt*.37f*smooth(.83f,1.64f,-h.delta.y);
 h.delta+=n*lift+stray*proj(V(0,-.58f-h.delta.y,0),n);
}
}
