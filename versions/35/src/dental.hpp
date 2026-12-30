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
 {Canine, 1,1.225f,5.976f,1.342f,.199f,.251f, 0},
 {Premolar,1,1.390f,5.284f,.313f,.121f,.214f,-6},
 {Premolar,2,1.515f,4.461f,.413f,.149f,.350f,-7},
 {Premolar,3,1.641f,3.557f,.456f,.176f,.414f,-8},
 {Premolar,4,1.805f,2.343f,.611f,.224f,.701f,-8},
 {Molar,   1,1.937f,1.063f,.590f,.284f,.469f,-6},
 {Molar,   2,2.001f,.169f,.436f,.216f,.337f,-4}
};
constexpr Site lower[]={
 {Incisor,1,.111f,7.005f,.372f,.110f,.149f,  3},
 {Incisor,2,.344f,6.972f,.410f,.121f,.163f, 12},
 {Incisor,3,.609f,6.871f,.492f,.141f,.176f, 27},
 {Canine, 1,0.740f,6.431f,1.352f,0.248f,0.293f, 0},
 {Premolar,1,1.043f,5.368f,.457f,.127f,.216f, 2},
 {Premolar,2,1.064f,4.478f,.540f,.190f,.344f,-12},
 {Premolar,3,1.209f,3.656f,.631f,.187f,.419f, 1},
 {Premolar,4,1.291f,2.767f,.729f,.217f,.459f,-10},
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
    if(mandible&&t.type==Canine){
     // Match the scalloped collar to the emerging oblique neck.
     r.x+=.093f+.024f*s;
     r.z+=.131f;
    }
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
   if(mandible){
    float rim=bell((near-1.f)/.36f);
    h+=crown*(.025f*rim-.074f*front-.063f*bell((a-4.f)/.42f)+.014f*noise({x*5,z*2,2.f}));
    // Support the papilla on the tongue side of the I3 socket.
    h+=.011f*bell((a-3.f)/.32f)*smooth(-.2f,-.79f,across)*smooth(.01f,.51f,facing);
   }
   float y=gumHeight(mandible,z)+e*h;
   V position=mirror({x,y,z});
   V base=mandible?V(155,69,61):V(85,37,36);
   V lip=mandible?V(230,138,126):V(142,83,72);
   float facingUp=smooth(-.4f,.96f,facing);
   V col=mix(base,lip,.328f*facingUp+.391f*wet+.293f*front);
   col*=1.f-.087f*rear-.243f*notch+.147f*noise(position*4)+.091f*noise(position*13.f);
   float ao=.834f+.146f*facingUp-.093f*rear-.17f*notch;
   if(mandible){
    float fold=bell((near-.91f)/.191f);
    float edge=bell((near-1.19f)/.343f);
    col*=1.f+crown*(.102f*edge-.125f*fold+.069f*noise(position*6.f));
    ao*=1.f-.053f*fold*crown;
    // Darker slivers sit at the tooth necks and behind the last blade.
    float shadow=smooth(3.9f,.11f,z)*(.72f+.28f*facingUp);
    col*=1.f-.1f*shadow+.052f*noise(position*11.f);
    ao*=1.f-.079f*shadow;
   }
   return Point(position,col,joint,Tongue,{},ao);
  },winding(),true);
 }
 void crown(Site t)const{
  if(mandible){
   // Preserve the sockets and tongue-side gum. Seat shorter crowns
   // inside them and incline the premolars towards the shearing blade.
   if(t.type==Incisor){
    constexpr float height[]={.341f,.371f,.445f};
    constexpr float width[]={.108f,.120f,.140f};
    t.h=height[t.rank-1];t.w=width[t.rank-1];
   }else if(t.type!=Canine){
    // Lower P1 through M3. Local centre in x, z and exposed height.
    constexpr float seat[][3]={{1.043f,5.218f,.407f},{1.034f,4.308f,.533f},
     {1.193f,3.503f,.599f},{1.261f,2.647f,.636f},{1.367f,1.472f,.697f},
     {1.508f,.213f,.572f},{1.582f,-.524f,.441f}};
    const float* dst=seat[(t.type==Molar?4:0)+t.rank-1];
    t.x=dst[0];t.z=dst[1];t.h=dst[2];
   }
  }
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
    if(mandible){
     // Lower canines emerge close to the incisors. The labial sweep
     // rounds forward before turning back and away from the tongue.
     r*=1.f+.063f*bell((f-.52f)/.23f);
     float lingual=0.255f,labial=0.862f;
     float flare=.5f*((labial+lingual)*across+labial-lingual);
     x=t.w*r*flare+0.411f*f+0.133f*sinf(PI*f)+0.073f*f*f*f;
     z=t.d*r*along+0.516f*f-0.571f*f*f;
     // The lingual face is flatter at the back of the neck.
     float heel=bell((f-.214f)/.182f)*smooth(-.088f,-.822f,along);
     x+=.052f*heel;
     z+=.043f*heel;
     // Seat the neck inside the socket, then swing out around
     // the tongue. Leave a channel behind the shaft for upper C1.
     float neck=smooth(0.f,.19f,v),exposed=neck*smooth(.718f,.238f,v);
     float seat=(.54f+.46f*neck)*smooth(.718f,.238f,v);
     float arc=neck*smooth(.93f,.29f,v);
     float blade=smooth(.142f,.481f,v)*smooth(.96f,.51f,v);
     x-=(.21f+.042f*s)*seat+.087f*max(-across,0.f)*exposed;
     x+=.044f*f*f*f-.047f*arc;
     z+=.015f*along*exposed-.129f*seat-.022f*f*f;
     z-=.075f*neck*smooth(.515f,.22f,v)+(.067f+.044f*along)*blade;
    }else{
     // The upper canine curves back behind the lower canine.
     // Its worn tip rounds over before the terminal point.
     float turn=smooth(.012f,.211f,v)*smooth(.966f,.425f,v);
     r*=1.f+.184f*smooth(.66f,.946f,v);
     x=t.w*r*across+.112f*f+.047f*sinf(PI*f)-.061f*turn-.051f*f*f;
     z=t.d*r*along+.041f*f-.608f*f*f-.033f*turn;
    }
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
    if(mandible&&t.rank>1){
     // Flatten the labial face, leaving a narrower scalloped edge.
     float lip=smooth(.24f,.784f,v);
     z+=lip*(.031f-.029f*b);
     rise+=lip*(-.015f*shoulder+.006f*lobe-.006f*b);
    }
    if(mandible){
     // Varied wear on the labial side, preserving the lingual margins.
     float rim=smooth(.171f,.404f,v)*smooth(.946f,.671f,v)*smooth(-.042f,.44f,b);
     float turn=t.rank==1?.041f:t.rank==2?-.038f:.098f;
     x-=rim*t.w*turn*a;
     z+=rim*t.d*.086f*b;
     rise+=rim*(.013f*lobe-.012f*shoulder);
     // Incisors have a flattened labial face and a short scalloped cutting edge.
     float cut=smooth(.45f,.864f,v);
     float crown=1.f-.067f*cut*(.64f+.36f*along);
     z*=crown;
     rise+=cut*(.013f*lobe-.011f*shoulder+.015f*s*across);
    }
    if(!mandible&&t.rank==3){
     // Widen the shoulder of I3 while preserving the biting edge.
     float flare=smooth(.104f,.558f,v)*smooth(.952f,.662f,v)*(.69f+.31f*a);
     x+=.091f*flare;
     z+=.008f*flare;
    }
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
    if(mandible){
     // The buccal wall climbs into an offset shearing edge. Keep its
     // narrower heel distinct from the mesial cusp of the next tooth.
     float flank=smooth(-.63f,.47f,n);
     float tip=peg?.079f:.107f+.013f*t.rank+.027f*s;
     float slant=tip-.185f*m-.157f*notch*n;
     if(!molar){
      float waist=.131f*heel+.067f*toe+.191f*max(0.f,-m);
      x+=t.w*(enamel*slant-waist*n*flank);
      z+=t.d*enamel*(.043f-.168f*n-.065f*heel);
      blade*=1.f-.237f*heel+.108f*toe;
      // Extend the shearing face into a small labial point and a lower heel.
      float spear=bell((m-.123f-.046f*s)/.332f);
      float wing=spear*smooth(.03f,.82f,n);
      x+=t.w*enamel*wing*0.250f;
      z+=t.d*enamel*(.056f*wing-.043f*heel);
      blade*=.866f+.233f*spear+.084f*toe;
      float joint=.86f+.14f*n;
      float press=peg?.137f:t.rank==2?.058f:t.rank==3?-.02f:.076f;
      x-=t.w*n*joint*press*enamel;
      z-=t.d*m*(.063f+.039f*toe)*enamel;
      blade*=(1.f+(.064f*peak-.088f*heel));
     }else{
      float relief=.193f*heel+.084f*toe+.129f*notch;
      x+=t.w*flank*(.035f*enamel-relief*n-.072f*m);
      z-=t.d*flank*enamel*(.084f*n+.038f*m);
      float width=cutter?.092f:t.rank==2?-.114f:-.044f;
      float lip=smooth(-.42f,.25f,n);
      x+=t.w*n*width*enamel*(cutter?lip:.88f);
      z+=t.d*m*(cutter?.023f:-.062f)*enamel;
     }
    }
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
   if(mandible&&front)join=canine?.122f:.178f;
   float collar=smooth(join-.052f,join+.113f,rise+.021f*noise(p*9.5f));
   float rear=smooth(2.24f,-.57f,t.z);
   float margin=smooth(join-.062f,join+.075f,rise);
   V cervical=mandible?V(183,137,118):V(157,111,88);
   if(mandible&&front)cervical=V(216,171,153);
   V ivory=V(245,238,224)+V(5,4,-5)*noise(p*4.3f);
   V col=mix(cervical,ivory,collar);
   col=mix(col,V(246,245,244),.64f*wash);
   col*=1.f-.13f*crease-.094f*rear+.031f*noise(p*10.8f);
   float ao=.827f+.173f*margin-.031f*crease+.015f*wash;
   if(mandible&&!incisor&&!canine){
    float valley=crease*smooth(.1f,.29f,rise);
    col*=1.f-.217f*valley-.12f*(1.f-wash);
    ao+=.035f*margin-.083f*valley;
    float riseLight=smooth(.19f,.41f,rise-.032f*along);
    float rootShade=(1.f-riseLight)*(.53f+.47f*max(across,0.f));
    col=mix(col,V(139,87,71),.354f*rootShade);
    col*=1.f-.096f*valley-.099f*rear;
    ao*=1.f-.122f*rootShade-.067f*rear;
   }
   if(mandible&&incisor){
    float seat=smooth(.342f,.172f,rise);
    float channel=bell((abs(across)-.94f)/.156f);
    float edge=clamp1(.72f*seat+.36f*channel);
    col=mix(col,V(194,143,122),.26f*edge);
    ao*=1.f-.055f*edge;
   }
   if(mandible&&canine){
    float dew=smooth(.11f,.237f,rise);
    col*=1.f-.091f*smooth(.653f,1.24f,rise);
    ao=mix(ao,.939f+.061f*dew,.73f);
    // Warmer dentin where the neck comes through the soft tissue.
    float neck=smooth(.543f,.126f,v);
    float flute=bell((along+.114f)/.43f)*sinf(PI*v);
    col*=1.f-.107f*neck-.072f*flute;
    ao*=1.f-.121f*neck-.051f*flute;
   }
   return Point(p,capped(col),joint,Teeth,{},ao);
  },winding(),true);
 }
};

// The gum was fitted before the crowns were inclined. Measure the small
// crevices on the assembled surfaces so the shadow follows each neck.
// These two materials move together on LowerArcade, including in glTF.
void enamelMargins(int vertex,int face){
 struct Facet{V p,n;float area;int material;};
 constexpr float reach=.405f;
 constexpr int nx=16,nz=28;
 array<vector<Facet>,nx*nz> cells;
 auto cell=[](V p){
  int i=clamp(int((p.x+2.74f)/reach),1,nx-2);
  int j=clamp(int((p.z+1.92f)/reach),1,nz-2);
  return i+nx*j;
 };
 for(int i=face;i<int(tris.size());i++){
  auto [a,b,c]=tris[i];
  V p=pts[a].p,q=pts[b].p,r=pts[c].p;
  V centre=(p+q+r)/3.f;
  V normal=norm(pts[a].n+pts[b].n+pts[c].n);
  cells[cell(centre)].push_back({centre,normal,.5f*len(cross(q-p,r-p)),pts[a].part});
 }
 for(int i=vertex;i<int(pts.size());i++){
  auto &p=pts[i];
  const int id=cell(p.p);
  float other=reach*reach,obstructed=0;
  for(int row:{-nx,0,nx})for(int col:{-1,0,1}){
   for(const auto& f:cells[id+row+col]){
    V d=f.p-p.p;
    float r=len2(d);
    if(r>=reach*reach)continue;
    if(f.material!=p.part)other=min(other,r);
    // Projected solid angle of a nearby facet. The area term keeps
    // the integral bounded as two adjoining surfaces touch.
    float a=dot(p.n,d),b=-dot(f.n,d);
    if(a<=0||b<=0)continue;
    float fall=sq(1.f-r/(reach*reach));
    obstructed+=a*b*fall*f.area/((r+f.area*.23f)*(PI*r+f.area));
   }
  }
  float cavity=obstructed/(.43f+obstructed);
  float contact=smooth(.123f,.012f,sqrtf(other));
  float rear=smooth(5.75f,5.46f,p.p.z);
  float incisor=smooth(6.72f,6.85f,p.p.z);
  if(p.part==Teeth){
   float neck=.56f*contact+.44f*cavity;
   float warm=neck*(.22f+.25f*rear+.083f*incisor);
   p.c=mix(p.c,V(216,137,122),warm);
   p.ao*=1.f-(.048f+.112f*rear+.029f*incisor)*cavity-(.047f-.031f*incisor)*contact;
   float facet=incisor*smooth(.33f,.84f,p.n.y)*smooth(-4.11f,-3.76f,p.p.y);
   p.c=mix(p.c,V(251,244,234),.49f*facet);
   // A shallower, worn labial facet and the more translucent
   // shoulders of the scalloped cutting edge.
   float polish=smooth(.38f,.93f,p.n.z)*smooth(-4.19f,-3.92f,p.p.y);
   float flute=smooth(.33f,.92f,fabsf(p.n.x))*smooth(.946f,.32f,p.n.y);
   float bevel=incisor*flute*(1.f-polish);
   p.c=mix(p.c,V(208,138,119),.28f*bevel);
   p.ao*=1.f-.078f*bevel;
  }else{
   float groove=.41f*contact+.59f*cavity;
   float hood=bell((fabsf(p.p.x)-.943f)/.213f)*bell((p.p.z-6.224f)/.289f);
   p.c=mix(p.c,V(113,40,39),.39f*groove+.32f*hood);
   p.ao*=1.f-.169f*groove-.1f*hood;
   // Daylight enters between the premolars and the forward blade.
   float open=smooth(2.16f,4.02f,p.p.z)*smooth(5.74f,4.88f,p.p.z);
   float edge=smooth(.33f,.97f,p.n.y)*open*(1.f-.62f*groove);
   p.c=mix(p.c,V(247,166,158),edge*(.48f+.14f*noise(p.p*7.f)));
  }
 }
}
}

void teeth(){
 label="Dentition";
 for(bool lower:{false,true}){
  int vertex=int(pts.size()),face=int(tris.size());
  for(int side:{-1,1})dental::Arch(lower,side).gums();
  for(int side:{-1,1}){
   dental::Arch arch(lower,side);
   for(int i=0;i<arch.count;i++)arch.crown(arch.row[i]);
  }
  if(lower)dental::enamelMargins(vertex,face);
 }
}
