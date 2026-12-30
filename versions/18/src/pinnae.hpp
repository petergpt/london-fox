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

V section(float a){
 static const array<V,22> profile={
  V(-1.000f,.296f,0), V(-.972f,.385f,0), V(-.845f,.423f,0),
  V(-.647f,.421f,0), V(-.439f,.338f,0), V(-.279f,.127f,0),
  V(-.195f,-.127f,0), V(-.031f,-.293f,0), V(.222f,-.365f,0),
  V(.471f,-.344f,0), V(.675f,-.264f,0), V(.795f,-.176f,0),
  V(.931f,-.182f,0), V(.999f,-.242f,0), V(.951f,-.357f,0),
  V(.788f,-.524f,0), V(.513f,-.642f,0), V(.195f,-.693f,0),
  V(-.154f,-.648f,0),V(-.485f,-.481f,0),V(-.793f,-.240f,0),
  V(-.961f,.093f,0)};
 int j=int(a);
 return cubic(profile[(j+21)%22],profile[j%22],profile[(j+1)%22],
              profile[(j+2)%22],a-j);
}
Point point(int side,float a,float b){
 const float s=float(side);
 const V axis=norm(V(s*4.12f,8.09f,-.30f));
 const V forward=norm(cross(V(1,0,0),axis));
 const V lateral=cross(axis,forward)*s;
 const float t=9.17f-11.96f*powf(1.f-b,1.17f);
 const float i=a==1.f?0.f:a*22.f;
 V sec=section(i);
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
 float helix=bell((i-12.23f)/2.09f)*smooth(1.45f,3.32f,t)*smooth(9.15f,7.8f,t);
 dz+=helix*(.453f*depth+.13f*asym);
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
 // The right marginal pouch tucks in as the bell opens. Its lower fold
 // extends farther down than the dark opening and ends in a short flat cuff.
 float heel=side<0?smooth(.12f,1.91f,t)*smooth(6.03f,3.44f,t)*
   smooth(6.25f,10.57f,i)*smooth(18.88f,15.21f,i):0.f;
 float hem=side<0?smooth(.57f,1.06f,t)*smooth(6.09f,4.65f,t)*
   smooth(9.24f,10.27f,i+.89f*smooth(2.32f,1.42f,t)-.14f*smooth(2.41f,3.83f,t))*
   smooth(14.06f,12.88f,i):0.f;
 float crease=hem*bell((t-2.79f-.62f*(i-10.18f))/.157f)*smooth(12.69f,11.1f,i);
 float hollowFold=hem*bell((i-11.91f-.36f*(t-2.78f))/.31f)*bell((t-2.78f)/.39f);
 float tab=side<0?smooth(.44f,1.11f,t)*smooth(2.18f,1.31f,t)*
   smooth(10.32f,12.58f,i)*smooth(15.3f,13.37f,i):0.f;
 dx-=heel*(.253f+.192f*smooth(1.39f,2.24f,t));
 dx+=.269f*tab;
 dz+=.125f*tab+.12f*heel+.16f*hem-.09f*crease;
 V p=V(4.1f*s,2.46f,-4.81f)+axis*(t-.14f*heel)+lateral*dx+forward*dz;

 float inside=smooth(0.f,.44f,i)*smooth(14.23f,13.27f,i);
 float medialEdge=smooth(20.18f,20.86f,i)+smooth(2.14f,.64f,i);
 float border=smooth(6.17f,2.76f,t);
 float band=smooth(10.70f-1.31f*border,12.10f-1.52f*border,i)*smooth(14.54f,13.42f,i);
 float hollow=smooth(7.34f,8.88f,i)*smooth(11.91f,10.26f,i);
 float tufts=bell((i-4.17f)/1.68f)*bell((t-3.42f)/1.37f);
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
 // A few tight groups bridge the crescent. Their shadows follow the
 // underlying fur direction and stay attached as the cartilage twists.
 float phaseLock=t*8.62f+.39f*i+1.17f*noise(V(i*.27f,t*.72f,s));
 float grouping=sinf(phaseLock)*bell((i-5.61f)/2.58f)*velvet;
 float lockTips=bell((i-6.4f)/1.64f)*bell((t-3.55f)/1.68f);
 V inner=mix(V(157,131,108),V(184,145,107),smooth(3.21f,6.3f,t));
 inner=mix(inner,V(247,245,226),tufts*.91f);
 inner=mix(inner,V(233,224,200),.38f*bell((i-5.97f)/1.12f)+.42f*lockTips);
 inner=mix(inner,V(108,76,61),hollow*(1.f-.65f*smooth(6.3f,8.89f,t)));
 inner=mix(inner,V(140,124,102),smooth(10.46f,12.37f,i));
 V c=mix(shell,inner,inside);
 float cream=max(medialEdge,band);
 c=mix(c,V(244,236,207),medialEdge*.94f);
 c=mix(c,V(252,253,237),band);
 c=mix(c,V(132,119,97),smooth(7.73f,9.08f,t)*inside*.79f);
 c=mix(c,V(243,251,241),lip*pocket*.97f);
 c=mix(c,V(109,66,45),.83f*roll);
 c=mix(c,V(46,31,23),max(split*.74f,seam*.84f));
 float outside=bell((i-14.48f)/.91f)*bell((t-3.42f)/1.39f);
 c=mix(c,V(239,242,224),outside*.72f);
 float pouchDimple=bell((i-14.37f+.15f*(t-3.47f))/.34f)*bell((t-3.47f)/1.01f);
 c=mix(c,V(48,32,24),pouchDimple);
 float cuff=smooth(-.3f,1.46f,t)*smooth(4.1f,1.5f,t);
 V insertion=mix(V(178,89,45),V(73,47,31),cuff*(.20f+.71f*hollow));
 c=mix(insertion,c,clamp1(root+.29f*pocket*lip-.34f*low*bell((t-2.25f)/1.38f)));
 c*=1.f+.084f*flecks+.089f*lock*inside+velvet*(.223f*transverse-.027f)+.209f*grouping;

 float notch=max(.86f*crease,.51f*hollowFold);
 float channel=hem*bell((t-2.39f)/.382f)*bell((i-9.94f-.51f*(t-2.39f))/.55f);
 c=mix(c,V(240,264,275)*(1.f+.046f*flecks),hem);
 c=mix(c,V(52,52,61),max(notch,.53f*channel));
 float length=mix(.245f,.134f,inside)+.042f*cream+.38f*collar;
 length+=hairs*(.582f+.709f*tufts+.179f*transverse+.22f*grouping)+lockTips*.28f+band*(.124f+.075f*pocket)+.46f*(1.f-root);
 length*=1-.67f*tip;
 length*=1-.63f*max(split,seam);
 length=mix(length,.185f+.04f*lock,hem);
 float sweep=mix(.43f,-.035f,smooth(2.95f,5.88f,t))+.22f*lock+.235f*grouping;
 V comb=norm(lateral+axis*sweep+forward*(.11f-.093f*hairs));
 V flow=mix(axis+lateral*(.14f*lock),comb,smooth(.34f,2.2f,i));
 flow=mix(flow,-lateral+axis*(.27f+sweep*.39f),smooth(6.5f,9.96f,i));
 flow=mix(flow,axis+lateral*(.49f*lock+.17f),smooth(12.91f,14.97f,i));
 flow=mix(flow,axis,.77f*tip);
 flow=mix(flow,-axis-forward*.46f,collar);
 flow=mix(flow,-forward+lateral*.32f+axis*.12f,smooth(2.08f,.47f,t));
 flow=mix(flow,-axis*.50f-lateral*.46f+forward,.91f*hem);
 Fur fur={flow,length,.162f+.294f*hairs,1.54f,.223f+.037f*inside,
          .017f*inside+.029f*cream+.072f*tufts};
 fur.variation=mix(fur.variation,.101f,hem);
 fur.silver*=1.f-.73f*hem;
 int ear=side>0?EarL:EarR,end=side>0?EarTipL:EarTipR;
 // The buried end of the cartilage rotates with the ear. Blending that
 // narrow socket back to the skull inverts the rim on the fastest turns.
 // The medial lip turns with the apex. The pouch follows the stiffer
 // proximal cartilage, so the bell widens slightly when it swings out.
 float rim=smooth(7.99f,12.21f,i)*smooth(17.8f,13.6f,i);
 float scapha=smooth(.05f,3.31f,i)*smooth(10.69f,6.28f,i);
 float flex=smooth(2.68f+2.69f*rim-1.21f*scapha,
                   7.50f+1.14f*rim-2.58f*scapha,t);
 flex+=.66f*heel*(1.f-flex);
 Skin skin(ear,end,flex);
 float ao=1.f-.08f*hollow*(1.f-tip)-.12f*max(split,seam)-.21f*neck;
 ao=mix(ao,.998f-.086f*notch,hem);
 return Point(p,c,skin,Coat,fur,ao);
}
}
void pinnae(){
 // Intrinsic paint on both sides avoids projecting the frontal cup shadow
 // onto the rolled edge. Other face surfaces retain their photo pigment.
 label="Auricles";
 for(int s:{1,-1}){
  patch(88,54,[&](float a,float b){return auricle::point(s,a,b);},s,true);
 }
}
