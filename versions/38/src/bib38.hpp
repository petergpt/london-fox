#pragma once
#include "coat.hpp"
namespace bib38 {
inline bool allowed(const Strand& h){
 if(h.cheek>0.f||h.skin.j[0]<NJ)return false;
 const V p=h.root;
 if(p.y<=16.75f||p.y>=32.8f||p.z<=13.3f||p.z>=29.78f||fabsf(p.x)>=7.12f||h.n.y>=.035f)return false;
 for(int k=1;k<4;k++)if(h.skin.w[k]>0.f&&h.skin.j[k]<NJ)return false;
 return true;
}
// Neutral-centimetre coordinates on the swept shafts. Follow the fronts
// of the locks, where pale and dark hairs emerge through the down.
inline void refine(Strand& h){
 if(!allowed(h))return;
 const V p=h.root,n=h.n,q=p+.659f*h.delta+.428f*h.bow;
 const float warm=(h.c.x-h.c.z)/(h.c.x+h.c.z+12.f);
 const float u=q.x,v=.72f*(q.y-21.f)+.69f*(q.z-18.f);
 const float x=fabsf(u),tone=smooth(.334f,.103f,warm);
 const float blend=smooth(.035f,-.274f,n.y)*smooth(7.10f,5.55f,fabsf(p.x))
                   *smooth(16.76f,19.95f,p.y)*smooth(32.8f,29.04f,p.y)
                   *smooth(13.31f,15.38f,p.z)*smooth(29.77f,27.53f,p.z)
                   *smooth(-2.03f,.14f,v)*smooth(12.4f,10.22f,v);
 const float mask=blend*max(tone,.78f*smooth(4.01f,2.6f,x));
 if(mask<.001f)return;
 const float strand=clamp(dot(h.delta,n),.043f,.573f);
 const float grain=noise(p*20.16f);
 const float lock=noise(q*3.62f);
 const float warp=noise(q*1.38f);
 const float f=u+.031f*grain+.041f*lock+.049f*warp;
 const float g=v+.045f*grain+.074f*warp;
 auto stripe=[&](float x0,float h0,float w,float l,float tilt){
   return bell((g-h0)/l)*bell((f-x0-tilt*(g-h0))/w);
 };
 // The crescent behind the right fork and the longer silver margin
 // behind the left. A sliver of grey down still shows between them.
 const float right=.82f*stripe(-3.46f,9.97f,1.17f,1.86f,-.106f)
                 +.88f*stripe(-5.08f,6.61f,.81f,1.83f,.126f)
                 +.52f*stripe(-4.32f,4.29f,.81f,2.23f,-.133f)
                 +.178f*stripe(-3.32f,1.42f,1.13f,1.56f,-.294f);
 const float left=.47f*stripe(4.31f,7.27f,1.37f,3.67f,-.42f)
                 +.46f*stripe(5.18f,3.24f,.98f,2.82f,-.29f)
                 +.58f*stripe(5.66f,9.81f,1.36f,2.86f,-.23f);
 const float centre=.41f*stripe(-1.48f,7.92f,.93f,2.41f,.19f)
                   +.48f*stripe(-2.11f,2.83f,.92f,3.03f,.13f)
                   +.61f*stripe(-.32f,3.95f,1.18f,3.04f,.24f)
                   +.43f*stripe(.87f,2.04f,.98f,2.51f,.11f)
                   +.32f*stripe(1.41f,6.33f,.96f,1.99f,-.25f);
 // Pale guard bundles running parallel to the dark ones.
 const float salt=.88f*stripe(2.02f,5.50f,.218f,1.84f,-.374f)
                 +.98f*stripe(3.23f,6.49f,.211f,2.18f,-.424f)
                 +.96f*stripe(3.99f,4.09f,.209f,1.64f,-.391f)
                 +.95f*stripe(-4.07f,4.53f,.205f,1.56f,.139f)
                 +.86f*stripe(-3.26f,3.92f,.219f,1.91f,-.121f)
                 +.71f*stripe(.44f,4.77f,.218f,1.86f,.15f);
 // On her right, a short charcoal tuft above three descending locks.
 const float knot=1.24f*stripe(-4.65f,6.39f,.31f,.77f,.203f)
                 +.97f*stripe(-4.46f,4.41f,.183f,1.49f,.064f)
                 +.57f*stripe(-3.83f,4.24f,.184f,1.49f,-.053f)
                 +.68f*stripe(-2.88f,3.66f,.193f,1.35f,-.109f);
 // The opposite fork runs obliquely, then breaks into smaller tips.
 const float rake=.92f*stripe(2.87f,8.61f,.166f,1.29f,-.492f)
                 +.93f*stripe(2.65f,6.89f,.152f,1.64f,-.405f)
                 +.86f*stripe(2.34f,5.95f,.157f,1.61f,-.439f)
                 +.82f*stripe(3.87f,6.51f,.163f,1.49f,-.47f)
                 +.69f*stripe(3.72f,3.39f,.179f,1.41f,-.401f);
 const float split=.57f*stripe(5.86f,3.31f,.164f,.96f,-.331f)
                  +.65f*stripe(5.49f,2.25f,.177f,1.13f,-.561f)
                  +.65f*stripe(4.68f,1.44f,.164f,1.38f,-.3f);
 const float part=.69f*stripe(.88f,5.82f,.176f,1.74f,.117f)
                 +.55f*stripe(-1.14f,6.41f,.191f,1.71f,.226f)
                 +.96f*stripe(-1.73f,4.19f,.222f,1.43f,-.146f)
                 +.57f*stripe(.84f,3.48f,.157f,.99f,-.16f)
                 +.55f*stripe(.22f,2.74f,.196f,.81f,-.68f);
 const float slant=.58f*stripe(2.07f,7.15f,.217f,1.94f,-.382f)
                  +.75f*stripe(4.63f,5.31f,.224f,1.49f,-.381f);
 const float cap=.79f*stripe(-3.81f,9.98f,.96f,1.51f,.12f)
                +.51f*stripe(-4.91f,7.42f,.48f,1.46f,.18f);
 const float breed=smooth(49.f,193.f,h.c.y);
 const float cover=1.53f*right+.792f*left+.536f*centre+.57f*cap;
 const float dark=.89f*knot+.801f*rake+.59f*split
                 +.761f*part+.565f*slant;
 const float frost=clamp1(cover*(.97f+.251f*lock+.179f*grain));
 const float pearl=smooth(.089f,.981f,salt);
 const float marks=clamp1(dark*(1.11f+.203f*lock+.177f*grain));
 const float streak=smooth(.091f,1.038f,marks);
 const V silver=V(253,253,244)*(.896f+.131f*breed+.085f*grain);
 V col=mix(h.c,silver,frost*(.585f+.414f*breed));
 col=mix(col,V(248,252,241),.828f*pearl);
 col=mix(col,V(18,21,20),.791f*streak);
 h.c=capped(mix(h.c,col,mask));
 // Lift guard tips a little above the down. Keep roots, tangential
 // growth, curl and skin data intact for movement and responsive occlusion.
 const float guard=clamp1(.82f+.37f*lock+.17f*grain)*min(1.f,.39f+len(h.delta));
 const float rise=.114f;
 h.delta+=n*(mask*guard*(rise*(.87f+.37f*strand)*streak+(.181f*pearl+.041f*frost)*(1.f-streak)));
}
}
