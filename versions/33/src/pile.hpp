#pragma once
#include "geometry.hpp"
// Coordinates in the undeformed torso. The ruff has two spreading fans on
// each side and a much more upright, broken dark fork between them.
namespace pile {
struct Zone{
 float x,y,z,s,r,bib,outer,high,low,body,silver,fold,brown,crest,neck;
 Zone(V p,V n){
  x=fabsf(p.x);y=p.y;z=p.z;s=sgn(p.x);
  float m=noise(p*1.13f),d=noise(p*.52f);
  float side=smooth(.22f,.86f,n.x*s);
  r=.723f*(y-21.6f)+.69f*(z-18.f);
  high=bell((y-26.9f-.23f*d)/1.56f);
  low=bell((y-22.37f-.31f*d)/1.69f);
  outer=smooth(1.53f,4.21f,x+.21f*d+.19f*m);
  // Recess the rust notch between the pale scallops. Feather the back
  // of the outer fan so its darker roots remain continuous with the mane.
  float edge=19.06f-2.81f*low-.79f*high+1.26f*smooth(27,29,y)+.41f*bell((y-24.41f)/.92f)*outer
            +.31f*max(0.f,x-4.5f)-1.96f*bell(x/2.84f)+.37f*d+.33f*m;
  bib=smooth(19.71f,21.86f,y)*smooth(31.74f,28.68f,y)
     *smooth(29.46f,26.25f,z)*smooth(edge-.71f,edge+.47f,z)
     *smooth(7.12f,5.93f,x)*smooth(-.47f,.18f,n.z);
  // Protect the legs below the shoulder and the thigh below the hips.
  float hip=smooth(-3.8f,-10.f,z),blade=smooth(7,13,z);
  float floor=22.67f+5.6f*hip+3.92f*blade;
  body=smooth(floor,floor+2.56f,y)*smooth(-22,-16,z)*smooth(28,22.3f,z)*(1-bib);
  float band=y+.79f*d+.58f*m;
  float top=33.4f+2.55f*smooth(4,-13,z);
  float bottom=27.3f+1.17f*smooth(-3,7,z)+1.31f*smooth(-11,-18,z);
  silver=smooth(13.1f,2.42f,z+1.5f*d)*smooth(1.6f,5.73f,x)*smooth(top+2.3f,top-2.1f,band)
        *smooth(bottom-1.72f,bottom+1.15f,band);
  fold=side*bell((band-26.22f)/1.28f)*bell((z+5.46f)/4.21f);
  brown=side*smooth(30,25.38f,band)*smooth(-11,-6,z)*smooth(15,8,z);
  crest=smooth(31.88f,35.82f,y)*smooth(16,6,z);
  neck=smooth(6.5f,15.76f,z);
 }
};
void guides(V p,V n,V &colour,V &flow,float &shade){
 if(p.y<19.71f||p.z>29.46f)return;
 Zone v(p,n);
 if(v.body>.001f){
  // Upper flank paths run caudally. They bend down at the blade and
  // turn up over the hip, where the stifle changes their projected angle.
  float rib=smooth(-21,-11,v.z)*smooth(16,5,v.z);
  float up=bell((v.z+11.68f)/3.57f)*bell((v.y-32.16f)/3.84f);
  V sweep(v.s*.26f*smooth(.16f,4.23f,v.x),-.349f+.62f*up+.138f*v.brown,-1.07f);
  sweep.y+=.16f*noise(p*1.41f);
  flow=mix(flow,sweep,.88f*rib*v.body);
  V blade(v.s*.24f,-.61f+.21f*noise(p*.78f),-1.09f);
  flow=mix(flow,blade,.53f*v.neck*v.body);
  shade*=1-.09f*v.fold*v.body;
 }
 if(v.bib>.001f){
  float split=noise(p*1.83f),turn=noise(p*.89f);
  float out=v.outer*(.33f+.82f*v.high+.60f*v.low);
  float s=v.s*smooth(0,2.36f,v.x);
  V sweep(s*(.48f+.55f*out)+.27f*split,-1.f+1.38f*out+.17f*turn,-.94f-.78f*out);
  flow=mix(flow,sweep,v.bib);
  V bottom=mix(V(147,151,142),V(195,201,189),smooth(7,2,v.r));
  V pale=mix(bottom,V(239,245,238),v.outer);
  colour=mix(colour,pale*(1.f+.06f*turn),.86f*v.bib);
  shade=mix(shade,.88f+.21f*v.outer,v.bib);
 }
}
// Associate tips reaching the same small patch of skin with one lock.
// The distance is shorter along its long axis, so it stays tapered.
struct Lock{
 V offset;
 float grain,wave,lift;
 Lock(V p,V f){
  V q=p*3.29f;
  int x=floorf(q.x),y=floorf(q.y),z=floorf(q.z);
  float best=1.e8f; uint32_t id=0;
  for(int k=z-1;k<=z+1;k++)for(int j=y-1;j<=y+1;j++)for(int i=x-1;i<=x+1;i++){
   uint32_t h=hash32(i*137981u+j*730021u+k*499147u+3712947u);
   V d=V(i,j,k)+V(.13f)+V(hashf(h),hashf(h+1),hashf(h+2))*.74f-q;
   float r=len2(d)-.44f*sq(dot(d,f));
   if(r<best){best=r;offset=d/3.29f;id=h;}
  }
  grain=2*hashf(id+3)-1;
  wave=2*hashf(id+4)-1;
  lift=2*hashf(id+5)-1;
 }
};
// Short, raised wool interrupts the long combed guards. Alter the chord
// after the groom's bow has been chosen, keeping curved fibres at the tip.
V hair(V p,V n,V &delta,V original,float micro,float macro,bool guard,bool wool){
 if(p.y<19.71f||p.z>29.46f)return original;
 Zone v(p,n);
 float weight=v.bib+v.body;
 if(weight<.002f)return original;
 float depth=dot(delta,n);
 V tang=delta-depth*n;
 float span=len(tang);
 if(span<.01f)return original;
 V f=tang/span,a=cross(n,f);
 float ring=noise(p*3.97f),curl=noise(p*7.11f),chip=noise(p*16.74f);
 float fan=v.outer*(.73f+.27f*v.high);
 float group=.43f*micro+.41f*ring+.29f*macro;
 float rare=guard?smooth(.50f,.91f,chip+.21f*group):0.f;
 float prop=mix(.553f,.372f+.245f*fan,v.bib)+.081f*guard-.071f*wool;
 prop+=.18f*group+.11f*curl+.32f*rare;
 Lock lock(p+f*(.7f*span*prop),f);
 float twist=(.218f+.172f*v.bib*(1-fan)-.098f*v.bib*fan)*(.85f*ring+.57f*curl+.48f*chip+.31f*micro+.71f*lock.wave);
 float height=mix(.266f+.076f*v.silver,.53f+.13f*fan,v.bib)*(.87f+.22f*guard-.23f*wool);
 height*=1+.23f*lock.lift+.13f*group+.11f*ring;
 float depth2=mix(depth,height,.631f-.18f*rare);
 float tuft=clamp(1.f+.26f*ring+.43f*chip,.4f,1.61f);
 V pull=.41f*proj(lock.offset,n)+.23f*a*dot(a,lock.offset);
 V chord=(f+a*twist)*(span*clamp(prop,.22f,1.12f))+pull*min(1.f,span)+n*(depth2+tuft*span*(wool?.081f:.021f));
 delta=mix(delta,chord,weight);
 // Evaluate pigment near the exposed portions of overlapping locks.
 V q=p+.71f*proj(delta,n);
 V out=original;
 if(v.body>.001f){
  float band=noise(V((q.y-.42f*q.z+.09f*macro)*4.32f,q.z*2.44f,q.x*1.46f));
  float fine=noise(V((q.y-.32f*q.z)*6.5f,q.z*3.63f,q.x*3.86f));
  float key=.79f*band+.38f*fine+.09f*micro+.12f*chip+.26f*lock.grain;
  float streak=smooth(.16f,.43f,key+.075f*guard+.10f*v.silver-.11f*wool);
  float coal=smooth(-.26f,-.67f,key-.04f*guard);
  V copper=mix(V(145,95,66),V(211,126,74),v.brown);
  copper=mix(copper,V(95,61,41),v.crest);
  copper=mix(copper,V(164,107,73),v.neck);
  V ground=mix(copper,V(144,121,105),v.silver);
  V pearl=mix(V(209,175,139),V(215,215,202),v.silver);
  float scatter=.61f+.33f*v.silver-.28f*v.brown;
  V local=mix(ground,pearl,streak*scatter);
  local=mix(local,V(79,58,42),coal*(.72f+.18f*v.silver));
  local=mix(local,V(62,40,26),.94f*v.fold);
  out=mix(original,local*(1.f+.048f*macro+.084f*micro+.047f*chip),(.655f+.17f*v.silver)*v.body);
 }
 if(v.bib>.001f){
  float t=.723f*(q.y-21.6f)+.69f*(q.z-18.f);
  float x=fabsf(q.x)+.085f*micro+.047f*v.s;
  float stem=1.63f+.187f*(6.6f-t)+.197f*noise(q*.77f);
  float seam=bell((x-stem)/.49f)*smooth(-.28f,1.86f,t)*smooth(9.4f,6.67f,t);
  float throat=bell(v.x/1.99f)*smooth(2.6f,7.15f,v.r);
  float tip=noise(V((x+.25f*t)*4.73f,t*2.28f,q.x*1.3f));
  float hook=noise(V((x+.79f*t)*2.58f,t*1.77f,q.z*.87f));
  float key=.78f*tip+.49f*hook+.14f*micro+.12f*chip+.09f*guard+.32f*lock.grain;
  float rim=smooth(2.42f,3.66f,x+.27f*hook+.18f*tip);
  float dark=smooth(-.255f,-.53f,key-.45f*seam+.33f*rim);
  float silver=smooth(-.22f,.16f,key-.29f*throat+.25f*rim);
  V grey=mix(V(166,167,152),V(105,103,92),throat);
  V milky=mix(V(242,248,233),V(250,255,252),rim);
  V local=mix(grey,milky,silver);
  local=mix(local,milky,.76f*rim);
  local=mix(local,V(26,32,29),dark*(1-.34f*rim));
  local*=1-.048f*wool+.036f*chip+.041f*macro-.159f*rim*v.low;
  out=mix(out,local,v.bib*(.83f+.16f*rim));
 }
 return out;
}
}
