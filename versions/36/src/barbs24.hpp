#pragma once
#include "coat.hpp"
namespace barbs24 {
// All coordinates in cm in neutral skin space. No edits on the brush,
// skull or feet, including blended roots close to these joints.
inline bool reserved(const Strand& h){
 for(int k=0;k<4;k++)if(h.skin.w[k]>0.f){
  int j=h.skin.j[k];
  if((j>=Skull && j<=EarTipR)||(j>=Brush0 && j<=NasalBridge)||
     j==FLFoot||j==FLToe||j==FRFoot||j==FRToe||
     j==HLFoot||j==HLToe||j==HRFoot||j==HRToe)return true;
 }
 return false;
}
void refine(Strand& h){
 const V p=h.root,n=h.n;
 const float x=fabsf(p.x),y=p.y,z=p.z,s=sgn(p.x);
 if(y<=6.4f||y>=37.65f||z<=-23.7f||z>=26.52f||reserved(h))return;
 const float high=smooth(17.f,21.f,y),low=smooth(36.7f,32.9f,y);
 const float bib=smooth(13.8f,17.3f,z)*smooth(26.52f,24.4f,z)*smooth(17.2f,19.8f,y)*low;
 const float white=bib*smooth(5.86f,3.57f,x)*smooth(-.56f,.07f,n.z);
 const float apron=bell((z-15.79f)/1.72f)*bell((y-20.13f)/1.97f)*bell((x-4.39f)/1.83f);
 const float fan=bell((x-3.84f)/.93f)*bell((y-20.63f)/1.75f)*smooth(13.35f,14.87f,z);
 const float edge=smooth(1.1f,3.21f,x)*smooth(-.11f,.46f,s*n.x);
 const float trunk=high*smooth(-19.4f,-15.f,z)*smooth(37.65f,34.3f,y)*smooth(18.9f,14.5f,z);
 const float rib=trunk*edge*smooth(13.3f,5.f,z);
 const float shoulder=trunk*smooth(3.4f,10.f,z);
 const float left=p.x>0.f?1.f:0.f;
 const float leg=smooth(6.4f,9.3f,y)*smooth(21.f,17.f,y)*smooth(6.f,10.f,fabsf(z))*smooth(-23.7f,-21.3f,z);
 const float use=max(max(max(bib,leg),apron),max(shoulder,rib*(.23f+.77f*left)));
 if(use<.001f)return;
 V t=proj(h.delta,n);
 float span=len(t);
 if(span<.085f)return;
 V dir=t/span;
 const V across=cross(n,dir);
 float tall=smooth(.38f,1.7f,span);
 float down=1.f-smooth(.76f,.991f,h.ao);
 float guard=tall*(1.f-down);
 float rise=dot(h.delta,n);
 // Neighbouring shafts with different lengths meet near the tips. Fine
 // locks sit within larger, overlapping and offset light and dark bundles.
 V mid=p+.663f*h.delta+.379f*h.bow;
 V shell=p+.731f*h.delta+.364f*h.bow;
 const Guide bundle=cell(mid,.384f+.083f*bib,dir);
 const Guide lock=cell(shell,.216f+.064f*bib,dir);
 const float grain=noise(32.47f*p);
 const float curl=noise(2.16f*mid);
 float wave=noise(3.72f*mid);
 float key=.37f*wave+.47f*bundle.pm(79)+.30f*lock.pm(842)+.23f*curl+.078f*grain;
 float r=.72f*(mid.y-21.f)+.69f*(mid.z-18.f);
 float t0=fabsf(mid.x)+.52f*r+.31f*noise(.82f*mid);
 auto marks=[](V q){
  float a=noise(q);
  // Opposite flanks of a lock carry light and dark pigment. This
  // cancels broad accidental blotches and keeps the local exposure.
  float b=noise(q+V(.69f,0,0))+noise(q-V(.69f,0,0));
  return 1.97f*a-.669f*b;
 };
 float bibLock=marks(V(2.75f*t0,1.16f*r,.37f*mid.z+4.f*s));
 bibLock+=.51f*marks(V(3.74f*(fabsf(mid.x)+.78f*r),2.04f*r,.54f*mid.x));
 float row=mid.y-.53f*mid.z+.42f*noise(1.04f*mid);
 float moss=marks(V(2.94f*row,1.56f*mid.z,.45f*mid.x));
 moss+=.47f*marks(V(3.1f*(mid.y-.17f*mid.z),2.33f*mid.z,.62f*mid.x));
 float felt=mix(moss,bibLock,max(bib,apron));
 float mark=clamp(1.37f*felt+.342f*key,-1.f,1.f);
 const float crest=bell((y-30.f)/3.99f)*smooth(8.f,1.4f,z);
 const float weight=clamp1(.19f*leg+.30f*shoulder+(.73f+.16f*crest)*left*rib+.18f*bib+.66f*white+.57f*apron);
 // A little more fall at the saddle and a narrow turn at the forearm.
 float angle=s*fan*.204f;
 angle+=s*leg*(z>0.f?.093f:(p.x>0.f?-.05f:.143f));
 angle+=s*shoulder*(p.x>0.f?-.027f:.079f);
 angle+=s*rib*(-.041f+left*(-.13f*smooth(32.2f,34.f,y)+.169f*bell((y-30.f)/1.55f)*bell((z+15.4f)/1.81f)-.187f*bell((z-4.5f)/1.73f)*bell((y-30.f)/2.52f)));
 // Preserve the comb through the base, with a short, irregular turn at
 // the tip. Radius of convergence is capped for the longest guards.
 float pinch=dot(lock.offset,across)/max(span,.57f);
 float turn=(.61f+.75f*apron+.46f*white)*use*(.172f*lock.pm(432)+.165f*grain+.11f*bundle.pm(136)+.78f*pinch);
 float stop=min(.43f,(.48f+.35f*apron)/max(.7f,span));
 float phi=clamp(angle+turn,-stop,stop);
 float c=cosf(phi),a=sinf(phi);
 auto swing=[&](V v){return v*c+cross(n,v)*a+n*((1.f-c)*dot(n,v));};
 V chord=swing(t),bend=swing(h.bow);
 V lateral=swing(across);
 float wake=clamp(1.9f*noise(p*12.77f)+.55f*lock.pm(764),-1.f,1.f);
 float loose=smooth(.64f,1.02f,grain+.26f*lock.pm(48));
 float l=1.f+use*(.058f*lock.pm(17)+.066f*bundle.pm(214)-.029f*guard+.048f*white-.027f*fan+.103f*loose);
 l*=1.f-apron*(.086f+.21f*smooth(2.25f,4.24f,span));
 float lift=use*(.034f*wake+.047f*bundle.pm(372)+.08f*loose+.033f*mark)*min(1.36f,span);
 float limit=min(rise,dot(n,h.delta+2.f*h.bow));
 float hgt=max(-max(0.f,limit-.048f),lift);
 // Limit the excursion of an occasional very long guard.
 V change=l*chord-t+n*hgt;
 h.delta+=change*min(1.f,.85f/max(.001f,len(change)));
 h.bow+=proj(bend-h.bow,n);
 h.bow+=lateral*(min(1.72f,span)*((.078f+.068f*apron)*use*wake-.19f*turn));
 // A group of pale guard tips next to the darker down on the breast.
 float cream=smooth(.83f,.12f,(h.c.x-h.c.z)/(h.c.x+4.f));
 float flank=left*rib;
 float soft=bell((z-1.3f)/6.4f)*bell((y-28.9f)/4.3f);
 float grey=max(apron,max(white,cream));
 float strength=weight*(.72f+.28f*guard);
 float clump=mark*(.81f+.14f*noise(14.42f*p))+.27f*key;
 V salt=mix(V(232,174,116),V(235,237,228),clamp1(.05f+.84f*crest+1.23f*grey));
 V ash=mix(V(38,17,9),V(29,31,31),grey);
 float op=smooth(.04f,.74f,clump);
 float shadow=smooth(-.18f,-.69f,clump);
 float dark=smooth(181.f,81.f,h.c.y);
 float hot=smooth(130.f,227.f,h.c.y);
 float exposed=clamp1(.17f+.81f*white+.66f*apron+.26f*flank);
 float dusk=bell((z+10.2f)/4.15f)*bell((y-29.9f)/3.8f)*flank;
 float stem=bell(x/1.21f)*bell((y-23.91f)/2.16f)*bib;
 float silver=bell((x-3.21f)/1.55f)*bell((y-24.1f)/3.7f)*bib;
 float split=smooth(.15f,-.56f,bibLock+.37f*key)*silver;
 float light=clamp1(op*strength*(.61f-.25f*dark+.18f*exposed)+.078f*stem+.098f*dusk*op);
 float deep=clamp1(shadow*strength*(.49f-.19f*hot+.141f*exposed+.234f*flank)+.114f*split);
 V col=mix(h.c,salt,light);
 col=mix(col,ash,deep);
 float waist=bell((z+5.73f)/3.4f)*bell((y-22.67f)/1.81f);
 float edgeLight=bell((z-3.4f)/3.7f)*bell((y-29.3f)/3.35f);
 float umber=bell((x-6.2f)/1.76f)*bell((y-25.44f)/4.85f)*bib;
 col*=1.f+flank*(.092f*waist-.003f-.019f*soft-.041f*edgeLight);
 col*=1.f+white*.045f+.046f*silver-.011f*shoulder-.039f*(1.f-left)*umber+.066f*left*apron;
 // Paired pale and dark strokes recur on the same locks in several
 // poses. Use their centres in the neutral coat, including its asymmetry.
 if(flank>.001f){
  float a=mid.z+.13f*key,b=mid.y+.14f*curl+.119f*grain;
  auto dash=[&](float u,float v,float w,float r,float tilt){
   return bell((a-u)/w)*bell((b-v-tilt*(a-u))/r);
  };
  float hem=dash(-6.12f,23.88f,1.78f,.59f,-.04f);
  float crease=dash(-5.12f,25.38f,2.12f,.40f,.04f);
  float streak=dash(-3.53f,29.48f,1.58f,.353f,.22f)
              +.93f*dash(-2.54f,28.65f,1.22f,.36f,.29f)
              +.97f*dash(.14f,28.1f,1.03f,.42f,.34f)
              +.73f*dash(1.29f,29.2f,1.21f,.31f,.47f)
              +.55f*dash(-.96f,25.87f,1.61f,.58f,.02f);
  float tips=dash(-2.5f,30.34f,1.54f,.42f,.197f)
            +.82f*dash(-1.29f,29.32f,1.14f,.3f,.33f)
            +.6f*dash(-6.f,31.f,1.43f,.484f,.08f)
            +.53f*dash(-9.79f,33.38f,1.27f,.381f,-.21f);
  col=mix(col,V(239,165,113),flank*hem*(.52f+.17f*key));
  col=mix(col,V(243,242,236),clamp1(flank*tips*(.61f+.18f*mark)));
  col=mix(col,V(38,22,15),clamp1(flank*(.32f*crease+.57f*streak)*(.98f-.25f*mark)));
 }
 if(bib>.001f){
  float a=mid.x+.098f*grain+.163f*key;
  float b=r+.16f*curl;
  auto fork=[&](float u,float v,float w,float depth,float tilt){
   return bell((b-v)/depth)*bell((a-u-tilt*(b-v))/w);
  };
  float dusk=fork(-2.42f,5.72f,.43f,1.71f,.21f)
    +.75f*fork(.27f,3.24f,.452f,.94f,-.07f)
    +.77f*fork(2.52f,2.71f,.44f,1.18f,-.34f)
    +.71f*fork(-2.25f,3.37f,.425f,1.06f,.48f);
  float pearl=fork(-.77f,5.04f,.575f,1.99f,.36f)
              +.73f*fork(1.76f,1.74f,.411f,1.18f,-.36f);
  col=mix(col,V(234,241,236),clamp1(bib*(.328f+.072f*mark)*pearl));
  col=mix(col,V(19,21,21),clamp1(bib*(.41f-.12f*mark)*dusk));
 }
 // The far ribs showed a 4 out of 255 dark shift on adjacent views.
 // Keep the new locks but blend their pigment toward the original coat.
 h.c=capped(mix(h.c,col,1.f-.64f*flank));
}
}
