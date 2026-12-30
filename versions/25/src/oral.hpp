#pragma once
#include "skull.hpp"

// Oral surfaces of C0262. All sections in cm in the skull's rest frame.
// +Z is forward. The jaw, palate, cheek lining and tongue remain separate
// surfaces so the two rigid dental arches can close past one another.
float occlusal(float z){
 return k(z,{{-5,-5.33f},{-2,-4.45f},{-.2f,-4.43f},{2.2f,-4.19f},
             {4.65f,-4.59f},{5.90f,-4.43f},{7.2f,-4.11f},{7.53f,-4.01f}});
}
float jawWidth(float z){
 return k(z,{{-7,.032f},{-5,2.91f},{-2,3.36f},{-.2f,2.89f},{1.63f,2.36f},
             {4.1f,1.82f},{5.6f,1.55f},{6.86f,1.14f},{7.24f,.75f},{7.42f,.025f}});
}

namespace oral {
float arcade(bool lower,float z){
 if(lower)return k(z,{{-1.25f,1.68f},{1.2f,1.46f},{3.5f,1.26f},{4.9f,1.13f},
                      {6.10f,.995f},{6.52f,.88f},{6.95f,.59f},{7.09f,.05f}});
 return k(z,{{-1.25f,2.08f},{1.2f,1.86f},{3.65f,1.60f},{5.23f,1.39f},
             {6.15f,1.25f},{6.68f,1.12f},{7.10f,.78f},{7.32f,.055f}});
}
float gumHeight(bool lower,float z){
 return occlusal(z)+(lower?-.13f:.56f);
}
void normals(const Chart &c,int flip){
 int m=c.u+1;
 auto at=[&](int i,int j){return pts[c.start+clamp(i,0,c.u)+m*clamp(j,0,c.v)].p;};
 for(int j=0;j<=c.v;j++)for(int i=0;i<=c.u;i++){
  V n=cross(at(i+1,j)-at(i-1,j),at(i,j+1)-at(i,j-1));
  if(len2(n)>1.e-12f)pts[c.start+i+m*j].n=norm(n)*float(flip);
 }
}

// Sculpt the roof into the undersurface of the maxilla. An overlaid roof
// would leave the unmodified skull crossing the ridges and the tooth roots.
void palate(){
 for(auto c:charts){
  if(c.name!="Mask")continue;
  float s=sgn(pts[c.start+(c.v/2)*(c.u+1)+c.u/2].p.x);
  for(int j=0;j<=c.v;j++)for(int i=0;i<=c.u;i++){
   Point &p=pts[c.start+j*(c.u+1)+i];
   float u=float(i)/c.u,z=p.p.z,x=fabsf(p.p.x),front=smooth(-3.78f,-.38f,z);
   // The part of the old skull underside enclosed by the pharynx
   // has no coat, even when the lower jaw opens all the way.
   float buried=smooth(-6.25f,-5.00f,z)*smooth(3.47f,2.12f,x)*smooth(.693f,.828f,u);
   p.fur.length*=1.f-buried;
   if(!front)continue;
   float lip=smooth(.627f,.691f,u);
   float aw=arcade(false,z),rel=x/max(.16f,aw);
   float inside=smooth(.68f,.79f,u)*smooth(1.33f,.83f,rel)*smooth(7.45f,6.98f,z);
   float angle=.25f*sq(rel)+.067f*abs(x);
   float raphe=bell(x/.091f);
   float ridges=powf(.5f+.5f*cosf(8.63f*(z+angle)),3.5f);
   ridges*=smooth(.05f,.33f,x)*smooth(-.37f,.9f,z)*smooth(7.05f,6.16f,z);
   float height=gumHeight(false,z)+.245f*(1-min(1.f,rel*rel))-.104f*ridges+.037f*raphe;
   float fold=bell((z-5.75f)/1.57f);
   float frontLip=smooth(6.25f,7.46f,z);
   float drape=.303f*fold+.171f+.060f*frontLip+.12f*bell((z-3.17f)/1.14f);
   p.p.y-=drape*front*bell((u-.684f)/.085f)*smooth(7.80f,7.52f,z);
   p.p.y-=frontLip*(.290f+.161f*bell(x/.74f))*smooth(.666f,.815f,u)*smooth(7.84f,7.54f,z);
   p.p.y=mix(p.p.y,height,inside*front);
   // Curve the upper lip back from the longer central pad towards the
   // corner. Leave the inner dental shelf and whisker bed in place.
   float corner=smooth(5.16f,6.86f,z)*smooth(.46f,.638f,u)*smooth(.821f,.682f,u);
   p.p.y+=corner*(.102f*smooth(.41f,1.62f,x)-.088f*bell(x/.75f));
   p.p.z-=.112f*corner*smooth(1.17f,1.7f,x);
   // Narrow dark margin where the coat rolls over the lip. Only that lip
   // lifts in a snarl. The palatal surface and sockets stay on the skull.
   float rim=front*smooth(.646f,.686f,u);
   V base=mix(V(46,28,25),V(28,20,21),.55f+.39f*noise(p.p*2.14f));
   V lining=mix(V(49,19,22),V(120,57,53),smooth(-.5f,6.6f,z));
   lining*=1+.14f*ridges-.18f*raphe+.07f*noise(p.p*5.3f);
   p.c=mix(p.c,mix(base,lining,inside),rim);
   p.fur.length*=1-front*lip;
   float bridge=smooth(2.76f,.05f,z)*front*smooth(.598f,.649f,u)*smooth(.819f,.697f,u);
   p.c=mix(p.c,V(189,180,166),.86f*bridge);
   p.fur.length+=.36f*bridge;
   float muzzle=smooth(7.26f,7.65f,z)*smooth(.58f,.74f,u)*smooth(.043f,.39f,x);
   p.c=mix(p.c,V(186,180,162),muzzle*.92f);
   p.fur.length+=.058f*muzzle;
   if(rim>.92f&&muzzle<.35f)p.part=inside>.35f?Interior:Rim;
   float retraction=.618f+.382f*fold;
   float lift=smooth(-1.05f,-4.53f,p.p.y)*smooth(-2.25f,2.f,z)*smooth(-.5f,-3.15f,p.p.y)*retraction;
   float liningMove=max(0.f,(gumHeight(false,z)+.049f-p.p.y)*.85f);
   lift=mix(lift,min(lift,liningMove),smooth(.662f,.724f,u)*smooth(7.75f,6.29f,z));
   p.skin=blend(Skin(Skull,LipR,lift),Skin(Skull,LipL,lift),smooth(-1.15f,1.15f,p.p.x));
   p.ao=mix(p.ao,.63f+.24f*smooth(1,7,z),inside*front);
  }
  normals(c,-int(s));
 }
}

void mandible(){
 label="Mandible";
 patch(80,102,[&](float u,float v){
  float a=tau*(u-.5f),z=mix(-7.f,7.42f,v),w=jawWidth(z);
  float base=k(z,{{-7,-5.8f},{-5,-7.02f},{-2,-6.68f},{0,-6.23f},{3.4f,-5.79f},
                  {5.1f,-5.53f},{6.49f,-5.04f},{7.19f,-4.68f},{7.42f,-4.23f}});
  float h=spow(cosf(a),.68f),x=spow(sinf(a),.69f)*w;
  float corner=smooth(2.56f,-3.10f,z),upper=smooth(.05f,.79f,h);
  float top=occlusal(z)-.045f+.83f*corner;
  float ridge=bell((abs(x)-arcade(true,z))/.34f);
  float y=mix(base,top,.5f+.5f*h)+upper*(.137f*ridge-.136f*(1-ridge));
  // The canine lip stands above the gum on the lateral surface. It rolls
  // back into the lower jaw and conceals the gum line at neutral closure.
  float turn=abs(a)/PI;
  float line=occlusal(z)+.073f+.283f*smooth(5.95f,7.22f,z);
  float ra=k(turn,{{0,0},{.145f,.55f},{.23f,.734f},{.308f,.895f},{.383f,.98f},
                   {.45f,1.006f},{.55f,1.f},{.66f,.909f},{.79f,.692f},{.90f,.39f},{1,0}});
  float ha=k(turn,{{0,.71f},{.141f,.806f},{.235f,.83f},{.305f,.896f},{.379f,1.f},
                   {.45f,.898f},{.55f,.63f},{.66f,.32f},{.79f,.121f},{.90f,.038f},{1,0}});
  float build=smooth(-2.01f,.31f,z);
  x=mix(x,w*sgn(a)*ra,build);
  y=mix(y,mix(base,line,ha),build);
  y-=.048f*bell((turn-.175f)/.135f)*build;
  float pad=smooth(6.78f,7.27f,z);
  y=mix(y,line-.067f-.19f*smooth(.47f,.94f,turn),pad*smooth(.57f,.33f,turn));
  // Taper to the front of the chin, keeping its tracked tip at z = 7.32.
  y=mix(y,-4.285f,smooth(7.28f,7.43f,z));
  float frenum=smooth(5.2f,5.99f,z)*smooth(7.05f,6.68f,z)*smooth(.28f,.01f,turn);
  float fluting=bell((abs(x)-.275f-.018f*sinf(z*8.f))/.094f);
  y+=frenum*(.092f*fluting+.124f*bell(x/.076f));
  // A rounded, slightly protruding tuft of chin below the dark rim.
  float mentum=bell((z-6.61f)/.981f)*smooth(.568f,.874f,turn);
  y-=mentum*(.146f+.063f*bell(x/.531f));
  // The recumbent upper canine slips between the jaw and the outer
  // lip. The fleshy lower margin conceals the gum below its point.
  float sheath=bell((z-5.27f)/1.11f)*smooth(.36f,.71f,turn);
  float underLip=bell((z-6.58f)/.493f);
  x*=1.+.105f*sheath+.111f*underLip*smooth(.21f,.405f,turn);
  y-=.24f*sheath*(.71f+.64f*bell((turn-.705f)/.159f));
  y+=.093f*underLip*bell((turn-.51f)/.19f);
  V p=profilefit::chin({x,y,z+.053f*mentum});
  float mouth=smooth(.604f,.453f,turn+.048f*pad);
  mouth=mix(mouth,.54f,smooth(7.27f,7.414f,z));
  V c=mix(V(196,187,171),V(224,220,211),smooth(-1,5,z));
  c=mix(c,V(52,36,33),mouth);
  float flesh=smooth(.366f,.24f,turn)*(1-pad);
  V lining=mix(V(74,33,32),V(140,58,58),smooth(-1.58f,6.7f,z));
  lining*=.86f+.12f*ridge+.12f*noise(p*3.05f)+.058f*noise(p*8.f);
  c=mix(c,lining,flesh);
  c=mix(c,V(154,99,91),.76f*frenum);
  c*=1+.16f*fluting*frenum;
  float coat=(1-mouth);
  return Point(p,c,Jaw,mouth>.94f?(frenum>.15f?Tongue:Interior):Coat,
               Fur{{sgn(x)*.4f,-.61f,-1},(.19f+.58f*smooth(5,-2,z))*coat,.26f,1.16f,.17f},
               .79f+.13f*smooth(-2,6,z));
 },-1,true);
}

// Continuous U-shaped throat and cheek return. Start on the midline, follow
// the deep inner wall to the mouth corner, roll around its wet edge, finish
// against the exterior ruff. A single surface keeps the throat closed as the
// mandible swings through its full range.
void cheeks(){
 // The underside of the muzzle continues into the soft palate behind
 // the last tooth. Carry the lining across the facial coat boundary.
 for(auto chart:charts)if(chart.name=="Mask"){
  int sign=sgn(pts[chart.start+chart.u/2+(chart.u+1)*(chart.v/2)].p.x);
  for(int j=0;j<=chart.v;j++)for(int i=0;i<=chart.u;i++){
   Point &p=pts[chart.start+j*(chart.u+1)+i];
   float u=float(i)/chart.u,x=abs(p.p.x),z=p.p.z;
   float throat=smooth(.744f,.817f,u)*smooth(-.09f,-1.36f,z)
                *smooth(-6.26f,-4.95f,z)*smooth(3.17f,2.19f,x);
   if(!throat)continue;
   float r=smooth(-1.4f,-4.32f,z);
   float pillar=bell((x-.855f-.354f*r)/.223f);
   float hollow=bell(x/.61f)*bell((z+2.6f)/.965f);
   float wake=bell((x-1.486f-.19f*r)/.128f);
   V lining=mix(V(54,22,23),V(102,53,46),.31f*r+.295f*pillar+.15f*wake);
   lining*=1.f-.245f*hollow+.121f*noise(p.p*3.f)+.06f*noise(p.p*8.31f);
   p.c=mix(p.c,lining,throat);
   p.ao=mix(p.ao,.844f+.082f*pillar-.134f*hollow,throat);
   p.p.y+=throat*(.112f*hollow-.094f*pillar-.046f*wake);
   // Carry the soft palate down behind the tongue root. The narrow
   // central return overlaps the back of the jaw at full extension.
   float returnFold=bell((z+4.18f)/.74f)*smooth(2.24f,.988f,x)*smooth(.62f,.94f,throat);
   p.p.y-=.37f*returnFold*smooth(-5.42f,-4.79f,z)*smooth(-3.42f,-3.92f,z);
   p.fur.length*=1.f-throat;
   if(throat>.55f)p.part=Interior;
  }
  normals(chart,-sign);
 }
 // The lining continues round the lower commissure and rolls onto
 // the jaw. Keep the dark edge only on the outer fold of the lip.
 for(auto chart:charts)if(chart.name=="Mandible"){
  for(int j=0;j<=chart.v;j++)for(int i=0;i<=chart.u;i++){
   Point &p=pts[chart.start+j*(chart.u+1)+i];
   float t=abs(2.f*i/chart.u-1.f),z=p.p.z;
   float lining=smooth(.141f,.268f,t)*smooth(.47f,.378f,t)
                *smooth(-1.53f,.54f,z)*smooth(6.57f,5.43f,z);
   float roll=bell((t-.342f-.011f*sinf(5.3f*z))/.061f);
   V lip=mix(V(99,43,39),V(158,77,67),.48f*roll+.25f*smooth(1,5,z));
   lip*=.943f+.152f*noise(p.p*3.2f)+.098f*noise(p.p*9.6f);
   // The outer margin follows the cheek as the jaw opens. Preserve
   // the inner gum seat, the canine socket and the rigid chin.
   float rise=.5f*(sat(.276f,.372f,t)+smooth(.276f,.372f,t));
   float cuff=rise*smooth(.765f,.425f,t);
   float fold=smooth(-.276f,1.45f,z)*smooth(6.21f,2.25f,z);
   float rollWeight=min(.9999f,cuff*fold);
   if(rollWeight>0.f)p.skin=Skin(Jaw,p.p.x>0?BuccalL:BuccalR,rollWeight);
   p.c=mix(p.c,lip,lining);
   p.ao=mix(p.ao,.855f+.066f*roll,lining);
  }
 }
 label="Cheeks";
 for(int side:{-1,1}){
  float s=side;
  patch(76,30,[&](float u,float v){
   float bend=sinf(PI*v),inset=.83f*bend;
   float zTip=1.65f+.54f*v-inset;
   float w=2.29f+.25f*v-.057f*bend;
   float x=k(u,{{0,0},{.17f,1.07f},{.30f,1.69f},{.424f,1.95f},
                {.54f,w-.34f},{.625f,w-.21f},{.68f,w-.04f},{.712f,w+.103f},
                {.76f,w+.33f},{.88f,3.27f+.20f*v},{1,2.86f+.42f*v}});
   float z=k(u,{{0,-1.15f},{.17f,-.90f},{.30f,-.46f},{.424f,.17f},
                {.54f,zTip-.40f},{.625f,zTip-.105f},{.68f,zTip},{.712f,zTip-.077f},
                {.76f,zTip-.54f},{.88f,-.61f},{1,-2.07f}});
   float fold=bell((u-.33f)/.064f);
   z+=bend*(.12f*fold-.31f*bell(u/.21f))+.025f*bend*noise({x*2,v*4,z});
   float y=occlusal(z)+mix(-.65f,1.02f,v)-.25f*bend*smooth(.26f,.67f,u);
   x=mix(x,min(x,jawWidth(z)*.90f+.29f*(x-w)),smooth(.36f,.61f,u)*smooth(.22f,.0f,v));
   V p(s*x,y,z);
   float wave=noise(V(s*x*3.14f,v*8.91f,z*4.67f));
   float margin=u+.0161f*wave+.013f*sinf(9.46f*v);
   float outside=smooth(.687f,.749f,margin)*smooth(.044f,.176f,v);
   float rim=smooth(.624f,.696f,margin);
   float light=smooth(.074f,.62f,u)*(.774f+.226f*v);
   float crease=bell((margin-.559f-.046f*(v-.5f))/.036f);
   float ridge=bell((margin-.639f)/.027f);
   p.x+=s*bend*(.047f*crease-.029f*ridge);
   float fluting=.62f*fold+.38f*bell((u-.52f)/.043f);
   V c=mix(V(52,21,23),V(130,64,55),light);
   c*=1+.146f*fluting-.175f*crease+.173f*wave+.131f*noise(p*5.8f);
   c=mix(c,V(157,83,72),.43f*ridge);
   c=mix(c,V(84,42,39)*(1.f+.13f*wave),rim);
   c=mix(c,V(119,58,54),.68f*smooth(.221f,.064f,v)*smooth(.51f,.68f,u));
   c=mix(c,mix(V(157,145,128),V(215,211,200),v),outside);
   float pull=.565f*smooth(-2.4f,2.2f,z)*smooth(.21f,.679f,u);
   Skin skin=blend(Skin(Jaw),Skin(Skull,s>0?LipL:LipR,pull),v);
   float hair=smooth(.714f,.777f,margin)*smooth(.045f,.155f,v);
   return Point(p,c,skin,u>.731f?Coat:u>.603f?Rim:Interior,
                Fur{{s*.14f,-.49f,-1},.79f*hair,.32f,1.43f,.15f},
                mix(.714f+.201f*light,.94f,outside));
  },side);
 }
}

#include "dental.hpp"
Skin tongueAxis(float z){
 if(z<.6f)return Skin(Jaw,TongueBase,smooth(-3.73f,.6f,z));
 // Linear weights keep the rolling blade on an arc between the two anchors.
 if(z<3.45f)return Skin(TongueBase,TongueMid,sat(.60f,3.45f,z));
 return Skin(TongueMid,TongueTip,sat(3.45f,5.45f,z));
}
// Each side of the moving blade can fold separately. Keep two axial
// influences and divide each between the centre and the nearer edge.
Skin tongueSkin(float x,float z){
 Skin s=tongueAxis(z);
 float f=.884f*smooth(-1.64f,.72f,z)*smooth(.0f,.945f,fabsf(x));
 for(int i=0;i<2;i++){
  if(s.j[i]<TongueBase||s.j[i]>TongueTip)continue;
  s.j[2+i]=TongueBaseL+2*(s.j[i]-TongueBase)+(x<0);
  s.w[2+i]=f*s.w[i];
  s.w[i]-=s.w[2+i];
 }
 return s;
}
void tongue(){
 label="Tongue";
 patch(64,94,[&](float u,float v){
  float a=tau*u,z=mix(-3.84f,5.45f,1.f-sq(1-v));
  float width=k(z,{{-3.84f,.35f},{-2.89f,1.37f},{-1.33f,1.225f},{-.4f,1.083f},
                   {1.35f,.889f},{2.81f,.781f},{3.69f,.848f},{4.65f,1.029f},{5.45f,1.115f}});
  float y=k(z,{{-3.84f,-4.77f},{-2.1f,-4.03f},{.60f,-4.18f},{3.45f,-4.29f},{5.45f,-4.24f}});
  float f=cosf(a),n=spow(sinf(a),.92f),tip=sat(4.26f,5.45f,z);
  float end=sqrtf(1.00024f-tip*tip*(.81f+.19f*tip)),x=width*n*end;
  float r=k(z,{{-3.84f,.14f},{-2.34f,.725f},{-.03f,.591f},{1.51f,.466f},
               {3.67f,.292f},{4.83f,.219f},{5.45f,.203f}});
  float dorsum=smooth(-.12f,.45f,f),valley=bell((x-.026f*sinf(z*3.13f))/.105f);
  float groove=valley*dorsum*smooth(-2.65f,.08f,z)*smooth(5.32f,3.81f,z);
  float underside=bell(x/.145f)*(1-dorsum)*smooth(.44f,2.44f,z);
  float curl=.107f*n*n*smooth(1.63f,4.12f,z);
  float texture=noise({x*4.67f,1,z*4.61f})+.47f*noise({x*9.16f,1,z*7.09f});
  float sideRidge=bell((abs(n)-.76f)/.147f)*smooth(.37f,2.07f,z);
  float vein=bell((fabsf(x)-(.22f+.097f*sinf(z*3.1f+.28f*x)))/.055f);
  float frenulum=bell((x-.021f*sinf(z*5.f))/.062f);
  float ventral=(1-dorsum)*smooth(2.45f,4.05f,z)*end;
  y+=ventral*(.022f*vein-.031f*frenulum+.014f*noise({x*13,2,z*7}));
  // Round the free edge in plan while retaining the raised dorsal
  // surface where it wraps around the nose.
  float crown=sat(4.76f,5.45f,z);
  float section=mix(end,sqrtf(1.00024f-crown*crown*crown),.762f*dorsum);
  y+=section*(r*spow(f,.75f)-.121f*groove-.044f*underside+curl+.015f*texture+.049f*sideRidge*dorsum);
  // A small asymmetric rise follows the curl against the far nostril.
  float tuck=bell((x+.754f)/.178f)*smooth(4.27f,4.77f,z)*smooth(5.31f,5.f,z);
  y+=.020f*tuck*dorsum*end;
  // Keep the opposite shoulder below the nasal rim between pose keys.
  float pressure=bell((x-.61f)/.141f)*bell((z-4.59f)/.186f);
  y-=.0021f*pressure*dorsum*end;
  V p(x,y,z);
  V c=mix(V(32,13,16),V(142,61,56),smooth(-1.34f,2.27f,z));
  c=mix(c,V(204,94,102),smooth(1.84f,4.98f,z));
  c=mix(c,V(147,67,61),.88f*(1-dorsum)*smooth(.3f,3.33f,z));
  c+=V(6,9,8)*underside+V(14,14,17)*sideRidge;
  c*=1+ventral*(-.152f*vein+.117f*frenulum);
  c+=V(49,80,88)*smooth(4.0f,5.18f,z)*(1-dorsum);
  c*=1-.423f*groove+.073f*texture+.061f*noise(p*11.34f)+.07f*sq(n)*end;
  // Subtle colour variation stays in the tissue as the blade turns.
  float fleck=noise({x*23.7f,4,z*28.2f});
  c+=(V(9,8,8)*fleck+V(5,4,4)*noise(p*54.7f))*smooth(-.6f,2.33f,z);
  return Point(p,c,tongueSkin(x,z),Tongue,{},.69f+.31f*smooth(-.87f,3.04f,z));
 },-1,true);
}
}
#include "mouthfit.hpp"
void jaw(){oral::palate();oral::mandible();oral::cheeks();mouthfit::shape();}
void dentition(){oral::teeth();oral::tongue();}
#include "vibrissae.hpp"
void buildHead(){skull();eyes();rhinarium();nasal::fleck(Fleck);pinnae();jaw();dentition();vibrissae();}
Pose testHead(float yaw,float pitch,float roll,float opening=0,float blink=0){
 Pose pose;
 Xf head{rz(roll)*ry(yaw)*rx(pitch),{}};
 for(auto &x:pose)x=head;
 pose[Jaw]=head*about(hinge,rx(opening));
 pose[LowerArcade]=pose[Jaw];
 float gape=smooth(4,56,opening),flex=smooth(9,64,opening),lip=smooth(63,81,opening);
 pose[TongueBase]=pose[Jaw]*Xf{{},{0,.26f*flex,0}};
 pose[TongueMid]=pose[TongueTip]=pose[Jaw]*Xf{{},{0,.44f*flex,0}};
 for(int i=0;i<6;i++)pose[TongueBaseL+i]=pose[TongueBase+i/2];
 pose[LowerLip]=pose[BuccalL]=pose[BuccalR]=pose[Jaw];
 for(int side:{-1,1}){
  float s=side;
  pose[s>0?LipL:LipR]=head*Xf{{},V(s*(.095f*gape+.135f*lip),.09f*gape+.94f*lip,-.13f*gape-.24f*lip)};
  for(int up:{1,-1}){
   int j=up>0?(s>0?LidUL:LidUR):(s>0?LidLL:LidLR);
   pose[j]=head*about(eyeCenter(s),ocular::lidRotation(s,up,blink,lip));
  }
 }
 return pose;
}
