#pragma once
#include "geometry.hpp"
struct Strand{V root,delta,bow,n,c;Skin skin;float width,ao;};
vector<Strand> fur;
float groomQuality=1;
void grow(float quality){
 groomQuality=quality;
 fur.clear();if(quality<=0)return;
 fur.reserve(400000*quality);
 for(size_t i=0;i<tris.size();i++){
  auto [ia,ib,ic]=tris[i];
  const auto &a=pts[ia],&b=pts[ib],&c=pts[ic];
  float avg=(a.fur.length+b.fur.length+c.fur.length)/3.f;
  if(avg<.021f)continue;
  float area=.5f*len(cross(b.p-a.p,c.p-a.p));
  float count=quality*area*(78+224.f/(.62f+avg))*(a.fur.density+b.fur.density+c.fur.density)/3.f;
  Random rng{hash32(i+637)};
  int N=int(count+rng());
  for(int it=0;it<N;it++){
   float x=rng(),y=rng();
   if(x+y>1){x=1-x;y=1-y;}
   float z=1-x-y;
   V p=a.p*x+b.p*y+c.p*z,n=norm(a.n*x+b.n*y+c.n*z);
   V flow=a.fur.dir*x+b.fur.dir*y+c.fur.dir*z;
   float l=a.fur.length*x+b.fur.length*y+c.fur.length*z;
   if(l<.027f || len2(n)<.5f)continue;
   float density=a.fur.density*x+b.fur.density*y+c.fur.density*z;
   float lift=a.fur.lift*x+b.fur.lift*y+c.fur.lift*z;
   float variation=a.fur.variation*x+b.fur.variation*y+c.fur.variation*z;
   float silver=a.fur.silver*x+b.fur.silver*y+c.fur.silver*z;
   V t=proj(flow,n);
   if(len2(t)<.002f)t=tangent(n);
   t=norm(t);
   V across=cross(n,t);
   // Wind through the natural waves; fine tufts converge without moving roots.
   float strand=smooth(.46f,2.55f,l);
   float wave=noise(p*.82f),swirl=noise(p*1.71f+V(2,0,0));
   float locks=noise(p*4.37f),tipNoise=noise(p*7.f+V(3,7,9));
   float stray=rng(),white=rng()<silver;
   float guard=(stray>.971f?1.f:0.f);
   float dl=clamp(1+.16f*wave+.24f*locks+.19f*swirl+.18f*rng.normal(),.39f,1.68f);
   float clump=(noise((p+across*.058f)*4.0f)-noise((p-across*.058f)*4.0f))*.42f;
   V main=t+across*(.28f*wave+.29f*swirl+clump+.13f*tipNoise+.182f*rng.normal()+guard*.21f*rng.pm());
   float up=lift*(.91f+.54f*locks+.29f*rng.normal()+.22f*wave)+guard*rng()*.42f;
   float L=l*dl*(1+.34f*guard+.17f*white);
   V delta=norm(main)*L+n*(up*L-L*L*.035f);
   V bow=n*(L*(.17f+.109f*swirl+.063f*rng.normal()))+across*(L*(rng.pm()*.066f+.045f*swirl));
   V col=a.c*x+b.c*y+c.c*z;
   float grey=clamp1(col.z*.005f);
   float variationTerm=clamp(1+variation*(.87f*rng.normal()+.71f*tipNoise+.85f*locks+.51f*wave),.41f,1.51f);
   col=mix(col,mix(V(214,188,148),V(229,223,204),grey),white*(.77f+.23f*rng()));
   col*=variationTerm;
   col+=V(9,5,-1)*(rng.normal()*.51f);
   if(rng()<.024f)col*=.49f;
   float w=(.016f+.006f*strand)*(.73f+rng()*.62f)*(.96f+.36f*guard+.14f*white);
   w/=sqrtf(max(.6f,density));
   float ao=a.ao*x+b.ao*y+c.ao*z;
   Skin skin=blend(blend(a.skin,b.skin,y/max(.00001f,x+y)),c.skin,z);
   fur.push_back({p-n*.012f,delta,bow,n,capped(col),skin,w,ao});
  }
 }
 cout<<fur.size()<<" strands\n";
}
