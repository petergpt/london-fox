#pragma once
#include "geometry.hpp"

// The ears share the measured long axis used by ears_fit. Positions are in
// centimetres relative to the pupil midpoint. Station is distance up the ear.
// The section runs from the inner lip across the concha to the outer fold,
// then returns over the black velvet back. The section closes periodically.
namespace auricle {
// A lowered ear receives warm reflected light from the coat and ground.
// Facing the sky, the pale inside receives more diffuse daylight.
inline V skylight(V c,int joint,const Xf& m,const Pose& pose){
 if(joint<EarL||joint>EarTipR)return c;
 float pale=smooth(38.f,96.f,c.z);
 float down=max(smooth(.61f,.891f,-m.r.z.y),.52f*smooth(.69f,.914f,-pose[Skull].r.z.y))*pale;
 // Broad skylight reaches the pale lining as the head lifts. The
 // dark backing and the saturated ginger socket absorb most of it.
 V brow=pose[Skull].r.z;
 float lining=smooth(46.f,82.f,c.x)*smooth(.25f,.45f,c.z/max(1.f,c.x));
 float up=smooth(-.22f,.105f,brow.y)*smooth(25.f,59.f,c.z)*lining;
 float sky=smooth(-.26f,.33f,dot(brow,V(-.81f,.74f,.16f)));
 float guard=smooth(34.f,76.f,c.z)*smooth(233.f,130.f,c.z)*lining;
 float turn=smooth(.33f,.83f,dot(pose[Skull].r.x,m.r.z));
 float sideLight=smooth(.23f,.69f,dot(m.r.z,V(-.93f,.37f,0)));
 V scatter=(V(39,50,56)*sky+V(34,31,28)*(sideLight*(1.f-up)))*guard;
 V lit=c*(V(1.f)-V(.41f,.52f,.60f)*down)+scatter;
 up*=1.f-.25f*(1.f-turn)*smooth(109.f,57.f,c.z);
 return mix(lit,V(193,199,189)+V(58,60,64)*turn,(.56f+.37f*turn)*up);
}

V section(float a,float amount){
 static const array<V,22> profile={
  V(-1.000f,.296f,0), V(-.972f,.385f,0), V(-.845f,.423f,0),
  V(-.668f,.441f,0), V(-.481f,.332f,0), V(-.355f,.108f,0),
  V(-.271f,-.139f,0), V(-.103f,-.31f,0), V(.205f,-.389f,0),
  V(.471f,-.367f,0), V(.68f,-.266f,0), V(.813f,-.158f,0),
  V(.918f,-.136f,0), V(.999f,-.222f,0), V(.954f,-.349f,0),
  V(.801f,-.539f,0), V(.531f,-.653f,0), V(.195f,-.693f,0),
  V(-.154f,-.648f,0),V(-.485f,-.481f,0),V(-.793f,-.240f,0),
  V(-.961f,.093f,0)};
 static const array<V,22> narrow={
  V(-1.000f,.296f,0), V(-.972f,.385f,0), V(-.845f,.423f,0),
  V(-.647f,.421f,0), V(-.439f,.338f,0), V(-.279f,.127f,0),
  V(-.195f,-.127f,0), V(-.031f,-.293f,0), V(.222f,-.365f,0),
  V(.471f,-.344f,0), V(.675f,-.264f,0), V(.795f,-.176f,0),
  V(.931f,-.182f,0), V(.999f,-.242f,0), V(.951f,-.357f,0),
  V(.788f,-.524f,0), V(.513f,-.642f,0), V(.195f,-.693f,0),
  V(-.154f,-.648f,0),V(-.485f,-.481f,0),V(-.793f,-.240f,0),
  V(-.961f,.093f,0)};
 int j=int(a);
 auto curve=[&](const array<V,22>& shape){
  return cubic(shape[(j+21)%22],shape[j%22],shape[(j+1)%22],
               shape[(j+2)%22],a-j);
 };
 return mix(curve(narrow),curve(profile),amount);
}
Point point(int side,float a,float b){
 const float s=float(side);
 const V axis=norm(V(s*4.12f,8.09f,-.30f));
 const V forward=norm(cross(V(1,0,0),axis));
 const V lateral=cross(axis,forward)*s;
 const float t=9.17f-11.96f*powf(1.f-b,1.17f);
 const float i=a==1.f?0.f:a*22.f;
 V sec=section(i,smooth(.16f,1.84f,t)*smooth(8.91f,7.f,t));
 // Preserve the socket and the last tapered stations. In the open cup
 // a deeper floor separates the intertragic fold from the inner roll.
 float u=sec.x;
 // Distinct medial and lateral tangencies. The outer shoulder is widest
 // beside the marginal pouch, well below the broadest part of the bell.
 float medial=k(t,{{-1.45f,.22f},{-.25f,1.59f},{1.38f,2.21f},
  {2.8f,2.61f},{4.25f,2.57f},{6.f,1.94f},{7.55f,1.37f},
  {8.42f,.92f},{8.95f,.551f},{9.17f,.012f}});
 float outer=k(t,{{-1.45f,.24f},{-.25f,1.45f},{.72f,2.43f},
  {1.72f,3.36f},{2.38f,3.26f},{4.15f,2.77f},{6.03f,2.22f},
  {7.64f,1.58f},{8.57f,1.07f},{9.01f,.59f},{9.17f,.014f}});
 float depth=k(t,{{-1.45f,.32f},{.23f,2.21f},{2.4f,2.91f},
   {4.27f,2.36f},{6.42f,1.48f},{8.1f,.82f},{8.73f,.71f},{9.06f,.53f},{9.17f,.023f}});
 // The outer margin is slightly narrower on the animal's right.
 float asym=smooth(1.3f,3.7f,t)*smooth(8.99f,7.6f,t);
 outer+=asym*(side>0?.09f:-.13f);
 float dx=u*mix(medial,outer,smooth(-.97f,.92f,u));
 float dz=depth*sec.y-.391f*smooth(-.8f,2.f,t)*smooth(9.17f,5.f,t);
 // The pointed helix folds toward the front. In profile the narrow
 // pale rim obscures the hollow while the dark convex back stays visible.
 float helix=bell((i-12.23f)/2.09f)*smooth(.29f,3.82f,t)*smooth(9.15f,7.8f,t);
 dz+=helix*(.378f*depth+.12f*asym);
 float roll=bell((i-13.34f+.109f*(t-4.98f))/.39f)*bell((t-5.25f)/2.31f)*smooth(8.94f,7.54f,t);
 dx-=.075f*roll;
 float neck=smooth(.2f,-1.45f,t);
 float root=smooth(.48f,2.64f,t+.11f*noise(V(dx,2*t,dz)*2.85f));
 float collar=bell((i-15.87f)/1.92f)*smooth(3.21f,1.47f,t);
 float lip=smooth(8.54f,10.82f,i)*smooth(15.4f,13.f,i);
 float pocket=smooth(4.31f,2.64f,t)*smooth(.09f,1.24f,t);
 float split=bell((t-(3.85f-.61f*u))/.17f)*lip;
 float seam=bell((i-12.51f+.31f*(t-2.8f))/.57f)*pocket;
 dx+=.091f*lip*pocket-.061f*split-.083f*seam;
 dz+=.19f*pocket*lip-.21f*split-.145f*seam;
 // Roll the medial edge into the cup. With the ears turned outward this
 // crest and its pale, side-combed hairs conceal part of the dark interior.
 float crest=bell((i-2.72f)/2.31f)*smooth(0.f,1.20f,i);
 dz+=depth*.066f*crest;
 float innerBase=bell((i-7.35f)/3.53f)*smooth(0.f,1.2f,i);
 dz+=.71f*innerBase*bell((t-1.54f)/1.35f);
 // The dark back falls away behind the white edge in the profile at 750.
 dz-=.48f*bell((i-16.37f)/1.74f)*bell((t-4.46f)/1.72f);
 dz-=.19f*bell((i-18.2f)/1.96f)*bell((t-6.1f)/1.6f);
 // A shallow ridge crossing the back gives the short guard hairs a subtle parting.
 float ridge=bell((i-17.12f+.22f*(t-4.6f))/.67f)*bell((t-4.65f)/2.46f);
 dz+=.135f*ridge;
 // Below the visible lip the tube opens into a broad, ginger socket.
 // Carry the lower surface under the temporal fur, even in an outward turn.
 float socket=smooth(2.09f,-.44f,t);
 float sockRad=k(t,{{-2.79f,.15f},{-2.23f,1.20f},{-1.f,1.92f},
                    {.18f,2.25f},{1.06f,2.51f},{2.38f,2.74f}});
 float zRad=k(t,{{-2.79f,.14f},{-1.91f,1.37f},{-.21f,1.62f},
                 {.73f,1.39f},{2.38f,1.01f}});
 float phase=PI*(i<13.f ? i/13.f : 1.f+(i-13.f)/9.f);
 dx=mix(dx,.33f-sockRad*cosf(phase),socket);
 dz=mix(dz,zRad*sinf(phase)-.02f,socket);
 // The marginal pouch cups forward before merging with the lateral
 // skull. Its broad lower leaf has a shorter, recessed return. This
 // carries the break between the pale rim and the black back in relief.
 float heel=smooth(.07f,1.54f,t)*smooth(6.43f,3.37f,t)*
   smooth(6.25f,10.57f,i)*smooth(18.88f,15.21f,i);
 float hem=smooth(.838f,1.416f,t)*smooth(5.81f,4.05f,t)*
   smooth(9.43f,10.83f,i+.53f*smooth(2.32f,1.42f,t)-.13f*smooth(2.41f,3.83f,t))*
   smooth(14.87f,13.49f,i);
 float crease=hem*bell((t-2.891f-.303f*(i-10.62f))/.176f)*smooth(13.65f,12.12f,i);
 float hollowFold=hem*bell((i-11.91f-.36f*(t-2.78f))/.31f)*bell((t-2.78f)/.39f);
 float tab=smooth(.36f,1.17f,t)*smooth(2.92f,1.43f,t)*
   smooth(9.46f,12.42f,i)*smooth(15.77f,13.62f,i);
 float auricular=bell((i-13.79f)/1.95f)*bell((t-2.33f)/1.64f)*smooth(.07f,1.12f,t);
 float trough=bell((i-14.57f+.17f*(t-3.35f))/.356f)*bell((t-3.41f)/1.18f)*smooth(.06f,.91f,t);
 float under=bell((i-12.18f+.22f*(t-2.81f))/.33f)*bell((t-2.64f)/.89f)*smooth(.07f,1.12f,t);
 dx-=heel*((side<0?.26f:.12f)+.168f*smooth(1.32f,2.56f,t));
 dx+=.045f*tab-.113f*trough-.043f*under;
 dz+=.23f*heel+.147f*hem+.29f*tab+.24f*auricular-.091f*crease-.10f*under;
 // Lift the shoulder out of the thickest part of the neck. Carry
 // the underside of the fold up with it to avoid a dangling point.
 float height=t+.24f*heel+.16f*tab-.06f*under;
 if(side<0){dx-=.124f*tab;height-=.138f*tab;}
 // The tight outer fold is eased at the midpoint. A pointed horn here
 // would face the viewer as soon as the animal lowered its ears.
 float returnFold=bell((i-12.53f)/1.88f)*bell((t-3.56f)/1.16f)*smooth(.13f,1.46f,t);
 dz-=.453f*returnFold;
 dx+=.063f*returnFold;
 // Keep the outer wall continuous across the two leaves of the pouch.
 float wall=smooth(9.1f,12.1f,i)*smooth(16.44f,13.56f,i)*
   bell((t-3.28f)/1.09f)*smooth(.12f,1.73f,t);
 dx+=(side<0?.174f:.085f)*wall;
 // Cross-sectional fit to the ear boundaries as the head passes
 // through the front, foreshortened and side views. The three basis
 // functions move the centreline and adjust width and depth in local
 // space. Neither the insertion nor the tracked apex is displaced.
 float span=smooth(.19f,2.07f,t)*smooth(9.06f,7.61f,t);
 float lo=span*bell((t-2.13f)/1.55f);
 float mid=span*bell((t-4.52f)/2.01f);
 float hi=span*bell((t-6.96f)/1.74f);
 if(side>0){
  dx+=lo*(.12f-.062f*dx)+mid*(.15f-.066f*dx)+hi*.12f;
  dz+=lo*(.03f-.067f*dz)+mid*(-.06f-.128f*dz)+hi*(.092f-.251f*dz);
  height+=.155f*lo+.17f*mid-.022f*hi;
 }else{
  dx+=lo*(.045f-.014f*dx)+mid*(.181f-.008f*dx)+hi*(.095f+.049f*dx);
  dz+=lo*(-.522f+.016f*dz)+mid*(-.118f-.233f*dz)+hi*(-.1f-.142f*dz);
  height-=.19f*lo+.026f*mid+.037f*hi;
 }
 // The two rolled edges meet around a shallow furrow. Fit their
 // transverse widths with an oval that closes at the tracked apex.
 V terminalNormal;
 float crown=smooth(5.72f,8.87f,t);
 if(crown>0.f&&t<9.17f){
  // Concentrate the last few rings on the steeper part of the curve.
  float r=9.17f-t;
  float offset=.57f*r*bell(r/.36f);
  height+=offset;
  r-=offset;
  float path=r/sqrtf(r+.25f);
  float radius=sqrtf(r)*(1.f+.23f*expf(-4.3f*r));
  float x0=.05f*r+(side>0?.236f:.136f)*path;
  float z0=side>0?-.204f*r+.248f*path:-.158f*r-.091f*path;
  float xr=side>0?1.24f-.015f*r:1.107f-.031f*r;
  float zr=side>0?.51f+.04f*r:.50f+.075f*r;
  // The last complete ring straddles each end of the ridge by half
  // a step. Each face then retains a finite area across the join.
  float close=smooth(.65f,.055f,r);
  float angle=tau*(i/22.f+.5f/88.f);
  float arc=mix(phase+.31f*cosf(phase),angle+.10f*sinf(2*angle),close);
  float groove=bell((i-8.35f)/2.94f)*smooth(.02f,.98f,r)*smooth(0.f,1.f,i);
  float bend=smooth(.055f,.185f,r);
  float z=zr*sinf(arc)-bend*(.02f*cosf(arc)+.405f*groove);
  dx=mix(dx,bend*x0-xr*radius*cosf(arc),crown);
  dz=mix(dz,bend*z0+radius*z,crown);
 }else if(b==1.f){
  // Both sides end on the same curved ridge, with the measured
  // apex at its centre. Preserve its tangent through the join.
  float u=1.f-fabsf(i-11.f)/5.5f, half=side>0?.32f:.28f;
  dx=half*u;
  dz=0.f;
  height=9.17f-.046f*u*u;
  terminalNormal=norm(axis+lateral*(.092f*u/half));
 }
 // The two rims split at the head. The medial roll continues over
 // the temple and the shorter outer fold hangs below the crease.
 // Follow both surfaces of the cartilage through these offsets.
 {
  float foot=smooth(-.82f,1.62f,t)*smooth(5.23f,2.62f,t);
  float rim=smooth(1.43f,3.69f,t)*smooth(7.94f,5.39f,t);
  float leaf=smooth(.08f,1.27f,t)*smooth(3.21f,1.69f,t);
  float outside=smooth(6.77f,11.69f,i)*smooth(18.85f,14.05f,i);
  float inside=smooth(4.61f,1.77f,i)+smooth(17.41f,20.20f,i);
  height-=.32f*foot*outside;
  dx+=.08f*leaf*outside-.18f*foot*inside;
  dx+=rim*((side>0?-.02f:.08f)*inside-(side>0?.03f:.17f)*outside);
  if(side>0){
   float bowl=smooth(-.12f,1.48f,t)*smooth(7.71f,4.48f,t);
   dx+=.11f*bowl*smooth(4.15f,7.37f,i)*smooth(12.44f,9.03f,i);
  }
 }
 // The bright medial rim is rolled toward the bowl. The crest is
 // inside the silhouette, with the darker lining beginning behind it.
 float turn=smooth(.49f,1.93f,t)*smooth(7.77f,5.64f,t);
 float ridgeLip=turn*smooth(.05f,1.81f,i)*smooth(4.16f,2.24f,i);
 dx+=.116f*ridgeLip;
 dz+=.102f*ridgeLip;
 dz-=.052f*crease;
 // The right medial roll has a shallow lip in profile.
 // Taper the edge into the bell without moving the lateral seam.
 if(side<0){
  float at=i>11.f?i-22.f:i;
  float contour=smooth(5.14f,2.1f,fabsf(at))*smooth(.01f,1.23f,t)*smooth(-1.57f,.83f,at)*smooth(8.2f,6.62f,t);
  dz-=contour*(.42f*bell((t-2.53f)/1.54f)+.09f*bell((t-4.91f)/1.81f)+.15f*bell((t-6.48f)/1.14f));
 }else{
  // Carry both layers of the folded cuff backward, and shorten
  // the bottom leaf. The upper crest tapers below the tip.
  float opening=bell((i-11.74f)/1.31f)*smooth(.78f,2.71f,t)*smooth(7.66f,5.8f,t);
  float leaf=smooth(.24f,1.76f,t)*smooth(3.32f,2.13f,t)*smooth(8.78f,11.1f,i)*smooth(15.17f,13.23f,i);
  float margin=smooth(8.08f,11.5f,i)*smooth(17.73f,14.23f,i)*smooth(.78f,2.71f,t)*smooth(7.66f,5.8f,t);
  dz-=.14f*opening+.16f*margin+.155f*leaf;
  height+=.105f*leaf;
  dz-=.072f*bell((t-7.31f)/.84f)*smooth(0.f,1.24f,i)*smooth(5.14f,3.31f,i)*smooth(8.91f,8.12f,t);
 }
 V p=V(4.1f*s,2.46f,-4.81f)+axis*height+lateral*dx+forward*dz;

 float inside=smooth(0.f,.44f,i)*smooth(14.23f,13.27f,i);
 float medialEdge=smooth(20.18f,20.86f,i)+smooth(2.14f,.64f,i);
 if(side<0){
  float edge=.28f*bell((t-1.52f)/1.12f)+.26f*bell((t-5.37f)/.91f)-.18f*bell((t-3.15f)/1.21f);
  medialEdge=smooth(20.18f+edge,20.86f+edge,i)+smooth(2.14f,.64f,i);
 }
 float ruff=turn*smooth(2.48f,1.31f,i)*smooth(0.f,.66f,i);
 medialEdge=max(medialEdge,.79f*ruff);
 float border=smooth(6.17f,2.76f,t);
 float band=smooth(10.96f-1.03f*border,12.19f-1.21f*border,i)*smooth(14.13f,13.43f,i);
 float hollow=smooth(6.7f,8.43f,i)*smooth(12.0f,10.65f,i);
 float tufts=bell((i-4.38f)/1.67f)*bell((t-3.31f)/1.52f);
 float hairs=bell((i-3.87f)/2.01f)*smooth(.21f,1.82f,i);
 float tip=smooth(7.5f,9.17f,t);
 float flecks=noise(p*V(2.65f,4.08f,3.72f))+.58f*noise(p*6.9f);
 float lock=noise(p*V(1.63f,5.61f,2.61f));
 float velvet=inside*smooth(2.18f,3.49f,t)*smooth(9.5f,8.4f,t);
 // A brown-black velvet back with a soft reddish transition at the base.
 float low=bell((i-16.94f)/2.64f);
 float black=smooth(.77f,2.96f,t+.36f*flecks-.62f*low);
 V shell=mix(V(143,73,38),V(43,41,39),black);
 shell=mix(shell,V(30,29,28),smooth(2.45f,8.06f,t)*.89f);
 shell=mix(shell,V(131,69,43),collar*.73f);
 shell*=1.f+.18f*noise(p*.89f)+.15f*noise(p*2.19f)-.22f*ridge;
 // The pale edge is narrow. Ochre and flax locks cross the opening and
 // leave a broad warm, shadowed crescent against the outer fold.
 float transverse=noise(V(i*.33f,t*3.02f+.18f*i,s*1.22f));
 // The blanket of hairs parts into locks growing across the cavity.
 // Neighbours above and below a guide converge toward it. Each lock
 // narrows on its way across the fold, leaving open, darker channels.
 float guide=t+(.159f+.059f*bell((t-3.69f)/1.70f))*(4.59f-i);
 float phaseLock=guide*8.19f+.93f*noise(V(i*.11f,guide*.83f,s))+.86f*s;
 float braid=sinf(phaseLock)+.48f*sinf(phaseLock*1.395f+.29f*i+.41f*t);
 float lining=smooth(1.f,3.36f,i)*smooth(8.4f,5.8f,i)*
   smooth(1.36f,2.59f,t)*smooth(8.9f,6.77f,t);
 float ribbon=smooth(-.44f,.68f,braid);
 float grouping=(ribbon-.402f)*lining;
 float lockTips=bell((i-6.03f)/1.34f)*bell((t-3.39f)/1.61f);
 V inner=mix(V(157,131,108),V(184,145,107),smooth(3.21f,6.3f,t));
 inner=mix(inner,V(247,245,226),tufts*.91f);
 inner=mix(inner,V(233,224,200),.38f*bell((i-5.97f)/1.12f)+.42f*lockTips);
 inner=mix(inner,V(108,76,61),hollow*(1.f-.65f*smooth(6.3f,8.89f,t)));
 inner=mix(inner,V(140,124,102),smooth(10.46f,12.37f,i));
 V c=mix(shell,inner,inside);
 float cream=max(medialEdge,band);
 c=mix(c,V(244,236,207),medialEdge*.89f*(1.f-.57f*tip));
 c=mix(c,V(252,253,237),band*(1.f-.48f*tip));
 c=mix(c,V(132,119,97),smooth(7.73f,9.08f,t)*inside*.79f);
 c=mix(c,V(243,251,241),lip*pocket*.92f*smooth(9.67f,11.34f,i));
 c=mix(c,V(109,66,45),.83f*roll);
 c=mix(c,V(46,31,23),max(split*.74f,seam*.84f));
 float outside=smooth(13.63f,14.37f,i)*smooth(15.25f,14.98f,i)*smooth(1.21f,2.f,t)*smooth(4.91f,3.73f,t);
 c=mix(c,V(239,242,224),outside);
 float pouchDimple=trough;
 if(side>0){
  // The upper leaf and dark crease break up the pale lower cuff.
  float cleft=bell((i-14.51f+.14f*(t-3.95f))/.437f)*bell((t-4.02f)/.97f);
  pouchDimple=max(.6f*pouchDimple,cleft);
  float upper=smooth(14.21f,14.94f,i)*smooth(15.68f,15.08f,i)*smooth(2.24f,2.97f,t)*smooth(4.58f,3.97f,t);
  c=mix(c,V(241,238,214),upper);
 }
 float cuff=smooth(-.3f,1.46f,t)*smooth(4.1f,1.5f,t);
 V insertion=mix(V(178,89,45),V(73,47,31),cuff*(.20f+.71f*hollow));
 c=mix(insertion,c,clamp1(root+.29f*pocket*lip-.34f*low*bell((t-2.25f)/1.38f)));
 c*=1.f+.084f*flecks+.089f*lock*inside+velvet*(.21f*transverse-.015f)+.59f*grouping;

 float notch=max(.94f*crease,max(.56f*hollowFold,.62f*under));
 float channel=hem*bell((t-2.39f)/.419f)*bell((i-10.36f-.51f*(t-2.39f))/.57f);
 c=mix(c,V(240,264,275)*(1.f+.046f*flecks),hem);
 c=mix(c,V(52,52,61),max(notch,.53f*channel));
 c=mix(c,V(48,32,24),pouchDimple);
 if(side>0){
  float opening=smooth(3.65f,5.59f,i)*smooth(11.78f,10.38f,i)*smooth(1.87f,3.46f,t)*smooth(7.60f,5.77f,t);
  c=mix(c,V(84,59,47),.4f*opening);
  float pale=smooth(1.62f,2.41f,t)*smooth(7.62f,5.93f,t)*smooth(10.19f,11.82f,i)*smooth(13.66f,12.88f,i);
  c=mix(c,V(240,238,220),.54f*pale);
 }
 float length=mix(.245f,.134f,inside)+.042f*cream+.38f*collar;
 length+=hairs*(.582f+.709f*tufts+.179f*transverse+.22f*grouping)+lockTips*.28f+band*(.124f+.075f*pocket)+.46f*(1.f-root);
 length*=1-.67f*tip;
 length*=1-.63f*max(split,seam);
 length=mix(length,.185f+.04f*lock,hem);
 length*=1.f+.705f*grouping-.201f*lining;
 length+=.134f*lining*lockTips*ribbon+.09f*under;
 if(side>0){
  float angle=smooth(1.82f,3.83f,t)*smooth(7.39f,5.64f,t);
  length*=1.f-.29f*angle*smooth(2.53f,4.04f,i)*smooth(7.51f,5.46f,i);
 }
 // A sparse opposing row grows off the lip, breaking up the far wall
 // of the opening without filling the central channel.
 float fringe=bell((i-10.91f)/1.18f)*bell((t-3.76f)/1.67f);
 length+=fringe*(.174f+.162f*ribbon);
 // Lower locks lie nearly across the bowl. Near the point they turn
 // toward the rim, with a slightly steeper comb on the animal's right.
 float sweep=mix(side<0?.473f:.308f,side<0?.201f:.069f,smooth(3.88f,6.38f,t));
 sweep+=.138f*lock+.196f*lining*cosf(phaseLock);
 V comb=norm(lateral+axis*sweep+forward*(.15f-.19f*hairs));
 V flow=mix(axis+lateral*(.14f*lock),comb,smooth(.34f,2.2f,i));
 flow=mix(flow,-lateral+axis*(.27f+sweep*.39f),smooth(6.5f,9.96f,i));
 flow=mix(flow,axis+lateral*(.49f*lock+.17f),smooth(12.91f,14.97f,i));
 flow=mix(flow,axis,.77f*tip);
 flow=mix(flow,-axis-forward*.46f,collar);
 flow=mix(flow,-forward+lateral*.32f+axis*.12f,smooth(2.08f,.47f,t));
 flow=mix(flow,-axis*.50f-lateral*.46f+forward,.91f*hem);
 flow=mix(flow,-lateral+axis*(.24f*lock-.11f)+forward*.17f,.74f*fringe);
 // The short pile follows the rim before longer hairs part and
 // sweep across the well. Leave the recessed grooves clear of it.
 float parted=turn*bell((i-2.69f)/.66f)*smooth(5.34f,3.38f,t);
 length*=1.f-.31f*parted;
 length*=1.f-.75f*max(notch,pouchDimple);
 flow=mix(flow,axis-lateral*.11f+forward*.21f,.74f*ruff);
 // Comb the long lining into the fold, then up along the narrowing
 // rim to keep individual tufts from hooking over the end.
 float guard=smooth(6.24f,8.5f,t);
 float trim=.16f+.031f*lock+.099f*hairs-tip*(.073f+.055f*hairs);
 length=mix(length,trim,guard);
 flow=mix(flow,axis+lateral*(.12f*lock-.22f*u),.48f*guard);
 Fur fur={flow,length,.162f+.243f*hairs+.104f*grouping,1.54f-.105f*lining,.223f+.037f*inside,
          .017f*inside+.029f*cream+.072f*tufts};
 fur.lift=mix(fur.lift,.235f,guard);
 fur.variation=mix(fur.variation,.101f,hem);
 fur.silver*=1.f-.73f*hem;
 fur.silver+=.072f*ruff;
 int ear=side>0?EarL:EarR,end=side>0?EarTipL:EarTipR;
 // The buried end of the cartilage rotates with the ear. Blending that
 // narrow socket back to the skull inverts the rim on the fastest turns.
 // The medial lip turns with the apex. The pouch follows the stiffer
 // proximal cartilage, so the bell widens slightly when it swings out.
 float rim=smooth(7.99f,12.21f,i)*smooth(17.8f,13.6f,i);
 float scapha=smooth(.05f,3.31f,i)*smooth(10.69f,6.28f,i);
 float flex=smooth(2.68f+2.69f*rim-1.21f*scapha,
                   7.50f+1.14f*rim-2.58f*scapha,t);
 // Keep the original skin weights. Only the near fold follows
 // the distal twist, with full proximal support on the other side.
 float bias=side<0?smooth(.12f,1.91f,t)*smooth(6.03f,3.44f,t)*
   smooth(6.25f,10.57f,i)*smooth(18.88f,15.21f,i):0.f;
 flex+=.66f*bias*(1.f-flex);
 Skin skin(ear,end,flex);
 float ao=1.f-.08f*hollow*(1.f-tip)-.12f*max(split,seam)-.21f*neck;
 ao=mix(ao,.998f-.086f*notch,hem);
 Point sample(p,c,skin,Coat,fur,ao);
 sample.n=terminalNormal;
 return sample;
}
}
void pinnae(){
 // Intrinsic paint on both sides avoids projecting the frontal cup shadow
 // onto the rolled edge. Other face surfaces retain their photo pigment.
 label="Auricles";
 for(int s:{1,-1}){
  int first=pts.size(),face=tris.size();
  patch(88,54,[&](float a,float b){return auricle::point(s,a,b);},s,true);
  // Preserve the rectangular chart for fitting, but use one shared
  // vertex per seam sample in the surface, including the tip itself.
  int end=int(pts.size())-89;
  for(int j=0;j<=44;j++){
   auto& front=pts[end+j];auto& back=pts[end+88-j];
   front.c=(front.c+back.c)*.5f;
   back=front;
  }
  auto weld=[&](int& v){
   if(v>=end)v=end+min(v-end,end+88-v);
   else if((v-first)%89==88)v-=88;
  };
  for(int j=face;j<int(tris.size());j++){
   auto& t=tris[j];weld(t.a);weld(t.b);weld(t.c);
  }
 }
}
