#pragma once
#include "geometry.hpp"
namespace dapple {
// Paired pale guards and shaded neighbours across a lock. Turn the
// lattice away from both hair axes so flecks cannot fall into rows.
float fleck(float u,float v,float x){
 V a(.738f,.548f,-.393f),b(.444f,.043f,.895f);
 V q=a*u+b*v+cross(a,b)*x;
 return noise(q)-.36f*noise(q+a*1.06f)-.31f*noise(q-a*1.21f);
}
V flank(V p,V delta,V bow,V n,V c,float ao){
 float x=fabsf(p.x),y=p.y,z=p.z;
 if(z<=-22.f||z>=13.f||x<=1.63f||y<=24.54f)return c;
 float left=float(p.x>0.f);
 float body=smooth(-22,-17,z)*smooth(13,5,z)*smooth(1.63f,4.14f,x);
 float ripple=.43f*noise(.68f*p)+.24f*noise(1.52f*p);
 float hip=smooth(-10,-16,z),blade=smooth(-4,6,z);
 float bottom=24.76f+1.13f*blade+2.84f*hip;
 float mantle=body*smooth(bottom,bottom+2.33f,y+ripple);
 if(mantle<.0001f)return c;
 // Silver runs diagonally from the high hip down across the ribs.
 float crest=29.69f-.369f*max(z,-15.f)+.21f*max(z,0.f)-left*.67f;
 float stripe=bell((y+ripple-crest)/(3.04f-.36f*hip+.44f*left))*smooth(9.f,1.55f,z)*smooth(-21,-13,z);
 float silver=(.54f+.41f*smooth(3.f,-7.f,z)+.046f*left)*stripe;
 float high=smooth(crest+1.28f,crest+3.85f,y+ripple);
 float raised=bell((z+11.7f)/6.21f)*stripe*(1-.91f*left);
 float dark=hip*(1-stripe);
 // Follow existing tips where the coat is visible. Short underfur
 // retains more of the original body tone than the raised guards.
 V q=p+proj(delta*.637f+bow*.32f,n);
 float wave=.061f*noise(1.25f*q)+.024f*noise(2.53f*q);
 float u=q.y-.584f*q.z+wave-.558f*max(0.f,-8.f-q.z);
 float fine=fleck(u*8.94f,q.z*4.24f,q.x*1.53f);
 float medium=fleck((u+.16f*q.z)*5.48f,q.z*2.28f,q.x*2.05f);
 float grain=noise(q*13.18f);
 float guard=smooth(.87f,1.025f,ao);
 float key=.77f*fine+.51f*medium+.21f*grain+.092f*guard-.045f+.182f*raised+.018f*blade+.019f*left;
 // On the hip a few crossing groups break up the long horizontal comb.
 float hipKey=noise(V((q.z-.66f*q.y)*3.26f,q.y*1.72f,q.x*2.38f));
 key+=dark*(.91f*hipKey+.39f*noise(1.21f*q)-.116f)-.051f*high;
 float pale=smooth(.093f,.207f,key);
 float jet=smooth(-.03f,-.178f,key);
 V base=mix(V(179,114,72),V(147,92,55),high);
 base=mix(base,V(151,105,75),dark);
 base=mix(base,V(164,133,105),silver);
 V pearl=mix(V(245,188,143),V(217,160,123),high);
 pearl=mix(pearl,V(232,215,197),dark);
 pearl=mix(pearl,V(242,250,243),silver);
 V pepper=mix(base,V(54,32,22),jet);
 V salt=mix(pepper,pearl,pale);
 float level=.56f+.382f*guard-.135f*left-.16f*blade-.057f*high;
 return capped(mix(c,salt,mantle*level));
}
}
