#pragma once
#include "coat.hpp"

// Fine, individually rooted guard hairs along the exposed lip of the pinna.
// Add last so the other passes keep their original strand indices and seeds.
namespace rim39 {
inline void grow(){
 if(groomQuality<=0)return;
 constexpr int W=earPile::width;
 int ear=0;
 for(const auto& ch:charts){
  if(!earPile::supports(ch))continue;
  const bool left=ear++==0;
  const V axis=norm(V(left?4.12f:-4.12f,8.09f,-.30f));
  const uint32_t salt=left?0x93c0e86du:0xb2fc1647u;
  auto at=[&](int i,int j)->const Point&{
   return pts[ch.start+W*j+i%(W-1)];
  };
  // Use patch()'s diagonal and the welded seam. The terminal ridge
  // joins the two skins, so stop at the last complete ring below it.
  for(int j=23;j<ch.v-1;j++)for(int i=0;i<ch.u;i++)for(int k=0;k<2;k++){
   const Point &a=at(i,j),&b=at(i+1,j+1),&c=at(i+1-k,j+k);
   const float area=.5f*len(cross(b.p-a.p,c.p-a.p));
   Random r{hash32(salt+uint32_t(2*(j*(W-1)+i)+k))};
   const int count=int(436.f*groomQuality*area+r());
   for(int h=0;h<count;h++){
    float x=r(),y=r();
    if(x+y>1.f){x=1.f-x;y=1.f-y;}
    const float z=1.f-x-y;
    const float arc=.25f*(i+y+(k?0.f:z));
    const float t=earPile::station(j+y+(k?z:0.f));
    const float m=arc>17.f?arc-22.f:arc;
    const float run=smooth(3.21f,5.29f,t);
    const float cap=smooth(7.32f,8.89f,t);
    const float leading=bell((m-.54f-.27f*cap)/(1.27f+.39f*cap));
    const float outer=bell((arc-12.87f+.96f*cap)/1.74f)*smooth(6.57f,8.37f,t);
    const float crest=smooth(8.54f,9.06f,t);
    const float amount=max({run*leading*(left?.83f:.59f),.41f*outer,.43f*crest});
    if(r()>=amount)continue;
    const V p=x*a.p+y*b.p+z*c.p,n=norm(x*a.n+y*b.n+z*c.n);
    // Follow the rising edge of the fold. Neighbours share a slight
    // cant and separation, leaving gaps between the longer filaments.
    const V rise=k?c.p-a.p:b.p-c.p;
    const V lay=proj(norm(rise)+.58f*axis,n);
    if(len2(lay)<.04f||len2(n)<.9f)continue;
    const V along=norm(lay),across=cross(n,along);
    const float group=noise(p*3.36f),grain=noise(p*9.42f);
    const float fly=smooth(.81f,.99f,r());
    const float turn=.32f*group+.13f*grain+.18f*r.pm();
    const float size=(.213f-.077f*cap)*(.97f+.17f*group+.21f*r.pm()+.29f*fly);
    const float lift=.37f+.10f*grain+.12f*r.pm()+.18f*fly+.079f*cap;
    // On the tighter outer fold the lip closes across the tips during
    // the bow. Give this patch enough lift to clear the folding ridge.
    const float bend=left?smooth(10.f,11.f,arc)*smooth(14.f,13.f,arc)*
                            smooth(6.7f,7.2f,t)*smooth(8.45f,8.05f,t):0.f;
    const V end=size*(norm(along+turn*across)+lift*n)+(.060f*bend)*n;
    const V bow=size*(.135f*n+(.065f*r.pm()-.17f*turn)*across);
    // Carry the skin's warm transition onto the shafts. A few ash
    // points on the lining taper out before the charcoal reverse.
    V pigment=x*a.c+y*b.c+z*c.c;
    const float flax=leading*smooth(-.38f,.46f,m)*(.095f+.24f*fly)*(.99f-.46f*crest);
    pigment=mix(pigment,V(226,210,181),flax);
    pigment*=1.01f+.112f*group+.16f*r.pm();
    const float width=.0048f+.0034f*r()+.00061f*fly;
    const float ao=x*a.ao+y*b.ao+z*c.ao;
    fur.push_back({p-.007f*n,end,bow,n,capped(pigment),rootSkin(a,b,c,x,y,z),width,ao});
   }
  }
 }
}
}
