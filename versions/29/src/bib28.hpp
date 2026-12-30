#pragma once
#include "coat.hpp"
// The breast keeps its pigment and group direction in neutral space (cm).
namespace bib28 {
inline void refine(Strand& h){
 const V p=h.root, n=h.n;
 const float x=fabsf(p.x), y=p.y, z=p.z, s=sgn(p.x);
 if(z<=13.05f||z>=29.63f||y<=16.2f||y>=32.7f||x>=6.76f||n.y>=.16f)return;
 for(int k=0;k<4;k++)if(h.skin.w[k]>0.f){
    auto j=h.skin.j[k];
    if((j>=Skull&&j<=EarTipR)||(j>=Brush0&&j<=NasalBridge))return;
 }
 const float cream=smooth(.57f,.19f,(h.c.x-h.c.z)/(h.c.x+8.f));
 float centre=smooth(3.94f,1.66f,x);
 float edge=smooth(6.76f,4.75f,x)*smooth(32.7f,29.31f,y);
 float use=edge*smooth(.16f,-.23f,n.y)*smooth(13.05f,16.94f,z)*smooth(29.63f,27.24f,z)*smooth(16.2f,19.71f,y);
 float mask=use*max(centre,.13f+.87f*cream);
 if(mask<.001f)return;
 V t=proj(h.delta,n);
 float span=len(t);
 if(span<.035f)return;
 V dir=t/span,crossing=cross(n,dir);
 const V mid=p+.63f*h.delta+.455f*h.bow;
 const float u=mid.x, v=.72f*(mid.y-21.f)+.69f*(mid.z-18.f);
 float grain=noise(p*22.04f),warp=noise(mid*1.38f);
 float twist=noise(mid*3.62f);
 // Two independent scales of matted down, with the same guide centre
 // for the short and long fibres that reach a given part of the surface.
 float spread=.387f+.067f*bell((fabsf(u)-3.1f)/1.74f);
 float side=1.f-centre;
 float course=fabsf(u)+spread*v+.042f*warp;
 V grid=V(course,v*.555f+6.43f*s,(mid.y-mid.z)*.050f);
 Guide mat=cell(grid,.363f,{0,1,0});
 Guide tip=cell(grid,.236f,{0,1,0});
 auto ripple=[](V a){
    return 1.72f*noise(a)-.681f*(noise(a+V(.79f,.14f,0))+noise(a-V(.79f,.14f,0)));
 };
 float grainLock=ripple(V(2.93f*course,1.65f*v,.1f*mid.z+s));
 float flakes=ripple(V(4.28f*(fabsf(u)+.643f*v),2.81f*v,.31f*mid.x));
 float key=1.035f*mat.pm(524)+.376f*grainLock+.178f*flakes+.21f*tip.pm(561)+.143f*twist;
 float rank=clamp(key,-1.f,1.f);
 float crest=smooth(-.388f,.597f,rank);
 float hollow=smooth(-.664f,-.94f,rank);
 float wing=bell((x-3.9f)/1.52f)*bell((z-15.3f)/1.56f);
 float foreshort=bell((x-2.72f)/1.51f)*bell((z-18.5f)/1.47f);
 float reverse=(1.f-s)*.5f;
 float angle=s*(.44f*wing-.205f*foreshort*(1.f-reverse)+.258f*reverse*bell((z-24.48f)/2.2f)*smooth(5.2f,2.41f,x));
 angle+=s*(.158f*bell((z-22.8f)/1.91f)-.171f*bell((z-26.32f)/1.37f))*(1.f-reverse)*smooth(1.f,3.55f,x);
 // At the tapered edge of a mat, the shaft bends toward the centre.
 float axis=dot(crossing,{s,.72f*spread,.69f*spread});
 float split=.84f*mat.offset.x+.64f*tip.offset.x;
 float draw=split*axis/(max(.51f,span)*(.154f+axis*axis));
 float turn=.315f*mat.pm(42)+.17f*tip.pm(115)+.218f*twist+.102f*grain+1.32f*draw;
 float lim=min(.645f,.615f/max(.45f,span));
 float phi=clamp(mask*(angle+turn),-lim,lim);
 float a=sinf(phi),b=cosf(phi);
 auto rotate=[&](V q){return q*b+cross(n,q)*a+n*((1.f-b)*dot(n,q));};
 float shorter=smooth(1.36f,2.83f,span);
 float scale=1.f+mask*(.102f*mat.pm(85)+.095f*tip.pm(119)-.086f-.098f*shorter+.099f*crest);
 float rise=mask*(-.026f*rank+.125f*mat.pm(276)+.054f*grain)*min(1.f,.3f+span);
 float clearance=min(dot(n,h.delta),dot(n,h.delta+2.f*h.bow));
 rise=max(-max(0.f,clearance-.041f),rise);
 V shift=rotate(t)*scale-t+n*rise;
 h.delta+=shift*min(1.f,.76f/max(.001f,len(shift)));
 h.bow+=proj(rotate(h.bow)-h.bow,n);
 h.bow+=rotate(crossing)*(min(1.64f,span)*mask*(.12f*grain-.132f*turn+.107f*tip.pm(312)));
 // Unequal forks on the two sides of this fox's throat. Coordinates
 // follow the visible shafts above their roots.
 float f=u+.034f*grain+.047f*twist+.071f*warp;
 float g=v+.061f*grain+.086f*warp;
 auto dash=[&](float cx,float cy,float w,float l,float tilt){
    return bell((g-cy)/l)*bell((f-cx-tilt*(g-cy))/w);
 };
 float longMark=dash(3.144f,5.11f,.219f,1.55f,-.432f)
                +.42f*dash(2.09f,6.83f,.279f,1.22f,-.224f)
                +.887f*dash(5.27f,5.54f,.183f,1.56f,-.449f)
                +.52f*dash(3.97f,8.04f,.193f,1.24f,-.407f);
 float dotMark=dash(-4.474f,6.636f,.155f,.54f,.332f)
                +1.26f*dash(-5.362f,7.48f,.164f,.932f,.395f)
                +.72f*dash(-3.69f,4.51f,.231f,1.45f,.09f)
                +.44f*dash(-4.8f,5.27f,.225f,.876f,.457f)
                +.66f*dash(-3.84f,5.99f,.209f,.876f,-.364f);
 float fork=dash(.013f,3.08f,.269f,1.21f,.246f)
            +.632f*dash(-1.14f,6.96f,.303f,1.62f,.21f)
            +.77f*dash(-2.42f,5.62f,.363f,1.45f,.56f)
            +.8f*dash(4.57f,1.38f,.287f,1.39f,-.39f)
            +.81f*dash(5.45f,.08f,.33f,1.51f,-.51f)
            +.914f*dash(1.26f,7.54f,.357f,1.3f,.199f)
            +.78f*dash(-1.81f,4.91f,.261f,1.06f,.202f)
            +.79f*dash(-2.03f,8.27f,.241f,1.37f,.191f)
            +.57f*dash(-2.78f,5.89f,.28f,.974f,.26f);
 float pale=dash(-4.52f,3.12f,.805f,2.01f,-.12f)
            +.8f*dash(3.95f,5.52f,.543f,1.66f,-.417f)
            +.56f*dash(1.4f,6.22f,.465f,1.79f,-.11f);
 float bars=clamp1(1.31f*dotMark+.949f*longMark+.467f*fork);
 float charcoal=smooth(.045f,.93f,bars*(1.19f-.23f*rank));
 float hot=smooth(95.f,217.f,h.c.y);
 float collar=smooth(24.26f,27.65f,z)*smooth(5.55f,2.7f,x);
 // Bring individual charcoal hairs to the surface in the two
 // darkest locks. Their roots remain below the white surround.
 float dark=mask*smooth(.25f,.84f,charcoal);
 h.delta+=n*((.185f+.059f*reverse)*dark*min(1.f,span+.24f));
 float burnt=.077f*centre+.028f*centre*smooth(27.6f,24.f,z);
 float silver=dash(3.84f,4.53f,1.22f,3.45f,-.35f)+dash(-4.17f,3.16f,.973f,3.19f,.18f);
 float thin=bell((x-4.5f)/1.41f)*bell((z-17.01f)/2.58f);
 float outer=smooth(5.22f,6.32f,fabsf(u));
 float chin=dash(-1.74f,9.1f,1.45f,2.f,.18f)+dash(1.03f,6.71f,1.01f,1.66f,.17f);
 float snow=dash(-4.91f,6.12f,1.64f,1.48f,.06f)+dash(-3.45f,1.15f,1.22f,2.36f,-.21f);
 float lift=4.6f+9.9f*side+18.4f*silver+6.3f*thin-18.5f*outer+21.4f*snow-18.8f*chin;
 V col=capped(h.c+V(.94f,1.f,.87f)*lift);
 col=mix(col,V(246,251,243),clamp1((.57f+.16f*side)*crest+.314f*pale+.074f*side+.14f*snow));
 col=mix(col,V(24,24,23),clamp1((.687f-.141f*side-.149f*silver-.056f*snow)*hollow+burnt*hot));
 col*=1.f-.061f*collar;
 col=mix(col,V(10,14,12),charcoal);
 h.c=capped(mix(h.c,col,mask));
}
}
