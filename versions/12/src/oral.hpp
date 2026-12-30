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
   float drape=.342f*fold+.185f+.066f*frontLip+.12f*bell((z-3.17f)/1.14f);
   p.p.y-=drape*front*bell((u-.684f)/.085f)*smooth(7.80f,7.52f,z);
   p.p.y-=frontLip*(.298f+.082f*bell(x/.71f))*smooth(.666f,.815f,u)*smooth(7.84f,7.54f,z);
   p.p.y=mix(p.p.y,height,inside*front);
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
  V p(x,y,z);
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
   float outside=smooth(.69f,.734f,u);
   float rim=smooth(.539f,.683f,u);
   float light=smooth(.04f,.58f,u)*(.54f+.46f*v);
   float fluting=.62f*fold+.38f*bell((u-.52f)/.043f);
   V c=mix(V(37,12,17),V(95,44,39),light);
   c*=1+.24f*fluting+.115f*noise(p*2.56f)+.069f*noise(p*7.8f);
   c=mix(c,V(42,24,24),rim);
   c=mix(c,mix(V(157,145,128),V(215,211,200),v),outside);
   float pull=.565f*smooth(-2.4f,2.2f,z)*smooth(.21f,.679f,u);
   Skin skin=blend(Skin(Jaw),Skin(Skull,s>0?LipL:LipR,pull),v);
   float hair=smooth(.701f,.747f,u);
   return Point(p,c,skin,u>.709f?Coat:rim>.5f?Rim:Interior,
                Fur{{s*.14f,-.49f,-1},.79f*hair,.32f,1.43f,.15f},
                mix(.58f+.24f*light,.94f,outside));
  },side);
 }
}

void gingiva(bool lower){
 int j=lower?LowerArcade:UpperArcade;
 V gum=lower?V(154,69,66):V(98,43,42);
 // Rounded paired shelves. They meet at the incisor papilla.
 for(int side:{-1,1}){
  tube(14,72,[&](float t){
   float z=mix(-1.32f,lower?7.09f:7.32f,t*(1.25f-.25f*t));
   float x=side*arcade(lower,z);
   V p(x,gumHeight(lower,z),z);
   float swelling=.052f*bell((z-(lower?6.55f:6.01f))/.35f);
   float radius=.151f+swelling+.051f*smooth(5,1,z)+.01f*sinf(z*9.35f);
   V c=gum*(.68f+.34f*smooth(-1.f,5.51f,z)+.094f*noise(p*3.14f));
   return make_pair(Point(p,c,j,Tongue,{},.87f),radius);
  });
 }
}

enum Kind{incisor,canine,premolar,molar};
void tooth(int side,bool lower,Kind kind,float x,float z,float h,float width,float depth){
 float e=lower?1.f:-1.f,s=side;
 int j=lower?LowerArcade:UpperArcade;
 bool fang=kind==canine,front=kind==incisor;
 V socket(s*x,gumHeight(lower,z)-e*.066f+(!lower&&fang?.28f:0),z);
 // Mesial and distal cusps are part of each cheek tooth. The long upper
 // canine leans caudally while the lower pair angle out past the incisors.
 patch(fang?24:16,fang?20:14,[&](float u,float t){
  float theta=tau*u,ax=sinf(theta),az=cosf(theta);
  float r=t,y=t;
  V offset;
  if(fang){
   r=(.95f+.082f*sinf(PI*sqrtf(t)))*powf(1.00085f-powf(t,1.45f),.68f);
   offset=V(s*((lower?.384f:-.031f)*t+.044f*sinf(PI*t)),0,
            (lower?.037f:.046f)*t-(lower?.149f:.451f)*t*t);
  }else if(front){
   float cap=smooth(.68f,1.01f,t);
   r=(.796f+.208f*smooth(.0f,.6f,t))*sqrtf(1-.9998f*cap*cap);
   y=.81f*t+.19f*smooth(.45f,.82f,t)-.042f*sq(ax*r)*smooth(.49f,.85f,t);
   az*=1-.30f*t;
   offset=V(s*.024f*t,0,.062f*t-.088f*t*t);
  }else{
   float a=sat(.39f,1,t);
   r=(.84f+.154f*smooth(.0f,.39f,t))*cosf(1.553f*a);
   float m=az*r,n=ax*r;
   float boss=bell((m-.07f)/.394f)*bell(n/.75f);
   float rear=bell((m+.60f)/.268f)*bell(n/.84f);
   float nose=bell((m-.65f)/.21f)*bell(n/.77f);
   float cusp=kind==molar?.44f*boss+.35f*rear+.25f*nose:.48f*boss+.205f*rear+.162f*nose;
   y=.40f*sat(0,.39f,t)+(.084f+cusp)*sinf(PI*.5f*a);
   offset=V(s*.025f*t,0,-.058f*t*t);
  }
  V p=socket+offset+V(width*r*ax,e*h*y,depth*r*az);
  float root=smooth(.12f,.59f,t);
  V c=mix(V(168,133,109),V(249,244,235),root);
  c*=.984f+.024f*noise(p*4.1f)+.023f*t;
  return Point(p,c,j,Teeth,{},.96f+.04f*root);
 },lower?1:-1,true);
}

void teeth(){
 label="Dentition";
 for(bool lower:{false,true}){
  gingiva(lower);
  for(int side:{-1,1}){
   for(int i=0;i<3;i++){
    float z=(lower?7.01f:7.245f)-(lower?.033f:.038f)*i*i;
    float x=(lower?.109f:.135f)+i*(lower?.232f:.275f);
    tooth(side,lower,incisor,x,z,(lower?.407f:.532f)+.064f*i,
          (lower?.111f:.134f)+.013f*i,.125f+.017f*i);
   }
   tooth(side,lower,canine,lower?.918f:1.228f,lower?6.55f:6.01f,
         lower?1.43f:1.648f,.225f,lower?.241f:.274f);
   // Four premolars in each quadrant. The largest upper premolar and first
   // lower molar form the shearing pair. Two upper and three lower molars.
   auto cheek=[&](Kind type,float z,float h,float w,float d){
    tooth(side,lower,type,arcade(lower,z),z,h,w,d);
   };
   if(lower){
    cheek(premolar,5.54f,.41f,.109f,.213f);
    cheek(premolar,4.85f,.58f,.141f,.344f);
    cheek(premolar,3.97f,.65f,.155f,.392f);
    cheek(premolar,3.03f,.78f,.183f,.473f);
    cheek(molar,1.91f,.86f,.238f,.678f);
    cheek(molar,.76f,.65f,.219f,.443f);
    cheek(molar,.02f,.53f,.155f,.246f);
   }else{
    cheek(premolar,5.18f,.576f,.125f,.22f);
    cheek(premolar,4.40f,.745f,.152f,.321f);
    cheek(premolar,3.54f,.83f,.181f,.369f);
    cheek(premolar,2.33f,1.005f,.23f,.665f);
    cheek(molar,1.05f,.676f,.288f,.447f);
    cheek(molar,.166f,.523f,.225f,.325f);
   }
  }
 }
}
Skin tongueSkin(float z){
 if(z<.6f)return Skin(Jaw,TongueBase,smooth(-3.73f,.6f,z));
 // Linear weights keep the rolling blade on an arc between the two anchors.
 if(z<3.45f)return Skin(TongueBase,TongueMid,sat(.60f,3.45f,z));
 return Skin(TongueMid,TongueTip,sat(3.45f,5.45f,z));
}
void tongue(){
 label="Tongue";
 patch(64,94,[&](float u,float v){
  float a=tau*u,z=mix(-3.84f,5.45f,1.f-sq(1-v));
  float width=k(z,{{-3.84f,.35f},{-2.89f,1.37f},{-1.33f,1.225f},{-.4f,1.083f},
                   {1.35f,.889f},{2.81f,.781f},{3.69f,.848f},{4.65f,1.029f},{5.45f,1.115f}});
  float y=k(z,{{-3.84f,-4.77f},{-2.1f,-4.03f},{.60f,-4.18f},{3.45f,-4.29f},{5.45f,-4.24f}});
  float f=cosf(a),n=spow(sinf(a),.92f),tip=sat(4.76f,5.45f,z);
  float end=sqrtf(1.00024f-tip*tip*tip),x=width*n*end;
  float r=k(z,{{-3.84f,.14f},{-2.34f,.725f},{-.03f,.591f},{1.51f,.466f},
               {3.67f,.292f},{4.83f,.219f},{5.45f,.203f}});
  float dorsum=smooth(-.12f,.45f,f),valley=bell((x-.026f*sinf(z*3.13f))/.08f);
  float groove=valley*dorsum*smooth(-2.65f,.08f,z)*smooth(4.65f,3.12f,z);
  float underside=bell(x/.145f)*(1-dorsum)*smooth(.44f,2.44f,z);
  float curl=.075f*n*n*smooth(1.63f,4.12f,z);
  float texture=noise({x*4.67f,1,z*4.61f})+.47f*noise({x*9.16f,1,z*7.09f});
  float sideRidge=bell((abs(n)-.76f)/.147f)*smooth(.37f,2.07f,z);
  float vein=bell((fabsf(x)-(.22f+.097f*sinf(z*3.1f+.28f*x)))/.055f);
  float frenulum=bell((x-.021f*sinf(z*5.f))/.062f);
  float ventral=(1-dorsum)*smooth(2.45f,4.05f,z)*end;
  y+=ventral*(.022f*vein-.031f*frenulum+.014f*noise({x*13,2,z*7}));
  y+=end*(r*spow(f,.75f)-.087f*groove-.044f*underside+curl+.015f*texture+.049f*sideRidge*dorsum);
  V p(x,y,z);
  V c=mix(V(44,16,20),V(162,66,65),smooth(-1.34f,2.27f,z));
  c=mix(c,V(219,108,114),smooth(1.84f,4.98f,z));
  c=mix(c,V(211,107,115),.46f*(1-dorsum)*smooth(.3f,3.33f,z));
  c+=V(13,19,17)*underside+V(13,20,22)*sideRidge;
  c*=1+ventral*(-.152f*vein+.117f*frenulum);
  c+=V(13,23,24)*smooth(4.48f,5.31f,z)*(1-dorsum);
  c*=1-.302f*groove+.078f*texture+.086f*noise(p*11.34f)+.097f*sq(n)*end;
  return Point(p,c,tongueSkin(z),Tongue,{},.69f+.31f*smooth(-.87f,3.04f,z));
 },-1,true);
}
}
void jaw(){oral::palate();oral::mandible();oral::cheeks();}
void dentition(){oral::teeth();oral::tongue();}
void vibrissae(){
 label="Vibrissae";
 Random rng{74001};
 for(int side:{1,-1}){
  float s=side;
  for(int i=0;i<12;i++){
   float f=rng(),r=rng(),z=4.16f+f*2.5f;
   V p((2.13f-.405f*f*f)*s,-2.734f-r*.92f,z);
   float l=2.61f+rng()*3.84f;
   V mid=p+V(s*l*.51f,1.16f-1.01f*r,-l*(.44f-.53f*f));
   V end=p+V(s*l,(1.51f-3.49f*r)+rng.pm()*.57f,-l*(1.01f-.89f*f));
   V c=i%6==4?V(176,163,142):V(51,41,32);
   tube(5,11,[&](float u){return make_pair(bez(p,mid,end,u),.015f*(1-u*.91f));},Whisker,Skin(Skull,s>0?LipL:LipR,.48f),c);
  }
  for(int i=0;i<4;i++){
   float r=rng();
   V p(3.34f*s,1.f+r*.62f,-1.f);
   tube(4,9,[&](float u){return make_pair(p+V(s*(1.7f+2*r)*u,2.46f*u-.53f*u*u,2.7f*u-2*u*u),.011f*(1-.96f*u));},Whisker,Skull,V(67,43,27));
  }
 }
}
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
 for(int side:{-1,1}){
  float s=side;
  pose[s>0?LipL:LipR]=head*Xf{{},V(s*(.095f*gape+.135f*lip),.09f*gape+.94f*lip,-.13f*gape-.24f*lip)};
  for(int up:{1,-1}){
   int j=up>0?(s>0?LidUL:LidUR):(s>0?LidLL:LidLR);
   Mat basis=eyeFlat*ry(s*32.684f);
   pose[j]=head*about(eyeCenter(s),basis*rx(blink*(up>0?28.7f:-18.f))*basis.transpose());
  }
 }
 return pose;
}
