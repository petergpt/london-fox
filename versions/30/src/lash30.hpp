#pragma once
#include "skull.hpp"
#include "coat.hpp"
// The four margins move independently. Work on their final skin and
// interpolate every root on the same diagonal as the triangulated chart.
namespace lash {
// For a blend of rotations about the same centre, bound the radial
// contraction of any vector. The fitted angle envelopes are 43 and 30
// degrees relative to the skull and 55 degrees between the lids.
float distanceScale(Skin a){
 float loss=0;
 for(int i=0;i<3;i++)for(int j=i+1;j<4;j++){
  int x=min(a.j[i],a.j[j]),y=max(a.j[i],a.j[j]);
  float angle=x>Skull?55.f:(y>LidUR?30.f:43.f);
  loss+=2*a.w[i]*a.w[j]*(1-cosf(rad*angle));
 }
 return sqrtf(max(0.f,1-loss));
}
// The ordinary coat generator also lays roots at the edge of the
// fold. Do not let these or the extra fibres graze the eye at maximum
// compression. All three controls must stay on the outside of a common
// tangent plane, with space for the tapered ribbon and packing tolerances.
bool atRisk(const Strand& h,V eyes){
 bool lid=false;
 for(int j:h.skin.j)if(j>=LidUL&&j<=LidLR)lid=true;
 if(!lid)return false;
 V root=h.root-eyes-eyeCenter(sgn(h.root.x-eyes.x));
 V n=norm(root);
 float edge=min(0.f,min(dot(n,h.delta),dot(n,h.delta*.5f+h.bow)));
 return (len(root)+edge)*distanceScale(h.skin)<eyeR*ocular::globeScale+.012f+1.58f*h.width;
}
void finish(V eyes){
 int count=0;
 for(auto& ch:charts){
  if(ch.name!="Eyes"||ch.u!=84||ch.v!=39)continue;
  int s=count<2?-1:1,up=count++%2?-1:1;
  V across=eyeAcross(s),front=eyeFront(s),north=eyeUp();
  auto at=[&](int i,int j)->Point&{return pts[ch.start+85*j+i];};
  auto depth=[](float b){return .61f*b+.78f*b*b;};
  for(int j=0;j<25;j++)for(int i=0;i<=84;i++){
   Point& a=at(i,j);
   float t=-cosf(PI*i/84.f),d=depth(j/39.f);
   float duct=smooth(-.50f,-.94f,t)*(1-smooth(.35f,.71f,d));
   float arch=smooth(.045f,.109f,d)*(1-smooth(.155f,.34f,d));
   float fold=noise((a.p-eyes)*V(8.2f,13.9f,5.4f));
   float crease=noise((a.p-eyes)*24.3f);
   V warm=mix(V(38,26,23),V(84,50,28),smooth(.075f,.36f,d+.033f*crease));
   warm*=1.f+.21f*fold+.113f*crease;
   a.c=mix(a.c,warm,duct*(up>0?.461f:.602f));
   float liner=up<0?smooth(.045f,.108f,d)*(1-smooth(.13f,.242f,d)):0;
   a.c*=1-.244f*liner;
   a.c*=1+arch*(.108f*fold+.078f*crease);
  }

  auto seed=[&](float a,float b,int group,Random& r){
   float u=a*84.f,v=b*39.f;
   int i=min(83,int(u)),j=min(38,int(v));
   float du=u-i,dv=v-j;
   auto &A=at(i,j),&B=at(i+1,j+1),&C=du>=dv?at(i+1,j):at(i,j+1);
   float x=1-max(du,dv),y=min(du,dv),z=fabsf(du-dv);
   V p=x*A.p+y*B.p+z*C.p;
   V n=norm(x*A.n+y*B.n+z*C.n);
   V radial=norm(p-eyes-eyeCenter(s));
   if(dot(n,radial)<.18f||len2(n)<.5f)return;
   float t=-cosf(PI*a),d=depth(b);
   float tuft=noise((p-eyes)*V(7.4f,11.6f,6.2f));
   float grain=noise((p-eyes)*28.2f);
   float nasal=smooth(-.39f,-.91f,t);
   float sweep=up*(.34f+.25f*tuft)+t*.32f;
   float tip=r(),q=r.pm();
   float fade=smooth(.048f,.098f,d);
   V base=x*A.c+y*B.c+z*C.c;
   V c;float length,width;
   V flow,curve;
   if(group==0){
    // Sparse upper cilia project forward from the lid. The roots flare
    // toward the brow before the tips sweep out over the temporal fold.
    if(t<-.78f||t>.96f)return;
    float taper=smooth(-.74f,-.16f,t)*(1-smooth(.681f,.94f,t));
    float arch=.20f+.31f*t+.37f*tuft+.17f*q;
    flow=front*(.67f-.32f*t)+north*(arch-.48f)+across*(.295f+.38f*t+.18f*grain);
    curve=n*.06f-north*.188f-across*.044f;
    length=(.105f+.109f*taper+.055f*tip)*(.91f+.26f*r.pm()+.12f*tuft);
    width=.0064f+.0041f*r();
    c=V(39,26,22)*(1+.36f*grain+.31f*q);
   }else{
    // Very short, warm down at the root of the muzzle. Darker hairs
    // lead into the longer cinnamon guard hairs above the eye.
    float dir=group==1?.6f+.392f*tuft:1.f;
    float inner=group==1?smooth(-.48f,-.86f,t):.47f*nasal;
    float upward=mix(sweep,up*(.71f+.54f*tuft),inner);
    float wet=smooth(-.92f,-.999f,t);
    upward=mix(upward,.19f+.64f*tuft,wet);
    flow=across*(dir-1.283f*inner+.199f*q)+north*(upward+.32f*grain+.204f*r.pm());
    flow=norm(proj(flow,n))+n*(.315f+.155f*tip+.103f*grain+.14f*nasal);
    curve=n*(.14f+.06f*q)-up*.03f*north;
    float mixLight=smooth(.075f,.448f,d+tuft*.061f+.041f*q);
    if(group==3){
     V trail=across*(1.f+.205f*tuft)+north*(up*.275f+.29f+.23f*grain+.18f*q);
     flow=norm(proj(trail,n))+n*(.385f+.161f*grain);
     curve=n*.117f+.064f*up*north;
    }
    length=(.081f+.117f*mixLight+.050f*tip)*(.95f+.295f*q+.22f*tuft)*(.71f+.29f*fade);
    width=.0067f+.0032f*r();
    float silver=smooth(.934f,.998f,tip)*mixLight;
    c=mix(V(45,31,27),V(142,79,46),mixLight);
    c=mix(c,base,group==3?.573f:.316f)+V(47,48,37)*silver;
    c*=.916f+.35f*q+.185f*grain+.235f*tuft;
   }
   V delta=norm(flow)*length;
   V bow=curve*length;
   V half=delta*.5f+bow;
   for(V dir:{radial,n}){
    delta+=dir*max(0.f,.019f-dot(delta,dir));
    half+=dir*max(0.f,.012f-dot(half,dir));
   }
   if(dot(delta,n)<.016f||dot(half,n)<.01f)return;
   bow=half-delta*.5f;
   Skin skin=rootSkin(A,B,C,x,y,z);
   V root=p-.0065f*n;
   fur.push_back({root,delta,bow,n,capped(c),skin,width,.940f});
  };
  Random r{hash32(0x9ab36f8u+count*2357u)};
  if(up==1)for(int i=0;i<94;i++){
   float a=.258f+.612f*(i+r())/94.f;
   seed(a,.094f+.048f*r()+.012f*r.pm(),0,r);
  }
  for(int i=0;i<1470*groomQuality;i++){
   float a=.365f*r();
   float b=.119f+.44f*r();
   if(b<.177f+.038f*noise({a*13,b*8,float(s)})&&r()<.79f)continue;
   seed(a,b,1,r);
  }
  for(int i=0;i<(up>0?1040:489)*groomQuality;i++){
   float a=.225f+.731f*r();
   float b=.127f+.217f*r();
   if(up<0)b+=.076f;
   seed(a,b,2,r);
  }
  for(int i=0;i<(up>0?604:479)*groomQuality;i++){
   float a=.721f+.275f*r(),b=.108f+.244f*r();
   if(a<.821f&&r()>.53f)continue;
   seed(a,b,3,r);
  }
  if(up<0){
   auto first=ch.start-85*40;
   for(int j=0;j<35;j++)for(int i=0;i<12;i++){
    auto& top=pts[first+85*j+i];auto& bottom=at(i,j);
    float d=depth(j/39.f);
    float taper=1.f-smooth(.0f,.116f+.216f*d,len(top.p-bottom.p));
    V col=mix(top.c,bottom.c,.31f);
    V normal=norm(top.n+bottom.n);
    for(Point* v:{&top,&bottom}){
     v->c=mix(v->c,col,taper);
     v->n=norm(mix(v->n,normal,taper));
    }
   }
  }
 }
 fur.erase(remove_if(fur.begin(),fur.end(),[&](const Strand& h){return atRisk(h,eyes);}),fur.end());
}
}
