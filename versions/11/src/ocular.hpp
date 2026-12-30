#pragma once
// Include from skull.hpp below skull(). All distances are in centimetres.
// U in each eye points toward the temple. V is up in the first portrait.
namespace ocular {

// Apparent iris pigment through the curved tear film. Keep the reflected
// sky separate so that it moves across the pigment as the fox looks around.
V pigment(float phi,float radius,float side){
 float cs=cosf(phi),sn=sinf(phi);
 float x=radius*cs,y=radius*sn;
 float a=phi+.048f*noise({x*5,y*5,side})+.018f*sinf(17.f*radius+3*phi);
 auto fibre=[&](float f,float depth){
  return noise({f*cosf(a),f*sinf(a),depth*radius+side*11});
 };
 float ray=fibre(14,2.1f),fine=fibre(31,7.7f);
 float r=radius*(1+.016f*ray+.008f*fine);
 float pupil=sqrtf(sq(x/.244f)+sq(y/.309f))+.013f*ray;
 float fringe=bell((pupil-1.34f-.073f*ray)/.155f);
 float flecks=noise({x*16,y*16,17*side});
 V umber=mix(V(72,46,33),V(114,79,57),.422f+.40f*ray+.31f*fine+.29f*flecks);
 umber=mix(umber,V(112,80,59),fringe*(.44f+.29f*fine));
 umber*=1+.075f*ray-.092f*bell((pupil-1.27f-.137f*ray)/.083f);
 umber*=.45f+.61f*smooth(.22f,-.38f,y);
 umber*=1-.20f*smooth(.51f,.64f,r);
 V pit=mix(V(18,17,17),V(32,27,24),smooth(.05f,-.27f,y));
 V c=mix(pit,umber,smooth(.81f,1.184f,pupil));
 c=mix(c,V(21,17,17),smooth(.501f,.641f,r));
 float inner=smooth(-.53f,-.78f,x)*smooth(.068f,-.26f,y);
 c=mix(c,V(43,31,30)*(1+.072f*flecks),inner);
 // The outer crescent of sclera appears briefly on the leading glance.
 float crescent=smooth(.985f,1.121f,x)*bell(y/.64f);
 return mix(c,V(225,212,189),crescent);
}

void globe(int side){
 float s=side;
 V axis=norm(eyeFront(s)-eyeAcross(s)*.063f+eyeUp()*.021f);
 V u=norm(proj(eyeAcross(s),axis)),v=norm(proj(proj(eyeUp(),axis),u));
 int joint=side>0?GlobeL:GlobeR;
 patch(144,54,[&](float a,float b){
  float phi=tau*a;
  float angle=k(b,{{0,.00015f},{.16f,.173f},{.31f,.269f},{.63f,.548f},
                   {.76f,.84f},{.89f,1.39f},{1,PI-.00015f}});
  V normal=axis*cosf(angle)+(u*cosf(phi)+v*sinf(phi))*sinf(angle);
  V c=angle<1.54f?pigment(phi,eyeR*sinf(angle),s):V(25,19,17);
  Point out(eyeCenter(s)+normal*eyeR,c,joint,Cornea);
  out.n=normal;
  return out;
 },-side,true);
}

// Angular centres and widths follow the low inner corner, broad upper arch
// and short upsweep at the temple. Both canthi stay attached to the skull.
Point lid(float a,float b,int side,int up){
 float s=side;
 float t=-cosf(PI*a),q=sqrtf(max(0.f,1-t*t));
 float width=powf(q,1.19f)*(1-.125f*t);
 float middle=k(t,{{-1,-.442f},{-.84f,-.232f},{-.5f,-.071f},{0,.014f},
                   {.39f,.091f},{.72f,.199f},{1,.354f}});
 float theta=middle+up*.378f*width;
 float x0=.095f+.940f*t;
 float y0=sqrtf(sq(eyeR)-x0*x0)*sinf(theta);
 float d0=sqrtf(sq(eyeR)-x0*x0)*cosf(theta)-eyeR;
 // The leading edge turns inward, then rolls out over the eye. B is denser
 // at the wet line to keep that rounded section when the eyelid closes.
 float dist=.61f*b+.78f*b*b;
 float extend=dist-.026f*smooth(.0f,.042f,dist);
 float x=x0+extend*t*.83f;
 float y=y0+extend*(up*q+.118f*t);
 float lip=k(dist,{{0,-.027f},{.018f,.025f},{.04f,.055f},{.074f,.083f},
                   {.116f,.094f},{.211f,.088f},{.61f,.066f},{1.39f,.045f}});
 lip+=.012f*q*(up>0?1:0);
 float globe=sqrtf(max(.001f,sq(eyeR+lip)-x*x-y*y))-eyeR;
 float fold=d0-.178f+.204f*smooth(.031f,.219f,dist);
 float rim=orbit(x,y)-.06f-.47f*smooth(.78f,1.26f,dist);
 fold=mix(fold,rim,smooth(.173f,.72f,dist));
 float d=max(fold,globe)+.022f*sq(clamp1(1-fabs(fold-globe)/.088f));
 float tear=bell((t+1)/.235f),tail=bell((t-1)/.154f);
 float foldRoll=.084f*bell((dist-.352f)/.218f)-.016f*bell((dist-.201f)/.068f);
 d+=tear*foldRoll;
 float ripple=noise(V(x,y,d)*7.4f)+.42f*noise(V(x,y,d)*18.9f);
 d+=.009f*ripple*smooth(.08f,.25f,dist);
 V p=fromEye(s,x,y,d);
 Pelt coat=face(p);
 float mottling=noise(p*5.7f)*.65f+noise(p*15.3f)*.35f;
 float dark=(up<0?.185f:.094f)+.201f*tear+.071f*tail+.053f*mottling;
 float fur=smooth(dark-.016f,dark+.114f,dist);
 float soft=smooth(dark-.035f,dark+.274f,dist);
 V line=mix(V(32,24,22),V(52,45,43),up<0?.82f:.06f);
 line=mix(line,V(37,29,26),.69f*tear);
 line*=1+.22f*mottling+.056f*ripple;
 float film=bell((dist-.131f+.021f*mottling)/.033f);
 float drop=tear*bell((dist-.269f)/.047f);
 line+=V(61,67,70)*(film*(up<0?.30f+.225f*tail:.06f)+1.07f*drop)*(.76f+.40f*ripple);
 V tint=mix(V(132,67,36),V(162,87,44),up>0?.51f:.92f);
 tint*=.98f+.135f*mottling+.085f*noise(p*2.15f);
 tint*=1-.22f*tear-.13f*tail;
 tint=mix(tint,coat.color,smooth(.30f,.74f,dist));
 V c=mix(line,tint,soft);
 coat.fur.length=mix(.077f+.147f*smooth(.095f,.47f,dist),coat.fur.length,smooth(.32f,.73f,dist))*fur;
 V flow=eyeAcross(s)*(.83f+.20f*mottling)+eyeUp()*(up*.67f+.17f*t);
 coat.fur.dir=mix(flow,coat.fur.dir,smooth(.14f,.66f,dist));
 coat.fur.density=mix(2.31f,coat.fur.density,smooth(.11f,.67f,dist));
 coat.fur.silver*=smooth(.13f,.47f,dist);
 if(up>0){
  float edge=bell((dist-.127f)/.047f)*smooth(-.94f,-.38f,t);
  coat.fur.length+=edge*(.053f+.056f*smooth(-.32f,.43f,ripple));
  coat.fur.dir+=edge*(1.31f*eyeFront(s)-.37f*eyeUp());
  coat.fur.lift+=edge*.29f;
 }
 float sweep=.188f*sq(max(t,0.f));
 float weight=min(1.f,width*(up>0?1.012f-sweep:.982f+sweep*1.15f));
 weight*=1-smooth(.095f,.92f,dist);
 int joint=up>0?(side>0?LidUL:LidUR):(side>0?LidLL:LidLR);
 float ao=mix(.90f,coat.ao,smooth(.16f,.69f,dist));
 return Point(p,c,Skin(Skull,joint,weight),dist<.083f?Rim:Coat,coat.fur,ao);
}
} // namespace ocular

void eyes(){
 label="Eyes";
 for(int side:{-1,1}){
  ocular::globe(side);
  for(int up:{1,-1}){
   patch(84,39,[&](float a,float b){return ocular::lid(a,b,side,up);},side*up);
  }
 }
}
