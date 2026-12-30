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
 float down=smooth(.61f,.891f,-m.r.z.y)*pale;
 float up=smooth(-.29f,.12f,pose[Skull].r.z.y)*smooth(22.f,77.f,c.z);
 return c*(V(1.f)-V(.41f,.52f,.60f)*down+(V(.29f,.32f,.36f)-V(.35f)*smooth(108.f,242.f,c.z))*up);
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
  {2.8f,2.58f},{4.25f,2.49f},{6.f,1.89f},{7.55f,1.27f},
  {8.42f,.82f},{8.95f,.438f},{9.17f,.009f}});
 float outer=k(t,{{-1.45f,.24f},{-.25f,1.45f},{.72f,2.43f},
  {1.72f,3.32f},{2.38f,3.19f},{4.15f,2.78f},{6.03f,2.27f},
  {7.64f,1.73f},{8.57f,1.16f},{9.01f,.55f},{9.17f,.009f}});
 float depth=k(t,{{-1.45f,.32f},{.23f,2.21f},{2.4f,2.91f},
   {4.27f,2.38f},{6.42f,1.40f},{8.6f,.53f},{9.06f,.19f},{9.17f,.015f}});
 float dx=u*mix(medial,outer,smooth(-.97f,.92f,u));
 float dz=depth*sec.y-.391f*smooth(-.8f,2.f,t)*smooth(9.17f,5.f,t);
 float neck=smooth(.2f,-1.45f,t);
 float root=smooth(.48f,2.64f,t+.11f*noise(V(dx,2*t,dz)*2.85f));
 float collar=bell((i-15.87f)/1.92f)*smooth(3.21f,1.47f,t);
 float lip=smooth(8.54f,10.82f,i)*smooth(15.4f,13.f,i);
 float pocket=smooth(4.31f,2.64f,t)*smooth(.09f,1.24f,t);
 float split=bell((t-(3.51f-.71f*u))/.126f)*lip;
 float seam=bell((i-12.82f+.28f*(t-2.8f))/.43f)*pocket;
 dx+=.082f*lip*pocket-.11f*split-.071f*seam;
 dz+=.22f*pocket*lip-.28f*split-.12f*seam;
 // Roll the medial edge into the cup. With the ears turned outward this
 // crest and its pale, side-combed hairs conceal part of the dark interior.
 float crest=bell((i-2.72f)/2.31f)*smooth(0.f,1.20f,i);
 dz+=depth*.066f*crest;
 float innerBase=bell((i-7.35f)/3.53f)*smooth(0.f,1.2f,i);
 dz+=.71f*innerBase*bell((t-1.54f)/1.35f);
 // The dark back falls away behind the white edge in the profile at 750.
 dz-=.71f*bell((i-16.63f)/1.69f)*bell((t-4.16f)/1.84f);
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
 V p=V(4.1f*s,2.46f,-4.81f)+axis*t+lateral*dx+forward*dz;

 float inside=smooth(0.f,.32f,i)*smooth(14.5f,13.06f,i);
 float medialEdge=smooth(20.08f,20.65f,i)+smooth(3.32f,1.67f,i);
 float border=.88f*smooth(7.02f,4.28f,t);
 float band=smooth(9.24f-border,10.61f-1.30f*border,i)*smooth(14.84f,13.58f,i);
 float warm=smooth(2.5f,6.21f,t);
 float tufts=bell((i-3.56f)/1.77f)*bell((t-3.68f)/1.31f);
 float hollow=smooth(5.07f,7.65f,i)*smooth(11.90f,8.64f,i);
 float hairs=bell((i-3.25f)/1.73f)*smooth(0.f,1.2f,i);
 float tip=smooth(7.36f,9.16f,t);
 float flecks=noise(p*V(2.65f,4.08f,3.72f))+.58f*noise(p*6.9f);
 float lock=noise(p*V(1.63f,5.61f,2.61f));
 V shell=mix(V(134,80,48),V(33,33,35),smooth(-.27f,2.35f,t+.20f*flecks));
 shell=mix(shell,V(26,27,29),smooth(2.f,7.82f,t)*.85f);
 shell=mix(shell,V(132,75,48),collar*.83f);
 V inner=mix(V(142,115,97),V(177,127,87),warm);
 inner=mix(inner,V(249,251,248),tufts*.97f);
 inner=mix(inner,V(109,85,77),hollow*(1.f-.84f*smooth(6.5f,9.04f,t)));
 inner=mix(inner,V(157,148,142),smooth(9.8f,11.42f,i));
 inner=mix(inner,V(229,212,181),.69f*bell((i-4.91f)/.92f));
 V c=mix(shell,inner,inside);
 float cream=max(medialEdge,band);
 c=mix(c,V(249,250,243),cream);
 c=mix(c,V(164,123,85),smooth(5.22f,7.48f,t)*bell((i-2.91f)/1.47f)*.71f);
 c=mix(c,V(247,252,247),lip*pocket*.91f);
 c=mix(c,V(49,37,34),max(split,seam));
 c=mix(c,V(119,103,89),smooth(8.36f,9.16f,t)*inside*.59f);
 c=mix(c,V(109,81,63),bell((i-3.17f)/1.19f)*bell((t-1.75f)/.81f)*.32f);
 float cuff=smooth(-.3f,1.46f,t)*smooth(4.1f,1.5f,t);
 V insertion=mix(V(179,92,47),V(75,48,34),cuff*(.20f+.66f*hollow));
 c=mix(insertion,c,clamp1(root+.20f*pocket*lip));
 float velvet=inside*smooth(2.18f,3.49f,t)*smooth(9.5f,8.4f,t);
 // The fine transverse groups are warm straw in the upper cup, broken
 // by narrow dark gaps at the roots. A pale lip outlines the far side.
 float transverse=noise(V(i*.52f,t*4.35f+.39f*i,s*1.22f));
 float straw=smooth(4.f,7.1f,t)*smooth(8.81f,7.41f,i)*smooth(.31f,1.6f,i);
 c=mix(c,V(200,169,132),.44f*straw*velvet);
 float creamLip=smooth(8.64f,10.91f,i)*smooth(14.4f,13.38f,i);
 c=mix(c,V(244,245,231),.35f*creamLip*smooth(.91f,1.71f,t));
 c*=1.f+.072f*flecks+.074f*lock*inside+velvet*(.217f*transverse-.047f);

 float length=mix(.205f,.149f,inside)+.058f*cream+.36f*collar;
 length+=hairs*(.515f+.534f*tufts+.09f*transverse)+band*(.144f+.085f*pocket)+.51f*(1.f-root);
 length*=1-.69f*tip;
 length*=1-.59f*max(split,seam);
 float sweep=mix(.72f,.04f,smooth(2.74f,6.54f,t))+.12f*lock;
 V comb=norm(lateral+axis*sweep+forward*(.065f-.085f*hairs));
 V flow=mix(axis+lateral*(.09f*lock),comb,smooth(.34f,2.2f,i));
 flow=mix(flow,-lateral+axis*(.27f+sweep*.39f),smooth(6.5f,9.96f,i));
 flow=mix(flow,axis+lateral*(.21f*lock),smooth(12.91f,14.97f,i));
 flow=mix(flow,axis,.77f*tip);
 flow=mix(flow,-axis-forward*.46f,collar);
 flow=mix(flow,-forward+lateral*.32f+axis*.12f,smooth(2.08f,.47f,t));
 Fur fur={flow,length,.166f+.299f*hairs,1.58f,.155f+.055f*inside,
          .013f*inside+.034f*cream+.107f*tufts};
 int ear=side>0?EarL:EarR,end=side>0?EarTipL:EarTipR;
 // The buried end of the cartilage rotates with the ear. Blending that
 // narrow socket back to the skull inverts the rim on the fastest turns.
 // The medial lip turns with the apex. The pouch follows the stiffer
 // proximal cartilage, so the bell widens slightly when it swings out.
 float rim=smooth(7.99f,12.21f,i)*smooth(17.8f,13.6f,i);
 float scapha=smooth(.05f,3.31f,i)*smooth(10.69f,6.28f,i);
 float flex=smooth(2.68f+2.69f*rim-1.21f*scapha,
                   7.50f+1.14f*rim-2.58f*scapha,t);
 Skin skin(ear,end,flex);
 float ao=1.f-.11f*hollow*(1.f-tip)-.12f*max(split,seam)-.21f*neck;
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
