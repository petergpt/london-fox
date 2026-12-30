#pragma once

// Included inside oral in oral.hpp. Keep the enamel and gingiva on their
// respective arcade joints so the visible neck of each tooth stays seated.
namespace dental {
enum Class { Incisor, Canine, Premolar, Molar };
struct Site {
 Class type;
 int rank;
 float x,z,h,w,d,angle;
};

// One side of each arcade, starting at the midline. Width and depth are
// half-dimensions in the individual crown's transverse and mesial axes.
// Heights are measured from the alveolar ridge before adding the soft rim.
constexpr Site upper[]={
 {Incisor,1,.129f,7.257f,.422f,.126f,.130f,  3},
 {Incisor,2,.402f,7.225f,.465f,.140f,.144f, 10},
 {Incisor,3,.712f,7.166f,.563f,.158f,.162f, 23},
 {Canine, 1,1.225f,5.976f,1.689f,.199f,.251f, 0},
 {Premolar,1,1.390f,5.284f,.405f,.121f,.214f,-6},
 {Premolar,2,1.515f,4.461f,.637f,.149f,.350f,-7},
 {Premolar,3,1.641f,3.557f,.691f,.176f,.414f,-8},
 {Premolar,4,1.805f,2.343f,.917f,.224f,.701f,-8},
 {Molar,   1,1.937f,1.063f,.590f,.284f,.469f,-6},
 {Molar,   2,2.001f,.169f,.436f,.216f,.337f,-4}
};
constexpr Site lower[]={
 {Incisor,1,.111f,7.005f,.372f,.110f,.149f,  3},
 {Incisor,2,.344f,6.972f,.410f,.121f,.163f, 12},
 {Incisor,3,.609f,6.871f,.492f,.141f,.176f, 27},
 {Canine, 1,.917f,6.565f,1.416f,.226f,.248f, 0},
 {Premolar,1,1.043f,5.414f,.456f,.134f,.251f,-5},
 {Premolar,2,1.129f,4.689f,.553f,.185f,.384f,-6},
 {Premolar,3,1.208f,3.792f,.622f,.199f,.453f,-6},
 {Premolar,4,1.298f,2.817f,.729f,.218f,.517f,-6},
 {Molar,   1,1.393f,1.612f,.817f,.292f,.695f,-6},
 {Molar,   2,1.492f,.412f,.639f,.263f,.473f,-5},
 {Molar,   3,1.570f,-.332f,.462f,.189f,.263f,-4}
};

struct Arch {
 bool mandible;
 int side,joint,count;
 float s,e;
 const Site* row;
 Arch(bool lowerJaw,int sign):mandible(lowerJaw),side(sign),
  joint(lowerJaw?LowerArcade:UpperArcade),count(lowerJaw?int(size(lower)):int(size(upper))),
  s(float(sign)),e(lowerJaw?1.f:-1.f),row(lowerJaw?lower:upper){}
 V mirror(V p)const{return {s*p.x,p.y,p.z};}
 int winding()const{return mandible?side:-side;}
 // Width of attached gingiva, then a soft turn into the floor or palate.
 V centre(int i)const{
  if(i==0)return V(0,.221f,row[0].z+.004f);
  if(i<0){V p=centre(-i);p.x=-p.x;return p;}
  if(i>count){
   V p=centre(count);
   return p+V(.065f,-.12f,-.657f)*float(i-count);
  }
  const Site &t=row[i-1];
  float r=t.type==Incisor?.231f-.006f*t.rank:
          t.type==Canine?.337f:t.w+.151f;
  return V(t.x,r,t.z);
 }
 V ridge(float a)const{
  int i=min(count,int(a));
  V p=centre(i-1),q=centre(i),r=centre(i+1),t=centre(i+2);
  // Chord length controls the tangents at the turn round the canines.
  auto unit=[](V d){d.y=0;return norm(d);};
  V prev=unit(q-p),cur=unit(r-q),next=unit(t-r);
  float u=a-i,L=len(V(r.x-q.x,0,r.z-q.z));
  V start=norm(prev+cur)*L,finish=norm(cur+next)*L;
  V line=mix(q,r,u*u*(3-2*u))+(start*(1-u)-finish*u)*(u*(1-u));
  line.y=cubic(p.y,q.y,r.y,t.y,u);
  return line;
 }

 void gums()const{
  // The two halves meet at x=0 with identical cross sections. The angular
  // seam runs along the buried surface, away from the scalloped free edge.
  patch(24,(count+1)*14,[&](float u,float v){
   float a=v*(count+1),b=tau*(u-.5f);
   V p=ridge(a);
   // Smooth the transverse axes independently of spacing along the row.
   float turn=rad*k(a,{{0,0},{1,3.4f},{2,11.3f},{3,mandible?29.f:27.f},
                       {4,mandible?66.f:75.f},{5,83.f},{8,84.f},{11,84.5f}});
   V out(sinf(turn),0,cosf(turn));
   float across=spow(sinf(b),.92f),facing=cosf(b);
   float end=smooth(float(count)+.15f,float(count)+1.f,a);
   float width=p.y*(1-.871f*end);
   float x=p.x+across*width*out.x,z=p.z+across*width*out.z;
   // Space for the opposing canines between incisor three and upper
   // canine, and just outside the first lower premolar. The lower first
   // molar runs along the inside of the upper shearing tooth.
   if(mandible){
    float seat=smooth(5.436f,5.732f,z)*smooth(6.35f,6.09f,z);
    x-=.549f*seat*max(0.f,x-.87f);
    x-=.052f*bell((z-2.70f)/.593f)*smooth(1.36f,1.61f,x);
   }else{
    float seat=smooth(.86f,1.27f,z)*smooth(2.45f,1.86f,z);
    x+=.155f*seat*smooth(1.88f,1.41f,x);
    x+=.063f*bell((z-2.80f)/.639f)*smooth(1.65f,1.39f,x);
   }
   float near=4.f,second=4.f,edge=0.f;
   // Measure distance in each socket's own footprint. The papilla between
   // two crowns rises a little higher than the lip along either side.
   for(int i=max(0,int(a)-3);i<min(count,int(a)+2);i++){
    auto &t=row[i];
    V r=ry(-t.angle)*V(x-t.x,0,z-t.z);
    float q=sqrtf(sq(r.x/t.w)+sq(r.z/t.d));
    if(q<near){second=near;near=q;edge=abs(r.z/t.d);}
    else if(q<second)second=q;
   }
   float crown=smooth(-.03f,.52f,facing);
   float front=smooth(5.94f,6.82f,z);
   float rear=smooth(1.37f,-.55f,z);
   float cusp=bell((near-1.065f)/.244f);
   float notch=bell((near-.84f)/.103f)*crown;
   float papilla=bell((second-near)/.461f)*smooth(2.1f,1.02f,near);
   float shoulder=bell((near-1.27f)/.49f);
   float wet=clamp1(cusp+.48f*papilla);
   float h=mix(-.344f,.113f,.5f+.5f*spow(facing,.70f));
   h+=crown*(.065f*shoulder+.034f*cusp+.051f*papilla-.026f*notch);
   h+=crown*(.034f*min(1.f,edge)+front*(mandible?.083f:.016f));
   if(!mandible)h-=(.821f+.332f*bell((z-6.452f)/.218f))*
                     smooth(6.160f,6.366f,z)*smooth(7.019f,6.628f,z);
   h=mix(h,-.296f+.038f*facing,end);
   h+=.014f*noise({x*17,z*3,4.f})*crown;
   h+=.011f*noise({x*8,z*4,4.f});
   float y=gumHeight(mandible,z)+e*h;
   V position=mirror({x,y,z});
   V base=mandible?V(155,69,61):V(85,37,36);
   V lip=mandible?V(230,138,126):V(142,83,72);
   float facingUp=smooth(-.4f,.96f,facing);
   V col=mix(base,lip,.328f*facingUp+.391f*wet+.293f*front);
   col*=1.f-.087f*rear-.243f*notch+.147f*noise(position*4)+.091f*noise(position*13.f);
   float ao=.834f+.146f*facingUp-.093f*rear-.17f*notch;
   return Point(position,col,joint,Tongue,{},ao);
  },winding(),true);
 }
 void crown(const Site &t)const{
  bool incisor=t.type==Incisor,canine=t.type==Canine,molar=t.type==Molar;
  bool cutter=mandible?(molar&&t.rank==1):(t.type==Premolar&&t.rank==4);
  bool peg=t.type==Premolar&&t.rank==1;
  int nu=incisor?20:canine?24:cutter?32:24;
  int nv=incisor?14:canine?19:cutter?23:17;
  float skew=.029f*noise({s*1.31f,t.x*5,t.z*3});
  float h=t.h*(1.f+skew);
  auto rotation=ry(t.angle);
  patch(nu,nv,[&](float u,float v){
   float angle=tau*u,across=sinf(angle),along=cosf(angle);
   float x=0,z=0,rise=0,crease=0,wash=0;
   if(canine){
    // Broad cervical section, then a taper with a distinct hooked tip.
    float f=sat(.122f,1.f,v);
    float r=k(v,{{0,.686f},{.105f,.927f},{.205f,1.f},{.38f,.865f},
                 {.61f,.592f},{.82f,.347f},{.962f,.141f},{1,.009f}});
    float ridge=bell((along+.69f)/.14f);
    float groove=bell((along+.21f)/.208f);
    r*=1.f+(.052f*ridge-.046f*groove)*sinf(PI*v);
    x=t.w*r*across+(mandible?.437f:.112f)*f+.047f*sinf(PI*f);
    z=t.d*r*along+(mandible?.094f:.041f)*f-(mandible?.288f:.575f)*f*f;
    rise=h*(v-.122f)/.878f;
    crease=.39f*groove*sinf(PI*v);
    wash=.36f*ridge+.46f*v;
   }else if(incisor){
    // A pinched neck and an outward flare to a shallow scalloped edge.
    float end=sat(.721f,1.f,v),cap=cosf(end*1.561f);
    float r=(.612f+.388f*smooth(.04f,.584f,v))*cap;
    float a=r*spow(across,.645f),b=r*spow(along,.783f);
    float shoulder=bell((a-.56f)/.14f)+bell((a+.54f)/.15f);
    float lobe=bell((a-.10f)/.468f);
    float edge=t.rank==3?.168f:.095f;
    x=t.w*a+.010f*v*(t.rank-1);
    z=t.d*b*(1.f-.20f*v)+(mandible?-.016f:.019f)*v+.031f*sinf(PI*v);
    rise=mix(-.167f,h*.765f,sat(0,.721f,v));
    rise+=h*sinf(1.5707f*end)*(.172f+edge*lobe-.072f*shoulder-.033f*b);
    crease=.315f*shoulder*smooth(.31f,.82f,v);
    wash=.43f*smooth(.64f,1.f,v);
   }else{
    // The crown has a mesiodistal blade. Varying the width along that
    // blade creates a narrow waist between cusps in the open-jaw view.
    float a=sat(.345f,1.f,v);
    float r=(.656f+.344f*smooth(.005f,.345f,v))*cosf(1.5666f*a);
    float m=r*spow(along,peg?.97f:.88f);
    float n=r*spow(across,molar?.635f:.723f);
    float neck=bell((m+(cutter?.29f:.38f))/.131f);
    float second=bell((m-(mandible?.317f:.473f))/.133f);
    float notch=peg?0.f:neck+(molar?.65f:.45f)*second;
    float girth=1.f-.161f*notch-.097f*m+.071f*bell((m-.096f)/.241f);
    float heel=bell((m+.6f)/.344f);
    float toe=bell((m-.685f)/.251f);
    float kink=heel*(molar?-.11f:.08f)+toe*(mandible?.12f:-.13f);
    float crest=bell((n-.147f-kink)/.626f);
    float wall=bell((n+.415f)/.401f);
    float peak=bell((m-.084f)/.373f);
    float blade=.581f*peak*crest+.316f*heel*crest+.217f*toe*crest;
    blade+=.075f*wall*peak;
    if(peg)blade=.522f*bell((m+.07f)/.525f)*bell(n/.69f);
    else if(cutter){
     // Upper P4 and lower M1 shear past one another. The lower tooth also
     // carries a recessed heel and a smaller cusp on the tongue side.
     float lead=bell((m-(mandible?.044f:.19f))/.267f);
     float tail=bell((m+.524f)/.262f);
     float front=bell((m-.601f)/.196f);
     blade=(.593f*lead+.474f*tail+.323f*front)*crest;
     blade+=wall*(mandible?.289f*tail+.252f*lead:.363f*front+.11f*lead);
    }else if(molar){
     blade=(.412f*peak+.364f*heel+.224f*toe)*crest;
     blade+=(.307f*peak+.207f*heel+.174f*toe)*wall;
    }
    float enamel=sinf(1.5707f*a);
    float ridge=.076f*bell((m+.09f)/.89f)*bell(n/.82f);
    x=t.w*(girth*n+r*kink)+.025f*enamel;
    z=t.d*m-.039f*enamel;
    float shoulder=mandible?.338f:.268f;
    rise=mix(-.177f,h*shoulder,sat(0,.345f,v));
    rise+=h*enamel*(.165f+(blade+ridge)*(mandible?.787f:.879f));
    crease=clamp1(.58f*notch+.521f*bell((n+.175f)/.114f)*float(molar));
    crease*=smooth(.21f,.54f,v);
    wash=clamp1(1.63f*blade)*enamel;
   }
   V delta=rotation*V(x,0,z);
   V p=mirror({t.x+delta.x,gumHeight(mandible,t.z)+e*rise,t.z+delta.z});
   // A warm cervical band, ivory dentin and a cooler translucent edge.
   float front=incisor||canine?1.f:0.f;
   float join=(mandible?.172f:.113f)+front*(mandible?.095f:.025f);
   float collar=smooth(join-.052f,join+.113f,rise+.021f*noise(p*9.5f));
   float rear=smooth(2.24f,-.57f,t.z);
   float margin=smooth(join-.062f,join+.075f,rise);
   V cervical=mandible?V(199,154,125):V(170,124,98);
   V ivory=V(254,249,242)+V(2,1,-3)*noise(p*4.3f);
   V col=mix(cervical,ivory,collar);
   col=mix(col,V(246,244,243),.52f*wash);
   col*=1.f-.066f*crease-.029f*rear+.022f*noise(p*10.8f);
   float ao=.827f+.173f*margin-.031f*crease+.015f*wash;
   if(mandible&&!incisor&&!canine)ao+=.035f*margin;
   return Point(p,capped(col),joint,Teeth,{},ao);
  },winding(),true);
 }
};
}

void teeth(){
 label="Dentition";
 for(bool lower:{false,true}){
  for(int side:{-1,1})dental::Arch(lower,side).gums();
  for(int side:{-1,1}){
   dental::Arch arch(lower,side);
   for(int i=0;i<arch.count;i++)arch.crown(arch.row[i]);
  }
 }
}
