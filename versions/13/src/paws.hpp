#pragma once
// Included in body.hpp after the limb controls. Foot-local x points laterally,
// y is above the support plane and z starts at the Foot joint. The planted
// pad centres and the lower support arcs are shared with poseaudit.py.
namespace paws {
struct Digit {
 float order,x,z;
 float axis(float depth) const {
  float t=sat(1.15f,z+1.14f,depth);
  return x*(.79f+.24f*smooth(0,.82f,t))-.052f*order*sq(t);
 }
};

struct Foot {
 float side,width;
 bool hind;
 int joint;
 V origin;
 array<Digit,4> digits;
 Foot(float s,bool h):side(s),width(h?.91f:1),hind(h),
  joint(h?(s>0?HLFoot:HRFoot):(s>0?FLFoot:FRFoot)),
  origin(flipSide(h?rearBind[3]:foreBind[4],s)){
  origin.y=0;
  for(int i=0;i<4;i++){
   float o=i-1.5f;
   digits[i]={o,.91f*o,3.56f-.61f*(fabsf(o)/1.5f)-.075f*o};
  }
 }
 V world(V v) const {return origin+V(v.x*side*width,v.y,v.z);}
 static float join(float a,float b,float w){
  return min(a,b)-.25f*w*sq(max(0.f,1-fabsf(a-b)/w));
 }
 // The metapodium narrows at the pastern. Long, pitched digit envelopes
 // rise into one dorsal arch proximally, separating towards the cuticles.
 float field(V v) const {
  float x=v.x,y=v.y,z=v.z;
  float body=len(V(x/(1.56f+.11f*clamp(z,-1.f,2.f)),(y-1.44f+.038f*z)/1.205f,
                (z-.88f+.26f*(y-1.5f))/2.27f))-1;
  float rise=len(V(x/1.318f,(y-2.14f)/1.72f,(z-.60f+.49f*(y-2.14f))/1.73f))-1;
  float d=join(body,rise,.32f);
  float toes=10;
  for(auto &a:digits){
   float t=z-a.z,outer=fabsf(a.order)-.5f;
   float q=t+.485f;
   float jointRise=.108f*bell((t+.53f-.054f*a.order)/.38f)-.049f*bell((t-.094f)/.22f);
   float h=.995f-.125f*outer-.104f*q+.43f*jointRise;
   float centre=1.29f-.133f*outer-.207f*q+.57f*jointRise;
   float low=smooth(1.06f,.31f,y),dx=x-a.axis(z);
   float r=.594f+.028f*outer-.047f*q+.043f*bell((t-.46f)/.4f)+.058f*low;
   float e=.75f*(len(V(dx/r,(y-centre)/max(.52f,h),q/(1.68f+.062f*low)))-1);
   // An inset and a shallow rolled lip at the nail bed.
   float cuticle=sq(dx/.244f)+sq((y-.897f)/.279f);
   e+=smooth(.79f,1.14f,t)*(.055f*expf(-cuticle)-.014f*bell((cuticle-1)/.52f));
   toes=join(toes,e,mix(.35f,.064f,smooth(1.75f,3.46f,z)));
  }
  return join(d,toes,.31f);
 }
 Point hair(V p) const {
  float x=p.x,y=p.y,z=p.z;
  float a=9,b=9,offset=0,dz=0,o=0;
  for(auto &toe:digits){
   float dx=x-toe.axis(z),t=z-toe.z;
   float distance=sq(dx)+.37f*sq(max(0.f,t));
   if(distance<a){b=a;a=distance;offset=dx;dz=t;o=toe.order;}
   else b=min(b,distance);
  }
  float fork=smooth(1.20f,3.31f,z);
  float seam=fork*bell((b-a)/.236f);
  float nail=smooth(.53f,1.1f,dz)*bell(offset/.255f)*bell((y-.89f)/.307f);
  float crest=bell(offset/.39f)*fork*bell((dz+.34f)/.83f);
  float sole=smooth(.82f,.27f,y);
  float sides=smooth(.92f,1.65f,fabsf(x));
  // The folded hock sweeps through over 80 degrees. A broad linear ramp
  // keeps its heel from turning inside out and the toe flex independent.
  float wrist=clamp1((y-.58f-.24f*z)*(hind?.23f:.27f))*smooth(3.47f,1.59f,z);
  float toe=(1-wrist)*smooth(1.68f,3.07f,z);
  Skin skin(joint,joint-1,joint+1,wrist,toe);
  Point v(world(p),{},skin);
  pelage::Tile g(v);
  float dust=clamp1(.27f+.26f*g.grain+.21f*g.wisp+.24f*sides+.11f*crest);
  V boot=hind?V(30,28,29):V(25,24,24);
  V tint=mix(boot,mix(V(30,27,27),V(49,40,34),dust),smooth(-.72f,2.97f,z+.19f*g.jitter()));
  tint=mix(tint,V(55,46,40),sole*(.54f+.21f*g.wisp));
  tint*=1+.11f*crest-.29f*seam-.33f*nail;
  // Fan the long cuff over the knuckles. The shorter tip fur parts around
  // the claws, turns under the foot and is sparse near the contact patch.
  float comb=smooth(-.92f,1.3f,z)*smooth(3.7f,2.18f,y);
  float split=mix(.14f*x,.10f*o+(.73f+1.43f*nail)*offset,fork);
  V flow(side*(split+.11f*g.grain),-.92f+.55f*comb-.47f*sides-.39f*fork,
         -.11f+1.16f*comb+.09f*g.broad);
  flow=mix(flow,V(side*.33f*x,-.19f,.85f),sole);
  float L=.255f+.117f*comb+.058f*sides-.152f*smooth(.03f,1.18f,dz)-.095f*seam-.068f*nail;
  L=min(.46f*y,max(.062f,L));
  pelage::finish(v,g,tint,flow,L,.192f+.058f*sole,.96f+.17f*fork,.188f,0,
                 1-.21f*seam-.174f*nail-.15f*sole);
  return v;
 }

 // A small surface net keeps the three interdigital clefts in the same
 // closed skin as the heel. Its chart records one unstructured vertex run.
 void envelope() const {
  constexpr float h=.119f;
  constexpr int nx=41,ny=37,nz=65,nxy=nx*ny,n=nxy*nz;
  auto at=[](int x,int y,int z){return V(x-20.f,y-.7f,z-20.35f)*h;};
  vector<float> d(n);
  vector<int> net(n,-1);
  for(int z=0,i=0;z<nz;z++)for(int y=0;y<ny;y++)for(int x=0;x<nx;x++)d[i++]=field(at(x,y,z));
  int start=pts.size(),first=tris.size();
  const int step[]={1,nx,nxy};
  const int delta[]={0,1,nx,nx+1,nxy,nxy+1,nxy+nx,nxy+nx+1};
  for(int z=0;z<nz-1;z++)for(int y=0;y<ny-1;y++)for(int x=0;x<nx-1;x++){
   int i=x+y*nx+z*nxy,mask=0;
   for(int j=0;j<8;j++)if(d[i+delta[j]]<0)mask|=1<<j;
   if(mask==0||mask==255)continue;
   if(!x||!y||!z||x==nx-2||y==ny-2||z==nz-2)throw runtime_error("Paw reaches grid boundary");
   V centre;
   int count=0;
   for(int j=0;j<8;j++)for(int k=0;k<3;k++){
    int next=j|(1<<k);
    if(((mask>>j)^(mask>>next))&1){
     float a=d[i+delta[j]],b=d[i+delta[next]];
     centre+=V(j&1,(j>>1)&1,j>>2);centre[k]+=a/(a-b);count++;
    }
   }
   V q=at(x,y,z)+centre*(h/count);
   q.y*=.46f+.54f*smooth(.21f,.83f,q.y);
   net[i]=pts.size();pts.emplace_back(world(q),V{});
   for(int k=0;k<3;k++)if((mask^(mask>>(1<<k)))&1){
    int u=step[(k+1)%3],v=step[(k+2)%3];
    int a=net[i],b=net[i-u],c=net[i-u-v],e=net[i-v];
    if(min({b,c,e})<0)throw runtime_error("Open paw surface");
    if(bool(mask&1)!=(side>0))swap(b,e);
    if(len2(pts[a].p-pts[c].p)<len2(pts[b].p-pts[e].p)){
     tris.push_back({a,b,c});tris.push_back({a,c,e});
    }else{
     tris.push_back({a,b,e});tris.push_back({e,b,c});
    }
   }
  }
  int count=int(pts.size())-start;
  charts.push_back({start,count-1,0,label});
  vector<V> sum(count);
  vector<int> degree(count);
  for(int pass=0;pass<2;pass++){
   fill(sum.begin(),sum.end(),V{});fill(degree.begin(),degree.end(),0);
   for(int i=first;i<int(tris.size());i++){
    auto [a,b,c]=tris[i];
    auto add=[&](int a,int b){sum[a-start]+=pts[b].p;degree[a-start]++;};
    add(a,b);add(b,c);add(c,a);
   }
   for(int i=0;i<count;i++)pts[start+i].p=mix(pts[start+i].p,sum[i]/degree[i],.33f);
  }
  for(int i=start;i<int(pts.size());i++){
   V p=pts[i].p-origin;
   p.x*=side/width;
   // In the long, close stance the two medial flanks meet. Tuck the
   // soft shoulder of each forepaw in, leaving all contact pads alone.
   if(!hind){
    float flank=smooth(-1.03f,-1.68f,p.x)*smooth(.14f,.62f,p.y)*smooth(2.61f,1.76f,p.y);
    p.x+=.18f*flank*smooth(-.56f,.82f,p.z)*smooth(4.4f,3.35f,p.z);
   }
   pts[i]=hair(p);
  }
  for(int i=first;i<int(tris.size());i++){
   auto [a,b,c]=tris[i];
   V n=cross(pts[b].p-pts[a].p,pts[c].p-pts[a].p);
   pts[a].n+=n;pts[b].n+=n;pts[c].n+=n;
  }
  for(int i=start;i<int(pts.size());i++)pts[i].n=norm(pts[i].n);
 }

 // A sagittal ring through each contact centre retains the earlier sampled
 // lower arc. Change the outline away from this meridian without lowering it.
 void cushion(const Digit* toe) const {
  V base=world(toe?V(toe->x,.331f,0):V(0,.39f,.99f));
  if(toe)base.z=origin.z+3.56f-.61f*(fabsf(toe->order)/1.5f)-.075f*toe->order+.11f;
  V radius=toe?V(.487f,.33f,.84f):V(1.36f,.38f,1.46f);
  int rows=toe?8:12;
  patch(toe?32:56,2*rows,[&](float u,float v){
   float a=tau*u,b=(v-.5f)*(PI-.0001f);
   float x=side*sinf(a)*cosf(b),down=-sinf(b),z=cosf(a)*cosf(b);
   // Recess the extra rows a little inside each old support chord so
   // 1/256 cm studio quantization cannot turn one into a new low point.
   if(int(roundf(v*2*rows))&1){
    float chord=cosf(.5f*(PI-.0001f)/rows);
    down*=chord;z*=chord;
    down-=.015f*smooth(.24f,.57f,down);
   }
   float grain=noise((base+radius*V(x,-down,z))*13.6f);
   float back=smooth(-.31f,-.94f,z);
   float X,Y=.021f*sq(x)*(1+grain),Z=0;
   if(toe){
    X=x*(.93f+.057f*z-.073f*back-.089f*smooth(.45f,-.17f,down))-.059f*z*toe->order*sq(x);
    Y+=.046f*sq(x)*smooth(.08f,.87f,z);
   }else{
    X=x*(1-.48f*smooth(-.44f,.97f,z)+.092f*back);
    Z=back*(.265f*bell((x+.015f)/.305f)-.074f*bell((fabsf(x)-.49f)/.23f));
    float groove=bell((fabsf(x)-.44f-.12f*z)/.071f)*smooth(.05f,-.66f,z);
    Y+=.15f*groove+.056f*sq(x);
   }
   V p=base+radius*V(X*side*width,-down+Y,z+Z);
   float pores=.13f*noise(p*4.9f)+.24f*grain+.085f*noise(23.f*p);
   float weather=clamp1(.26f+.43f*down+pores*(.42f+.58f*smooth(.98f,.77f,down)));
   V c=mix(V(34,29,28),V(86,73,65),weather);
   c*=1-.21f*bell((down-.44f)/.11f);
   return Point(p,c,joint+(toe?1:0),Leather,{},.729f+.05f*grain);
  },1,true);
 }

 // A curved keratin sheath with a broad dorsal crown, a tucked underside
 // and a fine worn point. The dewclaw uses the same section on the wrist.
 void claw(const Digit* toe) const {
  auto path=[&](float t){
   if(!toe)return V(-1.405f-.336f*t+.22f*t*t,4.33f-1.02f*t+.24f*t*t,-1.18f+.21f*t+.55f*t*t);
   float o=toe->order;
   float outer=fabsf(o)-.5f;
   float reach=1.01f-.064f*outer+.017f*o;
   return V(toe->axis(toe->z+1.1f)-(.044f+.014f*outer)*o*t,1.063f-.207f*t-(.514f-.062f*outer+.013f*o)*t*t,
            toe->z+.68f+reach*(1.26f*t-.26f*t*t));
  };
  Skin skin=toe?Skin(joint+1):Skin(joint-1,joint-2,.335f);
  patch(14,13,[&](float u,float t){
   float a=tau*u,c=cosf(a),s=sinf(a);
   V p=path(t),axis=norm(path(t+.002f)-path(t-.002f));
   V up=norm(cross(axis,V(1,0,0))),across=cross(up,axis);
   float r=(toe?.175f-.012f*fabsf(toe->order):.126f)*powf(1.001f-t,.61f)*(1+.093f*bell((t-.27f)/.13f));
   V q=p+r*(across*(c*(.81f+.16f*s))+up*(1.23f*s+.213f*bell(c/.39f)*max(0.f,-s)));
   float vein=.14f*noise(V(c*8,t*1.67f,s*4))+.071f*cosf(5*a-.4f*t);
   V colour=mix(V(30,24,21),V(102,88,71),.09f+.32f*s+.43f*t+.17f*sq(t)+vein);
   return Point(world(q),colour,skin,Claw,{},.76f+.24f*smooth(.19f,.6f,t));
  },int(side),true);
 }
 void carpus() const {
  // Match the caudal and medial faces of the existing foreleg near the
  // wrist. Both tracks bend over the elbow-to-wrist skin transition.
  sphere(24,14,[&](V q){
   float y=5.42f+.766f*q.y;
   float x=.072f+.655f*q.x*side*(1-.29f*q.y);
   V p=world({x,y,-2.735f-.183f*q.y+.406f*spow(q.z,.84f)+.063f*bell(x/.175f)*smooth(0,-.79f,q.y)});
   Skin skin(joint-1,joint-2,.724f+.136f*q.y);
   float tone=.4f+.24f*noise(p*6.4f)+.21f*noise(p*14.f)-.14f*q.z;
   Point a(p,mix(V(30,26,26),V(78,66,59),tone),skin,Leather,{},.70f+.078f*tone);
   return a;
  });
  sphere(18,14,[&](V q){
   float y=4.68f+.764f*q.y;
   V p=world({-1.173f+.394f*q.x*side+.128f*q.y,y,-1.23f+.483f*q.z-.268f*q.y});
   Skin skin(joint-1,joint-2,.48f+.224f*q.y);
   Point v(p,V(28,26,25),skin,Coat,Fur{{-.19f*side,-1,.31f},.209f,.19f,1,.18f});
   coatTone(v);return v;
  });
  claw(nullptr);
 }
 void build() const{
  label=string(hind?"Hind paw ":"Forepaw ")+(side>0?"L":"R");
  envelope();
  cushion(nullptr);
  for(auto& toe:digits){cushion(&toe);claw(&toe);}
  if(!hind)carpus();
 }
};
}
void paw(float s,bool hind){paws::Foot(s,hind).build();}
