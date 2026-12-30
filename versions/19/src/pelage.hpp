#pragma once
#include "geometry.hpp"
#include "pile.hpp"
// These are *rest-space* colour boundaries, fibre lengths in cm and guide
// directions. Measurements from both sides are tabulated in coat_samples.csv.
// No view transform or animation time enters this field.
namespace pelage {
struct Tile{
 V p,n;
 float s,x,y,z,h,d,broad,grain,wisp;
 Tile(const Point& a):p(a.p),n(a.n),s(sgn(p.x)),x(std::abs(p.x)),y(p.y),z(p.z){
  h=n.x*s;d=n.z;
  broad=noise(p*.47f);
  grain=noise(p*1.27f);
  wisp=noise(p*V(2.62f,2.23f,1.74f));
 }
 float jitter()const{return .57f*broad+.36f*grain+.21f*wisp;}
};
V rgb(const V&c){return capped(c);}
void finish(Point& a, const Tile& f, V col,V flow,float length,float lift,float density,float contrast,float silver,float shade){
 float patch=f.broad,med=f.grain,fine=f.wisp;
 a.c=rgb(col*(1.f+.086f*patch+.066f*med+.055f*fine));
 a.fur=Fur{flow,length*clamp(1.f+.144f*patch+.098f*med+.081f*fine,.61f,1.49f),lift,density,contrast,clamp1(silver)};
 a.ao=clamp(shade,.44f,1.04f);
}
// Dark forks under the chin part into the two pale fans of the ruff.
// In the bind pose the chest is steeply sloped. Its longitudinal arc
// coordinate, along the skin rather than straight down, is used here.
struct Breast{float mask,smoke,cut,fan;V white,dir;};
Breast chest(const Tile& v){
 float x=v.x,y=v.y,z=v.z,u=v.jitter();
 float r=.723f*(y-21.6f)+.69f*(z-18.f);
 float notch=.23f*x+.21f*(x-4.f)*smooth(15,24,y);
 float edge=k(y,{{14,15.8f},{17,15.08f},{19.3f,14.63f},{21.18f,15.3f},{23.4f,17.32f},{25.35f,16.88f},{28.f,17.18f},{30.4f,20.61f},{32.75f,25.52f},{35.2f,29.46f},{38.4f,36.f}});
 edge+=notch-1.27f-1.47f*bell(x/2.8f)+.46f*bell((x-6.4f)/.64f)*bell((y-23.48f)/1.74f);
 float fall=smooth(15.4f,19.82f,y+.45f*u);
 float rim=smooth(-.73f,.60f,z-edge+u*.98f)*fall;
 // No sudden stripe at the top of the scapula or on the back of the elbow.
 float fan=smooth(1.65f,5.6f,x)*smooth(16.5f,22,y)*bell((r-4.2f)/8.2f);
 float lock=noise(V(x*.72f,(r+.68f*x)*1.11f,v.s*1.45f+.31f*y));
 float branch=noise(V(x*.94f,(r+1.13f*x)*2.27f,v.s*1.62f+.58f*z));
 float smoke=smooth(4.38f,1.32f,x+.88f*lock+.82f*branch+u-.87f*bell((r-6.f)/3.2f));
 float dark=clamp1(.58f+.71f*lock+.68f*branch+.56f*v.wisp);
 float centre=bell(x/2.29f)*smooth(-1,6,r);
 float scar=smooth(-.25f,.61f,lock+.4f*branch+.33f*v.grain);
 float scale=mix(.386f,1.12f,dark)-.12f*centre;
 V soft=mix(V(201,207,200),V(242,246,241),smooth(-.58f,.4f,r)+.09f*branch);
 V soot=V(168,173,165)*scale;
 // Broken outer hooks within the light field share the same outward comb.
 float split=smoke*mix(.72f,1.07f,scar)+.54f*fan*bell((r-.23f)/2.26f)*scar;
 V white=mix(soft,soot,clamp1(split));
 float fanOut=v.s*smooth(.06f,2.31f,x)*(.71f+.24f*smooth(23.f,29.f,y));
 V flow=V(fanOut,-.71f-.22f*smoke,-.85f-.33f*fan);
 flow.y+=.39f*smooth(23,29,y)*smooth(2.84f,6.6f,x);
 flow+=V(.19f*v.s*branch,-.16f*lock,.16f*lock);
 return {rim,smoke,scar,fan,white,flow};
}
void body(Point& a){
 Tile v(a);
 float x=v.x,y=v.y,z=v.z,h=v.h,d=v.d,s=v.s,jit=v.jitter();
 float band=y+.90f*jit+.76f*noise(V(.39f*x,.40f*y-.22f*z,.17f*z));
 // Saddle and waist. The hot orange strip sits below the grey of this animal.
 float dorsal=smooth(32.3f,37.1f,y);
 float forward=smooth(3.76f,18.6f,z);
 float neck=smooth(15.f,29.6f,z);
 float rump=smooth(-4.2f,-16.2f,z);
 float high=smooth(24.f,32.f,y);

 float ribs=bell((z-2.4f)/13.f);
 float scar=smooth(.41f,.98f,h)*bell((z-11.73f-.27f*(y-26.5f))/1.48f)*bell((y-29.8f)/6.6f);
 float top=k(z,{{-24,34.4f},{-19,35.9f},{-11,36.43f},{-5,35.1f},{1.f,33.4f},{5.7f,33.5f},{11,31.8f},{18,30.46f}});
 float low=k(z,{{-24,29.3f},{-19,25.9f},{-13,27.1f},{-8,26.9f},{-1,27.47f},{8,30.1f},{19,30.4f}});
 float side=smooth(1.44f,5.48f,x);
 float mantle=smooth(top+1.41f,top-2.77f,band)*smooth(low-.79f,low+1.34f,band)*side;
 mantle*=smooth(10.2f,1.08f,z+.97f*jit);
 float whiteSpine= .09f*bell((y-top)/3.7f)*smooth(11,-9,z);
 float frost=clamp1(mantle*(.90f+.19f*v.grain)+whiteSpine+.07f*high);
 float silverRibs=side*smooth(-17.f,-10.f,z+.51f*jit)*smooth(7.8f,-1.2f,z+1.02f*jit)*smooth(low-.31f,low+1.71f,band)*smooth(top+1.6f,top-1.64f,band);
 float fold=bell((band-low+1.03f)/1.2f)*bell((z+7.f)/5.6f);
 V coat=mix(V(181,107,62),V(166,95,54),forward);
 coat=mix(coat,V(140,83,46),.67f*high+.18f*neck);
 coat=mix(coat,V(158,99,62),.31f*rump+.21f*dorsal);
 coat=mix(coat,V(169,92,54),.63f*neck);
 coat=mix(coat,V(118,92,70),.87f*frost);
 coat=mix(coat,V(172,153,139),.84f*silverRibs);
 coat=mix(coat,V(94,66,48),.82f*scar);
 coat=mix(coat,V(108,69,46),.62f*fold);
 float L=.99f+.38f*high+.33f*rump+.25f*neck;
 float lift=.228f+.063f*dorsal;
 float mixGrey=.016f+.25f*frost+.024f*rump+.007f*high+.12f*silverRibs;
 float contrast=.175f+.056f*frost;
 float density=.92f+.051f*frost;
 float shade=1-.23f*fold;
 // Along the ribs the coat lies back on the upper flank, then arcs down.
 V guide=V(s*smooth(.16f,4.73f,x)*(.56f-.36f*smooth(2,5.5f,x)),-.42f-.36f*side,-1.f);
 guide.y+=.28f*ribs*smooth(30,23,y);
 guide+=V(0,.17f,-.31f)*neck;
 const V bone(207,213,205),cold(170,172,159);
 // A small amount of warm colour remains at the edge of the belly.
 float hem=k(z,{{-23,25.f},{-18,24.f},{-9,24.6f},{-2,22.9f},{7,21.93f},{12,22.3f},{18,22.1f}});
 float belly=smooth(hem+1.2f,hem-.72f,band)*smooth(6.37f,3.22f,x);
 belly*=smooth(-23,-14,z);
 V bellyhair=mix(V(171,170,154),V(196,198,188),smooth(-6,13,z));
 coat=mix(coat,bellyhair,belly);
 shade*=1-.14f*belly-.12f*belly*bell((z+9.f)/5.16f);
 guide=mix(guide,V(s*.21f,-.96f,-.86f),belly);
 L+=.59f*belly;
 // Lateral and medial faces of the haunch, through stifle, hock and metatarsals.

 float hind=smooth(-3.,-9.8f,z)*smooth(33.6f,23.f,y)*smooth(2.28f,5.61f,x);
 hind=max(hind,smooth(25.8f,20.18f,y)*smooth(-2.1f,-7.18f,z));
 if(hind>.001f){
  float paleInner=smooth(.22f,-.52f,h+.20f*jit-.12f*d);
  float curve=k(y,{{8,-19.f},{11,-18.8f},{14,-16.46f},{16,-13.99f},{18,-12.01f},{20,-10.88f},{22,-9.75f},{25,-6.85f},{30,-3.61f}});
  float front=smooth(curve-1.4f,curve+.48f,z+.64f*jit+h*.03f);
  front*=smooth(9.51f,13.7f,y)*smooth(26.92f,21.82f,y);
  float white=max(front,paleInner)*smooth(7.69f,11.3f,y+jit-.47f*d);
  float ankle=k(h,{{-1,8.69f},{-.58f,8.15f},{0,9.17f},{.62f,8.35f},{1,6.81f}});
  float boot=smooth(ankle+1.22f,ankle-1.22f,y-jit-.76f*d);
  float coal=smooth(.27f,.99f,d)*smooth(15.8f,7.1f,y)*smooth(-.67f,.27f,h);
  float dusk=smooth(16.23f,25.4f,band);
  float outer=smooth(-.23f,.86f,h);
  V brown=mix(V(149,85,49),V(118,78,57),dusk*.83f);
  brown=mix(brown,V(120,87,67),.68f*outer*dusk);
  brown=mix(brown,V(85,51,32),.94f*coal);
  brown=mix(brown,mix(cold,bone,.71f*front),white);
  brown=mix(brown,V(30,28,29),boot);
  coat=mix(coat,brown,hind);
  float grizzle=.031f+.058f*dusk+.035f*outer+.067f*dusk*outer;
  mixGrey=mix(mixGrey,grizzle*(1-boot)*(1-.88f*white),hind);
  L=mix(L,k(y,{{0,.19f},{4,.32f},{9,.36f},{13,.48f},{16,.84f},{22,1.50f},{26,1.45f},{33,1.37f}}),hind);
  lift=mix(lift,.21f+.091f*dusk,hind);
  contrast=mix(contrast,.17f+.059f*dusk,hind);
  shade*=1-.26f*hind*paleInner*smooth(10,22,y);
  guide=mix(guide,V(s*(.19f*h+.09f),-1.f,-.24f-.29f*high+.71f*smooth(12,8,y)),hind);
 }
 // The black sock rises to a slender point down the front. A narrow copper
 // line on the outside and a white inner stripe continue well below the elbow.
 float sleeve=max(smooth(24.f,15.9f,y),.84f*bell((z-14.f)/4.1f)*smooth(32,22,y));
 sleeve*=smooth(6.f,10.f,z)*smooth(21.2f,17.1f,z)*max(smooth(2.73f,4.82f,x),smooth(19.4f,15.6f,y));
 if(sleeve>.0001f){
  float medial=smooth(-.08f,-.62f,h+.15f*jit-.10f*d);
  float stripe=medial*smooth(6.85f,10.8f,y+jit*.82f-.39f*h);
  float height=8.15f+2.91f*d+1.4f*bell((h-.16f)/.51f)-3.83f*medial;
  float boot=max(smooth(7.28f,5.87f,y+.39f*jit),smooth(height+1.46f,height-.74f,y+jit*.84f));
  V copper0=mix(V(94,48,24),V(171,93,49),smooth(10.1f,17.6f,y+1.9f*d+1.58f*jit));
  copper0=mix(copper0,V(71,44,30),.66f*bell((y-11.35f)/3.45f)*smooth(.0f,.9f,h));
  V white=mix(V(201,208,200),V(241,244,236),smooth(6,13,y));
  V glove=mix(mix(copper0,white,stripe),V(25,24,24),boot);
  coat=mix(coat,glove,sleeve);
  mixGrey=mix(mixGrey,.038f*smooth(11,20,y),sleeve);
  L=mix(L,k(y,{{0,.22f},{9,.31f},{13,.39f},{18,.56f},{21,.72f},{28,1.14f}}),sleeve);
  lift=mix(lift,.17f+.036f*smooth(16,21,y),sleeve);
  contrast=mix(contrast,.157f,sleeve);
  shade*=1-.105f*sleeve*medial*smooth(13,20,y);
  guide=mix(guide,V(s*h*.22f,-1.f,-.14f-.52f*smooth(18,29,y)),sleeve);
 }
 auto bib=chest(v);
 if(bib.mask>0){
  coat=mix(coat,bib.white,bib.mask);
  L=mix(L,1.85f+.46f*bib.fan+.60f*bib.cut+.14f*bib.smoke,bib.mask);
  lift=mix(lift,.303f+.14f*bib.fan+.078f*bib.cut,bib.mask);
  guide=mix(guide,bib.dir,bib.mask);
  shade=mix(shade,.997f-.18f*bib.smoke,bib.mask);
  density=mix(density,1.19f,bib.mask);
  contrast=mix(contrast,.168f+.21f*bib.smoke,bib.mask);
  mixGrey=mix(mixGrey,.012f+.085f*bib.smoke,bib.mask);
 }
 guide+=V(.12f*v.grain,-.14f*v.broad,.095f*v.grain);
 // Trim the high collar. At eye-line its pale tips fold back into the
 // rufous shoulder. They follow the cervical sweep into the lower fans.
 float tucked=smooth(21.7f,25.f,z)*smooth(24.9f,28.2f,y)*smooth(33.8f,31.6f,y);
 float pocket=smooth(2.4f,4.33f,x)*tucked;
 guide=mix(guide,V(.088f*s,-.72f+.18f*v.broad,-1.22f),pocket*.84f);
 L*=1-.29f*tucked-.17f*pocket;
 lift*=1-.31f*tucked;
 density*=1+.14f*tucked;
 // The outer edge of the scarf changes to tawny silk well before the
 // shoulder. The pale underfur faces mostly forward and folds down along
 // the arm. Retain grey forks only in the low fans and on the sternum.
 float wing=smooth(3.1f,5.22f,x+.14f*jit)*smooth(18.9f,24.3f,y+.51f*jit)
            *smooth(33.6f,30.f,y)*smooth(14.6f,17.5f,z)*smooth(25.1f,20.6f,z);
 float sideburn=smooth(3.32f,5.64f,x+.11f*jit)*smooth(20.9f,25.2f,y)
           *smooth(33.4f,29.f,y)*smooth(14.6f,18.8f,z)*smooth(24.f,20.32f,z);
 float line=smooth(16.3f,19.4f,z+.72f*jit)*smooth(21.77f,18.7f,z+.74f*jit);
 float trim=max(wing,sideburn*.89f);
 float red=trim*mix(.31f,.989f,line)*smooth(3.44f,4.82f,x+.33f*jit);
 float copper=smooth(-.42f,.71f,jit+.11f*v.wisp);
 V shoulder=mix(V(143,78,47),V(195,108,54),copper);
 coat=mix(coat,shoulder,red);
 L*=1.f-.46f*trim;
 lift*=1.f-.50f*trim;
 density*=1.f-.13f*trim;
 mixGrey*=1-.67f*red;
 guide=mix(guide,V(s*.083f,-1.06f+.16f*v.grain,-.58f+.12f*v.wisp),trim*.92f);
 float fore=smooth(2.94f,1.38f,x)*smooth(16,22,y)*smooth(30,25,y)*smooth(15,19,z);
 guide+=V(-.11f*s,-.19f,0)*fore;
 // The shoulder shell ends inside the skull. Keep long ruff fibres
 // from the buried closure out of the visible mouth when the jaw opens.
 L*=1.f-smooth(29.6f,31.84f,z)*smooth(4.1f,2.36f,x);
 pile::guides(a.p,a.n,coat,guide,shade);
 // The dark guard hairs continue between the medial silver and lateral
 // russet lower down the leg. Break the cuff with long streaks that lie
 // with the tendons, then comb the back of the pastern towards the toes.
 if(y<12.f){
  float wear=smooth(12.f,8.5f,y);
  float warm=smooth(-.12f,.85f,h-.38f*d+.32f*jit);
  float ash=smooth(.10f,-.81f,h+.16f*d+.31f*jit);
  float grain=noise(V(v.p.x*4.8f,y*1.27f,(z+y*(z>0?.246f:.106f))*3.86f));
  float rise=smooth(2.67f,7.58f,y+1.15f*grain+.65f*jit);
  float dark=smooth(83.f,34.f,coat.x);
  float edge=wear*dark*rise;
  V charcoal=(z>0?V(33,32,33):V(35,33,33))*(1.f+.15f*grain+.105f*v.broad);
  charcoal+=rise*(warm*V(17,8,4)+ash*V(8,9,10));
  coat=mix(coat,charcoal,wear*dark);
  float streak=clamp1(.44f+.18f*jit+.68f*grain);
  coat=mix(coat,V(95,68,52),edge*warm*streak*.33f);
  coat=mix(coat,V(96,101,100),edge*ash*streak*.33f);
  contrast+=.045f*wear*dark;
  guide.z+=wear*(.61f*smooth(6.4f,2.3f,y)-.24f*smooth(-.33f,-.85f,d));
  L+=wear*(.063f+.051f*warm+.026f*grain);
 }
 // The two coat fields overlap at the dorsal collar. The short hairs
 // underneath the moving crown lie flatter than the shoulder guards.
 float foldBack=smooth(19.45f,23.44f,z)*smooth(28.6f,26.4f,z)
               *smooth(36.12f,37.79f,y)*smooth(3.61f,1.57f,x+.11f*jit);
 if(foldBack>0.f){
  guide=mix(guide,V(.34f*s*smooth(.12f,1.32f,x),-.54f,-1.14f),.84f*foldBack);
  L*=1.f-.616f*foldBack;
  lift*=1.f-.812f*foldBack;
 }
 finish(a,v,coat,guide,L,lift,density,contrast,mixGrey,shade);
}
}
