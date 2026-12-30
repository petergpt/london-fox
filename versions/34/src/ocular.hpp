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
 float pupil=sqrtf(sq(x/.279f)+sq(y/.352f))+.013f*ray;
 float fringe=bell((pupil-1.34f-.073f*ray)/.155f);
 float flecks=noise({x*16,y*16,17*side});
 V umber=mix(V(77,49,37),V(111,79,58),.42f+.32f*ray+.29f*fine+.28f*flecks);
 umber=mix(umber,V(112,80,59),fringe*(.44f+.29f*fine));
 // The exposed lower crescent is cooler on the fox's left.
 umber=umber*V(.97f-.065f*side,1-.035f*side,1.107f);
 umber*=1+.075f*ray-.092f*bell((pupil-1.27f-.137f*ray)/.083f);
 umber*=.39f+.68f*smooth(.19f,-.36f,y);
 umber*=1-.15f*smooth(.55f,.69f,r);
 V pit=mix(V(24,22,21),V(35,30,27),smooth(.05f,-.27f,y));
 V c=mix(pit,umber,smooth(.78f,1.21f,pupil));
 c=mix(c,V(22,18,18),smooth(.55f,.70f,r));
 float inner=smooth(-.57f,-.82f,x)*smooth(.068f,-.26f,y);
 c=mix(c,V(43,31,30)*(1+.072f*flecks),inner);
 // The outer crescent of sclera appears briefly on the leading glance.
 float crescent=smooth(.968f,1.093f,x)*bell(y/.64f);
 return mix(c,V(225,212,189),crescent);
}

// Retain the measured pivots and gaze axes. The contact surface and the
// lid margins share the same radius all the way through a blink.
constexpr float globeScale=1.069f;
void globe(int side){
 float s=side;
 V axis=norm(eyeFront(s)-eyeAcross(s)*.011f+eyeUp()*.021f);
 V u=norm(proj(eyeAcross(s),axis)),v=norm(proj(proj(eyeUp(),axis),u));
 int joint=side>0?GlobeL:GlobeR;
 patch(144,54,[&](float a,float b){
  float phi=tau*a;
  float angle=k(b,{{0,.00015f},{.16f,.173f},{.31f,.269f},{.63f,.548f},
                   {.76f,.84f},{.89f,1.39f},{1,PI-.00015f}});
  V normal=axis*cosf(angle)+(u*cosf(phi)+v*sinf(phi))*sinf(angle);
  V c=angle<1.54f?pigment(phi,eyeR*sinf(angle),s):V(25,19,17);
  Point out(eyeCenter(s)+normal*(eyeR*globeScale),c,joint,Cornea);
  out.n=normal;
  return out;
 },-side,true);
}

// Match ocular_pose.py in isolated head studies. In the animated build,
// each side uses the independent measured blink track for that eye.
Mat lidRotation(float s,int up,float blink,float snarl){
 Mat basis=eyeFlat*ry(s*32.684f);
 blink=clamp1(blink+.032f*smooth(.65f,.90f,blink)*(1-smooth(.91f,1.f,blink)));
 float settle=(s<0?3.25f:-1.7f)*sq(snarl)*smooth(.50f,.93f,blink);
 float rest=(up>0?-2.3f-.55f*s:2.35f+.78f*s)*(1-smooth(.10f,.70f,blink));
 return basis*rz(s*20.5f*snarl*blink)*rx(blink*(up>0?34.4f:-19.9f)+settle+rest)*basis.transpose();
}

// Low inner corner, slightly flatter upper arch, narrow fold at the temple.
// Each margin leaves the same inner canthus and rejoins the same outer fold.
Point lid(float a,float b,int side,int up){
 float s=side;
 float t=-cosf(PI*a),q=sqrtf(max(0.f,1-t*t));
 float width=powf(q,1.038f)*(1-.019f*t);
 float middle=k(t,{{-1,-.731f},{-.938f,-.418f},{-.75f,-.155f},{-.5f,-.06f},
                   {0,-.013f},{.39f,.019f},{.72f,.096f},{1,.235f}});
 // A low, broad nasal corner curves under the iris before the duct.
 float hollow=bell((t+.615f)/.302f);
 float temple=smooth(.25f,.97f,t);
 float x0=.072f+.977f*t+.135f*bell((1+t)/.195f)-.025f*hollow-.023f*bell((1-t)/.188f);
 x0+=.032f*temple;
 // Roll the inner corner back into the nasal wall. Both lids leave
 // the same point and the effect dies away before reaching the brow.
 float dist=.61f*b+.78f*b*b;
 float openFold=1-smooth(.10f,.48f,dist);
 float archBias=side<0?1.f:.48f;
 x0+=.060f*bell((t+1)/.26f)*openFold;
 float radius=sqrtf(sq(eyeR)-x0*x0);
 float shelf=smooth(-.48f,-.83f,t);
 float lowAngle=asinf((-.609f+.031f*expf(-q/.16f)+.098f*openFold*expf(-q/.39f))/radius);
 middle=mix(middle-.042f*hollow,lowAngle+.430f*width,shelf);
 float theta=middle+up*.430f*width+(.037f-.019f*s)*temple;
 // A flatter arch over the right pupil, with the lower margin rising
 // a little sooner toward the temple. Preserve the full central ledge.
 float turn=up>0?-.066f*bell((t-.118f)/.526f)+.031f*bell((t+.62f)/.29f)
                :.045f*bell((t-.58f)/.283f);
 theta+=archBias*width*turn*openFold;
 if(side>0){
  float taper=up>0?-.047f*bell((t+.04f)/.427f)+.019f*bell((t-.731f)/.28f)
                  :.023f*bell((t-.25f)/.507f);
  theta+=width*taper*openFold;
 }
 float y0=radius*sinf(theta);
 float d0=radius*cosf(theta)-eyeR;
 // The leading edge turns inward, then rolls out over the eye. B is denser
 // at the wet line to keep that rounded section when the eyelid closes.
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
 // Both folds project ahead of the globe, especially in profile. Keep the
 // deep contact edge on the sphere so lid travel still seals the aperture.
 float tear=bell((t+1)/.243f),tail=bell((t-1)/.258f);
 float roll=smooth(.015f,.192f,dist)*(1-smooth(.215f,.772f,dist));
 float duct=smooth(.045f,.274f,dist)*(1-smooth(.344f,.85f,dist));
 // Recess the duct against the nasal wall. The temporal fold rises a
 // little higher on the right, as seen in the three-quarter portrait.
 float foldRoll=.131f*bell((dist-.409f)/.277f)-.024f*bell((dist-.214f)/.101f);
 x+=.042f*roll*tail-(.063f+.049f*s)*duct*tear;
 y+=(.091f-.067f*s)*roll*tail-(.038f+.019f*s)*duct*tear;
 y-=.019f*shelf*roll;
 // Cushion the return from the folded temple to the cheek. The wet
 // margin and the lid travel remain on their original contact arcs.
 float arch=tail*smooth(.19f,.52f,dist)*(1-smooth(.59f,.99f,dist))*(.88f+.12f*s);
 d+=tear*(foldRoll+.108f*duct)+tail*(.218f*roll)+.141f*arch;
 float ripple=noise(V(x,y,d)*7.4f)+.42f*noise(V(x,y,d)*18.9f);
 d+=.009f*ripple*smooth(.08f,.25f,dist);
 V p=fromEye(s,x,y,d);
 // Follow the globe even where the upper lid folds back toward it.
 // Fade into the existing brow only after the skin clears the sphere.
 V radial=p-eyeCenter(s);
 p+=radial*((globeScale-1)*(1-smooth(eyeR+.127f,eyeR+.55f,len(radial))));
 // The outer fold rolls over the globe beside the temple. The lower
 // nasal shelf extends forward to the root of the muzzle.
 if(side>0){
  float ridge=smooth(.014f,.261f,dist)*(1-smooth(.273f,.836f,dist));
  float lead=.164f*bell((t+.805f)/.423f)+.136f*smooth(-.195f,.421f,t);
  if(up<0)lead+=.067f*q*bell((t-.320f)/.361f);
  float rise=.034f*bell((t-.405f)/.531f)+.047f*tail+.063f*shelf;
  p+=eyeFlat*V(0,rise*ridge,lead*ridge);
 }
 // Give the outer pad of the upper fold room for a short coat even
 // when folded against the globe. The aperture and the wet edge stay
 // unchanged. Carry both roots and normals with this surface.
 if(up>0){
  const float shield=bell((dist-.483f)/.157f)*bell((t+.146f)/.558f)*
                     smooth(.21f,.38f,dist)*smooth(.84f,.65f,dist)*
                     smooth(.92f,.71f,fabsf(t));
  p+=norm(radial)*shield*(side<0?.049f:.031f);
 }
 Pelt coat=face(p);
 float mottling=noise(p*5.7f)*.65f+noise(p*15.3f)*.35f;
 float high=up>0?smooth(-.61f,.41f,t):0;
 float dark=(up<0?.223f:.108f)+.180f*tear+.012f*tail+.058f*mottling;
 dark+=(.067f-.062f*s)*high;
 if(up<0)dark+=.032f*bell((t+.46f)/.43f)-.073f*tear-.068f*tail;
 if(up>0)dark-=.044f*archBias*high;
 else if(side<0)dark+=.029f*bell((t-.04f)/.89f);
 float nasal=smooth(-.29f,-.82f,t);
 if(side>0)dark+=.011f*nasal;
 float fur=smooth(dark-.065f,dark+.135f,dist);
 float soft=up>0?smooth(dark-.043f,dark+.241f,dist):smooth(dark-.072f,dark+.199f,dist);
 float pale=smooth(-.57f,.70f,t+.74f*mottling);
 V line=mix(V(31,23,22),V(86,75,68),up<0?.208f+.46f*pale:.082f);
 line=mix(line,V(47,37,35),.86f*tear);
 if(up<0)line=mix(line,V(81,69,60),.54f*nasal);
 line=mix(line,V(68,50,40),.78f*tail);
 line*=1+.22f*mottling+.056f*ripple;
 if(side>0 && up<0){
  float bead=bell((dist-.172f+.016f*ripple)/.038f)*bell((t-.342f)/.297f);
  line+=V(19,19,18)*(bead*(1+.32f*ripple));
 }
 float film=bell((dist-.196f+.028f*mottling)/.041f);
 float drop=tear*bell((dist-.251f+.028f*ripple)/.060f);
 if(up<0)drop+=2.15f*nasal*bell((dist-.146f+.011f*ripple)/.039f);
 line+=V(66,72,77)*(film*(up<0?.12f+.36f*pale:.015f)+.213f*drop)*(.63f+.44f*ripple)*(1-.87f*tail);
 // The right lower lid shows a darker seam and a narrow pale rim.
 if(up<0 && side<0){
  float bead=bell((dist-.196f+.013f*ripple)/.031f);
  line*=1-.215f*(1-smooth(.09f,.16f,dist));
  line+=V(20,20,16)*(bead*(.90f+.25f*ripple)*smooth(-.23f,.48f,t)*(1-tail));
 }
 float corner=tear*bell((dist-.145f)/.065f)*bell(q/.37f);
 line+=V(25,23,21)*(corner*(.81f+.30f*ripple));
 V tint=mix(V(132,67,36),V(162,87,44),up>0?.51f:.92f);
 tint=mix(tint,V(133,91,71),.54f*tear);
 tint*=.98f+.135f*mottling+.085f*noise(p*2.15f);
 tint*=1-.22f*tear-.13f*tail;
 tint=mix(tint,coat.color,smooth(.30f,.74f,dist));
 V c=mix(line,tint,soft);
 float bridge=tear*smooth(.163f,.462f,dist)*(1-smooth(.51f,.79f,dist));
 c=mix(c,V(152,108,81)*(1+.148f*mottling),bridge*(.60f-.10f*s));
 if(up>0)c*=1-.315f*smooth(-.155f,-.72f,t)*smooth(.071f,.22f,dist)*(1-smooth(.41f,.70f,dist));
 // The dark fur continues beyond the wet temporal corner.
 float wing=smooth(.38f,.89f,t)*(1-smooth(.25f,.67f,dist));
 c=mix(c,V(40,30,28)*(1+.21f*mottling),wing*(up>0?.61f:.34f));
 if(side>0){
  float haze=nasal*smooth(.085f,.374f,dist)*(1-smooth(.4f,.74f,dist));
  c=mix(c,V(71,56,49)*(1+.27f*mottling),haze*.71f);
 }
 coat.fur.length=mix(.099f+.183f*smooth(.074f,.44f,dist),coat.fur.length,smooth(.28f,.73f,dist))*fur;
 V flow=eyeAcross(s)*(.91f+.20f*mottling)+eyeUp()*(up*.34f+.24f*t+.29f*ripple);
 coat.fur.dir=mix(flow,coat.fur.dir,smooth(.14f,.66f,dist));
 coat.fur.density=mix(2.85f,coat.fur.density,smooth(.20f,.67f,dist));
 // Taper fine hairs away from the glabrous edge of the nasal fold.
 float taper=nasal*(1-smooth(.262f,.552f,dist));
 coat.fur.length*=1-.985f*taper;
 coat.fur.dir+=eyeUp()*(taper*up*.72f)-eyeAcross(s)*(1.32f*taper);
 coat.fur.silver*=smooth(.16f,.54f,dist)*(1-taper);
 // A narrow fan of short fibres sweeps back along the orbital arch.
 float fan=smooth(.31f,.78f,t)*smooth(.105f,.29f,dist)*(1-smooth(.49f,.88f,dist));
 coat.fur.length+=.113f*arch;
 if(up<0){
  float edge=bell((dist-.20f)/.071f)*(1-.88f*tear-tail);
  coat.fur.length+=.078f*edge;
  coat.fur.lift+=.159f*edge;
  coat.fur.dir+=edge*(.49f*eyeFront(s)-.24f*eyeUp());
 }
 coat.fur.dir=mix(coat.fur.dir,eyeAcross(s)+eyeUp()*(.14f+.16f*ripple),fan*.89f);
 coat.fur.lift*=1-.49f*fan;
 coat.fur.silver*=1-.73f*fan;
 if(up>0){
  float edge=bell((dist-.14f)/.045f)*smooth(-.75f,-.28f,t)*(1-.87f*tail);
  coat.fur.length+=edge*(.034f+.061f*smooth(-.32f,.43f,ripple));
  coat.fur.dir+=edge*(1.11f*eyeFront(s)-.84f*eyeUp());
  coat.fur.lift+=edge*.29f;
 }
 float sweep=.176f*max(t,0.f);
 float influence=1-smooth(.102f,.92f,dist);
 float weight=min(1.f,width*(up>0?1.012f-sweep:.988f+sweep*1.48f));
 float lift=min(1-weight,.89f*(1-width)*smooth(.32f,.925f,t))*(1-.50f*roll*tail);
 int upper=side>0?LidUL:LidUR,lower=side>0?LidLL:LidLR;
 Skin skin=up>0?Skin(Skull,upper,lower,influence*weight,influence*lift)
               :Skin(Skull,lower,influence*(weight+lift));
 float ao=mix(.956f,coat.ao,smooth(.16f,.69f,dist));
 return Point(p,c,skin,dist<.055f?Rim:Coat,coat.fur,ao);
}
} // namespace ocular

void eyes(){
 label="Eyes";
 for(int side:{-1,1}){
  ocular::globe(side);
  for(int up:{1,-1}){
   int first=pts.size();
   patch(84,39,[&](float a,float b){return ocular::lid(a,b,side,up);},side*up);
   // The outer fur lies across both sides of the fold. Its support
   // follows the broad socket, softening the ridge between the charts.
   for(int j=1;j<39;j++)for(int i=0;i<=84;i++){
    float b=j/39.f,dist=.61f*b+.78f*b*b,t=-cosf(PI*i/84.f);
    float join=(up>0?.86f*smooth(.49f,.92f,t):.94f*smooth(.23f,.66f,t))+.56f*smooth(-.51f,-.88f,t);
    join*=smooth(.046f,.162f,dist)*(1-smooth(.55f,.86f,dist));
    if(join==0)continue;
    auto &v=pts[first+85*j+i];
    auto g=uvEye(v.p,side);
    V support=norm(eyeFront(side)+.14f*g.u*eyeAcross(side)+.28f*g.v*eyeUp());
    v.n=norm(mix(v.n,support,join));
   }
  }
 }
}
