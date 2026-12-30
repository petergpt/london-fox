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
 // Work on the smoothed skin after binding. The seam valleys follow the
 // pitch of the four rays. Keep the lower hem and every pad in place.
 V profile(V q) const {
  float x=q.x,y=q.y,z=q.z,ax=fabsf(x);
  float outside=smooth(.72f,1.36f,ax),skirt=smooth(.22f,.83f,y);
  float dorsal=smooth(.78f,1.86f,y),reach=smooth(1.49f,4.f,z);
  float offset=z-2.59f+.265f*outside;
  float arch=bell(offset/(offset<0?1.58f:1.10f));
  float ridge=-cosf(tau*x/.892f)*smooth(1.72f,1.36f,ax);
  float crown=(.27f-.082f*outside+.077f*ridge*smooth(1.7f,2.68f,z))*arch;
  q.y+=dorsal*(crown+.043f*bell((x+.45f)/.45f)*arch);
  q.y+=skirt*(.131f*bell((z-.63f)/1.f)*smooth(1.6f,.72f,y)-.048f*reach);
  q.z+=skirt*(.176f*smooth(.28f,-1.19f,z)*bell((y-1.31f)/1.04f)
              -(.078f+.157f*outside+.022f*x)*reach);
  // Allow room between the proximal knuckle and the toe hinge when
  // the toes roll forward during a stride.
  q.z+=.20f*dorsal*(bell((z-2.49f)/.76f)-.64f*bell((z-1.38f)/.86f));
  q.x*=1-skirt*(.046f*reach+.048f*bell((z-.43f)/1.16f));
  return q;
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
  Point v(world(profile(p)),{},skin);
  pelage::Tile g(v);
  float dust=clamp1(.27f+.26f*g.grain+.21f*g.wisp+.24f*sides+.11f*crest);
  V boot=hind?V(35,32,32):V(32,31,32);
  float band=bell((y-1.87f+.19f*z)/.80f);
  V tint=mix(boot,mix(V(29,28,29),V(52,44,39),dust),smooth(-.72f,2.70f,z+.29f*g.jitter()));
  tint+=V(6,6,7)*band*(.42f+g.wisp+.45f*g.broad);
  tint=mix(tint,V(55,46,40),sole*(.54f+.21f*g.wisp));
  tint*=1+.19f*crest-.33f*seam-.30f*nail;
  // Fan the long cuff over the knuckles. The shorter tip fur parts around
  // the claws, turns under the foot and is sparse near the contact patch.
  float comb=smooth(-.92f,1.3f,z)*smooth(3.7f,2.18f,y);
  float split=mix(.19f*x,.073f*o+(.97f+1.63f*nail)*offset,fork);
  V flow(side*(split+.11f*g.grain),-.92f+.55f*comb-.47f*sides-.39f*fork,
         -.11f+1.16f*comb+.09f*g.broad);
  flow=mix(flow,V(side*.33f*x,-.19f,.85f),sole);
  float L=.306f+.103f*comb+.082f*sides-.198f*smooth(.03f,1.f,dz)-.101f*seam-.083f*nail;
  L+=.075f*bell((z-.44f)/1.33f)*smooth(.84f,2.34f,y);
  L=min(.46f*y,max(.062f,L));
  pelage::finish(v,g,tint,flow,L,.18f+.037f*sole,1.015f+.124f*fork,.214f,0,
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
   float stain=.49f*bell((x+.28f*z)/.23f)*smooth(.3f,.95f,down);
   // Compacted earth on the high spots and darker creases at the
   // lateral heel lobes. Keep the pressure surface exactly as bound.
   float fold=toe?bell((z+.58f+.14f*x)/.11f)*.12f:
    bell((fabsf(x)-.44f-.12f*z)/.074f)*smooth(.39f,-.53f,z)*.32f;
   float rim=bell((down-.78f+.11f*grain)/.16f)*(.086f+.13f*grain);
   V c=mix(V(35,31,30),V(96,90,85),clamp1(weather+rim-fold));
   c+=V(8,7,5)*stain+V(8,8,9)*noise(p*11.6f);
   c*=1-.21f*bell((down-.44f)/.11f);
   // A dry pad uses the diffuse response. The renderer reserves lower
   // leather AO values for the moist nose reflection.
   return Point(p,c,joint+(toe?1:0),Leather,{},1.f);
  },1,true);
 }

 // A curved keratin sheath with a broad dorsal crown, a tucked underside
 // and a fine worn point. The dewclaw uses the same section on the wrist.
 void claw(const Digit* toe) const {
  auto path=[&](float t){
   if(!toe)return V(-1.35f-.49f*t+.34f*t*t,4.45f-1.21f*t+.36f*t*t,-1.245f+.17f*t+.515f*t*t);
   float o=toe->order;
   float outer=fabsf(o)-.5f;
   float wear=.032f*sinf(4.23f*o+1.47f*side+(hind?1.52f:0));
   float reach=.868f-.199f*outer-.022f*o+wear;
   float dx=.946f*toe->axis(toe->z+1.1f)-(.038f+.023f*outer)*o*t;
   float y=1.035f-.056f*outer-(.107f-.041f*o)*t-(.558f-.077f*outer+wear)*t*t;
   return V(dx,y,toe->z+.626f+reach*(1.43f*t-.43f*t*t));
  };
  Skin skin=toe?Skin(joint+1):Skin(joint-1,joint-2,.335f);
  patch(14,13,[&](float u,float t){
   float a=tau*u,c=cosf(a),s=sinf(a);
   V p=path(t),axis=norm(path(t+.002f)-path(t-.002f));
   V up=norm(cross(axis,V(1,0,0))),across=cross(up,axis);
   float r=(toe?.164f-.012f*fabsf(toe->order):.119f)*powf(1.001f-t,.66f)*(1+.093f*bell((t-.27f)/.13f));
   V q=p+r*(across*(c*(.81f+.16f*s))+up*(1.23f*s+.213f*bell(c/.39f)*max(0.f,-s)));
   float vein=.14f*noise(V(c*8,t*1.67f,s*4))+.071f*cosf(5*a-.4f*t);
   float worn=smooth(.78f+.036f*s,.98f,t);
   float ridge=.16f*bell((s-.29f-.18f*t)/.24f);
   V colour=mix(V(28,24,23),V(108,96,82),.09f+.27f*s+.41f*t+.18f*worn+vein+ridge);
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
   float fold=bell((x-.17f*q.y)/.12f)*smooth(.12f,-.7f,q.y);
   float tone=.42f+.27f*noise(p*6.4f)+.24f*noise(p*14.f)-.14f*q.z-.23f*fold;
   Point a(p,mix(V(30,26,26),V(78,66,59),tone),skin,Leather,{},1.f);
   return a;
  });
  sphere(18,14,[&](V q){
   float y=4.68f+.764f*q.y;
   V p=world({-1.145f+.423f*q.x*side+.145f*q.y,y,-1.23f+.498f*q.z-.268f*q.y});
   Skin skin(joint-1,joint-2,.48f+.224f*q.y);
   Point v(p,V(33,31,30),skin,Coat,Fur{{-.21f*side,-1,.48f},.254f,.18f,1,.21f});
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
