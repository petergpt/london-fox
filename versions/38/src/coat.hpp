#pragma once
#include "geometry.hpp"
#include "body_colour.hpp"
struct Strand{V root,delta,bow,n,c;Skin skin;float width,ao;float cheek=0;};
#include "auricle29.hpp"
vector<Strand> fur;
float groomQuality=1;
// Deterministic clumps in the undeformed 3D coat. The same lock is used by
// both underfur and guards, by the editor, and by the higher density proofs.
struct Guide {
 V offset;uint32_t key;
 float val(int i)const{return hashf(key+937*i);}
 float pm(int i)const{return val(i)*2-1;}
};
Guide cell(V p,float spacing,V axis){
 V a=p/spacing;
 int x=floorf(a.x),y=floorf(a.y),z=floorf(a.z);
 float best=1.e5f;
 Guide g{};
 for(int k=z-1;k<=z+1;k++)for(int j=y-1;j<=y+1;j++)for(int i=x-1;i<=x+1;i++){
  uint32_t key=hash32(i*145721u+j*371989u+k*6843719u+3627);
  V v=V(i,j,k)+V(.12f)+V(hashf(key),hashf(key+1),hashf(key+2))*.76f-a;
  // Clumps are elongated in the direction of growth.
  float d=len2(v)-.55f*sq(dot(axis,v));
  if(d<best){best=d;g={v*spacing,key};}
 }
 return g;
}
// Projected weights at the barycentric root. Drop only after the three
// corners have been accumulated. Small joint weights matter at the collar.
Skin rootSkin(const Point &a,const Point &b,const Point &c,float x,float y,float z){
 if(a.skin.w[0]>.99999f&&b.skin.w[0]>.99999f&&c.skin.w[0]>.99999f&&a.skin.j[0]==b.skin.j[0]&&a.skin.j[0]==c.skin.j[0])return a.skin;
 uint8_t j[12];float w[12];int n=0;
 auto accumulate=[&](const Skin& s,float area){
  for(int i=0;i<4;i++)if(s.w[i]*area>1.e-7f){
   int k=0;while(k<n&&j[k]!=s.j[i])k++;
   if(k==n){j[n]=s.j[i];w[n++]=0;}
   w[k]+=s.w[i]*area;
  }
 };
 accumulate(a.skin,x);accumulate(b.skin,y);accumulate(c.skin,z);
 if(!n)return a.skin;
 Skin out;float total=0;
 for(int i=0;i<min(n,4);i++){
  int ix=max_element(w,w+n)-w;out.j[i]=j[ix];out.w[i]=w[ix];total+=w[ix];w[ix]=-1.f;
 }
 for(float& f:out.w)f/=total;
 return out;
}
// Foot and leg skin overlap at the pastern. Remember the exact span
// grown from paw triangles so the foot pass never moves the lower leg.
struct PawSpan {size_t firstVertex,lastVertex,firstHair,lastHair;};
PawSpan pawRun{};
void grow(float quality,const vector<float>& cheek={}){
 pawRun={};
 earPile::records.clear();
 groomQuality=quality;
 fur.clear();if(quality<=0)return;
 fur.reserve(1300000*quality);
 int brush=1<<28,paws=1<<28,body=1<<28,ears=1<<28,earEnd=0;
 for(auto &ch:charts){
  if(earPile::supports(ch)){ears=min(ears,ch.start);earEnd=ch.start+(ch.u+1)*(ch.v+1);}
  if(ch.name=="Brush"){brush=ch.start;body=brush+(ch.u+1)*(ch.v+1);}
  if(ch.name=="Forepaw L")paws=min(paws,ch.start);
 }
 for(size_t i=0;i<tris.size();i++){
  auto [ia,ib,ic]=tris[i];
  const auto &a=pts[ia],&b=pts[ib],&c=pts[ic];
  float avg=(a.fur.length+b.fur.length+c.fur.length)/3.f;
  if(avg<.021f)continue;
  bool isBody=ia>=body,isFace=ia<paws,isBrush=ia>=brush&&ia<body;
  bool isPaw=ia>=paws&&ia<brush;
  bool onEar=ia>=ears&&ia<earEnd;
  float area=.5f*len(cross(b.p-a.p,c.p-a.p));
  float count=quality*area*(98+219.f/(.62f+avg))*(a.fur.density+b.fur.density+c.fur.density)/3.f;
  // Keep the same roots, colours and directions on the rest of the animal
  // after retiring 1,792 uncoated triangles before the ear surfaces.
  const size_t strandSeed=i+(ia>=ears?1792:0);
  Random rng{hash32(strandSeed+637)};
  int N=int(count+rng());
  for(int it=0;it<N;it++){
   float x=rng(),y=rng();if(x+y>1){x=1-x;y=1-y;}
   float z=1-x-y;
   V p=a.p*x+b.p*y+c.p*z,n=norm(a.n*x+b.n*y+c.n*z);
   V flow=a.fur.dir*x+b.fur.dir*y+c.fur.dir*z;
   float l=a.fur.length*x+b.fur.length*y+c.fur.length*z;
   if(l<.027f || len2(n)<.5f)continue;
   float density=a.fur.density*x+b.fur.density*y+c.fur.density*z;
   float lift=a.fur.lift*x+b.fur.lift*y+c.fur.lift*z;
   float variation=a.fur.variation*x+b.fur.variation*y+c.fur.variation*z;
   float silver=a.fur.silver*x+b.fur.silver*y+c.fur.silver*z;
   V t=proj(flow,n);if(len2(t)<.002f)t=tangent(n);
   t=norm(t);
   V across=cross(n,t);
   V col=a.c*x+b.c*y+c.c*z;
   float lengthWeight=smooth(.45f,2.62f,l);
   float ruff=isBody?smooth(13.4f,19.3f,p.z)*smooth(16.3f,20.5f,p.y)*smooth(34.4f,27.4f,p.y):0;
   float silvered=smooth(.06f,.24f,silver);
   float locks=isFace?.17f:(isBrush?.56f:isPaw?.238f:.315f);
   Guide cluster=cell(p,locks,t);
   Guide tuft=cell(p,locks*2.56f,t);
   float micro=cluster.pm(3),macro=tuft.pm(1);
   float wave=noise(p*.75f),wavelet=noise(p*1.5f+V(2,2.5f,-7.f));
   float striation=noise((p+t*.07f)*3.1f);
   float clump=mix(.48f,.75f,lengthWeight)+.126f*ruff;
   float tip=rng();
   bool guard=tip<.36f+.185f*lengthWeight;
   bool stray=tip<.015f+.008f*lengthWeight;
   bool wool=tip>.79f;
   float darkBrow=isFace&&col.y<55.f?1.f:0.f;
   float spec=clamp1(silver*(1.f+.74f*micro+.42f*macro+.22f*striation)*(guard?1.39f:.69f));
   bool white=rng()<spec && col.x>47.f;
   float fvar=clamp(1+.131f*macro+.153f*cluster.pm(2)+.106f*wavelet+.06f*wave+.093f*rng.normal(),.53f,1.38f);
   float lap=guard?1.123f:(wool?.537f:.841f);
   lap*=1+.21f*stray+.077f*white;
   // Tame stray flyaways. The largest coherent locks are under the jaw.
   float L=l*fvar*lap;
   float drag=mix(.49f,.76f,ruff);
   float convergence=(dot(cluster.offset,across)*clump+.45f*dot(tuft.offset,across)*drag)*(stray?.28f:1.f);
   float wind=.18f*wave+.14f*wavelet+tuft.pm(4)*(.119f+.049f*ruff)+cluster.pm(6)*.105f;
   wind+=rng.normal()*(stray?.268f:(wool?.131f:.076f));
   float angle=wind+convergence/max(L,.36f*l+.22f);
   V comb=norm(t+across*angle);
   float up=lift*clamp(1+.31f*macro+.36f*cluster.pm(5)+.15f*wave+.081f*rng.normal(),.39f,1.69f);
   up+=(stray?.198f*rng():wool?.12f:0);
   up+=.042f*guard*silvered;
   up+=.098f*ruff*cluster.pm(2);
   float fold=smooth(1.1f,2.76f,L);
   up-=fold*(.08f+.055f*ruff)*(isBrush?.12f:1.f);
   V delta=comb*L+n*((up-.024f*L)*L);
   if(isBrush)delta.y-=.014f*L*L;
   V bow=n*(L*(.158f+.084f*wavelet+.046f*rng.normal()))+across*(L*(.049f*cluster.pm(4)+.046f*rng.pm()-.23f*angle));
   float mottle=.74f*micro+.57f*macro+.25f*wave+.43f*striation;
   float tone=clamp(1+variation*(mottle+.79f*rng.normal()),.41f,1.53f);
   if(white){
    V pale=mix(V(213,170,122),V(210,205,195),clamp1(col.z*.0069f+.27f*silvered));
    col=mix(col,pale,.67f+.29f*rng());
    tone=mix(tone,1.f,.42f);
   }
   // Broken black and white guard-hair groups on the neck and the flank.
   float charred=clamp1((.147f*silvered+.037f+.34f*ruff)*(.93f-1.04f*macro-.62f*micro));
   if(!white&&rng()<charred){
    col*=mix(.65f,.315f,smooth(.18f,.62f,charred));
    if(!wool)delta*=1.126f;
   }
   if(ruff>.11f && col.x<195 && col.z>68){
    if(cluster.val(15)<.26f){col=mix(col,V(233,241,234),.84f);delta*=1.11f;}
    if(tuft.val(19)<.23f)col*=.49f;
   }
   col*=tone;
   col+=V(9,4,-1)*(rng.normal()*.46f*(1-darkBrow*.54f));
   if(isBody)col=body_colour::hair(p,n,delta,a.c*x+b.c*y+c.c*z,col,micro,macro,guard,wool);
   // A few ash and ochre strands catch the light even in the black
   // stocking. Keep them clustered and in the direction of the coat.
   if((isPaw||isBody)&&p.y<12.f&&guard){
    float cuff=smooth(12.f,8.f,p.y)*smooth(.35f,1.7f,p.y);
    float smoke=clamp1(.145f+.115f*macro+.069f*micro);
    float scatter=smooth(98.f,48.f,col.x)*cuff;
    if(tip<smoke){
     V fibre=mix(V(119,105,93),V(107,111,116),clamp1(.57f-.42f*n.x*sgn(p.x)+.17f*macro));
     col=mix(col,fibre,(.16f+.215f*cluster.val(14))*scatter);
     delta*=1.f+.09f*scatter;
    }
   }
   // Between the pads the tufts turn along the contact plane. Keep the
   // end and middle controls of each quadratic above the neutral ground.
   if(isPaw&&p.y<.72f){
    float under=smooth(.62f,.17f,p.y)*smooth(-.14f,-.78f,n.y);
    float along=1.f+1.35f*under;
    delta.x*=along;delta.z*=along;
    delta.y=max(delta.y,-.58f*p.y);
    bow.y=max(bow.y,-.66f*p.y-.5f*delta.y);
    V ash=V(111,103,97)*(1.f+.24f*micro+.16f*macro);
    col=mix(col,ash,under*(guard?.76f:.42f));
   }
   float w=(.0156f+.0068f*lengthWeight)*(.82f+rng()*.39f)*(guard?1.16f:.96f);
   w/=sqrtf(max(.66f,density));
   float ao=a.ao*x+b.ao*y+c.ao*z;
   ao*=wool?.813f:(guard?1.033f:.989f);
   Skin skin=rootSkin(a,b,c,x,y,z);
   if(isPaw){
    if(!pawRun.lastHair)pawRun={size_t(paws),size_t(brush),fur.size(),0};
    pawRun.lastHair=fur.size()+1;
   }
   fur.push_back({p-n*.013f,delta,bow,n,capped(col),skin,w,ao});
   if(size_t(ia)<cheek.size()&&size_t(ib)<cheek.size()&&size_t(ic)<cheek.size())
    fur.back().cheek=x*cheek[ia]+y*cheek[ib]+z*cheek[ic];
   if(onEar)earPile::record(fur.size()-1,ia-ears,ib-ears,ic-ears,x,y,z,guard,micro,macro);
  }
 }
 cout<<fur.size()<<" strands\n";
}
