#pragma once
#include "coat.hpp"
namespace tailbrush {
// The down follows the existing skin. Only the outer guard direction
// changes. Lay the fan flatter above and below the shaft and gather
// the guards along the narrowing white end without moving their roots.
void taper(Strand& h,V pivot){
 V n=h.n,p=h.root-pivot,r=norm(V(n.x,n.y,0)),side(-r.y,r.x,0);
 float reach=(-p.z-.68f*h.delta.z)/39.f;
 float tuft=smooth(.665f,.845f,reach)*smooth(1.053f,.967f,reach);
 float shaft=smooth(.155f,.344f,reach)*smooth(.755f,.574f,reach);
 float face=fabsf(p.y)/max(.04f,sqrtf(p.x*p.x+p.y*p.y));
 float flat=smooth(.15f,.94f,face),wide=smooth(.66f,.18f,face);
 float cosine=dot(r,n),gate=smooth(.16f,.68f,cosine);
 float gain=gate/max(.2f,cosine);
 // The short dark edge beneath the white flag lies close to the
 // shaft. Ease the last outer locks into that narrower end.
 float station=-p.z/39.f;
 float lower=smooth(.44f,.72f,station)*smooth(.94f,.81f,station)*smooth(.3f,-.62f,copysignf(face,p.y));
 float flag=smooth(.717f,.854f,station);
 float rake=.630f*tuft+shaft*(.335f*flat-.090f*wide);
 float press=gain*(rake+(1.f-rake)*(.220f*lower+.320f*flag));
 float focus=.120f*tuft*gate*smooth(.55f,1.53f,len(h.delta));
 // The direction normal to the shaft has no axial component. Every
 // fibre retains its original reach along the brush, even at the tip.
 V d=h.delta-r*(press*max(0.f,dot(h.delta,n)-.06f))-side*(focus*dot(h.delta,side));
 V b=h.bow-r*(press*max(0.f,dot(h.bow,n)))-side*(focus*dot(h.bow,side));
 float low=min(dot(h.delta,n),dot(h.delta+h.bow*2.f,n));
 float after=min(dot(d,n),dot(d+b*2.f,n));
 h.delta=d+r*(gain*max(0.f,min(.04f,low)-after));
 h.bow=b;
}
// Only the offsets and bows change. Each strand stays with its original
// skin patch throughout the rotation of the first caudal joint.
void settle(Strand& h,V pivot){
 V p=h.root,n=h.n;
 float x=fabsf(p.x),y=p.y-pivot.y,z=pivot.z-p.z;
 if(z< -4.6f||x>5.4f||y>6.f)return;
 bool tail=false;
 for(int k=0;k<4;k++)tail|=h.skin.w[k]>0.f&&h.skin.j[k]>=Brush0&&h.skin.j[k]<=Brush11;
 if(z>7.f){if(tail)taper(h,pivot);return;}
 if(y< -1.32f)return;
 V old=proj(h.delta,n);
 float length=len(old);
 if(length<.074f)return;
 V dir=old/length;
 float cloud=noise(.97f*p),kink=noise(3.32f*p);
 Guide lock=cell(p+.29f*dir,.371f,dir);
 float grain=lock.pm(8),wisp=noise(8.42f*p);
 // Light, long guard hairs sit under the shorter russet locks at the join.
 float pale=smooth(79.f,165.f,h.c.z);
 float guard=smooth(.87f,1.032f,h.ao);
 float transition=z+.67f*cloud+.64f*grain+.35f*kink;
 float reach,height,weight;
 V axis;
 if(tail){
  // Fine proximal guards lie close to the sleeve. A few russet
  // strands stand proud where the long silver groups begin to fan.
  float dorsal=smooth(-1.32f,.22f,y);
  weight=smooth(6.14f,.82f,transition)*dorsal;
  if(weight<.001f)return;
  axis=V(-.127f*p.x+.083f*cloud+.085f*grain,-.326f-.092f*cloud,-1.f);
  reach=length*(.922f-.523f*pale+.113f*grain+.092f*kink+.066f*guard);
  height=.231f+.093f*guard+.138f*grain+.092f*cloud+.061f*wisp-.226f*pale;
 }else{
  // The rump lays a fringe over the socket. The longest locks start
  // just above it, where the dorsal coat turns toward the ground.
  float width=smooth(5.2f,2.43f,x+.45f*kink);
  weight=width*smooth(-3.69f,-.67f,transition)*smooth(.97f,1.97f,y)*smooth(5.71f,3.47f,y)*smooth(-.28f,-.69f,n.z);
  if(weight<.001f)return;
  axis=V(-.20f*p.x+.185f*cloud,-1.f,-.95f);
  reach=length*(1.238f+.185f*grain+.111f*cloud+.14f*guard);
  height=1.386f+.598f*guard+.361f*grain+.199f*cloud+.211f*wisp-.119f*pale;
 }
 V comb=norm(mix(dir,norm(proj(axis,n)),tail?.71f:.68f));
 V side=cross(n,comb);
 float pull=.61f*dot(lock.offset,side);
 V tangent=norm(comb+side*(.18f*lock.pm(38)+.155f*kink+.097f*wisp+pull/max(.53f,reach)));
 V delta=tangent*reach+n*max(.076f,height);
 V bow=n*max(.051f,reach*(.179f+.078f*grain)+.04f*guard)+(cross(n,tangent)*(.08f*lock.pm(45)+.078f*wisp))*min(reach,1.f);
 h.delta=mix(h.delta,delta,weight);
 h.bow=mix(h.bow,bow,weight);
 // Protect the entire quadratic against a grazing start below the skin.
 h.delta+=n*max(0.f,.018f-min(dot(h.delta,n),dot(h.delta+h.bow*2.f,n)));
}
}
