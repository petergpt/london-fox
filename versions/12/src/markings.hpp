#pragma once
#include "skull.hpp"
#include "pigment.hpp"

// C0262. Work in the undeformed head with the eyes at Y=Z=0.
// Apply after pigment(), before positioning the skull or growing the coat.
namespace markings {
// Extract local pale tips from the existing three C0262 observations.
// The difference is taken against a 3.8 mm ring in each still. Low
// frequencies and the absolute brightness of the still are discarded.
struct Speckle {
 const Observations& src;
 const Mat front=rz(2.96f)*ry(1.7f)*rx(29.f);
 const Mat side=ry(-81.f)*rx(27.f);
 const Mat third=rz(2.67f)*ry(-21.9f)*rx(23.f);
 float sample(int i,V at)const{
  const V A(.38f,0,0),B(0,.38f,0);
  const V C(.27f,.27f,0),D(.27f,-.27f,0);
  V avg{};
  for(V q:{A,-A,B,-B,C,-C,D,-D})avg+=src.sample(i,at+q);
  avg*=.125f;
  V c=src.sample(i,at);
  return clamp(dot(c-avg,V(.05f,.65f,.30f))/(avg.y+27.f),-.26f,.26f);
 }
 float operator()(V p)const{
  float x=fabsf(p.x);
  V m(x,p.y,p.z);
  float f=sample(0,front*p);
  if(x<3.1f)return f;
  float alt=mix(sample(2,third*m),sample(1,side*m),smooth(4.23f,5.19f,x));
  return mix(f,alt,smooth(3.1f,5.19f,x)*(p.x>0?1.f:.69f));
 }
};
void paint(Point& a,const Speckle& flecks){
 const V p=a.p;
 const float side=sgn(p.x),x=fabsf(p.x),y=p.y,z=p.z;
 if(a.part!=Coat||a.fur.length<.01f||y< -4.42f||z< -8.8f)return;
 const float h=dot(p,eyeUp());
 auto [u,v,d]=uvEye(p,side);
 float r=distEye(u,v);
 float skin=smooth(-4.42f,-3.86f,y)*smooth(-8.8f,-5.6f,z);
 skin*=1-smooth(-1.7f,-.30f,d)*smooth(1.28f,.87f,r);
 if(skin<=.001f)return;
 const float grain=noise(p*2.27f),wisp=noise(p*4.67f),fine=noise(p*9.61f);
 const float edge=.091f*grain+.064f*wisp+.047f*fine;
 auto &fur=a.fur;
 V col=a.c;

 // The rust band has a low point behind the outside corner, a short
 // scallop under each eye and a second low point level with the whiskers.
 float hem=k(z,{{-8,-3.20f},{-6,-2.88f},{-4.10f,-2.27f},{-3.1f,-2.21f},
   {-2.09f,-2.68f},{-1.12f,-2.15f},{-.04f,-2.25f},{.87f,-2.05f},{1.4f,-2.21f},
   {2.44f,-2.49f},{3.31f,-2.48f},{4.27f,-2.14f},{5.19f,-1.99f},{6.91f,-2.06f}});
 hem+=.08f*side*bell((z+2.61f)/.93f)-.059f*side*bell((z-.88f)/1.08f);
 hem-=.065f*bell((z-1.82f)/.91f)*(side<0.f);
 hem+=.096f*noise(V(z*2.98f,p.x*.44f,3.71f));
 hem+=.147f*bell((z+1.52f)/.28f)-.068f*bell((z+2.02f)/.34f);
 float seam=y-hem+edge;
 seam=mix(seam,1.31f-.137f*(z-5.57f)-x+edge,smooth(4.55f,5.87f,z));
 float spread=.302f+.085f*smooth(3.22f,5.35f,z)+.066f*bell((z+3.f)/2.35f);
 float white=smooth(spread,-spread,seam);
 white=max(white,smooth(-2.42f,-3.14f,y)*smooth(6.13f,7.f,z));
 white=max(white,.82f*smooth(5.91f,7.32f,z)*smooth(.11f,.91f,x));
 float ridge=smooth(.32f,1.55f,z)*smooth(2.46f,1.60f,x);
 float temple=smooth(3.20f,4.68f,x)*smooth(-6.79f,-3.17f,z);
 float lower=smooth(.11f,-1.27f,h)*smooth(-5.8f,-3.55f,z);
 V rust=mix(V(173,100,61),V(153,89,56),.48f+side*.24f);
 rust=mix(rust,V(141,84,54),smooth(2.24f,1.61f,x+edge));
 rust=mix(rust,V(110,66,43),smooth(3.51f,4.40f,x+edge));
 rust*=1+.094f*grain+.109f*wisp;
 rust=mix(rust,V(194,138,94),.14f*bell((z-.58f)/1.1f)*bell((h+1.24f)/.74f));
 col=mix(col,rust,lower*.75f);
 col=mix(col,V(122,73,50),temple*.42f*smooth(4.2f,1.53f,h));
 // A dark mark runs from each inner eye corner partway down the bridge.
 float line=1.43f+.19f*bell((z-2.65f)/1.24f)-.16f*smooth(3.42f,5.08f,z);
 float centre=smooth(.88f,3.03f,z);
 float buff=smooth(2.61f,6.50f,z);
 float width=.52f+.37f*centre+.39f*buff;
 float stripe=bell((x-line+edge*.41f)/.526f)*bell((z-2.58f)/1.69f);
 V flank=mix(V(134,84,59),V(197,154,121),smooth(2.43f,5.6f,z));
 V ginger=mix(V(119,67,41),V(215,168,137),centre);
 ginger=mix(ginger,V(217,204,189),buff);
 V bridge=mix(flank,ginger,bell((p.x+.066f+edge*.37f)/width));
 bridge=mix(bridge,V(95,63,44),stripe*(.68f+.14f*side));
 bridge*=1+.054f*grain+.027f*wisp;
 col=mix(col,bridge,ridge*.92f);
 float tail=smooth(1.45f,1.98f,x)*bell((z-3.37f)/.86f)*smooth(-.85f,-1.68f,y);
 col=mix(col,V(66,46,36),.89f*tail);
 // Cool white pads, broken dark whisker field and the charcoal ruff ticks.
 float pad=smooth(1.87f,4.48f,z);
 V ivory=mix(V(239,250,251),V(230,244,249),pad);
 float slash=y+3.16f-.29f*(z-3.87f)+edge;
 float streak=bell(slash/.245f)*bell((z-3.74f)/1.28f)*smooth(1.58f,2.08f,x);
 streak+=.57f*bell((slash-.49f)/.193f)*bell((z-3.90f)/.92f);
 streak=clamp1(streak*(.85f+.26f*grain-.17f*wisp));
 float tick=bell((y-hem+.94f+.05f*z+edge)/.28f)*bell((z+.86f)/.85f);
 tick+=.95f*bell((y+3.28f-.042f*z+edge)/.23f)*bell((z+2.67f)/1.13f);
 tick+=.63f*bell((y+3.76f+.19f*(z+3.f)+edge)/.16f)*bell((z+3.45f)/1.03f);
 tick*=clamp1(.77f+.67f*wisp+.41f*grain);
 float dotRow=0;
 if(z>4.62f&&x>1.50f){
  for(int row=0;row<3;row++){
   float v0=y+2.73f+.362f*row+.14f*(z-6.f)+.027f*side;
   float u0=(z-4.98f+.147f*row+.06f*side+.051f*grain)/.413f;
   dotRow=max(dotRow,bell(v0/.102f)*bell((u0-roundf(u0))/.224f));
  }
  dotRow*=smooth(4.62f,5.22f,z)*smooth(7.22f,6.78f,z)*smooth(1.50f,1.89f,x);
 }
 ivory=mix(ivory,V(44,44,42),clamp1(streak+.73f*tick+.405f*dotRow));
 col=mix(col,ivory,white*.96f);

 // The frost forks out across both brows. Break the pale fibres into
 // short groups while leaving darker chestnut visible between them.
 float arch=h-.24f*bell((x-3.35f)/.95f)+edge;
 float brow=bell((arch-1.46f)/1.11f)*smooth(.86f,3.67f,x);
 float cap=smooth(.03f,1.07f,arch)*smooth(6.98f,5.68f,arch)*smooth(4.28f,2.45f,x);
 float cheek=temple*bell((h-.72f)/1.61f);
 float frost=clamp1(.32f*brow+.87f*cheek+.48f*cap);
 float shell=clamp1(1.35f*brow+cap+1.24f*cheek)*(1-white);
 float island=noise({p.x*5.8f,h*4.78f,z*3.39f});
 float fleck=shell>.001f?flecks(p):0;
 float patch=.28f*island+.205f*wisp+.24f*fine+2.38f*fleck;
 float spangle=smooth(.067f,.46f,patch);
 float bridgeTop=bell((h-4.31f)/1.92f)*bell(x/1.46f);
 col=mix(col,V(113,60,32),bridgeTop*.25f);
 col=mix(col,V(144,87,58),.70f*smooth(4.41f,6.13f,h)*bell(x/2.64f));
 col+=V(12,3,-1)*(cap*.97f+brow*.44f);
 col+=V(21,18,17)*cheek;
 col=mix(col,V(110,60,37),.53f*bell((z+2.91f)/1.34f)*smooth(3.82f,5.14f,x)*bell((y+.32f)/1.18f));
 // The camera sees a broader fan of pale hair on the fox's right.
 float fan=bell((arch-1.28f)/1.43f)*bell((x-4.42f)/1.31f);
 col=mix(col,V(226,172,132),(.19f-.074f*side)*fan);
 col=mix(col,V(107,64,40),.24f*bell((arch-.19f)/.78f)*smooth(3.53f,4.58f,x));
 col*=1.f+shell*(-.045f+.150f*patch+.046f*grain);
 col=mix(col,V(231,217,198),(.243f+.124f*cheek)*spangle*frost);
 float mask=clamp1(skin*(1-white));
 float contrast=.128f*frost+.036f*spangle+.067f*cap-.028f*brow;
 float silver=.016f+frost*(.12f+.51f*spangle)+.012f*brow;
 fur.silver=mix(fur.silver,silver,mask*shell);
 fur.variation=mix(fur.variation,.235f+contrast,mask*shell);
 float sleek=clamp1(ridge+.76f*lower+.84f*white);
 fur.variation=mix(fur.variation,.072f+.074f*(1-white)-.058f*ridge,sleek*skin);
 fur.silver*=1.f-.89f*sleek*skin;
 float trim=clamp1(.69f*lower+.56f*white+.39f*ridge);
 fur.length*=1-skin*trim*(.54f+.16f*wisp);
 float shortCoat=.16f+.053f*wisp+.029f*brow+.032f*cap+.076f*cheek+.17f*smooth(4.91f,5.61f,x);
 fur.length=mix(fur.length,min(fur.length,shortCoat),shell*skin);
 fur.dir+=V(.61f*island,.56f*fine,.37f*wisp)*(shell*skin);
 fur.dir.y-=.39f*shell*cheek*skin;
 a.c=capped(mix(a.c,col,skin));
}
}
void faceMarkings(const Observations& maps){
 markings::Speckle sample{maps};
 for(const auto &ch:charts)if(ch.name=="Mask"||ch.name=="Eyes")
  for(int i=ch.start;i<ch.start+(ch.u+1)*(ch.v+1);i++)markings::paint(pts[i],sample);
}
void faceMarkings(){faceMarkings(Observations("study/observations.png"));}
