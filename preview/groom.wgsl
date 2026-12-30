// London Fox. Skinning, light transport and hair ribbons operate in the same world.
// Axis lengths and shadow bias in cm. Vertex and strand pigment is sRGB.
// All lighting, visibility combination and temporal integration in linear RGB.
struct SkyView {
    U: vec4f,
    V: vec4f,
    L: vec4f,
}
struct Scene {
    X: vec4f, Y: vec4f, Z: vec4f,  // camera rows and film resolve strength in X.w
    aim: vec4f,                    // optical target and pixels / cm at target
    size: vec4f,                   // viewport, normalised principal point offset
    style: vec4f,                  // background, surface, low latency, ribbon steps
    counts: vec4f,                 // vertices, hairs, diameter scale, cone angle
    origin: vec4f,                 // centre of the shadow volume and inverse span
    sky: array<SkyView,3>,
    gaze: vec4f,                   // brow axis, world body present
    phase: vec4f,                  // jitter X/Y, exposure index, absolute frame
    base: vec4f,                   // skull bind position, perspective distance
    feet: array<vec4f,4>,          // paw centres, clearance relative to support
    shapes: array<vec4f,4>,          // breast, hip, brush centre, brush tip
    look: vec4f,                   // exposure, extinction, export alpha, grain
    volume: vec4f,                 // field corner and cells per cm
    lens: vec4f,                   // sampled pupil XY, focus plane Z, distance
    woods: vec4f,                  // recorded view and foreground enabled
    sweep: vec4f,                  // floor gradients, height at origin, pupil radius
    pads: array<vec4f,20>,         // heel and four digital pads per paw
    oral: vec4f,                   // upper arcade reference in the bind pose
    pawLoad: vec4f,                // FL FR HL HR, positive for recoil
}
struct Surface {
    P: vec4f,                      // skinned location, part ID
    N: vec4f,                      // deformed normal, occlusion
    C: vec4f,                      // sRGB pigment and brow correction
}
struct Lock {
    P: vec4f,                      // root and radius factor
    D: vec4f,                      // tip vector and stochastic coverage seed
    B: vec4f,                      // quadratic bend and contrast
    A: vec4f,                      // lit base
    T: vec4f,                      // lit guard
}
@group(0) @binding(0) var<uniform> g: Scene;
@group(0) @binding(1) var<uniform> bones: array<vec4f,768>;
@group(0) @binding(2) var<storage,read> data: array<u32>;
@group(0) @binding(3) var<storage,read_write> updateSurf: array<Surface>;
@group(0) @binding(4) var<storage,read> skin: array<Surface>;
@group(0) @binding(5) var distances: texture_depth_2d_array;
@group(0) @binding(6) var less: sampler_comparison;
@group(0) @binding(7) var<storage,read_write> updateLocks: array<Lock>;
@group(0) @binding(8) var<storage,read> fibres: array<Lock>;
@group(0) @binding(9) var hdr: texture_2d<f32>;
@group(0) @binding(10) var history: texture_2d<f32>;
fn sq(x:f32)->f32{return x*x;}
fn sat(x:f32)->f32{return clamp(x,0.,1.);}
fn unit(v:vec3f)->vec3f{return v*inverseSqrt(max(.0000001,dot(v,v)));}
fn lum(v:vec3f)->f32{return dot(v,vec3f(.2126,.7152,.0722));}
fn linear(c:vec3f)->vec3f{return select(c/12.92,pow(max(vec3f(0.),(c+.055)/1.055),vec3f(2.4)),c>vec3f(.04045));}
fn display(c:vec3f)->vec3f{return select(c*12.92,1.055*pow(max(vec3f(0.),c),vec3f(1./2.4))-.055,c>vec3f(.0031308));}
fn hash(x:u32)->u32 {
    var y=x; y = (y^(y>>16u))*0x7feb352du; y = (y^(y>>15u))*0x846ca68bu;
    return y^(y>>16u);
}
fn fraction(x:u32)->f32{return f32(hash(x)>>8u)*(.00000005960464477539);}
fn byte4(v:u32)->vec4u{return (vec4u(v)>>vec4u(0,8,16,24))&vec4u(255u);}
fn dual(v:u32)->vec2f{return vec2f(vec2i(bitcast<i32>(v<<16u)>>16u,bitcast<i32>(v)>>16u));}
fn joint(k:u32)->mat3x4f{
    let j=k*3u;
    return mat3x4f(bones[j],bones[j+1u],bones[j+2u]);
}
fn blendRig(indices:u32,weights:u32)->mat3x4f{
    let joints=byte4(indices);
    let w=unpack4x8unorm(weights);
    let s=w / max(.0001,dot(w,vec4f(1.)));
    var m=joint(joints.x)*s.x;
    if(w.y>0.){m+=joint(joints.y)*s.y;}
    if(w.z>0.){m+=joint(joints.z)*s.z;}
    if(w.w>0.){m+=joint(joints.w)*s.w;}
    return m;
}
// Same static bicubic field as the pad solver. Coordinates in world cm.
@group(0) @binding(20) var<storage,read> bed:array<f32>;
fn bedBasis(t:f32)->vec4f{
    let u=1.-t;
    return vec4f(u*u*u,4.-3.*t*t*(2.-t),4.-3.*u*u*(2.-u),t*t*t)/6.;
}
fn bedHeight(xz:vec2f)->f32{
    let q=(xz+vec2f(28.,18.))*.5;
    let p=vec2i(floor(q))-1;
    let x=bedBasis(fract(q.x));
    let z=bedBasis(fract(q.y));
    let a=clamp(p.x+vec4i(0,1,2,3),vec4i(0),vec4i(33));
    var h=0.;
    for(var i=0;i<4;i++){
        let j=34*clamp(p.y+i,0,59);
        h+=z[i]*dot(x,vec4f(bed[j+a.x],bed[j+a.y],bed[j+a.z],bed[j+a.w]));
    }
    return h;
}
// Shortening between the shoulder and carpus rounds the caudal
// flexors. The straight foreleg loads a slimmer, medial tendon.
// Follow both shapes on the skin, its attached coat and its shadow.
fn forearm(p:vec3f)->vec3f{
    let side=abs(p.x);
    if(p.y<=4.55 || p.y>=16.65 || side<=2.5 || side>=7.78 || p.z<=8.7 || p.z>=18.9){
        return p;
    }
    let s=sign(p.x);
    let right=p.x<0.;
    let arm=vec4f(s*5.05,26.55,16.9,1.)*joint(select(26u,32u,right));
    let elbow=vec4f(s*5.2,17.53,11.52,1.)*joint(select(27u,33u,right));
    let wrist=vec4f(s*4.62,4.58,15.87,1.)*joint(select(28u,34u,right));
    let other=vec4f(-s*4.62,4.58,15.87,1.)*joint(select(34u,28u,right));
    let gap=smoothstep(3.95,5.95,distance(wrist,other));
    let flex=1.-smoothstep(19.17,21.6,distance(arm,wrist));
    let hip=vec4f(0.,31.3,-16.7,1.)*joint(1u);
    let chest=vec4f(0.,29.18,12.,1.)*joint(4u);
    let load=smoothstep(21.82,23.30,arm.y-wrist.y)*smoothstep(11.48,13.23,elbow.y-wrist.y);
    let brace=load*smoothstep(-4.,1.4,chest.y-hip.y);
    let x=side-(4.45+.048*p.y);
    let z=p.z-(17.05-.268*p.y);
    let window=smoothstep(4.55,7.78,p.y)*(1.-smoothstep(10.05,16.65,p.y))
        *smoothstep(2.5,3.22,side)*(1.-smoothstep(7.12,7.78,side))
        *smoothstep(8.7,10.27,p.z)*(1.-smoothstep(17.63,18.9,p.z));
    let dz=z*inverseSqrt(.65+z*z);
    let radial=x*inverseSqrt(.62+x*x);
    let medial=smoothstep(.06,1.28,-x);
    let reach=flex*(.72+.28*gap);
    let rear=reach*(.426*dz-.019*dz*dz);
    let innermost=select(.078,.179,right);
    let across=.031*reach*radial+brace*(.01*radial-innermost*medial);
    return p+vec3f(s*across,.304*rear,rear)*window;
}
// Unload the pressed paw in bind space, before blending the wrist,
// foot and toe bones. The same root map drives hair and extinction.
fn unloadPaw(p:vec3f)->vec3f{
    if(g.gaze.w>.5 && p.y>4.55){return forearm(p);}
    if(g.gaze.w<.5 || p.y<=.86 || p.y>=4.21){return p;}
    let hind=p.z<0.;
    let width=select(1.,.91,hind);
    let x=(abs(p.x)-select(4.55,5.,hind))/width;
    let z=p.z-select(17.,-19.78,hind);
    if(abs(x)>=2.27 || z<=-1.51 || z>=3.64){return p;}
    let k=select(0u,2u,hind)+select(0u,1u,p.x<0.);
    let release=g.pawLoad[k];
    if(release==0.){return p;}
    let medial=1.-smoothstep(.67,.99,-x)*smoothstep(2.79,3.49,p.y);
    let amount=release*select(1.,.79,hind)*medial*(1.-smoothstep(1.68,2.27,abs(x)));
    let outer=smoothstep(.69,1.22,abs(x));
    let tip=z+.48*outer+.065*x;
    let toe=smoothstep(.86,1.57,p.y)*(1.-smoothstep(2.47,3.26,p.y))*
        smoothstep(.91,2.34,z)*(1.-smoothstep(2.56,3.56,tip));
    let arch=smoothstep(1.33,2.54,p.y)*(1.-smoothstep(3.28,4.21,p.y))*
        smoothstep(-1.51,-.28,z)*(1.-smoothstep(.83,2.13,z));
    let close=-sign(p.x)*width*.096*x*inverseSqrt(.095+x*x)*toe;
    return p+amount*vec3f(close,.111*toe+.151*arch,.059*arch-.031*toe);
}
fn compliance(y:f32,r:f32)->f32{
    let s=clamp(y+r,0.,2.*r);
    return max(y-r,0.)+.25*s*s/r;
}
fn arcEstimate(d:vec3f,b:vec3f)->f32{
    let a=1.15470054*b;
    return .5*(length(d+a)+length(d-a));
}
// The silver guards part at the front of the folded right stifle.
// The first two columns carry the same curved guide into extinction
// and colour. The others hold the transverse slope, transmission
// through the compressed pile and exposed fraction of the inner tips.
fn calfRipple(p:vec3f,free:mat2x3f,a:u32,m:mat3x4f,id:u32)->mat4x3f{
    let d=free[0];let b=free[1];
    let rest=mat4x3f(d,b,vec3f(0.),vec3f(1.,0.,0.));
    if(g.gaze.w<.5 || p.x>=-3.25 || p.x<=-8.34 || p.y<=16.3 || p.y>=25.4 || p.z>=-6.4 || p.z<=-14.8){return rest;}
    let hip=(vec4f(0.,31.3,-16.7,1.)*joint(1u)).y;
    let knee=(vec4f(-5.48,21.84,-9.46,1.)*joint(43u)).y;
    let heel=(vec4f(-5.45,10.98,-20.85,1.)*joint(44u)).y;
    let chest=(vec4f(0.,29.18,12.,1.)*joint(4u)).y;
    // A high chest separates the sit from a tucked leg during a stride.
    let press=smoothstep(1.,5.,chest-hip)*(1.-smoothstep(7.5,21.9,hip-heel))*smoothstep(-10.,-8.,knee-hip);
    if(press<.0001){return rest;}
    let n=unit(unpack4x8snorm(data[a+5u]).xyz);
    let weight=press*smoothstep(3.25,4.26,-p.x)*(1.-smoothstep(7.28,8.34,-p.x))
        *smoothstep(16.3,18.96,p.y)*(1.-smoothstep(22.79,25.4,p.y))
        *smoothstep(6.4,7.79,-p.z)*(1.-smoothstep(11.34,14.8,-p.z))*smoothstep(.045,.48,n.z);
    let tang=d-n*dot(n,d);
    let span=length(tang);
    if(weight<.0001 || span<.075){return rest;}
    let along=tang/span;
    let side=cross(n,along);
    let flick=fraction(id*9u+366u)*2.-1.;
    let q=p+.36*d+.27*b;
    let group=clamp(3.18*(padNoise(q*vec3f(2.88,2.12,2.67))-.5),-1.,1.);
    let tip=clamp(3.72*(padNoise(q*vec3f(6.46,4.1,5.31))-.5),-1.,1.);
    // Let the stifle open over the full extension of the lower leg.
    let load=smoothstep(22.68,25.01,chest-heel)*(1.-smoothstep(6.31,14.58,hip-heel));
    let pull=smoothstep(6.61,8.95,hip-heel)*(1.-smoothstep(7.79,12.86,hip-heel));
    let path=p.x+5.07+.179*load+.101*pull-.072*(p.y-20.)+.111*group+.056*tip+.041*flick;
    let inside=smoothstep(-.29,.31,path);
    let seam=exp(-sq(path/.54));
    let rim=exp(-sq((path+1.12)/.64));
    let edge=exp(-sq((p.x+7.21)/.48));
    let lower=smoothstep(17.12,20.51,p.y);
    let outside=exp(-sq((p.x+6.38)/.71));
    let guideAxis=vec3f(mix(-1.06,-.04,inside)+.22*group,-.881-.24*inside+.266*lower+.26*tip,-.27);
    let angle=atan2(dot(guideAxis,side),dot(guideAxis,along));
    let twist=weight*((.87-.7*rim*(1.-load)-.08*inside)*clamp(angle,-1.19,1.19)+.214*group+.138*tip+.076*flick);
    let u=cos(twist)*along+sin(twist)*side;
    let v=cos(twist)*side-sin(twist)*along;
    let bow=dot(b,along)*(u-along)+dot(b,side)*(v-side)
        +weight*v*min(1.,span)*(.087*group+.071*tip-.103*twist);
    let silver=smoothstep(.47,.78,unpack4x8unorm(data[a+6u]).g);
    let lock=p*vec3f(3.71,3.11,1.41);
    let flank=1.-smoothstep(6.82,7.94,-p.x);
    let tuft=padNoise(lock)-.5;
    let lift=weight*((-.078-.21*load)*seam+(.12+.56*(1.-load)*(2.*silver-1.))*rim-.423*edge*(2.*silver-1.)
             +flank*(.96*tuft+.104*inside)+.126*group+.107*tip+.062*flick);
    // Leave the bowed midpoint and tip outside the skin tangent.
    let gap=min(dot(n,d),dot(n,d+2.*b));
    let radius=length(d);
    let relief=clamp(lift,-min(.4*radius,max(0.,gap-.071)),min(.57,.42*radius));
    let delta=span*(u-along)+relief*n;
    let cap=min(1.,min(1.18,.91*radius)/max(.02,length(delta)));
    let end=d+cap*delta;
    let bend=b+cap*bow;
    // Recover length lost to the bend and cap any additional stretch.
    let posed=arcEstimate(vec4f(end,0.)*m,vec4f(bend,0.)*m);
    let limit=max(arcEstimate(d,b),arcEstimate(vec4f(d,0.)*m,vec4f(b,0.)*m));
    let keep=min(1.,limit/max(.000001,posed));
    // Transverse slope of the folded pile, evaluated in the root frame.
    let transverse=.46*mix(v,side,.39);
    let ripple=padNoise(lock-transverse)-padNoise(lock+transverse);
    let accent=.77*edge-.56*outside;
    let slope=3.48*ripple+.30*flick-2.26*path*seam-1.38*inside+accent
        +seam*(-.74+.13*load)+(.41*pull-.62*(1.-load))*rim-.57*(1.-lower)*rim;
    let change=v*(weight*flank*clamp(slope,-1.82,1.82));
    // Folded locks can share one cell in the extinction grid. Preserve
    // the original pigment, with less cover on the tips that rise free.
    let channel=smoothstep(18.24,20.67,p.y);
    let subpart=path+.053+.11*(.55-load)-.052*pull;
    let notch=exp(-sq(subpart/.48));
    let bunch=padNoise(p*vec3f(2.61,1.89,1.31)+vec3f(1.7,.33,.73));
    let depth=smoothstep(.461,.732,bunch+.15*group+.121*flick-.086*relief);
    let shade=weight*notch*(.15+.85*channel)*(.24+1.22*load+1.37*pull)*(.091+1.37*depth);
    let uncovered=smoothstep(-1.32,.26,path)*smoothstep(3.77,4.5,-p.x)
        *(1.-.63*smoothstep(20.64,23.69,p.y));
    let liftOut=weight*uncovered*(1.-.59*load-.39*pull)
        *smoothstep(-.28,.094,relief+.44*tuft+.31*(.5-bunch)+.11*flick);
    return mat4x3f(keep*end,keep*bend,change,vec3f(exp2(-shade),liftOut,0.));
}

// At full knee flexion, hair on the medial calf twists through the skin.
// Roll it around the stifle and part the free ends at the abdominal crease.
fn foldRun(p:vec3f,free:mat2x3f,a:u32,m:mat3x4f,id:u32)->mat2x3f{
    if(g.gaze.w<.5 || p.z>=-3.8 || p.z<=-20.6 || p.y<=12.2 || p.y>=26.2 || abs(p.x)>=9.6){return free;}
    let hip=(vec4f(0.,31.3,-16.7,1.)*joint(1u)).y;
    let knee=(vec4f(5.48,21.84,-9.46,1.)*joint(38u)).y;
    let heel=(vec4f(5.45,10.98,-20.85,1.)*joint(39u)).y;
    let press=(1.-smoothstep(6.28,17.5,hip-heel))*smoothstep(-9.,-3.2,knee-hip);
    if(press<.0001){return free;}
    let n=unit(unpack4x8snorm(data[a+5u]).xyz);
    let d=free[0];let b=free[1];
    let l=length(d);
    let calf=smoothstep(.92,2.64,p.x)*(1.-smoothstep(4.84,6.3,p.x))
        *smoothstep(14.26,17.21,p.y)*(1.-smoothstep(21.13,24.38,p.y))
        *smoothstep(7.32,9.87,-p.z)*(1.-smoothstep(14.13,17.73,-p.z))*smoothstep(.02,.52,-n.x);
    let hem=(1.-smoothstep(2.42,5.11,abs(p.x-.14)))
        *smoothstep(19.22,22.62,p.y)*(1.-smoothstep(24.38,26.2,p.y))
        *smoothstep(3.8,6.34,-p.z)*(1.-smoothstep(11.78,16.01,-p.z))*smoothstep(.04,.64,-n.y);
    let cuff=smoothstep(2.76,4.1,abs(p.x))*(1.-smoothstep(8.4,9.6,abs(p.x)))
        *smoothstep(12.2,14.31,p.y)*(1.-smoothstep(16.63,19.61,p.y))
        *smoothstep(11.43,14.28,-p.z)*(1.-smoothstep(18.14,20.6,-p.z));
    if(calf+cuff+hem<.0001){return free;}
    // Controls are in bind coordinates. Gravity and the axis of the rump
    // are carried into the same frame for both the opacity and colour passes.
    let lower=(m*vec3f(0.,-1.,0.)).xyz;
    let back=(m*(vec4f(0.,0.,-1.,0.)*joint(0u))).xyz;
    let flick=clamp(3.83*(padNoise((p+.41*d)*vec3f(2.33,1.69,3.19))-.5),-1.,1.);
    let seed=fraction(id*9u+365u)-.5;
    let wiggle=.23*flick+.11*seed;
    let loft=max((.69+.56*wiggle)*calf,(.67+.48*wiggle)*hem);
    let lowerRear=smoothstep(13.9,17.6,-p.z);
    let gather=max(cuff*(.47+.43*lowerRear+wiggle),calf*.21);
    let comb=calf*(.26+wiggle)+cuff*(.17+wiggle);
    let shift=n*(loft+.14*cuff)+lower*gather+back*comb;
    // Flatten the ends against the metatarsus without crossing their roots.
    let start=(vec4f(p,1.)*m).y-heel;
    let tip=start-dot(lower,d);
    let proposed=shift*min(1.22,.94*l);
    let stop=max(0.,dot(lower,proposed)-max(0.,tip+.28+.22*flick));
    let push=press*(proposed-stop*lower/max(.44,dot(lower,lower)));
    let curl=.119*push+.103*wiggle*calf*press*back*l;
    let gap=min(dot(n,d),dot(n,d+2.*b));
    let next=min(dot(n,d+push),dot(n,d+push+2.*(b+curl)));
    let delta=push+n*max(0.,min(.046,gap)-next);
    let cap=min(1.,min(.96*l,1.21)/max(.01,length(delta)));
    // The skinned lock can recover length lost as the limb folded, but it
    // should not become longer than its uncompressed arc on the standing leg.
    let end=d+cap*delta;
    let bend=b+cap*curl;
    let posed=arcEstimate(vec4f(end,0.)*m,vec4f(bend,0.)*m);
    let lengthScale=min(1.,arcEstimate(d,b)/max(.000001,posed));
    return mat2x3f(lengthScale*end,lengthScale*bend);
}

// The short brown flank and the silver sweep of the right thigh part
// as the femur extends. All sample positions are in the bind coat.
fn thighRun(p:vec3f,d:vec3f,b:vec3f,a:u32,id:u32)->mat2x3f{
    let free=mat2x3f(d,b);
    if(p.x>=-4.25||p.z>=-6.52||p.z<=-18.4||p.y<=20.4||p.y>=36.){return free;}
    let n=unit(unpack4x8snorm(data[a+5u]).xyz);
    if(n.x>-.24){return free;}
    let q=p+.61*d+.45*b;
    // The upper knee turns smoothly past the flank. The absolute height
    // of the knee reverses when a paw first comes off the ground.
    let hip=joint(1u);
    let shank=joint(43u);
    let thighPoint=vec4f(-5.4,25.,-10.6,1.);
    let loinPoint=vec4f(-5.4,30.,-9.7,1.);
    let femur=hip*(thighPoint*joint(42u)-thighPoint*hip);
    let flank=hip*(loinPoint*joint(2u)-loinPoint*hip);
    let knee=(hip*(vec4f(0.,1.,0.,0.)*shank)).z;
    let yaw=(hip*(vec4f(0.,0.,1.,0.)*shank)).x;
    let tilt=(hip*(vec4f(1.,0.,0.,0.)*shank)).y;
    let reach=smoothstep(-.782,-.326,knee)*(1.-smoothstep(1.7,3.53,flank.y));
    let unweight=smoothstep(1.18,2.48,flank.x)*(1.-smoothstep(1.13,1.62,flank.y));
    let roll=mix(smoothstep(-.144,.08,.86*yaw-.118*tilt+.015),1.,smoothstep(.36,.77,unweight));
    let bend=smoothstep(1.77,3.96,flank.y)*smoothstep(.45,2.08,-femur.y);
    // The overlying flank glides forward as it bears on the crossing
    // thigh. The knee can reverse direction before contact releases.
    let across=smoothstep(1.155,2.21,flank.x)*(1.-smoothstep(.04,.37,flank.z))
        *(1.-smoothstep(1.23,1.62,flank.y));
    let load=1.-smoothstep(.96,3.77,femur.x);
    let lowerSide=mix(-8.89,-7.42,load);
    let upperSide=mix(-10.37,-10.16,load);
    // At first extension the crown slides over the lateral thigh while
    // the hair below unfolds in the opposite direction.
    let rise=smoothstep(2.67,3.86,flank.y)*(1.-smoothstep(1.77,3.21,flank.x));
    let travel=smoothstep(-2.72,3.18,-femur.z);
    let opening=mix(smoothstep(.38,4.08,femur.y),smoothstep(-1.68,4.39,femur.y),rise);
    let pressure=mix((1.-.835*unweight)*(1.-opening),.879+.087*load,across);
    let low=mix(-11.34+(.98+1.03*roll)*reach-1.46*bend,-10.48-2.39*travel,rise);
    let highZ=mix(-14.15+(1.22+2.23*roll)*reach+.44*bend,-12.11-2.26*travel,rise);
    let lowerZ=mix(low,lowerSide,across);
    let upperZ=mix(highZ,upperSide,across);
    let carry=mix(reach,.89+.11*load,across);
    let pull=max(across,rise);
    // Slope from the lower hollow (27 cm) to its upper edge (31 cm).
    // The grouping, unlike the pressure above, stays in the root frame.
    let slope=(upperZ-lowerZ)*.25;
    let seed=2.*fraction(id*9u+364u)-1.;
    let sway=clamp(3.12*(padNoise(p*.74)-.5),-1.,1.);
    let cluster=clamp(3.42*(padNoise(q*vec3f(2.13,1.65,3.76))-.5),-1.,1.);
    let lock=clamp(3.91*(padNoise(q*vec3f(5.48,3.91,7.13))-.5),-1.,1.);
    let r=q.z-lowerZ-(q.y-27.)*slope+.12*sway+.04*seed+.059*lock+.069*cluster;
    // The loose guards can comb across the front shelf, but the
    // shorter hairs of the waist are free below this fold.
    let lip=across*smoothstep(25.4,27.12,p.y)*(1.-smoothstep(30.47,32.6,p.y))
        *smoothstep(.41,.72,-n.x);
    let widthMask=mix(smoothstep(8.,8.62,-p.z),smoothstep(6.52,7.16,-p.z),lip);
    let envelope=smoothstep(20.4,24.9,p.y)*(1.-smoothstep(32.5,36.,p.y))
        *widthMask*(1.-smoothstep(16.77,18.4,-p.z))
        *smoothstep(.24,.78,-n.x)*smoothstep(4.25,5.54-.72*lip,-p.x);
    let gate=envelope*(1.-smoothstep(2.17,4.1,abs(r)))*pressure;
    if(gate<.001){return free;}
    let tangent=d-n*dot(n,d);
    let span=length(tangent);
    if(span<.075){return free;}
    let along=tangent/span;
    let side=cross(n,along);
    let high=smoothstep(28.35,31.3,q.y);
    let ridge=gate*smoothstep(23.51,26.18,q.y)*(1.-smoothstep(32.83,35.2,q.y));
    let barrel=carry*(.65+.35*roll);
    let width=mix(1.08,2.04,carry)+.55*rise+high*(.57+.40*barrel);
    let path=.29-high*(.61+.37*roll);
    let present=1.-smoothstep(.51,1.62,r);
    let wrap=mix(.19,.46,pull);
    let weight=ridge*exp(-sq((r-path)/(width+.23*pull)))*(wrap+(1.-wrap)*present);
    let guideAxis=vec3f(-.065,-.96,.113+.706*high+.21*sway+.22*cluster+.13*lock+.13*seed);
    let angle=atan2(dot(guideAxis,side),dot(guideAxis,along));
    let steer=mix(.255+.769*carry+.416*bend+high*(.342-.212*carry),.928+.12*high,rise);
    // Offset the fixed angle. Reprojecting a moving target would let a
    // root facing away from the guide swap to the opposite turn.
    let rake=rise*(.584-.466*high-.311*travel)-across*(.04+.34*high+.24*load*(1.-high));
    let twist=weight*(steer*clamp(angle+rake,-1.69,1.69)+.126*lock+.105*cluster);
    let c=cos(twist);
    let s=sin(twist);
    let u=along*c+side*s;
    let v=side*c-along*s;
    let bow=dot(b,along)*(u-along)+dot(b,side)*(v-side)
        +weight*v*min(1.24,span)*(.116*lock+.115*cluster-.094*twist);

    // Recompute the distance where the turned hairs cross the fold.
    // Measuring at their roots would make the hollow drift onto the flank.
    let shift=.61*span*(u-along)+.45*bow;
    let t=r+shift.z-shift.y*slope+.058*lock;
    let belt=gate*smoothstep(23.71,26.3,q.y)*(1.-smoothstep(30.15,33.65,q.y));
    let slit=belt*exp(-sq((t-.12*cluster)/.696));
    let rim=ridge*exp(-sq((t+1.20+.15*cluster)/.687));
    let crest=belt*exp(-sq((t-1.13)/.969));
    let stripe=ridge*exp(-sq((t+2.09-.23*cluster)/.615));
    let pigment=unpack4x8unorm(data[a+6u]).rgb;
    let pale=smoothstep(.354,.727,pigment.y);
    let tuft=gate*exp(-sq((t+.35)/2.18))*smoothstep(24.81,26.7,q.y);
    let rear=gate*smoothstep(.8,1.55,-t)*(1.-smoothstep(2.71,3.84,-t));
    let warm=smoothstep(.189,.377,pigment.x-pigment.z);
    // A few silver guards lie over the copper inner coat. Vary which
    // existing shafts clear their neighbours without switching dyes.
    let copper=.224*crest*(2.*warm-1.)-.117*rim*(2.*warm-1.);
    let part=crest*(.232*(1.-bend)-.381*carry*smoothstep(.56,1.12,roll));
    let lift=(.037-.826*pale)*slit
             +(.174+.134*carry*roll)*rim*(2.*pale-.91)
             +part*(2.*pale-1.)+.048*crest+copper
             -.118*stripe*(2.*pale-.68)-(.048+.097*(1.-carry))*rear*(2.*pale-1.)
             +tuft*(.297*cluster*(2.*pale-1.)+.11*lock+.043*seed);
    // Keep the two free controls outside the original skin tangent.
    let gap=min(dot(n,d),dot(n,d+2.*b));
    let radius=length(d);
    // Overlap existing silver tips above the copper layer behind the
    // cleft. Compression uncovers short, dark tips along its floor.
    let floorBand=1.-smoothstep(28.14,31.22,q.y);
    let raising=rise*travel;
    let holding=across*load;
    let settling=across*(1.-load);
    let exposed=pull*.174*rim+settling*(.579*crest+.19*rim+.068*tuft);
    let buried=holding*(.903*slit+.22*crest+.137*tuft)+raising*(.145*tuft+.128*rim+.49*slit)
        +settling*.41*slit;
    let stack=(2.*smoothstep(.24,.665,pigment.y)-1.)*(.81+.45*cluster+.21*lock+.17*sway)
        *(exposed-buried*floorBand);
    let relief=clamp(lift+stack,-min(.426*radius,max(0.,gap-.071)),min(.548,.38*radius));
    let lean=clamp(1.-.176*slit+.081*rim+weight*(.071+.056*lock)+tuft*(.115*cluster+.078*seed),.757,1.255);
    // Friction separates the longer pale guards above the short,
    // compressed inner layer. Keep the movement tangent to the skin.
    let parting=clamp(1.53*t-.17*cluster,-1.,1.)*(pale-.42);
    let drag=pull*(.6*slit*parting+.19*tuft*(.43*lock+.26*cluster));
    let delta=span*(lean*u-along+drag*v)+relief*n;
    let clearance=.5*max(0.,dot(n,d+2.*b)+relief-.072);
    let rollBow=bow+n*max(-clearance,.15*stack)-v*(.27*drag*span);
    let cap=min(1.,1.49/max(.02,length(delta)));
    // Recover slack from the bend without straining individual shafts.
    let first=d+cap*delta;
    if(pull<=0.){return mat2x3f(first,b+cap*bow);}
    let curve=b+cap*rollBow;
    // Leave space for the small inertial rotation of the long guards.
    let next=first+2.*curve;
    let gap0=.122*length(first)-dot(n,first);
    let gap1=.122*length(next)-dot(n,next);
    let support=pull*smoothstep(.001,.152,gate);
    let end=first+n*(support*max(0.,max(gap0,gap1)));
    let ratio=arcEstimate(d,b)/max(.0001,arcEstimate(end,curve));
    let tension=mix(1.,clamp(1.,.952*ratio,1.048*ratio),pull);
    let motion=end*tension-d;
    let stop=min(1.,1.49/max(.001,length(motion)));
    return mat2x3f(d+stop*motion,b+stop*(curve*tension-b));
}

fn restBrush(p:vec3f,d:vec3f,b:vec3f,id:u32)->mat2x3f{
    let free=mat2x3f(d,b);
    // Only the caudal joints carry brush locks. The final value after the
    // 60 by 34 control grid is its maximum plus the compliant margin.
    let bone=id&255u;
    if(g.gaze.w<.5 || bone<47u || bone>58u){return free;}
    let t=p+d;
    let m=p+.5*d+b;
    if(min(t.y,m.y)>bed[2040]){return free;}
    let floor0=bedHeight(t.xz);
    let lift=compliance(floor0+.062-t.y,.29);
    if(lift==0. && m.y>bedHeight(m.xz)+.18){return free;}
    // A fibre laid against the floor spends the slack by sliding outward.
    // Its base stays attached to the skin as the fox shifts weight.
    let n=length(d.xz);
    let dir=d.xz/max(n,.16);
    let slip=clamp(sqrt(max(0.,n*n-lift*(2.*d.y+lift)))-n,0.,1.1*lift);
    let xz=t.xz+slip*dir;
    let floor1=bedHeight(xz);
    let y=t.y+lift+floor1-floor0;
    var shift=vec3f(xz.x,y,xz.y)-t;
    var mid=m+.17*shift;
    let h=bedHeight(mid.xz);
    mid.y+=smoothstep(0.,.29,lift)*max(h+.062-mid.y,-lift);
    // The quadratic clears a tangent plane when the middle control's
    // signed height exceeds minus the geometric mean of the end heights.
    let stop=h+.04-sqrt(max(0.,(p.y-bedHeight(p.xz)-.04)*(y-floor1-.04)));
    mid.y+=compliance(stop-mid.y,.14);
    // One length correction, using two Gauss samples of tangent speed.
    let error=arcEstimate(d,b)-arcEstimate(d+shift,mid-m-.5*shift+b);
    let adj=clamp(error*length(d+shift)/max(n+slip,.34),-.8*slip,1.36*lift);
    let laid=xz+adj*dir;
    shift=vec3f(laid.x,y+bedHeight(laid)-floor1,laid.y)-t;
    return mat2x3f(d+shift,b+(mid-m)-.5*shift);
}
// Coat inertia in world space. Use the exact same transform in the
// extinction pass and on the ribbons. No deformation at the root.
@group(0) @binding(37) var<uniform> lag:array<vec4f,768>;
fn pulse(k:u32)->mat3x4f{
    let j=k*3u;
    return mat3x4f(lag[j],lag[j+1u],lag[j+2u]);
}
fn recoilForce(a:u32,tip:vec3f)->vec3f{
    let j=byte4(data[a+7u]);
    let w=unpack4x8unorm(data[a+8u]);
    let u=w/max(.0001,dot(w,vec4f(1.)));
    var m=pulse(j.x)*u.x;
    if(u.y>0.){m+=pulse(j.y)*u.y;}
    if(u.z>0.){m+=pulse(j.z)*u.z;}
    if(u.w>0.){m+=pulse(j.w)*u.w;}
    return vec4f(tip,1.)*m;
}
fn cayley(v:vec3f,omega:vec3f,k:f32)->vec3f{
    let first=cross(omega,v);
    return v+(first+.5*cross(omega,first))*k;
}
// The lower right rib fold bows outward when the sternum drops.
// The free shafts must follow the tilt between neighbouring tissue
// frames. Rotating both curve controls preserves length and taper.
fn ribSweep(p:vec3f,a:u32,d:vec3f,b:vec3f,m:mat3x4f)->mat2x3f{
    let free=mat2x3f(d,b);
    let gap=p.x+2.90-.40*(p.z-3.);
    if(gap<=-3.23 || gap>=1.29){return free;}
    let seed=vec4f(-2.93,20.82,3.39,1.);
    let axis=unit(vec4f(-.588,-.798,-.124,0.)*joint(207u));
    let shear=dot(seed*joint(118u)-seed*joint(85u),axis);
    if(shear<=.71){return free;}
    let n=unit(vec4f(unpack4x8snorm(data[a+5u]).xyz,0.)*m);
    let flat=cross(d,n);
    let span=length(flat);
    if(span<.046){return free;}
    let zone=smoothstep(-2.,1.82,p.z)*(1.-smoothstep(5.14,9.21,p.z))
        *smoothstep(17.,19.46,p.y)*(1.-smoothstep(22.7,25.,p.y))
        *smoothstep(-6.4,-4.93,p.x)*(1.-smoothstep(-1.01,1.,p.x));
    let ridge=smoothstep(-3.23,-.71,gap)*(1.-smoothstep(-.52,1.29,gap));
    let crossing=dot(unit(d),unit(vec4f(.58,-.49,-.39,0.)*m));
    let influence=smoothstep(.71,2.82,shear)*zone*ridge*smoothstep(.08,.69,crossing);
    let angle=.63*influence;
    let omega=flat*(angle/span);
    let turn=1./(1.+.25*angle*angle);
    return mat2x3f(cayley(d,omega,turn),cayley(b,omega,turn));
}
fn mobileBrush(p0:vec3f,a:u32,p:vec3f,rest:mat2x3f,m:mat3x4f)->mat2x3f{
    var d=vec4f(rest[0],0.)*m;
    var b=vec4f(rest[1],0.)*m;
    let skin0=data[a+7u]&255u;
    // Restrict the motion to long coat, excluding face, paws, whiskers and ears.
    // The supports fade to zero as the coat contacts the floor.
    let d2=dot(rest[0],rest[0]);
    if(d2>.2916 && g.gaze.w>.5 && p0.z<31. && p0.y>8. && p.y>4.5 && (skin0<8u || skin0>24u)){
        let length0=sqrt(d2);
        let flexible=smoothstep(.54,2.14,length0)*(1.+.68*smoothstep(1.69,4.86,length0));
        let body=smoothstep(8.,15.,p0.y)*(1.-smoothstep(24.,31.,p0.z))*smoothstep(4.5,9.,p.y);
        let ruff=smoothstep(12.,20.,p0.z);
        let back=smoothstep(-12.,-7.,p0.z)*(1.-smoothstep(2.,7.,p0.z));
        let pad=.07+(.12+.141*ruff+.15*back)*smoothstep(14.,24.,p0.y);
        let tendency=recoilForce(a,p0+rest[0]);
        let scaled=cross(d,tendency)*(pad*body*flexible/max(.10,dot(d,d)));
        // Rotate both control vectors together. Bound the angle and the tip
        // excursion to keep a loose curl from flattening on a fast turn.
        let spin=scaled*inverseSqrt(1.+dot(scaled,scaled)*(1./sq(.155)+16.*d2));
        let k=1./(1.+.25*dot(spin,spin));
        d=cayley(d,spin,k);
        b=cayley(b,spin,k);
    }
    if(g.gaze.w>.5 && skin0>=71u && p0.y>17. && p0.y<25. && p0.x<1. && p0.x> -6.4 && p0.z> -2. && p0.z<10.){
        return ribSweep(p0,a,d,b,m);
    }
    return restBrush(p,d,b,data[a+7u]);
}
// Quadratic segments contribute their projected cross-section to a local
// extinction field. Average projected transverse length of uniform fibres
// is pi/4. Taper, redistribution of the fast preview sample, and cell area
// all affect the limit. Reuse the field as the viewing direction changes.
const resolution=vec3u(176,144,264);
@group(0) @binding(11) var<storage,read_write> extinction:array<atomic<u32>>;
@group(0) @binding(12) var writeField:texture_storage_3d<rgba8unorm,write>;
@group(0) @binding(13) var field:texture_3d<f32>;
@group(0) @binding(14) var blur:sampler;
fn address(c:vec3u)->u32{return c.x+resolution.x*(c.y+c.z*resolution.y);}
// The high bit marks a full-density part of the preview.
fn reference(i:u32)->u32{
    if(g.Z.w!=0.){
        let raw=data[u32(abs(g.Z.w))+i];
        return select(raw&0x7fffffffu,raw,g.Z.w>0.);
    }
    return i;
}
fn grid(p:vec3f)->vec3f{return (p-g.volume.xyz)*g.volume.w;}
@compute @workgroup_size(64)
fn deposit(@builtin(global_invocation_id) index:vec3u){
    let i=index.x;
    if(i>=u32(g.counts.y)){return;}
    let refIndex=reference(i);
    let id=refIndex&0x7fffffffu;
    let detailed=refIndex!=id;
    let a=i*9u;
    let w0=dual(data[a]); let w1=dual(data[a+1u]); let w2=dual(data[a+2u]);
    let w3=dual(data[a+3u]); let w4=dual(data[a+4u]);
    let p0=unloadPaw(vec3f(w0,w1.x)/256.);
    let m=blendRig(data[a+7u],data[a+8u]);
    let root=vec4f(p0,1.)*m;
    let parted=thighRun(p0,vec3f(w1.y,w2)/1024.,vec3f(w3,w4.x)/2048.,a,id);
    let seated=foldRun(p0,parted,a,m,id);
    let crease=calfRipple(p0,seated,a,m,id);
    let lock=mobileBrush(p0,a,root,mat2x3f(crease[0],crease[1]),m);
    let P=grid(root);
    let D=lock[0]*g.volume.w;
    let B=lock[1]*g.volume.w;
    let L=length(D);
    let n=i32(clamp(ceil(L*select(1.36,.94,g.style.z>.5)),1.,18.));
    let amount=w4.y*(.7854*8192./16000.)*select(g.counts.w,1.,detailed)*g.volume.w/f32(n);
    let seed=fraction(id+8813u);
    for(var k=0;k<n;k++){
        let s=(f32(k)+seed)/f32(n);
        let x=P+D*s+B*(2.*s*(1.-s));
        let cell=vec3u(max(x,vec3f(0.)));
        if(any(cell>=resolution)){continue;}
        let weight=amount*length(D+B*(2.-4.*s))*(1.-.925*s*s);
        atomicAdd(&extinction[address(cell)],u32(round(weight)));
    }
}
// Square root companding preserves faint wisps as well as the dense ruff.
@compute @workgroup_size(8,4,4)
fn integrate(@builtin(global_invocation_id) cell:vec3u){
    let tau=f32(atomicLoad(&extinction[address(cell)]))*(1./8192.);
    let value=sqrt(min(tau,12.)/12.);
    textureStore(writeField,cell,vec4f(value,0.,0.,1.));
}
fn thickness(q:vec3f)->f32{
    let packed=textureSampleLevel(field,blur,q/vec3f(resolution),0.).x;
    return 12.*sq(packed);
}
fn depthRay(c:vec3f,L:vec3f)->f32{
    var d=thickness(c+.62*L);
    d+=1.3*thickness(c+1.72*L);
    d+=1.84*thickness(c+3.43*L);
    d+=2.64*thickness(c+5.65*L);
    d+=3.56*thickness(c+8.89*L);
    return d;
}
fn optical(p:vec3f)->vec3f{
    let c=grid(p);
    let a=depthRay(c,g.sky[0].L.xyz);
    if(g.style.z>.5){return vec3f(a,2.72*thickness(c+g.sky[1].L.xyz),2.72*thickness(c+g.sky[2].L.xyz));}
    return vec3f(a,depthRay(c,g.sky[1].L.xyz),depthRay(c,g.sky[2].L.xyz));
}
// Separate the ballistic lobe from a broader coloured multiple-scattering
// term. Albedo controls how much light survives the path through the coat.
fn penetration(tau:vec3f,albedo:vec3f)->vec3f{
    let scattered=mix(.165,.404,sqrt(sat(lum(albedo))));
    return mix(exp(-.574*tau),vec3f(1.),scattered);
}
fn mantle(albedo:vec3f,amount:f32)->vec3f{
    return vec3f(1.)+(albedo-vec3f(lum(albedo)))*.32*amount;
}

fn camera(p:vec3f)->vec3f{return p * mat3x3f(g.X.xyz,g.Y.xyz,g.Z.xyz);}
fn magnify(z:f32)->f32{
    if(g.base.w<.1){return 1.;}
    return g.base.w/max(1.,g.base.w-z);
}
fn project(p:vec3f)->vec4f{
    let v=camera(p-g.aim.xyz);
    let s=magnify(v.z);
    // Off-axis shear for a sampled lens. Every view intersects the same
    // plane through the eyes, while nearer and farther fibres separate.
    let focus=g.lens.z;
    let shear=g.lens.xy*((focus-v.z)*s/max(1.,g.lens.w-focus));
    let screen=((v.xy*s+shear)*g.aim.w+g.phase.xy)/g.size.xy+g.size.zw;
    return vec4f(screen*2.,.5-v.z/452.,1.);
}
// Fraction of light transmitted by the thin wall into the pale lining.
// Evaluate it for skin as well as guard hairs, so the membrane showing
// between backlit strands receives the same fill as the roots.
fn earWall(opening:vec3f,nz:f32,blue:f32)->f32{
    let incidence=smoothstep(.39,.66,-dot(g.sky[0].L.xyz,opening));
    let raised=smoothstep(-.342,-.17,bones[25].z);
    return incidence*raised*smoothstep(.07,.55,nz)*smoothstep(.12,.36,blue);
}
// Brow response fit from the downward gaze sequence. Use the measured change
// of exposure on the short midline hairs with a falloff into the temples.
fn earLight(c:vec3f,j:u32,m:mat3x4f)->vec3f{
    if(j<21u||j>24u||g.gaze.w<.5){return c;}
    let b=c.b*255.;
    let brow=vec3f(bones[24].z,bones[25].z,bones[26].z);
    let across=vec3f(bones[24].x,bones[25].x,bones[26].x);
    let forward=vec3f(m[0].z,m[1].z,m[2].z);
    let down=max(smoothstep(.61,.891,-m[1].z),.52*smoothstep(.69,.914,-brow.y))*smoothstep(38.,96.,b);
    let lining=smoothstep(46.,82.,c.r*255.)*smoothstep(.25,.45,b/max(1.,c.r*255.));
    let up=smoothstep(-.22,.105,brow.y)*smoothstep(25.,59.,b)*lining;
    let sky=smoothstep(-.26,.33,dot(brow,vec3f(-.81,.74,.16)));
    let furBand=smoothstep(34.,76.,b)*(1.-smoothstep(130.,233.,b))*lining;
    let turn=smoothstep(.33,.83,dot(across,forward));
    let sideLight=smoothstep(.23,.69,dot(forward,vec3f(-.93,.37,0.)));
    let fill=vec3f(32.,41.,46.)*sky+vec3f(28.,25.,23.)*(sideLight*(1.-up));
    let lit=c*(vec3f(1.)-vec3f(.324,.414,.48)*down)+fill*(furBand/255.);
    let bounce=up*(1.-.25*(1.-turn)*(1.-smoothstep(57.,109.,b)));
    return mix(lit,(vec3f(198.,195.,180.)+vec3f(44.,45.,50.)*turn)/255.,(.45+.31*turn)*bounce);
}
fn localLight(rest:vec3f,j:u32,c:vec3f)->f32{
    if(g.gaze.w<.5){return 1.;}
    let p=rest-g.base.xyz;
    let open=smoothstep(-.035,.34,g.gaze.y);
    let left=1.-smoothstep(-3.2,-.5,p.x);
    let white=smoothstep(.31,.68,c.b);
    if(j>=21u && j<=24u){
        let tip=smoothstep(2.8,7.4,p.y);
        let rim=(.195+.094*white+left*.08)*tip*(.54+open*.46);
        let inside=smoothstep(.099,.44,c.r)*(1.-smoothstep(.336,.81,c.b));
        // Diffuse skylight through the short, pale hair on the right
        // marginal pouch. The cheek shades its inner edge until the head
        // turns toward the opening. Coordinates follow the ear at rest.
        let shade=.67*(1.-smoothstep(.043,.28,-g.gaze.x));
        let margin=smoothstep(5.61,6.24,-p.x-shade)*smoothstep(1.79,2.33,p.y);
        let low=1.-smoothstep(2.61,4.55,p.y);
        let cuff=margin*smoothstep(.46,.80,c.b)*(1.-smoothstep(4.48,5.69,p.y));
        let lift=.71+.29*smoothstep(.254,.426,g.gaze.y)+.82*smoothstep(.56,.81,g.gaze.y);
        return 1.07+rim+.26*inside+(.73+1.79*low)*cuff*lift;
    }
    if(j>=8u&&j<=18u){
        let u=smoothstep(-7.5,-1.7,p.z);
        let forehead=smoothstep(-.1,2.,p.y)*(1.-smoothstep(2.4,4.15,p.y));
        let temple=smoothstep(1.5,4.,abs(p.x))*(1.-smoothstep(2.12,3.87,p.y));
        let peak=smoothstep(.415,.89,lum(c))*smoothstep(-1.4,.7,p.y);
        let chestnut=(1.-peak)*smoothstep(-.83,1.22,p.y);
        let peach=1.04+.43*open+.67*forehead+.33*temple;
        let alabaster=1.17+.42*open+.41*temple;
        let residual=mix(peach,alabaster,white)+(.35+.57*open)*left*u*(1.-.61*white);
        let falloff=1.-.28*smoothstep(2.6,4.44,p.y);
        let lightEdge=.176*temple*chestnut;
        let lifted=mix(residual,1.05,peak*.84)*falloff*(1.-.27*peak+.08*chestnut+lightEdge);
        let bridge=(1.-smoothstep(.81,1.54,abs(p.x)))*smoothstep(1.2,2.5,p.z)*(1.-smoothstep(5.25,6.9,p.z));
        let nape=(1.-smoothstep(-9.5,-5.1,p.z))*smoothstep(-3.12,-1.2,p.y);
        let chin=smoothstep(2.3,5.3,p.z)*(1.-smoothstep(-5.1,-4.2,p.y));
        let muzzle=smoothstep(2.1,5.2,p.z)*(1.-smoothstep(7.26,7.85,p.z));
        let profile=smoothstep(.28,.76,abs(bones[24].z));
        let lid=smoothstep(2.36,3.3,abs(p.x))*smoothstep(-1.,.06,p.y)*(1.-smoothstep(1.11,2.43,p.y));
        let nose=length((rest-g.oral.xyz-vec3f(0.,-2.61,7.55))*vec3f(.834,1.12,1.14));
        let contact=mix(.285-.176*profile,1.,smoothstep(.911,1.302,nose));
        let factor=contact*(1.-.21*nape)*(1.-.36*chin)*(1.-muzzle*(.116+.135*profile));
        // Warm bounce under the sun-facing rim as the cheek turns into view.
        // Evaluate on the undeformed socket, in the same basis as the lids.
        let orbit=vec3f(abs(p.x)-2.855,p.yz);
        let across=dot(orbit,vec3f(.8417,-.2452,-.4811));
        let rise=dot(orbit,vec3f(0.,.891,-.454))-.144*across;
        let depth=dot(orbit,vec3f(.54,.3821,.7499));
        let r=sq(across/1.28)+sq(rise/.89);
        let socket=(1.-smoothstep(1.05,2.54,r))*(1.-smoothstep(.64,1.42,abs(depth)));
        let high=smoothstep(-.045,.285,g.gaze.y)*(1.-smoothstep(.53,.77,g.gaze.y));
        let sunRim=smoothstep(.039,.302,-g.gaze.x)*left;
        let flank=smoothstep(.58,.92,-g.gaze.x)*(1.-left);
        let tear=(1.-smoothstep(-.91,-.21,across))*left;
        let soft=smoothstep(.32,.88,across)*(1.-left)*(1.-flank);
        let eyeWindow=1.+socket*high*(.93*sunRim+.84*flank+.38*tear-.165*soft);
        return (mix(1.,lifted,smoothstep(-8.45,-2.1,p.z))+.32*bridge)*factor*(1.-.22*profile*lid)*eyeWindow;
    }
    // The broad pale bib is lit by a window in the canopy on the near
    // side. Soft fill reaches the white tufts at the edge of the breast.
    if(rest.z>12. && rest.y>15.1 && rest.y<36.){
        let fan=smoothstep(1.3,4.2,abs(rest.x));
        let pale=smoothstep(.61,.90,c.b)*smoothstep(-.032,.048,c.b-c.r+.108);
        let lobe=smoothstep(12.,17.2,rest.z)*smoothstep(15.1,20.3,rest.y)
            *(1.-smoothstep(29.65,34.8,rest.y));
        let bounce=.185+.245*fan+.14*left;
        return 1.+lobe*pale*bounce;
    }
    return 1.;
}
fn brow(rest:vec3f)->f32{
    let p=rest-g.base.xyz;
    if(abs(p.x)>4.9 || p.z < -7. || p.z>7.2 || p.y < -2.6 || p.y>6.6){return 1.;}
    let a=g.gaze.xyz;
    let rise=smoothstep(-.64,1.5,p.y);
    let crown=smoothstep(2.45,4.46,p.y);
    let q=mix(mix(vec3f(-.201,.623,.038),vec3f(-.186,.240,-.011),rise),vec3f(-.071,.106,-.003),crown);
    let t=dot(q,a);
    let nom=mix(mix(.482,.156,rise),.108,crown);
    let level=mix(mix(.040,.0134,rise),.0116,crown);
    let k=(level+.5*(t+sqrt(t*t+.0016*dot(q,q))))/nom;
    let strip=(1.-smoothstep(1.1+rise,3.2+rise*1.46,abs(p.x)))*
        smoothstep(-2.4,-1.12,p.y)*smoothstep(-5.8,-1.,p.z+p.y*.65)*(1.-smoothstep(5.9,7.2,p.z));
    let fixedLight=sat(dot(g.sky[0].L.xyz,vec3f(-.6,.8,-.04)));
    let direct=dot(a,g.sky[0].L.xyz);
    // Filling from the second opening keeps the downward-looking brow
    // visible. The forehead transfer already includes direct irradiance.
    let diffuse=smoothstep(.02,.46,dot(a,g.sky[1].L.xyz));
    let ambientFloor=.085+.132*diffuse*(1.-smoothstep(-.10,.16,a.y));
    let incident=mix(1.,clamp(k,ambientFloor,1.52),strip*(.11+.84*fixedLight));
    let plane=smoothstep(.76,1.54,p.y)*(1.-smoothstep(2.7,4.23,p.y))
        *smoothstep(-3.8,-1.25,p.z)*(1.-smoothstep(.28,1.84,p.z));
    let crossLight=dot(vec3f(bones[24].x,bones[25].x,bones[26].x),g.sky[0].L.xyz);
    let side=smoothstep(.9,3.25,abs(p.x))*(1.-smoothstep(3.9,4.92,abs(p.x)));
    let facingAway=smoothstep(-.34,.48,-sign(p.x)*crossLight);
    let exposed=smoothstep(.19,.52,direct);
    let indirect=smoothstep(.10,.31,a.y)*(1.-smoothstep(.54,.85,a.y));
    let wrap=.162*exposed+side*(.148*exposed+.32*facingAway*indirect+.16*smoothstep(.52,.74,direct)*(1.-facingAway));
    let crest=smoothstep(3.,4.15,p.y)*(1.-smoothstep(1.,2.67,abs(p.x)))*smoothstep(-7.,-4.3,p.z);
    let tilt=1.-smoothstep(-.185,.19,a.y);
    return incident*(1.-(plane*wrap+.48*crest*tilt)*g.gaze.w);
}
// The fold shields the upper hairs and exposes the shorter, paler fur
// below. Drive the transition with the relative angle of each lid pair.
fn lidAngle(p:vec3f)->f32{
    let upper=joint(select(16u,15u,p.x>g.base.x));
    let lower=joint(select(18u,17u,p.x>g.base.x));
    return 3.-dot(upper[0].xyz,lower[0].xyz)
             -dot(upper[1].xyz,lower[1].xyz)-dot(upper[2].xyz,lower[2].xyz);
}
fn lidIllumination(p:vec3f,d:f32,upper:bool)->f32{
    let compression=smoothstep(.135,.65,d);
    let raised=smoothstep(.50,.76,g.gaze.y);
    let turned=smoothstep(.58,.91,-g.gaze.x);
    let sunny=select(0.,1.,p.x<g.base.x);
    let level=smoothstep(.05,.30,g.gaze.y);
    let relief=mix(.98+1.02*sunny,1.50+.19*raised+.63*raised*sunny-.74*turned,level);
    let cover=mix(1.19,.66-(.29-.13*sunny)*raised-.52*turned,level);
    // Blend out the crease shadow across the outer orbital arch.
    let b=p-g.base.xyz;
    let u=dot(vec3f(abs(b.x)-2.855,b.yz),vec3f(.8417,-.2452,-.4811));
    let fold=1.-smoothstep(.51,1.05,abs(u))*(1.-.78*turned);
    let outer=smoothstep(.53,.87,u)*(1.-smoothstep(1.04,1.39,u));
    let cheek=smoothstep(1.12,1.50,u)*(1.-smoothstep(1.58,1.94,u));
    let shield=smoothstep(.16,.47,u)*(1.-smoothstep(.64,1.,u));
    let lid=select(relief*(1.-.49*shield*raised*(1.-sunny)),cover,upper);
    let flank=1.-outer*(.43*raised+.19*turned)+.65*raised*cheek;
    let open=1.-sunny*outer*.265;
    return mix(open,mix(1.,lid,fold)*flank,compression);
}
// Unused fractional bits in the earlier models decode to zero.
fn neutralPoint(w0:u32,w1:u32,w5:u32)->vec3f{
    let tail=bitcast<i32>(w5);
    let fine=vec3i(extractBits(tail,16u,5u),extractBits(tail,21u,5u),extractBits(tail,26u,6u));
    return vec3f(dual(w0),dual(w1).x)/256.+vec3f(fine)*vec3f(1./7680.,1./7680.,1./15872.);
}
@compute @workgroup_size(64)
fn shape(@builtin(global_invocation_id) tid:vec3u){
    let i=tid.x;
    if(i>=u32(g.counts.x)){return;}
    let a=i*6u;
    let w0=data[a]; let w1=data[a+1u]; let w2=data[a+2u];
    let w3=data[a+3u]; let w4=data[a+4u]; let w5=data[a+5u];
    let p=neutralPoint(w0,w1,w5);
    let n=unpack4x8snorm((w1>>16u)|(w2<<16u)).xyz;
    let pigment=unpack4x8unorm((w2>>16u)|(w3<<16u));
    let kind=f32((w2>>8u)&255u);
    let ji=(w3>>16u)|(w4<<16u);
    let bytes=(w4>>16u)|(w5<<16u);
    var m=blendRig(ji,bytes);
    // Reconstruct the fine wing weights across the rolled tip. The short
    // segments at its rim can be smaller than the 8-bit weight spacing.
    if((ji&65535u)==3083u && ((ji>>24u)==66u || (ji>>24u)==67u)){
        let ids=byte4(ji);
        let a=unpack4x8unorm(bytes);
        let b=a.xy+a.zw;
        let f=.884*smoothstep(0.,.945,abs(p.x));
        m=(joint(ids.x)*b.x+joint(ids.y)*b.y)*(1.-f)
          +(joint(ids.z)*b.x+joint(ids.w)*b.y)*f;
    }
    var rest=p;
    if(kind==0.){rest=unloadPaw(p);}
    if(kind==2. && g.gaze.w>.5 && p.y>4.55 && p.y<16.65){rest=forearm(p);}
    // Under tension the thin, unsupported centre yields before the
    // high corners. Apply the same local displacement as the GLB morph.
    if(kind==8. && (ji&65535u)==17929u && g.gaze.w>.5){
        let d=p-g.base.xyz;
        if(d.z>6.75 && d.z<7.026 && d.y> -4.11 && abs(d.x)<.50){
            let jaw=joint(9u);
            let lip=joint(70u);
            let a=vec4f(g.oral.xyz+vec3f(0.,-4.22,7.12),1.);
            let lift=(jaw*(a*lip-a*jaw)).y;
            let draw=sat((lift-.305)/.305);
            let front=smoothstep(6.75,6.89,d.z)*(1.-smoothstep(6.957,7.026,d.z));
            let rim=(1.-smoothstep(.09,.50,abs(d.x)))*smoothstep(-4.11,-3.9,d.y);
            let pull=.131*(1.+.18*sin(8.*d.x))*(.966+.034*cos(6.*d.x));
            rest+=vec3f(0.,-.58,.24)*(front*rim*pull*draw);
        }
    }
    let q=vec4f(rest,1.)*m;
    let nw=unit(vec4f(n,0.)*m);
    // Mark muzzle skin before posing. A turned jaw can aim its lip
    // highlight at the wrists, even at the same jaw-space depth.
    let muzzle=kind==0. && p.z>g.oral.z+1.;
    let material=select(kind,256.,muzzle);
    let joint0=(w3>>16u)&255u;
    let dye=earLight(pigment.rgb,joint0,m);
    var boost=brow(p)*localLight(p,joint0,pigment.rgb);
    if(joint0>=21u && joint0<=24u && g.gaze.w>.5){
        // Keep the already bright rim. Under the finer interior hairs,
        // reduce the extra return as the diffuse pigment approaches ivory.
        let channel=1.-smoothstep(.42,.70,pigment.b);
        let reserve=1.-.68*smoothstep(.56,.85,lum(dye));
        boost*=1.+2.26*channel*reserve*earWall(unit(vec4f(0.,0.,1.,0.)*m),n.z,pigment.b);
    }
    updateSurf[i]=Surface(vec4f(q,material),vec4f(nw,pigment.a),vec4f(dye,boost));
    // Single-bone digital and metapodial pads and claws use the spare
    // coat channel for a rigid frame. Carpal pads and dewclaws blend two bones.
    if((kind==2. || kind==10.) && g.gaze.w>.5){
        let bone=(w3>>16u)&255u;
        if(bone>=28u && bone<=46u){
            updateSurf[i].C.a=-f32(bone);
        }
    }
    // A whisker catches broken skylight beyond the white pad. Keep the
    // variation fixed to the shaft when the fox or the viewer turns.
    if(kind==9.){
        let b=p-g.base.xyz;
        let glint=.51+.31*sin(dot(b,vec3f(3.41,5.3,2.78)))+.18*cos(dot(b,vec3f(-1.3,4.8,3.18)));
        let side=unit(vec4f(sign(b.x),0.,0.,0.)*m);
        let light=smoothstep(-.55,.55,dot(side,g.sky[0].L.xyz));
        let falloff=smoothstep(2.48,4.76,abs(b.x));
        // More of the shaft clears the shadow of the cheek as the muzzle rises.
        let lift=smoothstep(.45,.87,g.gaze.y);
        let rim=.46*falloff+light*(.24+(.22+.95*lift)*falloff);
        updateSurf[i].C.a=(.08+.92*glint)*rim;
    }
    // A negative value in the unused coat-lighting channel marks the fleck.
    // The chip carries the light through the thin straw-coloured surface
    // while its pale side faces out. The lick rolls it onto its dark side.
    if(kind==1. && ((w3>>16u)&255u)==61u && g.gaze.w>.5){
        let up=vec4f(0.,1.,0.,0.);
        let pale=smoothstep(.532,.977,dot(up*m,up*joint(8u)));
        let side=smoothstep(.082,.728,abs(bones[24].z));
        updateSurf[i].C.a=-(.132+(.729+.621*side)*pale);
    }
    // At full lip lift, the upper incisors sit in the shadow of the
    // leathery pad. The tongue shares this material, but moves separately.
    if(kind==6. && ((w3>>16u)&255u)==59u && g.gaze.w>.5){
        let d=p-g.oral.xyz;
        let cover=smoothstep(6.981,7.401,d.z)*smoothstep(-3.981,-3.606,d.y)
            *(1.-smoothstep(.387,1.127,abs(d.x)));
        let dark=vec3f(.381,.525,.549);
        updateSurf[i].C=vec4f(pigment.rgb*mix(vec3f(1.),dark,cover),updateSurf[i].C.a);
    }
    // Carry the rest-space distance along each oral chart in the channel
    // used by the coat. Keep gum and tooth regions separate from the blade.
    if((kind==5. || kind==6.) && g.gaze.w>.5){
        let j=(w3>>16u)&255u;
        let z=p.z-g.oral.z;
        if(j==59u || j==60u){updateSurf[i].C.a=select(8.,24.,j==60u)+z;}
        if((j==9u && w3>>24u==10u) || (j>=10u && j<=12u)){
            updateSurf[i].C.a=40.+z;
            // Tongue AO is a function of z. Use the channel to
            // carry the width coordinate through the curl.
            updateSurf[i].N.w=.5+.25*(p.x-g.oral.x);
            // The free edges spread as the tip folds over the pad.
            // Release the spread before the blade passes the teeth.
            let b=joint(8u);
            let tip=joint(12u);
            let bend=3.-dot(b[0].xyz,tip[0].xyz)-dot(b[1].xyz,tip[1].xyz)-dot(b[2].xyz,tip[2].xyz);
            let jaw=3.-dot(b[0].xyz,bones[27].xyz)-dot(b[1].xyz,bones[28].xyz)-dot(b[2].xyz,bones[29].xyz);
            let away=(b*(q-vec4f(g.oral.xyz,1.)*b)).z;
            let spread=smoothstep(.81,1.49,bend)*(1.-smoothstep(.033,.094,jaw));
            let fan=spread*smoothstep(7.32,7.92,away)*smoothstep(.38,.78,abs(p.x));
            let delta=vec4f(.25*fan*p.x,0.,0.,0.)*m;
            updateSurf[i].P=vec4f(q+delta,kind);
        }
    }
    // Relative lid rotation excludes the skull and shared yawn roll.
    // The second skin index separates these eyelids from lips and feet.
    let lid=w3>>24u;
    if(g.gaze.w>.5 && (kind==3. || (lid>=15u && lid<=18u))){
        let d=lidAngle(p);
        if(kind==3.){
            // The fast leading glance tucks the iris under the nasal corner.
            let axial=vec4f(0.,0.,1.,0.)*m;
            let side=vec4f(1.,0.,0.,0.)*joint(8u);
            let lead=smoothstep(.192,.391,-dot(side,axial));
            updateSurf[i].C.a=max(smoothstep(.04,.55,d),.83*lead);
        }else{
            let rim=1.-smoothstep(.26,.45,lum(pigment.rgb));
            let compression=smoothstep(.135,.65,d);
            let profile=smoothstep(.58,.91,-g.gaze.x);
            let shade=vec3f(1.)-(vec3f(-.05,.072,.189)+.39*profile)*compression*rim;
            updateSurf[i].C*=vec4f(shade,lidIllumination(p,d,lid<=16u));
        }
    }else if(kind==3.){
        updateSurf[i].C.a=0.;
    }
}
fn shadowPoint(p:vec3f,k:u32)->vec3f{
    let a=g.sky[k];
    let v=(p-g.origin.xyz)*g.origin.w;
    return vec3f(dot(v,a.U.xyz),dot(v,a.V.xyz),dot(v,a.L.xyz));
}
@vertex
fn shadowVS(@builtin(vertex_index) i:u32,@builtin(instance_index) k:u32)->@builtin(position) vec4f{
    let v=shadowPoint(skin[i].P.xyz,k);
    return vec4f(2.*v.xy,.5-v.z,1.);
}
fn opening(p:vec3f,n:vec3f,layer:u32,rad:f32)->f32{
    let v=shadowPoint(p+n*.115,layer);
    let uv=vec2f(.5+v.x,.5-v.y);
    let k=i32(layer);
    let r=rad*g.origin.w;
    let z=.5-v.z-(.095+.19*rad)*g.origin.w;
    let c=textureSampleCompareLevel(distances,less,uv,k,z);
    if(g.style.z>.5){return c;}
    let q=textureSampleCompareLevel(distances,less,uv+vec2f(.81,.17)*r,k,z);
    let u=textureSampleCompareLevel(distances,less,uv+vec2f(-.17,.81)*r,k,z);
    let e=textureSampleCompareLevel(distances,less,uv+vec2f(-.81,-.17)*r,k,z);
    let b=textureSampleCompareLevel(distances,less,uv+vec2f(.17,-.81)*r,k,z);
    return mix(c,.25*(q+u+e+b),.66);
}
fn sky(p:vec3f,n:vec3f,r:f32)->vec3f{
    return vec3f(opening(p,n,0u,.51*r),opening(p,n,1u,.67*r),opening(p,n,2u,.72*r));
}
fn axisLight(n:vec3f)->vec3f{
    return n*mat3x3f(g.sky[0].L.xyz,g.sky[1].L.xyz,g.sky[2].L.xyz);
}
fn irradiance(n:vec3f,vis:vec3f,furry:f32)->vec3f{
    let l=axisLight(n);
    let w=mix(.16,.40,furry);
    let diff=max(vec3f(0.),(l+w)/(1.+w));
    let hemi=.5+.5*n.y;
    let fill=dot(vis,vec3f(.31,.36,.33));
    // Sky and forest are the dominant soft sources. In the folded portions
    // of the legs and beneath the jaw only a little ground bounce returns.
    let ground=vec3f(.068,.055,.044)*(1.-.52*hemi);
    let ambient=(.11+.14*hemi+.185*furry)*(.38+.62*fill);
    let key=diff.x*vis.x;
    let secondary=dot(diff.yz*vis.yz,vec2f(.226,.232));
    return ground+vec3f(.96,1.,1.051)*ambient+vec3f(1.035,.995,.937)*.517*key+vec3f(.939,1.,1.084)*secondary;
}

// Return from the immediately adjacent litter. The broad ground term
// in irradiance passes through the full coat. Close to the floor there
// is also a short path onto exposed fibres below the shadowed body.
fn litterBounce(h:f32)->vec3f{
    return vec3f(.0076,.00668,.00592)*(1.-smoothstep(.09,5.4,h));
}
fn eyePatch(delta:vec2f,wid:vec2f,variance:f32)->f32{
    let v=wid*wid+variance;
    return wid.x*wid.y*inverseSqrt(v.x*v.y)*exp(-.5*dot(delta/v,delta));
}
// Follow the moving iris in its unscaled pigment chart. Positive u
// runs toward the temple on either side. The specular film keeps n.
struct Iris {
    uv: vec2f,
    key: vec2f,
    side: f32,
    pupil: f32,
    shelter: f32,
    pitch: vec2f,
    anterior: vec2f,
    surface: vec3f,
}
fn eyeLayer(p:vec3f,n:vec3f,v:vec3f)->Iris{
    let outside=Iris(vec2f(2.),vec2f(0.),0.,0.,0.,vec2f(1.),vec2f(0.),vec3f(0.));
    if(g.gaze.w<.5){return outside;}
    let skull=joint(8u);
    let side=sign((skull*(p-vec4f(g.base.xyz,1.)*skull)).x);
    let globe=joint(select(20u,19u,side>0.));
    let mirror=vec3f(side,1.,1.);
    let u=vec3f(.84755,-.24073,-.47297);
    let y=vec3f(-.01134,.88279,-.46963);
    let frame=mat3x3f(u,y,cross(u,y));
    let normal=((globe*n).xyz*mirror)*frame;
    if(normal.z<.809){
        return Iris(vec2f(2.),vec2f(0.),side,0.,0.,vec2f(1.),vec2f(0.),1.29*normal);
    }
    let view=unit(v-(p-g.aim.xyz)*select(0.,1./max(1.,g.base.w),g.base.w>.1));
    // Use a single effective interface for the cornea and aqueous humour.
    let eta=.746;
    let ray=refract(-view,n,eta);
    let travel=((globe*ray).xyz*mirror)*frame;
    // Nearest intersection with z = R - recess - sag * dot(uv,uv).
    // Use the conjugate root for stability at the thin outer margin.
    let radius=1.29;
    let recess=.146;
    let sag=.165;
    let chord=radius*normal.xy;
    let a=sag*dot(travel.xy,travel.xy);
    let b=-travel.z-2.*sag*dot(chord,travel.xy);
    let c=max(0.,recess-radius*(1.-normal.z)+sag*dot(chord,chord));
    let path=2.*c/max(.01,b+sqrt(max(0.,b*b-4.*a*c)));
    let hit=chord+path*travel.xy;
    // Compensate the on-axis magnification of the fitted pupil.
    let scale=1.-(1.-eta)*recess/radius;
    let lamp=((globe*g.sky[0].L.xyz).xyz*mirror)*frame;
    let uv=hit/scale;
    let aperture=select(vec2f(.27,.309),vec2f(.275,.311),side>0.);
    // Inward rotation exposes the iris to the shadow of the bridge
    // when the key is across the muzzle. Use the pole in skull space.
    let pole=side*(skull*(vec4f(frame[2]*mirror,0.)*globe)).x;
    let sideLight=side*(skull*g.sky[0].L.xyz).x;
    let bridge=(1.-smoothstep(.23,.62,pole))*smoothstep(.038,.29,-sideLight);
    let direction=uv/max(.168,length(uv));
    let scallop=padNoise(vec3f(17.*direction,9.1*side))-.5;
    let waviness=padNoise(vec3f(5.1*direction,13.*side))-.5;
    let shape=uv/aperture;
    let taper=1.+.118*min(1.,sq(shape.y));
    // A continuous dark frill follows the aperture. Most of the fine
    // irregularities are pigment at the edge, with only shallow scalloping.
    let pupil=length(shape*vec2f(taper,1.))+.009*scallop+.026*waviness;
    // A bundle covers fewer pixels when viewed nearly edge-on. Resolve
    // the tangential and radial footprint separately on the moving eye.
    let rayChart=((globe*view).xyz*mirror)*frame;
    let facing=max(.063,dot(view,n));
    let tangent=vec2f(-direction.y,direction.x);
    let projected=vec2f(dot(rayChart.xy,tangent),dot(rayChart.xy,direction));
    let pitch=facing*inverseSqrt(vec2f(facing*facing)+projected*projected);
    // Intersect a second, slightly elevated sheet of fibres on the same
    // refracted ray. Its shallow relief disappears at both attachments.
    let lift=.0046*smoothstep(.977,1.28,pupil)*(1.-smoothstep(.53,.663,length(uv)));
    let slope=max(.12,-travel.z-2.*sag*dot(hit,travel.xy));
    let advance=min(path,2.*lift/(slope+sqrt(slope*slope+4.*a*lift)));
    let anterior=(hit-advance*travel.xy)/scale;
    return Iris(uv,lamp.xy,side,pupil,bridge,pitch,anterior,radius*normal);
}
// The pigment and the light returned by the tissue share a single
// scalloped border. Resolve its physical cuff and the sampled pixel.
fn pupilEdge(pupil:f32,px:f32)->f32{
    let band=.009+min(.20,1.67/max(px,1.));
    return smoothstep(.986-band,.986+band,pupil);
}
// Narrow radial bundles, interrupted at the pupil and collarette.
// The angular pitch is measured on the underlying iris, never in screen
// coordinates. Average a narrow ridge and groove over the pixel footprint.
fn irisStrand(turns:f32,count:f32,span:f32,width:f32)->f32{
    // Adjacent intervals share an endpoint, including at the angular seam.
    let x=turns*count;
    let i=floor(x);
    let f=fract(x);
    let first=u32(i+2.*count)%u32(count);
    let salt=4537u*u32(count);
    let l=unpack4x8unorm(hash(first+salt));
    let h=unpack4x8unorm(hash((first+1u)%u32(count)+salt));
    let fold=mix(l,h,f*f*(3.-2.*f));
    let period=span/count;
    let blur=sq(.287/max(.24,period));
    let w=width*(.767+.466*fold.y);
    let ridge=w*inverseSqrt(w*w+blur);
    let q=fract(f+.364*(fold.x-.5))-.5;
    let high=ridge*exp(-.5*q*q/(w*w+blur));
    let groove=.136*inverseSqrt(sq(.136)+blur);
    let low=groove*exp(-.5*sq(abs(q)-.312)/(sq(.136)+blur));
    return (.772+.502*fold.z)*smoothstep(1.42,2.94,period)*(high-2.5066*w+.373*(.627-low));
}
fn irisRelief(eye:Iris,px:f32,grain:f32,small:f32,wash:f32)->vec3f{
    let r=length(eye.uv);
    if(r<.192 || r>.715 || px<15.){return vec3f(1.);}
    let t=normalize(eye.anterior);
    let normal=eye.uv/r;
    let height=length(eye.anterior);
    let collar=eye.pupil*height/r;
    let arc=atan2(t.y,t.x)*.1591549431+.076*eye.side;
    let behind=atan2(normal.y,normal.x)*.1591549431-.107*eye.side;
    let span=6.2831853*r*px*1.069*eye.pitch.x;
    let fine=smoothstep(11.,53.,px*eye.pitch.x);
    let resolved=smoothstep(45.,149.,px*eye.pitch.x);
    let folded=padNoise(vec3f(12.6*t,6.5*height+17.*eye.side))-.5;
    let knot=padNoise(vec3f(21.5*t,12.*height+3.1*eye.side))-.5;
    let sector=padNoise(vec3f(5.23*t,3.*height+4.7*eye.side))-.5;
    let fray=padNoise(vec3f(31.*t,24.*height+9.*eye.side))-.5;
    let curl=padNoise(vec3f(13.8*t,24.*height+7.7*eye.side))-.5;
    let dark=padNoise(vec3f(normal*37.,r*36.+eye.side*4.))-.5;
    let fleck=padNoise(vec3f(t*48.,46.*height+eye.side*5.))-.5;

    // A meandering collarette, with low hollows between raised bridges.
    // The angular warp and lip vanish together at every sector boundary.
    let edge=collar-1.305-.235*wash-.224*folded-.124*knot-.295*sector;
    let turn=arc-.005*eye.side+.018*sector+.0056*folded+.0051*wash;
    let offset=fract(27.*turn)-.5;
    let across=offset/(.267+.175*sector+.083*wash);
    let along=(edge+.124*offset+.051*fray)/(.108+.102*grain+.037*knot);
    let contour=sq(across)+sq(along);
    let region=1.-smoothstep(.394,.498,abs(offset));
    let pocket=region*smoothstep(-.24,.183,knot+.59*grain-.28*sector);
    let crypt=pocket*(1.-smoothstep(.235,1.27,contour));
    let facing=.64*along+.52*dot(eye.key,vec2f(-t.y,t.x))*across+1.23*fleck;
    let lip=exp(-sq((contour-1.27)/.543))*pocket*smoothstep(-.32,.36,facing);
    let divide=across*pocket*exp(-.51*contour);

    // Short anterior bundles fan round each hollow and separate at the
    // collar. Independent, finer strands stay on the deeper surface.
    let root=arc+.0092*sector+.0055*grain+.0057*folded+.0047*wash+.0042*curl-.0047*divide;
    let fork=.0014*knot+.0041*folded*smoothstep(-.086,.207,edge)+.0026*divide;
    let primary=irisStrand(root+fork,77.,span,.15);
    let branch=irisStrand(root-.0061*sector+.00155*fray-.68*fork,143.,span,.114);
    let minor=irisStrand(behind+.0032*wash-.0027*grain+.00165*dark,227.,span,.126);
    let rootMask=smoothstep(-.166,.279,knot+.47*grain+.36*wash+.65*curl-.52*dark);
    let forkMask=smoothstep(-.214,.147,.34*fray+.53*small-grain+.59*curl+.73*dark);
    let bundles=(.061+.807*rootMask)*primary+(.074+.808*forkMask)*branch+.573*minor;
    let cilia=irisStrand(root+.00163*fray-.0033*sector,118.,span,.102);
    let rib=irisStrand(behind+.0026*wash+.0019*grain+.00177*dark,183.,span,.094);
    let filaments=cilia*(.56+.84*grain-.87*fray)+rib*(.54-.68*small+.71*dark);

    // The collarette is discontinuous. Sparse pigment flecks obscure
    // some of its fibres, leaving short tips beside the pupil.
    let channel=edge-.072+.107*fray+.038*fleck;
    let slot=exp(-sq(channel/.047))*smoothstep(-.062,.204,grain+.89*knot+.36*fleck);
    let thread=exp(-sq((channel-.055)/.035))*smoothstep(-.04,.182,folded+.81*small+.72*dark);
    let freckles=smoothstep(.209,.454,fleck+.65*small+.36*dark);
    let speck=smoothstep(.173,.401,dark+.34*small)*smoothstep(-.14,.2,knot+.61*sector);
    let neck=eye.pupil-1.041-.048*knot-.028*small;
    let cuff=exp(-sq(neck/.033))*smoothstep(-.079,.193,fray+.73*grain);
    let tip=exp(-sq((neck+.018-.029*small)/.032))*smoothstep(-.115,.192,curl-.68*grain);
    let accents=.628*lip-.392*crypt+.487*thread-.465*slot-.369*speck-.398*freckles+.544*fleck;
    let shade=mix(vec3f(.934,.995,.981),vec3f(1.17,1.069,.86),clamp(.42+1.66*sector+.94*grain,0.,1.));
    // Preserve the distinct pigment balance in each eye.
    let bands=1.023-.012*eye.side+.318*grain+.395*small+.332*sector+.264*fray;
    let upper=smoothstep(.009,.264,eye.uv.y+.043*folded);
    // The anterior strands fan into short oblique strands. The angular
    // direction stays fixed in each iris as the eye and camera turn.
    let transverse=vec2f(-t.y,t.x);
    let turnA=t+transverse*(.049*curl+.031*knot-.032*divide);
    let turnB=t+transverse*(.034*sector-.027*fray+.044*divide);
    let spray=padNoise(vec3f(33.*turnA,24.*height+11.4*eye.side))-.5;
    let wisps=padNoise(vec3f(49.*turnB,29.*height+19.*eye.side))-.5;
    let tuft=padNoise(vec3f(21.*turnA,31.*height+6.*eye.side))-.5;
    let strut=smoothstep(-.145,.217,tuft+.54*fray+.69*knot);
    let split=smoothstep(-.228,.211,spray-.61*small+.54*dark);
    let web=spray*(.76+.46*strut)+wisps*(.54+.48*split)+.38*tuft;
    let lipFade=smoothstep(.984,1.128,eye.pupil+.016*knot);
    let enamel=mix(.351,1.,lipFade);
    let tufts=1.+resolved*(.47*tuft-.27*split-.141);
    let sepia=vec3f(1.)+resolved*vec3f(.116,.006,-.172)*(.93*tuft+.67*spray);
    let strandLight=1.+resolved*(.094+.063*eye.side);
    let engraved=enamel*strandLight*(tufts*bundles*(1.066+.51*folded-.018*eye.side)*(1.-.681*crypt*resolved)
               +resolved*(accents+filaments*.436+.445*tip-.165*cuff+web*.996));
    // Small bundles interweave close to the collar. Each bundle
    // carries pigment for a different distance under the surface.
    let depth=height+.018*folded-.009*grain+.011*curl;
    let phi=t+transverse*(.021*curl+.014*fray-.033*divide-.013*dark);
    let trunk=padNoise(vec3f(37.1*phi,24.*depth+4.*eye.side))-.5;
    let trunk2=padNoise(vec3f(59.*t-transverse*(2.5*trunk+grain),48.3*depth+12.*eye.side))-.5;
    let tear=padNoise(vec3f(39.*normal,58.*r+22.*eye.side))-.5;
    let amber=padNoise(vec3f(normal*91.,83.1*r+25.*eye.side))-.5;
    let dust=padNoise(vec3f(eye.uv*119.,11.*height+16.*eye.side))-.5;
    let mesh=smoothstep(33.,113.,px*eye.pitch.x);
    let finest=smoothstep(75.,212.,px*eye.pitch.y);
    let pigmentTrunk=trunk+.67*mesh*trunk2;
    let granules=.69*mesh*tear+.75*finest*amber+.85*finest*dust;
    let tipMask=smoothstep(-.27,.141,spray+.65*tuft+.541*knot+.45*fleck-.76*grain);
    let parted=clamp(.28+.337*tipMask+.46*trunk+.377*dark,.13,.994);
    let shortFold=smoothstep(-.135,.212,granules+.58*trunk+fleck*.414+.36*small-.32*grain);
    let substrate=.854*trunk-.23*speck+.989*granules;
    let leaf=mesh*(.635-.427*rootMask)*(1.-.673*shortFold);
    let tissue=(.72*substrate+.67*pigmentTrunk+.28*tear*tipMask)*mesh;
    let braided=enamel*strandLight*(
          tufts*bundles*parted*(1.-.73*crypt*mesh)
        + resolved*(.78*accents+.387*filaments+.423*tip-.27*cuff+.828*web+.49*leaf-.099)
        + .95*tissue + mesh*(.16*shortFold-.105));
    // Broken fibre ridges under the bright side of the dome.
    let rimSun=smoothstep(.24,.62,eye.key.x);
    let ridgeLight=1.+0.1540*rimSun*mesh*(.35+.65*strut);
    let relief=mix(engraved,braided,0.685*mesh)*ridgeLight;
    let margin=smoothstep(.952,1.108,eye.pupil+.075*folded+.043*small);
    let rootTint=mix(1.015,bands,.44+.56*lipFade);
    let gain=max(.219,rootTint+relief*(.734+.458*margin)*(1.-.456*upper));
    let veil=1.-smoothstep(.602,.691,r+.025*grain);
    return mix(vec3f(1.),shade*sepia*gain*(.839+.170*margin)*(1.-.16*upper),veil*fine);
}
// Pigment in the iris crypts and along the outer limbus. Every texture
// coordinate follows the refracted iris. The wet reflection uses n alone.
fn eyePaint(eye:Iris,c:vec3f,px:f32)->vec3f{
    let uv=eye.uv;
    let r=length(uv);
    if(r>=.766){return c;}
    let t=uv/max(.08,r);
    let side=eye.side;
    let broad=padNoise(vec3f(5.7*t,3.2*r+2.*side))-.5;
    let warp=padNoise(vec3f(uv*13.,17.*side))-.5;
    let t1=t+vec2f(-t.y,t.x)*(.071*warp+.065*broad);
    let detail=smoothstep(15.,60.,px);
    let fibre=padNoise(vec3f(16.3*t1,6.2*r+side))-.5;
    let fine=padNoise(vec3f(38.1*t1,8.4*r+11.*side))-.5;
    let pupil=eye.pupil;
    let root=exp(-sq((pupil-1.28-.196*warp-.149*fibre)/.103));
    let breakUp=padNoise(vec3f(55.*t1,17.*r+19.*side))-.5;
    let strands=(.61*fine+.48*breakUp)*smoothstep(27.,94.,px);
    let smoothLip=smoothstep(.973,1.119,pupil+.027*fibre);
    let fan=.46+(.58+.42*smoothLip)*(.866*detail*fibre+strands)+.51*broad+.53*warp;
    let umber=mix(vec3f(75.,48.,36.),vec3f(113.,79.,60.),fan);
    let rim=r-select(.045,.011,side>0.)*sq(uv.x/.655)+.031*broad-.043*warp;
    let edge=smoothstep(.587,.652,rim+.011*fibre);
    let pigment=umber*vec3f(.953-.05*side,1.-.04*side,1.09)
             *(.40+.665*smoothstep(-.19,.35,-uv.y))*(1.-(.107+.103*broad)*root);
    let pit=mix(vec3f(23.,19.,17.),vec3f(34.,27.,23.),smoothstep(-.013,.27,-uv.y));
    // Keep the corrugated pupil edge sharp at close range. The dark
    // bordering fibres disappear as their width becomes subpixel.
    let cuff=1.-(.124+.244*broad)*detail*exp(-sq((pupil-1.008-.029*warp)/.038));
    let colour=mix(pit,pigment*cuff,pupilEdge(pupil,px*eye.pitch.y));
    let iris=mix(colour,vec3f(38.,30.,26.)*(1.+.20*broad),edge);
    return mix(iris/255.,c,smoothstep(.688,.766,r));
}
fn eyeStroma(c:vec3f,eye:Iris,px:f32,sun:f32,across:f32)->vec3f{
    let uv=eye.uv;
    let r=length(uv);
    if(r>=.74){return c;}
    let radial=uv/max(.06,r);
    let grain=padNoise(vec3f(9.3*radial,6.2*r+eye.side))-.5;
    let wash=padNoise(vec3f(5.1*uv,14.*eye.side))-.5;
    let small=padNoise(vec3f(29.9*radial,15.7*r+eye.side))-.5;
    let pupil=eye.pupil;
    let outside=1.-smoothstep(.587,.669,r+.032*wash+.017*grain-select(.029,.009,eye.side>0.)*sq(uv.x/.65));
    let disc=pupilEdge(pupil,px*eye.pitch.y)*outside;
    let detail=smoothstep(18.,61.,px);
    let low=1.-smoothstep(-.20,.036,uv.y);
    let flankWeight=smoothstep(.131,.361,abs(uv.x)+.07*wash);
    let shaded=select(0.,1.-across,eye.side>0.);
    let temple=smoothstep(.07,.407,uv.x);
    let flank=flankWeight*(1.-smoothstep(.097,.335,uv.y))*(.69+.51*low)
              *(1.-.76*temple*(1.-shaded)*(1.-across));
    let bounce=mix(vec3f(.033,.017,.013),vec3f(.0075,.005,.004),shaded);
    // A field of short reflections spreads through the lower tissue
    // opposite the key, interrupted by the radial fibres.
    let fan=dot(-radial,eye.key);
    let soft=smoothstep(-.34,.83,fan+.19*wash);
    let focus=exp(-sq((r-.498+.064*wash+.024*grain)/.155));
    let opening=(.24+.76*soft)*(.21+.79*low);
    let relief=1.+.55*wash+.437*grain+.454*detail*small;
    let sunward=select(.0,across,eye.side>0.);
    let transmitted=smoothstep(.008,.441,abs(uv.x)+.071*wash);
    let central=1.-.93*transmitted;
    let caustic=vec3f(.132,.065,.037)*(1.075*sun+sunward*central)*opening*focus;
    let trough=(.43+.57*low)*central;
    let fill=vec3f(.010,.0064,.0046)*shaded*trough;
    let scatter=smoothstep(.89,1.08,pupil)*(1.-smoothstep(1.12,1.34,pupil));
    let inner=vec3f(.044,.017,.006)*(sun*(.21+.84*temple)+.81*sunward*temple)*scatter*(.62+.38*low);
    // The travelling, oblique caustic runs out against the limbus.
    let pool=exp(-sq((r-.623+.044*grain+.04*wash)/.109));
    let softRim=vec3f(.013,.008,.005)*temple*(1.-shaded);
    let amber=vec3f(.043,.018,.008)*(1.-temple)*select(1.,0.,eye.side>0.);
    let outer=(vec3f(.133,.068,.034)*sun+softRim+amber)*pool*transmitted*low;
    let veil=1.-smoothstep(.651,.738,r);
    let nasal=smoothstep(.075,.415,-uv.x+.028*wash);
    let shade=select(0.,nasal*disc*(.365+.491*across),eye.side>0.);
    let hue=mix(vec3f(.98,1.,1.06),vec3f(.864,1.024,1.108),shaded);
    let reliefTint=.86+.31*wash+.19*detail*grain-temple*(.143*(1.-shaded)+.042*sun);
    let tissue=c*mix(vec3f(1.),hue*reliefTint,disc);
    let haze=vec3f(.00185,.00129,.00102)*(1.+3.4*across);
    let warm=select(vec3f(0.),vec3f(.00216,.00139,.00112),eye.side<0.);
    // Backscatter and absorption belong to the tissue. Only the visible
    // area of the pigment edge and fibres depends on the pixel footprint.
    let innerFrame=1.-pupilEdge(pupil,px*eye.pitch.y);
    let pupilDepth=(haze+warm)*(.924*innerFrame);
    let field=(bounce*flank+caustic+fill)*disc*relief+outer*veil*(.92+.47*grain);
    let transmission=1.-.94*eye.shelter;
    let radiance=mix(vec3f(1.),irisRelief(eye,px,grain,small,wash),disc);
    let pigment=(tissue*(1.-.486*eye.shelter*disc)+(field+inner)*transmission)*radiance;
    let returnLight=1.-.069*innerFrame;
    let openLight=vec3f(.0023,.00126,.00071)*disc*(.76+.47*shaded)*(.36+.58*low)*radiance;
    let fieldLight=(pigment+openLight)*(1.-shade)*returnLight;
    // The buried iris root sits under a pigmented annulus at the
    // corneal edge. The iris rim projects through the cornea but the
    // insertion at the translucent edge is closer to the front surface.
    let lower=smoothstep(.011,.334,-uv.y);
    let edgeR=mix(r,length(eye.surface.xy),0.16);
    let rootR=0.51+0.115*sq(radial.x)+.013*wash+.014*grain+.006*detail*small;
    let annulus=smoothstep(rootR-0.014,rootR+0.027,edgeR);
    // The corneal margin obscures the buried part of the iris. In a
    // raking beam the bright fringe of returning light passes above it.
    let ray=max(across,smoothstep(.0,.96,sun*1.35)*.789);
    let warmRoot=mix(vec3f(.0076,.0043,.0028),vec3f(.011,.0062,.0046),shaded);
    let limbPitch=smoothstep(38.,82.,px*eye.pitch.y);
    let fringeGrain=padNoise(vec3f(uv*71.,7.*eye.side))-.5;
    let rootFold=smoothstep(-.141,.14,grain+.56*small+.48*fringeGrain);
    let limbalTint=1.+limbPitch*0.61*(.64*fringeGrain+.21*rootFold-.181);
    let shadeRoot=warmRoot*(1.+.37*grain+.16*wash+.28*small*detail)*limbalTint;
    let depth=select(0.9,0.69,eye.side>0.)*(1.-ray*0.968);
    let zone=lower*annulus*veil*(1.-.594*temple);
    let rim=mix(fieldLight,shadeRoot,depth*zone);
    let positiveSide=eye.side>0.;
    let deep=central*across;
    let far=smoothstep(.465,.635,r+.02*wash+.023*grain);
    let absorb=mix(vec3f(.871,.961,1.021),vec3f(.70,.872,1.01),deep);
    let tint=select(vec3f(.921,.956,.984),absorb,positiveSide);
    let material=rim*mix(vec3f(1.),tint,disc*(1.-.9*far));
    let slope=exp(-sq((r-.596+.021*grain+.035*wash)/.115));
    let transmittedRim=vec3f(.016,.008,.005)*slope*sunward*low*(1.-nasal)*(.92+.4*grain);
    // The ridges immediately outside the pupil interrupt the amber band.
    // Distinct from the fibres in the deeper layer.
    let weave=padNoise(vec3f(radial*14.6,5.*r-6.3*eye.side))-.5;
    let arch=exp(-sq((r-.498+.026*grain+.022*wash)/.072))*(1.-annulus);
    let core=exp(-sq((pupil-1.20+.065*grain+.127*weave)/.23));
    let straw=exp(-sq((pupil-1.308+.095*grain+.11*weave-.06*small)/.125));
    let sparkle=smoothstep(.027,.431,weave+.69*small+.4*grain);
    let flash=arch*(.59+.67*relief)*(.04+.56*soft+.46*low)*low;
    let gather=select(.76,.195,positiveSide)*(1.-.52*temple);
    let returnBeam=vec3f(.0096,.0035,.0016)*flash*gather*(1.+.52*weave+.35*small);
    let recess=1.-0.197*core*disc*(.84-.70*sparkle)*(1.-.79*across);
    let collarette=straw*disc*sparkle*(.42+.58*low);
    let gold=0.68*vec3f(.037,.023,.012)*collarette*(1.-.78*across);
    let lit=material*recess+(returnBeam+gold)*(.47+.53*radiance)+transmittedRim*veil;
    let folds=clamp(radiance,vec3f(.32),vec3f(1.93))-1.;
    let reliefMask=detail*disc*(1.-.72*annulus)*low;
    // Some of the dark eye's shorter radial fibres are only separated
    // once the eye spans several dozen pixels. Conserve their mean
    // brightness under foreshortening and in the smaller source views.
    let visible=smoothstep(39.,81.,px*eye.pitch.y);
    let smallScale=visible*(1.-smoothstep(124.,233.,px*eye.pitch.x));
    let contrast=select(0.,0.528*smallScale*(1.-.62*across),positiveSide);
    let variation=vec3f(1.)+(.198+contrast)*reliefMask*folds;
    let ring=smoothstep(.72,.96,pupil)*(1.-smoothstep(.97,1.14,pupil));
    let fringe=1.-.91*smoothstep(-.24,.036,uv.y);
    let absorbRing=0.313*ring*visible*(.56+.44*fringe)*(.94-.65*small-.43*weave);
    let cuffLight=exp(-sq((pupil-1.113+.093*small+.068*grain)/.067));
    let rimLight=disc*visible*cuffLight*fringe*(.17+.71*sparkle+.095*low);
    // Warm light below the iris and the slightly darker amber
    // reflection of its fringe at the lower edge of the pupil.
    let underRim=smoothstep(.35,.976,pupil);
    let radialLight=smoothstep(.039,.224,-uv.y);
    let depthMask=innerFrame*(.48+.52*radialLight);
    let lateral=select(.44+.85*sun,.36+.52*across,positiveSide);
    let slopeLight=(.102+.898*underRim)*(.59+.41*weave+.28*grain);
    let tissueGlow=vec3f(.0073,.0031,.0018)*slopeLight*depthMask*(.41+1.83*lateral);
    let roll=exp(-sq((r-.511+.026*grain+.02*wash)/.132))*disc;
    let ochre=vec3f(.00454,.00076,.00009)*roll*low*(.49+.52*weave+.35*small)*(.36+1.67*lateral);
    let reflected=vec3f(.0031,.00138,.00093)*zone*low*(.23+.94*lateral);
    let layer=lit*variation+pupilDepth+.803*(tissueGlow+reflected+ochre*radiance);
    let cuffColour=vec3f(.033,.016,.008)*rimLight*0.7512;
    let irisLight=visible*disc*(1.-.73*annulus)*(.51+.49*low)*(.61+.39*shaded);
    let poolLight=vec3f(.0067,.0046,.0033)*irisLight*(1.-.71*across)*(.742+.416*grain+.771*weave)*radiance;
    let shadePupil=depthMask*visible*(.174+.096*shaded);
    // A narrow strip of light reaches the outer crypts from the
    // transparent corneal margin. Fall off into the opaque annulus.
    let slopeBand=r+.015*wash+.014*grain;
    let border=smoothstep(.565,.696,slopeBand)*(1.-smoothstep(.709,.74,r));
    let outerMask=border*smoothstep(.155,.502,uv.x)*(1.-smoothstep(-.03,.21,uv.y));
    let bounceBack=vec3f(.047,.021,.011)*outerMask*(.71+.46*small+.41*grain+.25*weave)
          *select(1.,.31+.15*across,positiveSide)*(1.-.63*across);
    return layer*(1.-absorbRing)*(1.-shadePupil)+cuffColour+poolLight+0.7700*bounceBack;
}
// Transform the corneal normal back through the upper lid, so the shadow
// of the arch follows the lid independently of the direction of the eye.
fn eyeCover(p:vec3f,n:vec3f)->f32{
    if(g.gaze.w<.5){return 1.;}
    let skull=joint(8u);
    let side=sign((skull*(p-vec4f(g.base.xyz,1.)*skull)).x);
    let local=(joint(select(16u,15u,side>0.))*n).xyz*vec3f(side,1.,1.);
    let u=1.29*dot(local,vec3f(.8417,-.2452,-.4811));
    let y=1.29*dot(local,vec3f(0.,.8910,-.4540));
    let t=clamp((u-.072)/.977,-1.,1.);
    let arch=.43*sqrt(max(0.,1.-t*t))-.014+.122*t
            +.117*smoothstep(.42,1.,t)-.163*smoothstep(.41,.84,-t);
    let height=sqrt(max(.01,1.6641-u*u))*sin(arch);
    return smoothstep(-.035,.298,height-y);
}
// An extended gap in the tree canopy, interrupted by a tapered limb
// and the fork that grows from it. The silhouette belongs to the light.
// Let the moving lid occlude the opening without rotating the
// branches reflected in it. The canopy stays fixed in world space.
fn eyeOpening(delta:vec2f,radius:vec2f,aa:f32)->f32{
    return eyeWindow(delta,radius,aa,radius.x*123.+radius.y*35.);
}
fn eyeWindow(delta:vec2f,radius:vec2f,aa:f32,seed:f32)->f32{
    let falloff=eyePatch(delta,radius,aa);
    let core=eyePatch(delta,radius*vec2f(.561,.735),aa);
    let resolved=1.-smoothstep(.000059,.00092,aa);
    let body=mix(falloff,.427*falloff+1.391*core,resolved);
    let detail=1.-smoothstep(.000012,.000218,aa);
    if(body<.0002 || detail<.005){return body;}
    let axis=vec2f(cos(seed),sin(seed));
    let q=vec2f(dot(delta,axis),dot(delta,vec2f(-axis.y,axis.x)));
    let leaves=padNoise(vec3f(q*vec2f(33.,62.),seed))-.5;
    let lace=padNoise(vec3f(q*vec2f(89.,101.),17.+seed))-.5;
    let buds=padNoise(vec3f(q*vec2f(157.,141.),11.-seed))-.5;
    let raw=leaves+.91*lace+.68*buds;
    let footprint=sqrt(aa);
    let h=length(delta/radius);
    let edge=.112+.89*footprint/min(radius.x,radius.y);
    let rim=1.92+.627*leaves-.358*lace;
    let canopy=1.-smoothstep(rim-edge,rim+edge,h);
    let penumbra=0.0460+31.*footprint;
    let density=raw+.12-.078*h;
    let gaps=smoothstep(-penumbra,penumbra,density);
    let stem=q.y-.007+.0023*sin(99.*q.x+seed)+.0046*leaves+.0012*lace;
    let splay=stem-.46*(q.x+.013)+.004*leaves+.002*lace;
    let branch=.00044+1.31*footprint;
    let radiusA=.00321+.00161*smoothstep(-.035,.034,q.x);
    let limb=smoothstep(radiusA-branch,radiusA+branch,abs(stem));
    let near=smoothstep(-.013,-.003,q.x)*(1.-smoothstep(.003,.014,footprint));
    let fork=mix(1.,smoothstep(.00184-branch,.00184+branch,abs(splay)),near);
    let stalk=q.x+.006+.325*q.y+.0029*leaves+.0021*lace;
    let shoot=eyePatch(vec2f(stalk,q.y),vec2f(.00172,.039),aa);
    let light=(.028+1.557*gaps)*(.029+.971*limb*fork)*(1.-.87*shoot);
    // Fine trailing leaves break the bright opening. Vary the width of
    // the narrow offshoots as they turn into the opening, then integrate
    // the angled stems over the reflected pixel footprint.
    let twist=q.y+.38*q.x-.019+.0023*sin(106.*q.x+3.5)+.0013*lace;
    let wing=abs(twist+.005+.006*buds);
    let shape=smoothstep(.0006, .065,abs(q.x));
    let small=smoothstep(.0017-branch,.0021+branch,wing);
    let curl=abs(q.x-.003+twist*.241+.0017*buds);
    let line=mix(1.,smoothstep(.00105-branch,.0015+branch,curl),smoothstep(.0,.018,twist));
    let fine=padNoise(vec3f(q*vec2f(237.,273.),31.+seed))-.5;
    let close=1.-smoothstep(.000012,.000115,aa);
    let dew=smoothstep(-penumbra,penumbra,density+.31*fine-.025);
    let dapples=mix(light,(.038+1.62*dew)*(.041+.959*limb*fork)*(1.-.76*shoot)
                     *(.113+.887*small*line)*(1.+.935*fine),0.728*close*(1.-.231*shape));
    return body*mix(1.,dapples*(.087+.913*canopy),detail);
}
// Angular footprint on the half-vector chart q. Differentiate the
// reflected ray along both tangents to the camera, including foreshortening
// on the sphere. This has unit scale when the view points along chart Z.
fn eyeSpread(q:vec3f,v:vec3f,n:vec3f,c:f32)->f32{
    let u=n.xy-q.xy*dot(q,n);
    let t=v.xy-q.xy*dot(q,v)+u/c;
    let sum=c*c*(2.-dot(q.xy,q.xy))-2.*c*dot(u,t)+dot(t,t)-dot(u,u);
    return clamp(.5*sum/max(.019,q.z*q.z),.40,10.);
}
// Preserve the glints already calibrated in the source view. As the
// camera turns, Fresnel weighting follows the incident ray. Near the
// silhouette, both entering and returning rays must clear the wet rim.
fn eyeReturn(c:f32,normalZ:f32)->f32{
    let x=1.-c;
    let y=1.-sat(normalZ);
    let a=.021+.979*x*sq(sq(x));
    let b=.021+.979*y*sq(sq(y));
    let ratio=a/b;
    let response=mix(1.+.66*(a-b)/(a+b),ratio,1.-smoothstep(.32,.97,ratio));
    // Relative projected opening of the shallow socket. Apply it to
    // each crossing and leave the calibrated opening unchanged on axis.
    let u=1.+sq(.194/max(.095,normalZ));
    let projected=min(1.,u/(1.+sq(.194/max(.018,c))));
    return response*sq(projected);
}
fn eyeGloss(c:vec3f,eye:Iris,n:vec3f,v:vec3f,p:vec3f,px:f32,sun:f32,keyDir:vec2f)->vec3f{
    // Use the same perspective ray for the refracted iris and the wet surface.
    let view=unit(v-(p-g.aim.xyz)*select(0.,1./max(1.,g.base.w),g.base.w>.1));
    let r=reflect(-view,n);
    let key=vec3f(-dot(r.xz,keyDir),r.y,dot(r.xz,vec2f(keyDir.y,-keyDir.x)));
    let keyV=vec3f(-dot(view.xz,keyDir),view.y,dot(view.xz,vec2f(keyDir.y,-keyDir.x)));
    let keyN=vec3f(-dot(n.xz,keyDir),n.y,dot(n.xz,vec2f(keyDir.y,-keyDir.x)));
    let qa=unit(key+vec3f(0.,0.,1.));
    let qb=unit(r+vec3f(0.,0.,1.));
    let a=qa.xy;
    let b=qb.xy;
    let incidence=sat(dot(n,view));
    let variance=sq(0.326/max(1.,px));
    let aa=variance*eyeSpread(qa,keyV,keyN,max(.09,incidence));
    let bb=variance*eyeSpread(qb,view,n,max(.09,incidence));
    let detail=smoothstep(11.,32.,px);
    let t=a.y-0.3040;
    let d=vec2f(a.x+0.86344-.208*t+.0047*detail*sin(83.*t),t);
    let twigs=padNoise(vec3f(d*vec2f(31.,23.),1.53))-.5;
    // As the head turns, the nasal fold covers the broader bottom of the gap.
    let show=1.-smoothstep(.093,.327,-g.gaze.x);
    let gap=eyeWindow(d,vec2f(0.04013,.0832+.0217*show+0.00637),aa,8.0350);
    let notch=eyePatch(d-vec2f(.034+.51*t,-.024),vec2f(.0106,.081),aa);
    let small=eyeOpening(d-vec2f(.096,.043),vec2f(.024,.052),aa);
    let shelter=1.-.55*smoothstep(.52,.81,dot(g.gaze.xz,keyDir));
    // The lower edge of this opening passes under the projecting
    // brow. The sky is clipped most as the fox looks into the key.
    let toward=smoothstep(.177,.34,dot(g.gaze.xz,keyDir));
    let visor=toward*smoothstep(.21,.43,g.gaze.y)*(1.-smoothstep(.48,.64,g.gaze.y));
    let toe=1.-0.5500*visor*(1.-smoothstep(.166,.284,a.y));
    let beam=toe*(2.597*gap*(1.-.82*notch)+.130*small)*(1.+1.27*detail*twigs)*smoothstep(-.986,-.902,key.z)*shelter;
    // The high branch splits the smaller streak seen on the left.
    let turn=smoothstep(.113,.289,-g.gaze.x);
    let slope=b.y-0.16494-0.00390-0.205*b.x+.006*sin(31.*b.x);
    let line=vec2f(b.x-0.3662,slope);
    let branch=padNoise(vec3f(b*vec2f(20.,36.),4.2))-.5;
    let twig=eyePatch(vec2f(line.x+.029-.28*slope,slope),vec2f(.012,.063),bb);
    let bit=eyeOpening(line-vec2f(0.14276,-0.0185),vec2f(0.04912,0.019984),bb)*(1.+0.37000*(1.-turn));
    let split=eyeWindow(line,vec2f(0.07848,0.0272+0.01212*turn),bb,10.65000)*(1.-0.56160*(1.-turn))*(1.-.48*twig);
    let low=eyeOpening(vec2f(b.x+0.3386+.009*branch,b.y-0.15146-.091*(b.x+0.3386)+.013*branch),vec2f(0.04932,0.023986),bb);
    let leaf=eyeOpening(vec2f(b.x-0.803+.275*(b.y-.306)+.013*branch,b.y-.306),vec2f(.0342,.0751),bb);
    let diffuse=(.365*leaf*(1.-.96*turn)+(.067+0.2890*turn)*split+(.267-.142*turn)*bit+(0.19212-0.14424*turn)*low)
                *(1.+1.18*detail*branch)*smoothstep(-.99,-.921,r.z);
    let haze=eyePatch(a-vec2f(-.715,.246),vec2f(.124,.096),aa);
    let thin=eyePatch(line,vec2f(.169,.072),bb);
    let fresnel=sq(1.-sat(dot(n,view)));
    let cover=eyeCover(p,n);
    let leaves=padNoise(r*vec3f(11.,6.,14.))-.5;
    let shade=smoothstep(-.24,.31,leaves+.57*branch-.14*twigs);
    let skylight=smoothstep(-.05,.431,r.y+.122*leaves)*(.49+.81*shade);
    let clear=smoothstep(-.328,.273,leaves+.9*branch+.66*twigs);
    let nest=padNoise(vec3f(b*vec2f(176.,223.),.6))-.5;
    let breaks=smoothstep(-.075,.145,leaves+.613*branch-.10+.46*nest);
    let cutout=mix(1.,.603+1.08*breaks,smoothstep(53.,131.,px));
    // The sky between the bright gaps bends over the dome. A lower
    // tier of branches interrupts it in reflected world directions.
    let bow=b.y-.246-.073*(abs(b.x)-.581)-.052*leaves-.026*branch-.021*b.x;
    let blue=eyePatch(vec2f(abs(b.x)-.584,bow),vec2f(.137,.044),bb);
    let ridge=eyePatch(vec2f(abs(b.x)-.565,bow+.062+.028*branch),vec2f(.187,.022),bb);
    let rim=padNoise(vec3f(b*vec2f(17.,41.),3.6))-.5;
    let grove=smoothstep(-.233,.204,rim+.841*leaves+.731*branch+.382*nest);
    let limb=bow+.017*sin(20.*b.x+.364)+.019*rim+.007*leaves;
    let shadow=eyePatch(vec2f(limb,0.),vec2f(.008,.12),bb);
    let bole=eyePatch(vec2f(abs(b.x)-.562+.038*leaves+.27*bow,0.),vec2f(.016,.12),bb);
    let lace=(blue+.37*ridge)*(.131+1.88*grove)*(1.+1.31*detail*rim)*(1.-.90*shadow)*(1.-.90*bole);
    let sky=cutout*(.0175*haze*(1.+1.7*detail*twigs)+.0119*thin*(1.+1.28*detail*branch))
            *mix(1.,.158+.678*clear,detail)+.00205*skylight+.0051*fresnel;
    let across=smoothstep(.598,.891,dot(g.gaze.xz,keyDir))*g.gaze.w;
    let window=a-vec2f(-.664,0.23308);
    let lower=eyeOpening(window,vec2f(.04,.0515),aa);
    let stem=eyePatch(window+vec2f(.38*window.y-.017,.005),vec2f(.009,.068),aa);
    let slant=a.y-0.24052-.184*(a.x+.46)+.014*twigs;
    let stripe=eyePatch(vec2f(a.x+.414,slant),vec2f(.066,.039),aa);
    let streak=eyePatch(vec2f(a.x+.406,slant-.008),vec2f(.061,.019),aa);
    let gapLight=1.-.70*eyePatch(vec2f(a.x+.455-.32*slant,slant),vec2f(.008,.064),aa);
    // The smaller, lower gap fragments against the same stand of trees.
    let branchlet=padNoise(vec3f(a*vec2f(43.,79.),6.2))-.5;
    let buds=padNoise(vec3f(a*vec2f(93.,127.),-7.))-.5;
    let spray=slant+.61*(a.x+.385)+.008*branchlet+.005*twigs;
    let speckle=1.-smoothstep(.00003,.00035,aa);
    let dark=eyePatch(vec2f(spray,0.),vec2f(.0054,.12),aa);
    let plume=1.+speckle*(1.66*branchlet+1.26*buds);
    let distant=lower*(1.-.70*stem)*(.943+.817*detail*twigs)
            +(stripe+.375*streak)*gapLight*(0.10732+.069*detail*twigs)*max(.053,plume)*(1.-.90*dark);
    let open=mix(beam,.007*beam+.976*distant,across);
    let pigment=eyeStroma(c,eye,px,sun,across)*(.79+.21*cover);
    let keyGain=eyeReturn(incidence,qa.z);
    let fillGain=eyeReturn(incidence,qb.z);
    let white=vec3f(1.,.982,.904);
    let cool=mix(vec3f(.911,.986,1.),white,.71*(1.-smoothstep(-.49,-.24,b.x)));
    let tint=mix(white,cool,1.-smoothstep(.49,.737,b.x));
    let reflection=max(white*open*(.91+.09*cover)*keyGain,tint*diffuse*(.77+.23*cover)*fillGain);
    let canopy=vec3f(.672,.849,.879)*lace*(.019+.015*across)*(.49+.51*cover)*fillGain;
    // Low sky visible through two neighbouring trees. This return
    // lies between the two bright reflected openings. Keep it in
    // reflected world space as the animal and observer turn.
    let east=b-vec2f(.641,.199);
    let bowl=east.y-.18*east.x;
    let pool=eyePatch(vec2f(east.x,bowl),vec2f(.118,.138),bb);
    let fringe=eyePatch(vec2f(east.x+.125,east.y-.121),vec2f(.202,.061),bb);
    let groveEdge=eyePatch(vec2f(b.x+.667,b.y-.288),vec2f(.116,.105),bb);
    let skyMask=(pool+.55*fringe+.413*groveEdge)*smoothstep(-.013,.144,b.y+.04*leaves);
    let bp=max(.0004,sqrt(bb));
    let highStem=abs(b.x-.641-.165*east.y-.162*sq(east.y)+.008*branch);
    let stemLight=smoothstep(.011-bp,.018+bp,highStem);
    let arm=abs(b.y-.13-.59*east.x-.042*leaves);
    let armLight=smoothstep(.004-bp,.009+bp,arm);
    let breaksLight=padNoise(vec3f(149.*b.x,117.*b.y,6.7))-.5;
    let crown=leaves+.47*branch+.56*detail*rim+.41*detail*nest;
    let openings=smoothstep(-.23-.61*bp,.19+.65*bp,crown+.21*breaksLight);
    let moss=padNoise(vec3f(b*vec2f(93.,181.),4.5))-.5;
    let filigree=smoothstep(-.108-bp,.173+bp,openings+.53*moss-.124+.52*breaksLight);
    let clefts=mix(openings,filigree,.61*smoothstep(48.,135.,px));
    let dapple=(.103+.897*armLight*stemLight)*(.123+1.867*clefts+.51*detail*breaksLight);
    let twinkle=smoothstep(.22,.56,crown+.61*breaksLight)*detail*armLight*stemLight;
    let gapReturn=max(.094,.64+1.025*(dapple-.75))+.51*twinkle;
    // The sky return narrows where a second reflected bough covers
    // the upper part of the cornea. Strong gaps remain separate.
    let spark=padNoise(vec3f(b*vec2f(86.,111.),8.5))-.5;
    let broken=smoothstep(-.082-1.44*bp,.133+1.44*bp,crown+.32*spark+.47*breaksLight);
    let accents=armLight*stemLight*(1.-smoothstep(.004,.016,bp));
    let fleck=1.+accents*(0.45*(broken-.53)+.41*detail*spark);
    let beyond=smoothstep(.11,.264,-g.gaze.x);
    let skyDye=mix(vec3f(1.076,.979,.869),vec3f(1.445,.939,0.466),beyond);
    let shadowTint=mix(vec3f(1.106,1.023,.955),vec3f(.38,.455,.409),beyond);
    let dye=mix(shadowTint,skyDye,smoothstep(-.32,.19,b.x));
    let energy=max(0.,0.036*gapReturn*skyMask*fleck*(1.-.144*turn*smoothstep(.35,.57,-b.x)));
    // The lower crown shades the diffuse sky beside the split opening.
    // Follow the reflected direction, leaving direct glints unobstructed.
    let bank=smoothstep(.112,.271,b.x)*(1.-smoothstep(.554,.657,b.x));
    let shadeTop=.372+.032*leaves+.026*branch;
    let gapScreen=smoothstep(.06-bp,.178+bp,b.y)*(1.-smoothstep(shadeTop-.053-bp,shadeTop+.046+bp,b.y));
    let front=1.-smoothstep(.161,.326,-g.gaze.x);
    let screen=bank*gapScreen*front;
    let transmission=1.-0.9430*screen;
    let canopyLight=dye*energy*fillGain*(.51+.49*cover)*transmission;
    let scattered=vec3f(.668,.887,.948)*sky*(.56+.44*cover)+canopy;
    // Side shelter is strongest for the broad return from the trees.
    let hollow=smoothstep(.14,.32,b.y)*(1.-smoothstep(.35,.49,b.y));
    let reflected=1.-0.4056*screen*hollow*(1.-smoothstep(.39,.53,b.x));
    let direct=pigment+scattered*transmission+reflection*reflected;
    // Scattered skylight and the unobstructed gaps occupy the same
    // patch of the cornea. Let the brighter, direct return dominate.
    let room=max(.00001,0.062-lum(direct));
    let medium=lum(canopyLight);
    let response=room*(1.-exp(-medium/room))/max(.000001,medium);
    return direct+response*canopyLight;
}

// The exposed membrane rotates with the globe. Its contact shadows follow
// the two eyelids independently, so the white never sticks to the iris.
fn canthusDistance(n:vec3f,side:f32,upper:bool)->f32{
    let jointID=select(18u,17u,side>0.)-select(0u,2u,upper);
    let l=1.29*(joint(jointID)*n).xyz*vec3f(side,1.,1.);
    let u=dot(l,vec3f(.84167,-.24516,-.48113));
    let y=dot(l,vec3f(0.,.89101,-.45399));
    let x=(u-.072)/.977;
    let t=clamp(x-.0327*smoothstep(.25,.97,x)+.0235*exp(-sq((x-1.)/.188)),0.,1.12);
    let fold=.019+.077*smoothstep(.39,.72,t)+.139*smoothstep(.72,1.,t)
            +(.037-.019*side)*smoothstep(.25,.97,t);
    let angle=asin(clamp(y*inverseSqrt(max(.028,1.6641-u*u)),-.98,.98));
    let offset=select(fold-angle,angle-fold,upper);
    let wall=max(0.,offset)/.417;
    return .71*(1.-length(vec2f(t,wall)));
}
fn scleralLight(base:vec3f,eye:Iris,n:vec3f,v:vec3f,px:f32)->vec3f{
    let a=eye.surface;
    if(eye.side==0. || a.z<.055 || abs(a.x)<.49){return base;}
    let side=eye.side;
    let released=1.-smoothstep(.078,.43,lidAngle(g.base.xyz+vec3f(side,0.,0.)));
    if(released<=0.){return base;}
    let detail=smoothstep(42.,134.,px);
    let film=reflect(-v,n);
    let sky=smoothstep(-.49,.36,film.y)*(.37+.63*smoothstep(-.62,.48,dot(film,g.sky[0].L.xyz)));
    if(a.x<0.){
        // Darker lacrimal fold. Keep the small wet return behind the
        // caruncle and away from the refracted edge of the coloured iris.
        let inward=smoothstep(.512,.772,-a.x)*smoothstep(.10,.392,-a.y);
        let join=smoothstep(.642,.744,length(a.xy));
        if(inward*join<.001){return base;}
        let branch=padNoise(vec3f(18.*a.xy,side*11.))-.5;
        let furrow=a.x-.31*a.y+.532+.034*branch;
        let bead=exp(-sq(furrow/.009))*(.36+.64*sky);
        let rolled=.21+.67*smoothstep(-.04,.02,furrow)+.43*branch;
        let body=vec3f(.0124,.0071,.0061)*rolled;
        let glisten=vec3f(.018,.019,.020)*bead*(1.+1.43*branch);
        return base+released*inward*join*(body+glisten);
    }
    if(a.x<.781){return base;}
    let upper=canthusDistance(n,side,true);
    let lower=canthusDistance(n,side,false);
    let border=min(upper,lower);
    // Arclength along the eye instead of the foreshortened corneal chord.
    let uv=1.29*vec2f(atan2(a.x,a.z),asin(clamp(a.y/1.29,-.999,.999)));
    let broad=padNoise(vec3f(uv*vec2f(5.,7.),12.*side))-.5;
    let fold=padNoise(vec3f(uv*vec2f(11.,25.),8.*side))-.5;
    let grain=padNoise(vec3f(uv*vec2f(41.,55.),4.*side))-.5;
    let limbus=smoothstep(.789,1.041,a.x+.036*broad+.015*fold);
    let pearl=smoothstep(.959,1.114,a.x+.021*broad+.012*fold);
    // The slender russet vessels separate and taper before the limbus.
    let spoke=atan2(a.y,a.x);
    let lane=(spoke+.044*uv.x+.063*broad+.015*fold+.004*grain)/.127;
    let shift=unpack4x8unorm(hash(bitcast<u32>(i32(floor(lane)))+select(73u,199u,side>0.)));
    let root=(fract(lane)-.29-.42*shift.x)*.127;
    let split=smoothstep(.002,.24,1.42+.19*shift.z-uv.x);
    let small=root+(.023+.011*fold)*split*sign(shift.w-.5)+.003*grain;
    let width=sqrt(sq(.00247)+sq(.42/max(1.,px)));
    let branch=exp(-.5*sq(root/width))+.59*split*exp(-.5*sq(small/(.84*width)));
    let twigs=.23+.77*smoothstep(-.174,.294,fold+.97*broad+.16*grain);
    let vessel=.00247/width*branch*detail*(.38+.77*shift.y)*twigs*smoothstep(.978,1.291,uv.x+.17*broad);
    let contact=border+.009*fold+.005*grain;
    let cover=smoothstep(-.012,.128,contact);
    let edge=exp(-sq((contact-.015)/.027));
    let relief=.994+.288*broad+.182*fold+detail*.149*grain;
    let colour=mix(vec3f(1.,.919,.85),vec3f(1.014,1.138,1.453),pearl);
    let shade=colour*relief*(.374+.787*cover-.144*edge);
    let tissue=shade*(vec3f(1.)-vec3f(.039,.329,.246)*vessel);
    let seam=.031*exp(-sq((contact-.023)/.007))*(.14+.86*sky)*(.53+fold+.33*grain);
    let fillLight=vec3f(.0061,.0053,.0052)*(.22+.78*cover)*(1.+broad);
    return mix(base,base*tissue+fillLight+vec3f(.83,.931,1.)*seam,released*limbus);
}

// A narrow, broken reflection follows the return of the lower wet lid.
// The material is also used for lips. Restrict it to the corneal shell.
fn tearLine(p:vec3f,n:vec3f,v:vec3f)->vec3f{
    let skull=joint(8u);
    let q=(skull*(p-vec4f(g.base.xyz,1.)*skull)).xyz;
    let side=sign(q.x);
    let radial=vec3f(abs(q.x),q.yz)-vec3f(2.1584,-.49291,-.96740);
    let radius=length(radial);
    let up=dot(radial,vec3f(0.,.89101,-.45399));
    if(abs(radius-1.412)>.125 || up>.39){return vec3f(0.);}
    let tangent=dot(radial,vec3f(.84167,-.24516,-.48113));
    let released=1.-smoothstep(.049,.34,lidAngle(g.base.xyz+vec3f(side,0.,0.)));
    let exposed=released*(1.-smoothstep(-.347,-.069,up))*(1.-smoothstep(.605,.934,abs(tangent)));
    let wet=padNoise(vec3f(radial*26.+vec3f(0.,0.,side*5.)))-.5;
    let px=g.aim.w*magnify(dot(p-g.aim.xyz,v));
    let width=sqrt(.000024+sq(.323/max(1.,px)));
    let bead=exp(-.5*sq((radius-1.422+.018*wet)/width))*.00755/width;
    let sky=reflect(-v,n);
    let window=smoothstep(-.43,.51,sky.y);
    let key=smoothstep(-.54,.45,dot(sky,g.sky[0].L.xyz));
    let cut=smoothstep(.015,.38,wet+.13*sin(32.*tangent));
    // The meniscus gathers in short stretches between the folds.
    let folds=padNoise(vec3f(.48*radial.xy,7.8*tangent+3.4*side));
    let gaps=smoothstep(.17,.69,folds+.38*wet);
    let streak=.005+(.044+.358*cut)*gaps;
    // At the two canthi the fluid turns up and back under the arch.
    // Preserve the original central return and carry a quieter reflection
    // out to the raised corners. The contact line stays on the lid.
    let temporal=smoothstep(.26,.79,tangent);
    let nasal=smoothstep(.33,.72,-tangent);
    let high=1.-smoothstep(-.136,.045,up-.31*temporal);
    let wall=1.-smoothstep(.918,1.18,abs(tangent));
    let foot=high*wall*released;
    let ripple=padNoise(vec3f(radial*16.+vec3f(3.,11.,side*6.)))-.5;
    let grain=padNoise(vec3f(radial*48.+vec3f(4.,9.,side*7.)))-.5;
    let returnLine=radius-1.423+.018*wet-.014*nasal+.012*ripple+.005*grain;
    let narrow=sqrt(sq(.0063)+sq(.32/max(1.,px)));
    let ridge=.0063/narrow*exp(-.5*sq(returnLine/narrow));
    let skin=exp(-.5*sq((returnLine-.003)/.018));
    let arc=smoothstep(-.15,.24,ripple+.81*wet+.91*grain+.16*folds);
    let gloss=(.12+.53*window+.39*key)*(.128+1.12*arc);
    let corners=.013+.244*temporal+.140*nasal;
    let fissure=.31+.69*smoothstep(-.43,.154,grain-.69*wet+.52*ripple);
    let light=foot*(.82+.38*ripple)*corners*(.079*skin+fissure*gloss*ridge);
    let silver=vec3f(.83,.932,1.)*streak*bead*exposed*(.22+.51*window+.34*key);
    return silver+vec3f(.805,.906,1.)*light;
}

// The skull is rigid. Work in centimetres about the centre of the nose.
fn noseLocal(p:vec3f)->vec3f{
    let skull=joint(select(0u,8u,g.gaze.w>.5));
    return (skull*(p-vec4f(g.oral.xyz+vec3f(0.,-2.61,7.55),1.)*skull)).xyz;
}
// Slightly domed cells of the wet nose. Wrap a jittered field around the
// muzzle in skull space. The narrow furrows between cells hold less sky.
fn noseCells(p:vec3f,px:f32)->vec4f{
    if(px<=8.){return vec4f(0.);}
    let u=p.xy*vec2f(14.2,15.8)*inverseSqrt(max(.31,.569+.53*p.z));
    let q=vec2f(.894*u.x+.447*u.y,.894*u.y-.447*u.x)
          +.174*sin(u.x*vec2f(1.,1.537)+u.y*vec2f(1.882,-.823));
    var nearest=9.;
    var next=9.;
    var seed=vec3f(0.);
    var neighbour=vec2f(0.);
    for(var j=-1;j<=1;j++){
        for(var i=-1;i<=1;i++){
            let b=floor(q)+vec2f(f32(i),f32(j));
            let cell=bitcast<vec2u>(vec2i(b));
            let dye=unpack4x8unorm(hash(cell.x+cell.y*21319u));
            let d=q-b-(.061+.878*dye.xy);
            let r=dot(d,d);
            if(r<nearest){
                next=nearest; neighbour=seed.xy;
                nearest=r; seed=vec3f(d,dye.z-.5);
            }else if(r<next){
                next=r; neighbour=d;
            }
        }
    }
    // Distance to the boundary between the nearest two cells. The narrow
    // rolled edge faces its neighbour. Fade it before it falls below a pixel.
    let span=seed.xy-neighbour;
    let inv=inverseSqrt(max(.01,dot(span,span)));
    let edge=.5*(next-nearest)*inv;
    let resolve=smoothstep(29.,94.,px);
    let crest=smoothstep(.006,.101,edge)-.773;
    let rolled=span*(inv*resolve*.42*exp(-sq((edge-.064)/.054)));
    return vec4f(seed.xy+rolled,seed.z,crest)*smoothstep(8.,53.,px);
}
fn noseLight(c:vec3f,n:vec3f,v:vec3f,ao:f32,p:vec3f,pigment:f32)->vec3f{
    let skull=joint(select(0u,8u,g.gaze.w>.5));
    let rounded=unit(vec4f(p*vec3f(.68,1.27,1.46),0.)*skull);
    let detail=mix(n,rounded,.321*smoothstep(.062,.485,p.y)*smoothstep(.7,.93,ao));
    let facing=sat(dot(n,v));
    let grain=clamp((pigment-.119)*5.74,-.104,.111);
    let px=g.aim.w*sqrt(facing);
    let pores=noseCells(p+vec3f(.093,-.087,0.)*grain,px);
    // Damp patches span neighbouring cells. Short ridges and troughs
    // move the sky reflection in different directions as the head turns.
    let damp=padNoise(p*vec3f(4.66,5.31,4.18)+vec3f(13.,3.,11.))-.5;
    let resolved=smoothstep(25.,91.,px);
    let fine=(padNoise(p*39.31)-.5)*smoothstep(36.,125.,px);
    let slope=vec2f(.894*pores.x-.447*pores.y,.894*pores.y+.447*pores.x);
    let ripple=slope*.073+vec2f(.043,-.035)*(pores.z+fine);
    let grainN=vec4f(ripple,-.47*dot(ripple,p.xy),0.)*skull;
    let h=unit(reflect(-v,unit(detail+grainN))+vec3f(0.,0.,1.));
    let a=sq(.245/max(1.,g.aim.w));
    let open=smoothstep(.012,.198,h.y);
    let bow=smoothstep(.367,.504,-skull[1].z);
    let side=smoothstep(.375,.804,abs(skull[0].z));
    let upright=smoothstep(-.259,.013,skull[1].z);
    // Fixed gaps in the canopy. The narrow upper one comes into view
    // when the snout dips. Wet leather softens the edges of the openings.
    let x=h.x+.063*(h.y-.176);
    // A larger sky opening carries across adjoining wet cells. The
    // overhanging alae shield the cleft and the lower lip of the slit.
    let shelter=smoothstep(.004,.237,p.y);
    let crown=unit(mix(detail,rounded,.53*shelter)+.57*grainN);
    let ray=unit(reflect(-v,crown)+vec3f(0.,0.,1.));
    let high=eyePatch(vec2f(ray.x+.448+.053*(ray.y-.176),ray.y-.153),vec2f(.045,.429),a);
    let branch=eyePatch(ray.xy-vec2f(-.652,.283),vec2f(.087,.193),a);
    let low=eyePatch(vec2f(x+.678,h.y-.224),vec2f(.047+.008*upright,.142-.019*upright),a);
    let split=eyePatch(h.xy-vec2f(-.835,.201),vec2f(.045+.009*upright,.087-.013*upright),a);
    let soft=eyePatch(h.xy-vec2f(-.597,.253),vec2f(.221,.223),a);
    // Water pools across nearby cells. Fine ripples break up the softer reflection.
    let glint=eyePatch(h.xy-vec2f(.49,.135),vec2f(.029,.046),a);
    let sheen=eyePatch(ray.xy-vec2f(.491,.147),vec2f(.076,.091),a)*shelter*(1.-.54*resolved);
    let bead=smoothstep(.204,.463,pores.z+.217*damp)*exp(-24.*dot(pores.xy,pores.xy));
    let film=(.994+.398*pores.z+(.512+.222*resolved)*pores.w)*(1.+.452*damp+.215*fine);
    let wet=smoothstep(.694,.934,ao)*(1.-.386*side);
    let edgeLight=4.+147.*side*open*smoothstep(.092,.51,p.y);
    let slant=smoothstep(.05,.339,abs(skull[0].z));
    let oblique=mix(101.*high+166.*branch,39.*high,side);
    let canopy=mix(153.*high,oblique,slant);
    let light=mix((179.+44.*upright)*low+(163.+23.*upright)*split,canopy*shelter,bow);
    let spec=wet*(light*mix(film,1.,.35+.20*bow)
                 +film*(28.*soft+50.*glint+36.*sheen+38.*bead*open+edgeLight*sq(1.-facing)))
        +(19.37-4.8*bow-1.06*upright)*open*smoothstep(.55,.93,ao)*(.53+.47*film);
    let cleft=(1.-smoothstep(.006,.056,abs(p.x)))*(1.-smoothstep(-.17,.15,p.y));
    let back=display(c);
    let ink=mix(.034,.081-.008*bow+.008*upright+.004*side,smoothstep(.288,.93,ao));
    let leather=1.+(.132+.097*resolved)*pores.z+(.119+.241*resolved)*pores.w+.087*damp+.236*fine;
    let base=max(back*(.904-.19*open),vec3f(1.,.977,.963)*ink)*leather;
    // A thin film of water bridges the lower rolled edge of each nostril.
    // Its wider response replaces multiple hard reflections inside the fold.
    let ax=abs(p.x);
    let wing=smoothstep(.12,.271,ax)*(1.-smoothstep(.03,.161,p.y))
             *smoothstep(.10,.37,p.z)*(1.-smoothstep(.616,.92,ax));
    let radius=length(vec2f((ax-.578)/.246,(p.y+.025+.28*(ax-.578)-.009*sign(p.x)+.026*smoothstep(.47,.79,ax))/.179));
    let lip=exp(-sq((radius-1.08+.049*damp)/(.134+.066*upright)))*smoothstep(.493,.831,ao);
    let streak=exp(-sq((ax-.502-.053*upright-.068*h.x)/(.043+.209*upright)));
    let gleam=(165.+31.*upright)*(1.-(.627+.120*upright)*smoothstep(-.16,.14,p.x));
    let haze=eyePatch(h.xy-vec2f(-.27,.312),vec2f(.61,.488),a);
    // The overhang hides the reflection inside a nostril in profile.
    let access=1.-.83*smoothstep(.31,.83,abs((skull*v).x));
    let water=lip*film*(streak*gleam*(.46+.54*haze)*access+14.*haze)
                        *smoothstep(.024,.421,facing);
    let dark=base*(1.-.145*cleft)+vec3f(.902,.973,1.)*(mix(spec,.153*spec+water,wing)/255.);
    // Follow the small pigment cells where the dry surface meets fur.
    let edge=p.z+.293*(p.y-.82)+grain+.116*pores.z+.026*pores.w+.062*fine;
    let join=smoothstep(-.246,.725,p.y)*(1.-smoothstep(-.264,.148,edge));
    let rim=mix(vec3f(.178,.19,.194),vec3f(.523,.516,.462),smoothstep(.489,.897,p.y));
    let sky=vec3f(.047,.06,.065)*smoothstep(.59,.84,p.y)*(1.-smoothstep(.281,.534,p.z));
    return linear(mix(dark+sky,rim*(1.+grain*1.23),join));
}
fn wetLight(n:vec3f,v:vec3f,base:vec3f,ao:f32,kind:u32,vis:vec3f)->vec3f{
    let N=dot(n,v);
    let skyRay=reflect(-v,n);
    let water=select(.028,.12,kind==2u);
    let gloss=select(.06,.138,kind==6u);
    let h=unit(g.sky[0].L.xyz+v);
    let a=sat(dot(h,n));
    let port=smoothstep(.018,.37,skyRay.y);
    let stem=.34+.66*smoothstep(-.81,-.48,skyRay.x);
    let amount=pow(1.-sat(N),5.);
    let fresnel=.026+.38*amount;
    var c=base+vec3f(.80,.89,1.)*fresnel*((port*water*stem)+(.25+3.5*gloss)*pow(a,182.)*vis.x)*ao;
    if(kind==2u){
        let t=unit(skyRay+vec3f(0.,0.,1.));
        let spot=eyePatch(t.xy-vec2f(-.41,.255),vec2f(.135,.064),.00001);
        let gap=eyePatch(t.xy-vec2f(-.114,.196),vec2f(.033,.028),.00001);
        let strip=eyePatch(t.xy-vec2f(.085,.165),vec2f(.14,.027),.00001);
        let shine=vec3f(.77,.91,1.)*(.021*port+.134*spot+.41*gap+.057*strip);
        c+=shine*smoothstep(.28,.84,ao);
    }
    return c;
}
// The sky catches in a thin wet film on the crowns, gums and tongue.
// The reflected openings follow the view and the illumination travels
// with the jaws, including during the return stroke of a nose wipe.
fn saliva(n:vec3f,v:vec3f,vis:vec3f,rough:f32)->vec3f{
    let h=unit(reflect(-v,n)+vec3f(0.,0.,1.));
    let blur=sq(.29/max(1.,g.aim.w))+.00016*rough;
    let band=eyePatch(h.xy-vec2f(-.395,.263),vec2f(.121,.036),blur);
    let spark=eyePatch(h.xy-vec2f(-.41,.215),vec2f(.023,.047),blur);
    let sky=eyePatch(h.xy-vec2f(.273,.477),vec2f(.074,.027),blur);
    let key=pow(sat(dot(n,unit(v+g.sky[0].L.xyz))),163./rough);
    let strand=eyePatch(h.xy-vec2f(-.178,.174),vec2f(.024,.124),blur);
    let pin=eyePatch(h.xy-vec2f(.171,.18),vec2f(.017,.028),blur);
    let film=.084*band+.325*spark+.134*sky+.184*key+.12*strand+.167*pin;
    let cover=dot(vis,vec3f(.46,.32,.22));
    let grazing=sq(1.-sat(dot(n,v)))*smoothstep(.05,.69,h.y);
    return vec3f(.864,.966,1.)*(film*(.37+.63*cover)+.023*grazing);
}
// The upper lip shields the sockets. Estimate the height of each side
// at the pad from its two bone transforms, in the skull's local frame.
fn upperArch(c:vec3f,p:vec3f,n:vec3f,v:vec3f,vis:vec3f,enamel:bool,hinge:f32)->vec3f{
    let wide=smoothstep(.18,.72,hinge);
    if(wide==0.){return c;}
    let h=joint(8u);
    let q=(h*(p-vec4f(g.oral.xyz,1.)*h)).xyz;
    let wall=(h*n).xyz;
    let x=abs(q.x);
    let z=q.z;
    let side=sign(q.x);
    let pad=vec4f(g.oral.xyz+vec3f(1.26*side,-4.4,6.39),1.);
    let lip=joint(select(14u,13u,q.x>0.));
    let lift=(h*(pad*lip-pad*h)).y;
    let root=vec4f(g.oral.xyz+vec3f(2.1*side,-4.61,3.5),1.);
    let spread=smoothstep(-.065,.83,side*(h*(root*lip-root*h)).x);
    let sun=smoothstep(.64,.798,g.gaze.y);
    let high=smoothstep(.743,.798,g.gaze.y);
    let free=smoothstep(.29,.83,lift);
    let incisor=smoothstep(6.89,7.06,z);
    let canine=(1.-incisor)*smoothstep(5.33,5.55,z+.26*smoothstep(4.53,4.9,-q.y));
    let cheek=1.-incisor-canine;
    // Dentin darkens abruptly near the gingival cuff. The fourth upper
    // premolar presents a broader cutting edge than the three in front.
    let neck=3.83-.19*smoothstep(.1,2.32,z)+.373*smoothstep(2.26,4.45,z)-.16*smoothstep(4.51,6.,z);
    let depth=-q.y-mix(neck,3.524+.075*x,incisor);
    let blade=exp(-sq((z-2.46)/.595));
    let clears=smoothstep(-.151,.102,lift);
    let emergence=smoothstep(.553,.922,lift);
    let raised=smoothstep(.468,.621,g.gaze.y);
    let fang=.217+.25*(1.-high)+.392*(1.-smoothstep(.116,.72,lift))+.877*(1.-clears)
        -.24*emergence*(1.-raised);
    let sill=.169+.246*(1.-high)+.239*(1.-free)+.053*smoothstep(.44,.77,abs(wall.x));
    let fold=.222+(.127+.075*free)*(1.-high)+.19*(1.-free)-.128*blade
        +.104*(1.-spread)+.044*sin(3.82*z-2.12*x);
    let crest=depth-dot(vec3f(incisor,canine,cheek),vec3f(sill,fang,fold));
    let light=smoothstep(-.116-.15*canine,.213+.249*canine,crest+.043*side*wall.x);
    let slot=smoothstep(-.61,.61,side*wall.x-.43*wall.y);
    let edge=.301+.699*smoothstep(1.11,2.49,z);
    let opening=mix(.09+3.72*emergence,1.,raised);
    let illuminated=incisor*(.71+.26*high)+canine*opening+
        cheek*edge*(.321+.679*slot)*(.64+.226*blade+.092*high)*(.55+.45*spread);
    let shade=vec3f(.011,.006,.005)*(.62+.38*sun);
    if(enamel){
        let bounce=.037+.041*slot*edge+.026*cheek;
        // The outer enamel transmits more of the warm bounce between teeth.
        let contact=smoothstep(.42,.92,abs(wall.x))*incisor;
        let intensity=(bounce+light*illuminated)*(.89+.11*sun)*(1.-.28*contact);
        let scatter=mix(vec3f(1.21,.83,.73),vec3f(1.),smoothstep(.03,.7,intensity));
        let film=saliva(n,v,vis,.57);
        let shine=film*light*illuminated*.45;
        // The front pad shields the short central incisors. The
        // split cutting blade catches light ahead of the rear molars.
        let mask=smoothstep(.693,1.32,hinge);
        let contactShade=incisor*(1.-smoothstep(.172,.451,depth-.075*x));
        let cutback=1.-smoothstep(.225,.437,x);
        let inner=exp(-sq((x-.415+.021*wall.z)/.132));
        let tips=1.026-.286*contactShade+.104*cutback-.643*inner*(.751+.249*side);
        let slotLight=exp(-sq((z-2.381+.073*wall.x)/.309));
        let notch=exp(-sq((z-3.11-.065*wall.z)/.113));
        let cusp=exp(-sq((z-4.371)/.256));
        let enamelTone=1.-incisor*(1.-tips)-cheek*(.164+.521*notch-.228*slotLight-.692*cusp);
        let polish=(.42+.58*free)*light*(.19+.81*slot);
        let beam=film*polish*(.823+.86*canine);
        let glaze=vec3f(1.,.957,.926)*(.067*slotLight*cheek+.036*canine)*polish;
        let ivory=shade*(1.-light)+c*intensity*scatter+shine;
        let turn=exp(-sq((wall.x-.173*side-.23*wall.y)/.19));
        let curved=canine*(.169*turn-.182*(1.-raised))*light;
        return mix(c,ivory+mask*(ivory*(enamelTone-1.+curved)+glaze+beam),wide);
    }
    let bead=smoothstep(-.055,.162,depth);
    let wash=vec3f(.73,.91,.92)*(.15+.55*bead)*(.61+.39*slot);
    return mix(c,c*wash+shade*.38+saliva(n,v,vis,1.25)*(.12+.43*bead),wide);
}
// The roof, the mobile cheek and the return of the lip meet below
// the back molar. Let the same light run across that join.
fn vaultLight(c:vec3f,q:vec3f,n:vec3f,v:vec3f,vis:vec3f)->vec3f{
    let h=joint(8u);
    let z=q.z;
    let x=abs(q.x);
    let y=q.y;
    let edge=smoothstep(1.19,2.37,x)*(1.-smoothstep(4.38,5.85,z));
    let deep=1.-smoothstep(-.11,2.36,z);
    let flank=smoothstep(-5.17,-4.02,y)*edge;
    let throat=(1.-smoothstep(-2.99,-1.37,z))*(1.-smoothstep(.23,1.33,x));
    // The transverse palatal folds converge on a fine midline groove.
    let rel=x/max(1.08,2.04-.121*z);
    let phase=8.63*(z+.25*sq(rel)+.067*x)+.137*sin(5.48*x-.87*z);
    let roof=smoothstep(.03,.82,z)*(1.-smoothstep(6.18,7.02,z))*(1.-smoothstep(.79,1.17,rel));
    let corrugation=pow(.5+.5*cos(phase),3.5);
    let ruga=roof*smoothstep(.04,.34,x);
    let seam=exp(-sq(x/.084))*roof;
    let socket=exp(-sq((rel-.91)/.135))*smoothstep(-1.,.8,z);
    let tide=sin(2.42*x+1.41*y+.71*z);
    let drape=exp(-sq((x-2.411-.46*z+.18*y)/.41));
    let lift=.58+.42*smoothstep(.403,.756,g.gaze.y);
    let furrow=exp(-sq((x-1.08+.15*(z+2.1))/.18))*deep;
    let ripple=.53*sin(12.8*z+4.7*x+3.8*y+1.54*tide)
        +.47*sin(7.8*y+9.1*z-13.6*x+2.12*cos(3.7*y+2.9*x));
    let response=(1.-.53*throat)*(1.-.38*flank)*(1.-.46*socket)*(1.-.336*seam)
        *(1.+.139*tide+.076*ripple+.213*furrow-ruga*(.16-.37*corrugation));
    let warm=mix(vec3f(.61,.62,.68),vec3f(.83,.97,1.11),deep);
    let foundation=vec3f(.007,.006,.005)*(.36+.86*deep)*(1.-.59*throat);
    let lining=vec3f(.018,.0076,.0064)*(1.+.196*tide+.059*ripple-.23*drape);
    let diffuse=mix(c*warm*response+foundation*lift,lining*lift,flank);
    // Break the reflection of the clearing over soft folds and beads.
    let curl=sin(7.2*y-3.3*z+3.2*x+1.7*tide);
    let trace=sin(19.34*y+17.33*z+11.45*x+sin(3.174*y+21.5*z)+3.27*tide);
    let bulge=vec3f(.105*sign(q.x)*ripple,.079*curl+.035*trace,.133*ruga*sin(phase)+.076*tide);
    let normal=unit(n+vec4f(bulge,0.)*h);
    let fresnel=smoothstep(.154,.638,dot(normal,v));
    let wet=saliva(normal,v,vis,1.14);
    let sky=unit(reflect(-v,normal)+vec3f(0.,0.,1.));
    let glint=eyePatch(sky.xy-vec2f(-.58,.246),vec2f(.034,.119),sq(.53/max(1.,g.aim.w)))
             +eyePatch(sky.xy-vec2f(.42,.308),vec2f(.069,.026),sq(.49/max(1.,g.aim.w)));
    let glaze=(fresnel+.038)*((.29+.21*edge)*wet+vec3f(.067,.065,.064)*glint);
    // The saliva on the inner cheek catches light in narrow broken lines.
    let wetFold=.71+.31*trace+.22*curl;
    let tear=eyePatch(sky.xy-vec2f(-.469,.124),vec2f(.029,.054),sq(.47/max(1.,g.aim.w)));
    let bead=vec3f(.143,.131,.124)*tear*(.23+.77*edge)*sq(wetFold);
    // Moisture catches the light along the palatal ridges. The
    // intervening furrows and adjoining cheek remain in shadow.
    let broken=smoothstep(-.11,.83,.45*curl+.25*trace+.51*ripple);
    let crest=pow(.5+.5*cos(phase+.27*tide+.112*trace),9.)*ruga;
    let luster=(.14+.86*broken)*(.42+.58*fresnel)*lift;
    let glisten=vec3f(.034,.019,.016)*crest;
    return diffuse*(1.-.193*drape*edge)+lift*(glaze*wetFold+bead)*(1.-.7*throat)+glisten*luster;
}
// Clearance and roll of the lower lip in the jaw frame. The two
// commissure controls rotate about local Z and lift over the gum.
fn cheekVeil(q:vec3f,jaw:mat3x4f)->vec2f {
    let side=sign(q.x);
    let rim=joint(select(69u,68u,side>0.));
    let z=vec4f(0.,0.,1.,0.);
    if(dot(z*jaw,z*rim)<.99997){return vec2f(0.);}
    let x=vec4f(1.,0.,0.,0.);
    let roll=1.-dot(x*jaw,x*rim);
    let anchor=vec3f(side*1.85,-4.39,3.14);
    let origin=vec4f(g.oral.xyz,1.)*jaw;
    let delta=(jaw*(vec4f(g.oral.xyz+anchor,1.)*rim-origin)).xyz-anchor;
    if(abs(delta.z+.019*delta.y)>.0004||abs(delta.x)>.50||delta.y>1.26){return vec2f(0.);}
    let lifted=smoothstep(.09,1.06,delta.y)*(.74+.26*smoothstep(.046,.178,roll));
    let fall=smoothstep(-1.53,.733,q.z)*(1.-smoothstep(3.16,5.72,q.z));
    let reach=delta.y*fall-(q.y+4.234);
    let margin=.117*(abs(q.x)-1.32)+.179*side*delta.x;
    let shield=lifted*smoothstep(-.653,.479,reach-margin)*(1.-smoothstep(4.73,5.89,q.z));
    // The cheek also screens the skylight on both sides of a small gape.
    // The roots are in shade first, with a softer edge over the cusps.
    let behind=smoothstep(.78,1.28,abs(q.x))*(1.-smoothstep(4.72,5.8,q.z));
    let crease=smoothstep(.001,.027,roll)*smoothstep(-1.02,.72,reach+.43);
    return vec2f(shield,behind*crease);
}
// Lower lip displacement in jaw coordinates. On a rig without this
// attachment keep the original response of the mouth.
fn lipRelease(jaw:mat3x4f)->f32{
    let lip=joint(70u);
    let pad=vec4f(g.oral.xyz+vec3f(0.,-4.22,7.12),1.);
    let release=(jaw*(pad*jaw-pad*lip)).xyz;
    if(abs(release.x)>.001||abs(release.z)>.132||release.y>.50){return 0.;}
    return max(0.,.5*release.y);
}
// The lower jaw has its own lighting as the row of cheek teeth turns
// into daylight and the tongue rolls back over the floor of the mouth.
fn lowerArch(c:vec3f,p:vec3f,n:vec3f,v:vec3f,vis:vec3f,region:u32,hinge:f32,contact:f32)->vec3f{
    let opened=smoothstep(.022,.176,hinge);
    if(opened==0.){return c;}
    let jaw=joint(9u);
    let q=(jaw*(p-vec4f(g.oral.xyz,1.)*jaw)).xyz;
    let normal=(jaw*n).xyz;
    let x=abs(q.x);
    let z=q.z;
    let side=sign(q.x);
    let front=smoothstep(5.62,6.13,z);
    let lifted=smoothstep(.482,.705,g.gaze.y);
    let light=smoothstep(.321,.446,g.gaze.y);
    let link=3.-dot(bones[27].xyz,bones[36].xyz)-dot(bones[28].xyz,bones[37].xyz)-dot(bones[29].xyz,bones[38].xyz);
    let hood=smoothstep(.76,1.63,link);
    // Irregular wet patches follow the gum without repeating across it.
    let cell=q.xz*vec2f(13.47,10.81)+vec2f(48.31,32.77);
    let id=vec2u(floor(cell));
    let seed=id.x+379u*id.y;
    let uv=fract(cell);
    let f=uv*uv*(3.-2.*uv);
    let a=mix(fraction(seed),fraction(seed+1u),f.x);
    let b=mix(fraction(seed+379u),fraction(seed+380u),f.x);
    let ripple=1.76*mix(a,b,f.y)-.88;
    let rise=vec4f(1.,0.,0.,0.)*jaw;
    let wet=saliva(unit(n+.113*ripple*rise),v,vis,.71);
    let veil=cheekVeil(q,jaw);
    let drape=veil.y*smoothstep(.022,.071,hinge)*(1.-smoothstep(.235,.70,hinge));
    let sky=vec3f(.038,.032,.033)*(.80+1.87*smoothstep(.115,.252,hinge));
    // Only the tips of the raised blade reach the light when the
    // muzzle turns down. The far cheek lies in the tongue's shadow.
    let through=smoothstep(.686,1.061,hinge)*smoothstep(.478,.615,g.gaze.y);
    let returning=through*(1.-smoothstep(.024,.141,link))*(1.-smoothstep(1.319,1.711,hinge));
    let arcExposure=smoothstep(1.317,1.716,hinge);
    let lowLight=arcExposure*(1.-lifted);
    let farWall=smoothstep(.21,.88,q.x);
    let eclipse=farWall*max(returning,.83*lowLight);
    if(region==5u){
        let aperture=smoothstep(1.297,1.552,hinge)*lifted;
        let incisor=smoothstep(6.686,6.757,z);
        let canine=front*(1.-incisor);
        let cheek=1.-front;
        // The ridged biting surface receives direct light. Between cusps,
        // steep facets take on the darker reflected colour of the sockets.
        let edge=-4.35+.184*(1.-smoothstep(2.16,4.51,z));
        let height=q.y-edge;
        let facet=smoothstep(-.16,.89,normal.y);
        let ridge=.52*normal.z+.34*side*normal.x+.137*ripple;
        let cut=smoothstep(-.196,.203,height+.083*facet-.16*ridge);
        let cusp=.371+.419*facet+.373*cut-.21*ridge;
        let incise=.778+.226*smoothstep(-4.12,-3.81,q.y);
        let sun=(.119+.922*light)*(1.-.238*hood*lifted);
        let bright=.097+.936*light;
        let dentin=canine*(1.05+.374*smoothstep(-4.4,-3.86,q.y));
        let crown=incisor*incise*sun;
        let fold=smoothstep(1.332,1.722,hinge);
        let deep=.283+.908*smoothstep(.21,1.573,z);
        let back=1.-smoothstep(.93,2.54,z);
        let tongue=smoothstep(.503,1.132,link);
        let raised=tongue*(1.-smoothstep(1.538,1.679,hinge));
        // Penumbra of the tongue moves down the row before the back
        // teeth emerge. The front of the cheek is still partly shaded.
        let halfLight=smoothstep(1.417,1.807,hinge+.099*facet-.123*back);
        let reflected=mix(.024,.74,halfLight)*(1.-.56*tongue);
        let shadow=mix(.22+.604*fold,mix(1.-.926*raised,reflected,.58),lifted);
        let sideCover=mix(mix(.84,.254,step(0.,q.x)),1.,lifted);
        let root=1.-smoothstep(-.202,.121,height-.111*ridge);
        let shelter=1.-.16*root-.38*back*sat(.71-normal.y);
        let slot=smoothstep(.092,.601,hinge);
        let lightWell=deep*cusp*shadow*sideCover*shelter*(.126+.874*slot);
        // Light first reaches the projecting cusps as the tongue unrolls.
        let emerging=smoothstep(1.433,1.739,hinge-.074*back+.036*facet)*hood*lifted;
        let crest=emerging*cut*smoothstep(.35,3.54,z);
        let leakLight=crest*(.323+.224*facet)*(1.-.322*step(0.,q.x));
        let diffuse=vec3f(1.,.91,.872)*leakLight;
        let ambient=vec3f(.054,.019,.017)*(.93-.539*lightWell);
        let film=(.188+1.043*sat(height+.28))*wet;
        let direct=c*lightWell+ambient*(.51+.49*slot)+diffuse+film*(.51+.677*shadow);
        // A raised cheek shields the row. Keep the taller cusps
        // and reflected light visible above the crease.
        let bounce=vec3f(.043,.019,.017)*(.62+.47*facet+.31*cut);
        let shielded=mix(direct,bounce+direct*.076+film*.26,veil.x);
        let sideBody=mix(shielded,sky*(.49+.33*facet+.212*cut)+shielded*.40+film*.24,drape);
        let sharp=saliva(n,v,vis,.56);
        let gloss=.043+.489*sharp.x;
        let glare=vec3f(1.,.954,.915)*gloss*(canine+.24*incisor)*light;
        let hooded=1.-.978*tongue*lifted*(1.-step(0.,q.x))*(1.-smoothstep(1.629,1.697,hinge));
        let rim=canine*vec3f(.071,.023,.012)*(1.-hooded);
        let edges=.10*canine*(1.-slot)*smoothstep(-3.91,-3.29,q.y);
        let enamel=cheek*sideBody+c*(crown+dentin*bright*hooded)+glare+rim+edges;
        // A low grazing ray through the buccal opening reaches the
        // large lower carnassial and the two smaller molars behind it.
        let cheekOpen=max(arcExposure,.93*aperture*(1.-.91*hood));
        let visible=cheekOpen*(1.-.84*farWall*(1.-lifted))*(.86+.14*light);
        let rearRow=1.-smoothstep(5.61,5.93,z);
        let endMolar=1.-smoothstep(-.307,-.002,z);
        let rear=1.-smoothstep(.783,1.034,z);
        let bladePeak=smoothstep(1.73,2.01,z)*(1.-smoothstep(2.26,2.42,z));
        let blade=smoothstep(.778,1.041,z)*(1.-smoothstep(2.21,2.46,z));
        let small=smoothstep(3.076,5.369,z);
        let backlit=.189+.253*rear+.199*small+.068*bladePeak-.218*endMolar;
        let strip=1.+(.405*rear-.184)*(1.-lifted);
        let sunlit=backlit*(1.-.426*tongue)+blade*(.09+.064*tongue)+.111*small*lifted
            +.148*small*tongue*farWall;
        let bloom=(.179+.174*smoothstep(.41,2.7,z)+.348*smoothstep(3.47,4.46,z))*(1.-farWall)*returning;
        let slopeLight=mix(.408,1.,smoothstep(-4.409,-3.872,q.y+.12*normal.y));
        let flank=.46*side*normal.x+.282*normal.z;
        let glossBand=smoothstep(-.56,.72,normal.y-.46*flank);
        let enamelRim=.69+.351*glossBand+.076*ripple;
        let groove=exp(-sq((z-1.376+.068*normal.z+.034*flank+.021*ripple)/.071));
        let heel=exp(-sq((z-1.13+.031*normal.z)/.17));
        let cuspGap=(.263*groove+.124*heel)*blade+.353*sq(1.-facet);
        let ambientWash=vec3f(1.,.964,.951)*(visible*sunlit*strip+bloom)*slopeLight*enamelRim;
        let exposure=max(visible,bloom);
        let glossBody=(sharp*(.94+.636*facet+.59*blade)+wet*.272)*exposure;
        // Follow the occlusal curve as the cheek covers the necks.
        // The low second molar loses light last on the dipping side.
        let shadeLine=-4.182+.488*smoothstep(.376,1.355,z)-.527*smoothstep(1.4,4.649,z);
        let slit=q.y-shadeLine+.294*returning*smoothstep(3.047,4.638,z);
        let tines=smoothstep(-.15,.13,slit+.077*flank+.059*normal.y);
        let screen=max(.736*max(lowLight,returning),.147*visible*tongue);
        let shade=max(eclipse,screen*(1.-tines))*(1.-.843*aperture);
        let shadowColor=vec3f(.041,.011,.01)*(.94+.38*normal.y+.18*ripple)+wet*.267;
        // Under the cheek, each cusp catches a separate sliver of sky.
        // The moist neck loses that light as it curves into the socket.
        let inner=smoothstep(-.71,.46,normal.y-.29*side*normal.x+.14*normal.z);
        let neckLine=smoothstep(-.107,.179,slit+.051*normal.y-.077*flank+.036*ripple);
        let relief=.43*inner+.57*neckLine;
        let canopy=(1.-smoothstep(.48,1.94,z))*(1.-.41*inner);
        let sheet=1.-.47*(.48*(1.-relief)+.314*canopy);
        let diffuseRow=enamel*sheet+ambientWash*(.86+.14*relief)*sheet;
        let wetRow=glossBody*(.214+.381*inner)*(.76+.24*sheet);
        let fill=.08+.097*rear+.131*small-.073*smoothstep(3.3,3.91,z)*(1.-small);
        let scatter=vec3f(1.,.92,.87)*fill*(.42+.58*neckLine)*visible;
        // The brightest enamel is a small worn plane on the cutting
        // edge. The tongue-facing shoulders pick up light from the gum.
        let worn=smoothstep(-4.219,-3.977,q.y+.086*facet+.04*normal.z);
        let table=smoothstep(-.194,.674,normal.y+.76*normal.z+.13*ripple);
        let polish=worn*(.19+.81*table);
        let opening=smoothstep(.33,1.56,hinge)*lifted;
        let sheen=pow(sat(dot(n,unit(v+g.sky[0].L.xyz))),17.);
        let window=incisor*max(arcExposure,opening);
        let reflectedEdge=vec3f(.168,.151,.149)*polish+vec3f(.047,.029,.029)*(1.-table);
        let enamelBounce=window*(1.59*reflectedEdge+polish*(.143*sheen+sharp*.293));
        // Separate the lit shoulder from the sheltered face. Local
        // occlusion follows the assembled crown, including tilted roots.
        let collar=1.-smoothstep(-.623,.848,normal.y-.244*flank+.19*height);
        let seal=.59*contact+.41*collar;
        let gapLight=smoothstep(1.57,3.98,z)*(1.-smoothstep(4.65,5.689,z));
        let scatterLight=vec3f(.51,.231,.219)*seal*(.84+.33*gapLight);
        // As the head turns, the bright opening reflected in the wet
        // surface gives way to the duller colour of the buccal wall.
        let reflectedSky=(jaw*reflect(-v,n)).xyz;
        let canopyLight=smoothstep(-.29,.67,reflectedSky.y-.41*side*reflectedSky.x+.16*reflectedSky.z);
        let slope=smoothstep(-.46,.57,normal.y-.61*side*normal.x-.173*normal.z);
        let rimLight=1.-sat(dot(n,v));
        let edgeLight=vec3f(.184,.165,.162)*(rimLight+.23*collar)*(1.+1.51*farWall*gapLight);
        // The broad heel catches the sky. The smaller molars behind it
        // sit in half-light under the cheek.
        let heelLight=smoothstep(.47,.994,z)*(1.-smoothstep(2.09,2.51,z));
        let shadeRear=1.-smoothstep(.272,.891,z);
        let carve=.82+.18*canopyLight;
        let seatLight=1.+exposure*(.131*heelLight-.154*shadeRear-.061);
        let shelterLight=1.-.374*seal-.224*(1.-slope);
        let absorbed=diffuseRow*seatLight*shelterLight*(1.-.068*(1.-canopyLight)*exposure);
        let damp=wetRow*(.247-.174*contact)*carve+vec3f(.032,.035,.039)*sheen*inner*exposure;
        let softEdge=(scatterLight+edgeLight*carve)*exposure;
        let lightFromGum=vec3f(.039,.012,.011)*sq(seal)*slope;
        let row=(absorbed+softEdge+damp+scatter+lightFromGum)*(1.-cuspGap*exposure);
        let points=mix(1.-lifted,lifted,farWall);
        let highPoints=vec3f(.185,.162,.148)*glossBand*canine*hooded*points*max(visible,returning);
        let finish=mix(enamel+enamelBounce,mix(row,shadowColor,shade),rearRow)+highPoints;
        return mix(mix(c,c*.35+sky*.72,drape),finish,opened);
    }
    // Two moist folds meet at the frenulum. Keep the saliva highlights
    // anchored to the ridges as the observer moves around the jaw.
    let central=1.-smoothstep(.29,.589,x);
    let line=exp(-sq((x-.278-.021*sin(9.*z)-.018*ripple)/.057));
    let relief=exp(-sq((x-.133+.019*sin(7.3*z))/.061));
    let frenum=smoothstep(4.46,5.974,z)*(1.-smoothstep(6.72,6.96,z))*central;
    let floor=mix(vec3f(.869,.94,1.06),vec3f(1.13,1.11,1.08),relief);
    let gleam=sq(sat(dot(n,v)))*(.022+.105*line)*(.76+.339*ripple)*smoothstep(4.48,5.96,z);
    let flare=frenum*(line+.47*relief)*(.16+.84*lifted);
    let sockets=(1.-smoothstep(.52,1.09,x))*front;
    let tissue=mix(c,vec3f(.174,.077,.071)*(.396+.604*light),.46*frenum);
    let fold=.67+.345*front+.128*ripple+.048*sin(17.*q.x-1.36*z);
    let base=tissue*fold*mix(vec3f(1.),floor,frenum);
    let red=vec3f(.061,.016,.012)*sockets*(1.-frenum);
    let gloss=(.29+.76*light)*(wet*(.476+.345*front)+vec3f(.96,.94,.997)*gleam*(.19+flare));
    let tissueColor=mix(c,base+gloss*(1.-.19*drape)+red*light,opened)*(1.-.46*drape)+sky*.34*drape;
    let cuff=smoothstep(6.12,6.56,z)*smoothstep(-4.49,-4.10,q.y)*(1.-smoothstep(.90,1.31,x));
    let ridge=exp(-sq((q.y+4.136+.054*ripple)/.091));
    let blush=vec3f(.135,.05,.055)*(.49+.28*ripple)+vec3f(.14,.089,.082)*ridge;
    let papilla=smoothstep(6.837,7.001,z)*(1.-smoothstep(.69,.90,x))*ridge;
    let bounce=vec3f(.267,.143,.132)*papilla;
    let reveal=smoothstep(.024,.122,hinge)*smoothstep(.014,.067,lipRelease(jaw));
    // Short broken reflections on the moist gingival collar and
    // the two translucent folds behind the lower incisors.
    let channel=smoothstep(.681,1.496,hinge)*(.217+.783*lifted);
    let folds=exp(-sq((x-.21-.035*ripple)/.075))*frenum;
    let cuffEdge=exp(-sq((q.y+4.349-.042*ripple)/.237));
    let lipline=smoothstep(.643,1.03,x)*(1.-front)*cuffEdge;
    let drips=smoothstep(-.2,.79,ripple+.39*cos(11.9*z+9.58*q.x));
    let site=x-1.392+.097*(z-1.61);
    let basin=exp(-sq((z-1.602)/.648)-sq((abs(site)-.266)/.095));
    let meniscus=basin*smoothstep(-4.362,-4.181,q.y);
    let returnLight=vec3f(.178,.076,.058)*lipline*(.11+.89*sq(drips))
        +mix(vec3f(.548,.454,.412),vec3f(.181,.12,.106),smoothstep(.007,.23,contact))*meniscus*(.75+.31*drips)*arcExposure;
    let flash=vec3f(.299,.274,.251)*(folds+.226*line*frenum)*(.19+.81*drips);
    // Short, irregular returns along wet tooth margins, with the
    // socket shadow strongest under the overhanging crown.
    let seat=smoothstep(-.55,.674,z)*(1.-smoothstep(5.75,6.71,z));
    let margin=seat*contact;
    let band=vec3f(.101,.076,.074)*(.57+.643*drips)+wet*.671;
    let forward=smoothstep(1.83,4.171,z)*(1.-smoothstep(4.76,5.816,z));
    let roll=smoothstep(-.52,.639,normal.y-.427*side*normal.x);
    let wash=forward*roll*(.728+.29*drips)*smoothstep(.02,.31,contact)*(1.-.55*contact);
    let reflection=vec3f(.347,.211,.207)*wash;
    let seam=vec3f(.151,.076,.08)*margin*forward*(.39+.39*drips);
    let glossLine=wet*(frenum*1.36+lipline*1.52+wash*1.37);
    let detail=returnLight+flash+glossLine+.65*band*margin+reflection+seam;
    let socket=1.-.58*eclipse*(1.-front)-.224*margin*channel;
    // Softer light behind the carnassial, deepest in its lingual recess.
    let shelter=(1.-smoothstep(1.22,2.61,z))*smoothstep(.014,.56,contact);
    let rearTint=mix(vec3f(1.),vec3f(.537,.714,.804),.72*shelter*channel);
    return (tissueColor+channel*detail)*socket*rearTint+cuff*light*reveal*(blush+wet*.77+bounce);
}
// Rest coordinates run across the blade and along its length. Return the
// value and analytic slopes of a smooth, non-repeating field in this chart.
fn lingualNoise(q:vec2f)->vec3f{
    let cell=vec2u(vec2i(floor(q))+vec2i(2048));
    let k=cell.x+5791u*cell.y;
    let a=vec4f(fraction(k),fraction(k+1u),fraction(k+5791u),fraction(k+5792u));
    let t=fract(q);
    let f=t*t*(3.-2.*t);
    let u=mix(a.xy,a.zw,f.y);
    let v=mix(a.xz,a.yw,f.x);
    return vec3f(mix(u.x,u.y,f.x)-.5,6.*t*(1.-t)*vec2f(u.y-u.x,v.y-v.x));
}

// Irregular rounded papillae lean towards the root. Each compact
// footprint vanishes before the next group of four samples.
fn papillae(q:vec2f)->vec3f{
    let t=fract(q);
    let cell=vec2u(vec2i(floor(q))+vec2i(1039));
    let seed=cell.x+2939u*cell.y;
    var acc=vec3f(0.);
    for(var k=0u;k<4u;k++){
        let offset=vec2u(k&1u,k>>1u);
        let u=unpack4x8unorm(hash(seed+offset.x+2939u*offset.y));
        let a=t-vec2f(offset)-.648*(u.xy-.5);
        let slant=.31*(u.w-.5);
        let size=vec2f(2.04,2.03)+.64*(u.z-.42);
        let d=vec2f(a.x+slant*a.y,a.y*(1.+.173*a.y))*size;
        let h=sat(1.-dot(d,d));
        let slope=d*size;
        let grad=vec2f(slope.x,slope.y*(1.+.346*a.y)+slant*slope.x);
        acc+=vec3f(h,-6.*grad)*h*h*(.29+.83*u.w);
    }
    return acc;
}

fn oralLight(p:vec3f,n:vec3f,v:vec3f,vis:vec3f,pigment:vec3f,ao:f32,arc:f32,kind:u32,span:vec2f)->vec3f{
    let hinge=3.-dot(bones[24].xyz,bones[27].xyz)-dot(bones[25].xyz,bones[28].xyz)-dot(bones[26].xyz,bones[29].xyz);
    let wide=smoothstep(.025,.36,hinge);
    let lifted=smoothstep(.409,.744,g.gaze.y);
    let angle=3.-dot(bones[27].xyz,bones[36].xyz)-dot(bones[28].xyz,bones[37].xyz)-dot(bones[29].xyz,bones[38].xyz);
    let raised=smoothstep(.86,1.68,angle);
    let soft=irradiance(n,vis,.24);
    let facing=sat(dot(n,v));
    let light=dot(vis,vec3f(.34,.38,.28));
    let head=joint(8u);
    let tip=joint(12u);
    let end=(head*(vec4f(g.oral.xyz+vec3f(0.,-4.24,5.45),1.)*tip-vec4f(g.oral.xyz,1.)*head)).xyz;
    if(arc<34.){
        let low=arc>17.;
        let z=arc-select(8.,24.,low);
        // When the muzzle points down only the lower incisors reach
        // direct daylight. The cheek teeth are deep beneath the lip.
        let front=smoothstep(4.67,6.46,z);
        let deep=smoothstep(-.84,2.77,z);
        let gap=smoothstep(1.19,1.74,hinge);
        let vault=.094+.685*gap*(1.-smoothstep(.45,.61,g.gaze.y))
                    +1.177*lifted*(1.-.916*raised);
        let rim=mix(.79-.214*gap,.914,lifted);
        let open=select(.17+.69*lifted+.13*gap,mix(vault,rim,front),low);
        let entry=mix(select(.045,.111,low),open,wide)*(.469+.531*deep);
        if(kind==5u){
            let neck=smoothstep(.758,.992,ao);
            let tip=mix(vec3f(1.,.765,.686),vec3f(1.),.52*facing+.48*neck);
            let ivory=tip*pigment*pow(ao,1.78);
            let glow=.103+.381*facing+.167*neck;
            let tint=mix(vec3f(1.19,.822,.774),vec3f(1.),smoothstep(.072,.49,entry));
            let body=tint*ivory*(glow+.704*soft);
            let fillet=vec3f(.042,.033,.026)*sq(1.-facing)*neck;
            let veil=vec3f(.021,.011,.008)*(1.-smoothstep(.09,.56,entry));
            let rearCoat=select(0.,1.-smoothstep(5.42,5.87,z),low)*smoothstep(.8,1.34,hinge);
            let enamelGlint=saliva(n,v,vis,.65+.81*rearCoat)*(1.11-.54*rearCoat);
            let c=veil+entry*(body+fillet+enamelGlint);
            if(!low){return upperArch(c,p,n,v,vis,true,hinge);}
            let contact=1.-smoothstep(.72,.996,ao);
            let enamel=lowerArch(c,p,n,v,vis,kind,hinge,contact);
            // An exposed crown still receives light from the sky through
            // the front opening as the cheek closes around the back teeth.
            let jaw=joint(9u);
            let q=(jaw*(p-vec4f(g.oral.xyz,1.)*jaw)).xyz;
            let door=smoothstep(.005,.033,hinge)*(1.-smoothstep(.19,.63,hinge));
            let aperture=smoothstep(.232,.44,g.gaze.y)*(1.-smoothstep(.01,.114,angle));
            let edge=smoothstep(5.694,6.12,z)*smoothstep(-4.33,-4.018,q.y);
            let glint=saliva(n,v,vis,.46);
            let bounce=vec3f(.184,.084,.065)*(1.-.53*neck);
            let frontIvory=pigment*vec3f(1.,.949,.936)*(.339+.28*neck+.21*facing+.264*soft);
            let direct=mix(enamel,frontIvory+bounce+glint,door*aperture*edge);
            // The mucosa at the gum line scatters red light onto the necks.
            // Keep the tops of the hooked teeth clear of the returning lip.
            let wall=(jaw*n).xyz;
            let side=sign(q.x);
            let tooth=smoothstep(6.69,6.81,z)*(1.-smoothstep(.72,.832,abs(q.x)));
            let roll=.35*wall.z+.42*side*wall.x;
            let high=smoothstep(-.51,.54,wall.y+.19*roll);
            let low=1.-smoothstep(.022,.056,hinge);
            let rise=q.y+mix(4.31,4.138,tooth)-.043*roll;
            let collar=smoothstep(-.062,mix(.226,.239,tooth),rise+.047*high);
            let bridge=smoothstep(.26,.89,hinge);
            let neckLight=mix(vec3f(.224,.097,.074),vec3f(.082,.05,.051),collar);
            let trans=mix(vec3f(.48,.322,.294),vec3f(.87,.915,.957),collar);
            let streak=(.77+.136*high+.105*facing)*(.911+.135*bridge);
            let rimmed=direct*trans*streak+neckLight*(.39+.41*neck)+glint*(.31+.39*high);
            // From above, a narrow band of coloured light reaches the
            // tongue-facing edges of the incisors through the sockets.
            let ridge=smoothstep(6.864,6.989,q.z+.221*sq(q.x));
            let caul=tooth*bridge*(1.-ridge)*.82;
            let pearl=mix(rimmed,rimmed*vec3f(.784,.377,.363)+vec3f(.161,.049,.044),caul);
            let far=(1.-smoothstep(-.92,-.36,q.x))*(1.-tooth);
            let eclipse=1.-smoothstep(.022,.035,hinge);
            let point=smoothstep(-3.92,-3.43,q.y)*(1.-tooth);
            let shadow=low*(.109+.137*far+.09*tooth)+.74*far*eclipse;
            let shield=shadow*(1.-.68*point);
            let toothBody=mix(mix(pearl,direct,.58*point),vec3f(.078,.018,.018),sat(shield));
            let gate=smoothstep(.005,.018,hinge)*smoothstep(5.99,6.22,z);
            let lobe=mix(direct,toothBody,gate*smoothstep(.27,.47,g.gaze.y)*smoothstep(.014,.067,lipRelease(jaw)));
            // The tip shades the enamel until it drops away from the lip.
            let shade=smoothstep(5.24,7.58,end.z)*smoothstep(-7.69,-5.44,end.y)
                *(1.-smoothstep(.19,.48,hinge))*smoothstep(5.66,6.47,z);
            return mix(lobe,vec3f(.052,.019,.016)+lobe*.084,shade);
        }
        let tissue=pigment*(vec3f(.65,.54,.54)+.47*soft)*ao;
        let c=(.131+.769*entry)*tissue*vec3f(.67,.86,.97)+entry*.81*saliva(n,v,vis,1.2);
        if(!low){return upperArch(c,p,n,v,vis,false,hinge);}
        return lowerArch(c,p,n,v,vis,kind,hinge,1.-smoothstep(.732,.978,ao));
    }
    let z=arc-40.;
    let skull=(head*(p-vec4f(g.oral.xyz,1.)*head)).xyz;
    let out=smoothstep(5.44,7.5,skull.z)*(1.-smoothstep(.06,.26,hinge));
    let blade=smoothstep(-.33,3.8,z);
    let rim=sq(1.-facing)*blade;
    let across=mix(mix((joint(10u)*(p-vec4f(g.oral.xyz,1.)*joint(10u))).x,
        (joint(11u)*(p-vec4f(g.oral.xyz,1.)*joint(11u))).x,smoothstep(.6,3.45,z)),
        (tip*(p-vec4f(g.oral.xyz,1.)*tip)).x,smoothstep(3.45,5.45,z));
    let flank=smoothstep(.21,.89,abs(across));
    // The blade's occlusion is a function of its length in oral.hpp.
    // This leaves room to interpolate the transverse rest coordinate
    // without inferring it from an inverted blend of the moving bones.
    let chart=vec2f(4.*ao-2.,z);
    let density=.69+.31*smoothstep(-.87,3.04,z);
    let body=pigment*(.61+.48*soft)*(.83+.17*density);
    let bounced=vec3f(.045,.009,.006)*blade*(.31+.69*light);
    let access=mix(.146+.223*blade,1.,lifted)*(.75+.25*blade);
    let sweep=chart.x*(1.+.049*chart.y)-.022*sin(3.77*z+.41*chart.x);
    let uv=vec2f(sweep,chart.y+.193*chart.x*chart.x);
    let rippleField=lingualNoise(uv*vec2f(4.17,3.91)+vec2f(.69*z,-.44*sweep));
    let ripple=.239*sin(36.*sweep+12.4*z)+.185*cos(47.*z-15.1*sweep)+1.26*rippleField.x;
    // Smooth orientation across the folds. The filiform relief lies
    // along the blade, fading on the softer ventral membrane.
    let rootFrame=joint(10u);
    let midFrame=joint(11u);
    let d=smoothstep(.46,3.56,z);
    let e=smoothstep(3.51,5.32,z);
    let axis=(rootFrame*(1.-d)+midFrame*d)*(1.-e)+tip*e;
    let wrinkle=unit(vec4f(1.,0.,0.,0.)*axis);
    let grainAxis=unit(vec4f(0.,0.,1.,0.)*axis);
    let upward=smoothstep(-.28,.416,dot(n,unit(cross(grainAxis,wrinkle))));
    let width=max(1./max(1.,g.aim.w*magnify(dot(p-g.aim.xyz,v))),max(.736*span.x,.537*span.y));
    let coarse=(1.-smoothstep(.028,.066,width))*(.72+.28*upward);
    let fine=(1.-smoothstep(.013,.036,width))*(.71+.29*upward);
    let grain=lingualNoise(uv*vec2f(16.11,9.27)+vec2f(.916,-.53)*rippleField.x);
    let tips=lingualNoise(uv*vec2f(36.38,22.15)+vec2f(-.697,1.31)*grain.x+.69*rippleField.x);
    let buds=papillae(uv*vec2f(26.31,16.837)+vec2f(-.51,.29)*rippleField.x+.39*grain.x);
    let etched=fine*(.45+.55*upward);
    let slope=vec2f(1.,.618)*(.147*coarse*grain.yz+.146*fine*tips.yz+.088*etched*buds.yz);
    let reliefFilm=unit(n-wrinkle*slope.x-grainAxis*slope.y);
    let surfaceRelief=coarse*grain.x+.84*fine*tips.x+.83*etched*(buds.x-.114);
    // Fluid smooths over the papillae at rest and spreads thinner
    // where the blade is pressed against the nose.
    let compressed=smoothstep(-3.71,-1.93,end.y)*raised;
    let liquid=unit(mix(reliefFilm,n,max(.59*compressed,.376*wide))+.052*ripple*wrinkle);
    let dewy=saliva(liquid,v,vis,1.17+.329*wide)*(1.-.148*compressed);
    let line=exp(-2.*sq((abs(across)+.014*ripple-.502)/.137));
    let flash=pow(sat(dot(n,unit(v+vec3f(.02,.75,.06)))),24.);
    let sheen=vec3f(.96,.916,.926)*line*flash*(.08+.22*sq(ripple));
    // Thin sides pass warmer light. The raised blade turns its broad
    // underside towards the sky for an instant before the jaw opens wide.
    // Light enters between the moving lips. With the head raised, the
    // lower edge catches the canopy even before the tip turns back.
    let cupped=smoothstep(.044,.156,angle);
    let opening=smoothstep(.49,.611,g.gaze.y)*smoothstep(mix(.085,.021,cupped),mix(.32,.242,cupped),hinge);
    let entry=opening*smoothstep(-.3,1.46,end.z)*(.88+.12*light)
             *(.087+.913*smoothstep(.004,.127,angle));
    let reverse=smoothstep(.069,.49,bones[37].y)*smoothstep(.17,.93,angle);
    let sheet=max(reverse,entry);
    let roll=smoothstep(1.92,4.42,z)*max(lifted,entry)*sheet;
    let overhead=smoothstep(-.57,.21,dot(n,unit(vec4f(0.,1.,0.,0.)*tip)));
    let leak=vec3f(.217,.029,.022)*flank*blade+vec3f(.107,.016,.009)*rim;
    let dew=(dewy*(.52+1.43*flank)+sheen)*(.3+.70*blade);
    let rose=vec3f(.265,.239,.244)*(.29+.71*overhead);
    let rimlight=vec3f(.159,.041,.028)*smoothstep(.36,.92,-across)*blade*(1.-lifted);
    let base=access*(body+bounced+leak+dew)+roll*rose+rimlight;
    // The deep red lower surface reflects into the raised tongue. The
    // receiving area slides towards the free edge as the tip turns up.
    let spread=smoothstep(3.79,5.48,z);
    let falloff=mix(vec3f(.416,.572,.505),vec3f(.784,.853,.751),spread);
    let cover=vec3f(1.)-smoothstep(1.18,1.72,hinge)*vec3f(.014,.234,.223);
    let shaded=base*falloff*cover+vec3f(.004,.006,.005);
    let palate=smoothstep(-.96,1.68,z)*(1.-smoothstep(1.84,3.41,z));
    let reflected=smoothstep(-1.74,1.16,z)*(1.-smoothstep(1.72,4.56,z));
    let fill=vec3f(.108,.054,.05)*palate+sheet*(
        vec3f(.242,.046,.05)*reflected+vec3f(.094,.122,.125)*smoothstep(2.27,4.9,z)
        +vec3f(.006,.024,.023)*(1.-smoothstep(.21,2.12,z)));
    let relief=.768+.232*smoothstep(.018,.38,pigment.x)+.047*ripple;
    let skylit=base*vec3f(.79,.928,.907)+fill*relief;
    // The wet groove narrows towards the tip. The dorsal folds turn out
    // towards the cheek teeth, leaving a shadow on each side of the root.
    let x=across-.026*sin(z*3.13)-.016*ripple-.011*cos(z*6.57+across);
    let ax=abs(x);
    let lobe=sin(7.38*z+3.94*x+.81*cos(3.17*z-4.1*x));
    let ridge=cos(14.6*x-3.41*z+1.57*lobe);
    let crease=exp(-sq(x/(.066+.026*lobe)))*smoothstep(-.34,.5,z)*(1.-smoothstep(2.7,4.46,z));
    let sidewall=smoothstep(.51,.961,ax)*(1.-smoothstep(1.74,3.12,z));
    let swell=exp(-sq((ax-.353+.05*lobe)/.218));
    let reliefLight=(1.+.093*lobe+.068*ridge+.059*swell)*(1.-(.03+.335*lifted)*crease-.56*sidewall);
    // Keep the attachment in the same deep shadow as the throat. The
    // first raised part clears the palate before the rest of the blade.
    let root=vec3f(.011,.0058,.0051)*(.62+.38*lifted+1.005*sidewall);
    let vault=exp(-sq((z-.863-.096*ridge)/.516));
    let shade=exp(-sq((z-2.112)/.798));
    let scatter=vec3f(.086,.034,.029)*vault*lifted*(1.-.81*sheet);
    let depth=mix(shaded,skylit,lifted)*vec3f(.991,.975,.956)*(1.-.278*shade*lifted);
    let foldGlow=smoothstep(1.35,3.56,z+.091*lobe)*(1.-smoothstep(4.89,5.54,z));
    let streak=.66*exp(-sq((x-.52-.063*lobe)/.49))+.34*exp(-sq((x+.56-.05*ridge)/.31));
    let natural=vec3f(.398,.332,.345)*(1.+.06*ridge+.06*lobe);
    let transmittedSheet=entry*foldGlow*natural*(.148+1.069*streak);
    let damp=(depth+scatter+transmittedSheet)*mix(1.,reliefLight,wide);
    let dorsal=mix(root,damp,smoothstep(-.732,.285,z+.051*lobe-.114*ax));

    // Soft, warm light crosses the thin sides of the tongue. The white
    // crowns beside it send a paler reflection across the raised edges.
    let rimBand=smoothstep(1.99,3.3,z)*(1.-smoothstep(4.38,5.18,z));
    let shoulder=smoothstep(.233,.686,ax+.042*lobe)*(.814+.159*ridge+.157*lobe);
    let bouncedRim=vec3f(.146,.067,.071)*shoulder+vec3f(.024,.009,.008)*(1.-smoothstep(.07,.46,ax));
    let transmitted=bouncedRim*lifted*(1.-.72*sheet)*rimBand;
    let underlit=smoothstep(3.99,5.31,z)*sheet*(1.-smoothstep(.047,.524,n.y))*(.692+.308*smoothstep(-.59,.31,x));
    let edgeGlow=vec3f(.246,.008,.004)*smoothstep(.45,.844,-x)*smoothstep(2.71,4.73,z);
    let warm=mix(dorsal,dorsal*vec3f(.589,.057,.042)+vec3f(.193,.004,.002),underlit);
    let red=smoothstep(3.11,4.94,z)*wide*(1.-smoothstep(.18,.74,ax-.042*lobe));
    let lowRim=smoothstep(3.74,5.33,z)*smoothstep(.118,.34,angle)*(1.-lifted);
    let foldTint=1.-vec3f(.20,.528,.463)*(red*entry*.91+min(1.,red*.467+lowRim)*(1.-lifted));
    let edgeShift=entry*(1.-smoothstep(.045,.422,ax+.052*lobe))*smoothstep(2.23,3.56,z);
    let innerShade=vec3f(1.)-vec3f(.15,.382,.335)*edgeShift;
    let reflectedEdge=smoothstep(.266,.652,-x)*smoothstep(1.97,3.53,z)*(1.-smoothstep(4.87,5.54,z));
    let shadowFillet=reflectedEdge*vec3f(.215,.147,.122)*smoothstep(.31,.52,hinge)*(1.-smoothstep(1.06,1.46,hinge));
    let rimWet=vec3f(.06,.168,.135)*smoothstep(.394,.83,ax)*smoothstep(1.96,3.33,z)*entry;
    let glow=warm*foldTint*innerShade+transmitted+rimWet+(edgeGlow+shadowFillet)*(1.-lifted)+vec3f(.162,.004,.001)*lowRim;

    // A broken reflection rides over the paired swells behind the blade.
    // Use local surface directions so it slips across the folds on orbit.
    let along=unit(vec4f(0.,0.,1.,0.)*joint(10u));
    let filmNormal=unit(mix(n,reliefFilm,.124)+wrinkle*(.038*ripple+.031*ridge)+along*(.041*lobe-.058*ripple));
    let lit=unit(reflect(-v,filmNormal)+vec3f(0.,0.,1.));
    let blur=sq(.384/max(1.,g.aim.w));
    let spark=eyePatch(lit.xy-vec2f(-.471,.087),vec2f(.027,.038),blur);
    let glint=eyePatch(lit.xy-vec2f(.046,.124),vec2f(.054,.026),blur);
    let pool=exp(-sq((z-.891-.107*ridge)/.276))*(1.-crease);
    let shine=lifted*pool*(.5*spark+.168*glint+.024*sq(ripple))*(.57+.43*light)*(1.-.63*sheet);
    // A split tongue ridge rims the centre furrow. The enamel on
    // each side reflects into the thin margins when the jaw is wide.
    let exposedRidge=smoothstep(.683,1.04,hinge);
    let skyAccess=exposedRidge*lifted;
    let closing=(1.-smoothstep(.03,.143,angle))*(1.-smoothstep(1.302,1.718,hinge));
    let shield=closing*lifted;
    let margin=smoothstep(.32,.671,ax+.032*lobe+.023*ridge);
    let farWall=smoothstep(-.33,.48,x);
    let right=margin*farWall;
    let waterline=exp(-sq((ax-.562+.034*ridge)/.109));
    let edgeLight=margin*(.78+.092*ripple+.136*lobe)+.46*waterline;
    let sideFill=vec3f(.183,.137,.143)*edgeLight*rimBand*(.11+.69*farWall)*(1.-.51*raised);
    let slant=right*smoothstep(3.14,4.,z)*(1.-smoothstep(5.01,5.43,z));
    let foldedLight=closing*slant*vec3f(.408,.327,.303);
    let apron=smoothstep(-.778,.263,z-.122*ax+.093*lobe);
    let rootBand=exp(-sq((z-.318+.069*lobe)/.728))*apron;
    let farFill=exp(-sq((z-2.415)/.822))*smoothstep(.14,.69,-x)*raised;
    let broad=vec3f(.241,.078,.064)*(.507+.44*margin+.69*raised*(1.-farWall))*rootBand*lifted
        +vec3f(.238,.144,.114)*farFill;
    let slit=exp(-sq((x+.029*ridge)/(.062+.008*lobe)));
    let depthShadow=.364*slit*smoothstep(.14,.74,z)*(1.-smoothstep(3.43,4.682,z));
    let lipShade=margin*(1.-raised)*(1.-smoothstep(1.99,3.464,z));
    let cheekDark=margin*(.667*shield*(1.-.85*slant)+.231*(1.-lifted))+.171*lipShade*lifted;
    // A broken film catches the reflected opening on the paired
    // ridges. The two pools move independently on a tilted blade.
    let tide=exp(-sq((z-.457+.071*ridge+.028*ripple+.163*x)/.063));
    let mid=smoothstep(-.036,.374,z)*(1.-smoothstep(1.17,1.98,z));
    let ridgeCatch=exp(-sq((ax-.547+.064*lobe)/.16))*mid;
    let fleck=eyePatch(lit.xy-vec2f(-.46,.034),vec2f(.043,.039),blur)
        +eyePatch(lit.xy-vec2f(.417,.208),vec2f(.052,.042),blur);
    let lace=smoothstep(.17,.887,.33*lobe+.46*ridge+.83*ripple);
    let moisture=vec3f(.993,.922,.931)*(ridgeCatch*(.48*tide+.891*fleck)+.396*lace*waterline*rimBand);
    let crestSpec=moisture*(.61+.39*light)+dewy*(.17+ridgeCatch+1.32*waterline*rimBand)*apron;
    let edgeRay=exp(-sq((z-3.549+.113*ridge)/.385))*smoothstep(.34,.84,-x);
    let flush=vec3f(.054,.007,.004)*(1.-lifted)*blade*(1.-.71*margin)
        +vec3f(.143,.048,.035)*edgeRay*(.63+.37*lace)
        +vec3f(.047,.002,.002)*skyAccess*(1.-raised)*mid;
    let transmission=(1.-depthShadow*skyAccess)*(1.-cheekDark*exposedRidge);
    // The valley stays in warm reflected light as the blade settles
    // below the two tooth rows. Keep the surface return independent.
    let settled=skyAccess*(1.-raised)*(1.-sheet);
    let warmShade=vec3f(1.)-vec3f(.102,.279,.298)*settled;
    let inShadow=1.-.192*(1.-lifted)*closing*wide;
    let flesh=glow+exposedRidge*(flush+broad)+skyAccess*(sideFill+foldedLight);
    let yawn=(flesh*warmShade*inShadow+vec3f(.938,.977,1.)*shine+skyAccess*crestSpec)*transmission;

    // The ventral side shades into the red fold at the lower lip.
    // Skylight crosses the thin tip after it rolls up over the nose.
    let turn=smoothstep(-3.97,-1.69,skull.y);
    let side=smoothstep(.28,1.18,abs(end.x));
    let thin=smoothstep(-2.74+.148*side,-1.62+.39*side,skull.y);
    let foldEdge=smoothstep(-2.69,-2.32,skull.y+.032*ripple+.097*across);
    let wash=vec3f(.017,.175,.172)*thin*(.57+.67*foldEdge);
    let tint=vec3f(.137,.032,.008)*rim*(.32+.68*light);
    let shift=mix(vec3f(1.),vec3f(1.106,.417+.451*thin,.433+.44*thin),side*turn);
    let fold=vec3f(.122,.016,.005)*flank*flank*blade*(1.-.8*turn);
    let flick=1.-smoothstep(.47,.83,bones[37].z);
    let turnback=flick*smoothstep(.08,.48,n.y);
    // Before retraction the exposed ventral edge catches the opening.
    // The same roll farther round the muzzle is under the far cheek.
    let curled=smoothstep(.715,.932,bones[37].y)*(1.-smoothstep(1.32,1.98,abs(end.x)));
    let lip=vec3f(.245,.072,.072)*turnback*blade+
            vec3f(.401,.233,.246)*curled*blade*(.46+.54*facing);
    let reflection=vec3f(.17,.169,.155)*flash*thin*sq(ripple);
    let lick=shift*(pigment*vec3f(.977,1.,1.)*(.241+.677*turn+.105*soft)+wash+tint+fold+lip+(dewy+sheen)*(.2+.79*turn)+reflection);
    let flashEdge=smoothstep(4.26,5.19,z)*(.39+.61*turn);
    let rolledBlade=lick*(1.+.044*ridge+.042*lobe)+flashEdge*(dewy+.047*sq(ripple));
    // The underside is translucent red where it clears the lip. The
    // wet pale rim is narrowest on its underside, widening at the fold.
    let extended=smoothstep(7.21,8.31,end.z)*(1.-smoothstep(-3.83,-2.85,end.y));
    let dorsalAxis=unit(vec4f(0.,1.,0.,0.)*tip);
    let up=dot(n,dorsalAxis);
    let vein=smoothstep(.14,.62,abs(across+.044*lobe));
    let venous=(1.-smoothstep(-.65,.27,up+.041*lobe+.069*ripple))*blade;
    let flushed=vec3f(1.06,.206,.128)+vec3f(.022,.159,.162)*vein;
    let pink=vec3f(.09,.019,.008)*(.78+.22*ridge);
    let beneath=rolledBlade*flushed+pink+(.21+.12*flank)*dewy;
    let ridgeWet=exp(-sq((abs(across)-.53-.063*lobe)/.186));
    let edge=vec3f(.194,.161,.149)*smoothstep(-.17,.71,up+.28*ridgeWet)*smoothstep(4.49,5.21,z);
    // A mobile fold forms on the ventral side as it turns and stretches.
    // Extending the membrane rotates the crease across the raised blade.
    let torque=smoothstep(2.17,3.54,angle);
    let lean=smoothstep(-.07,.71,-end.x);
    let rollLight=smoothstep(1.56,2.43,angle)*lean*smoothstep(.07,.81,-up);
    let shear=mix(across-.012,2.13*(z-4.93)-.673*across,torque)+.023*ripple;
    let band=smoothstep(4.41,4.84,z)*(1.-smoothstep(5.197,5.414,z));
    let foldRise=exp(-sq(shear/.078))*band;
    let slot=exp(-sq((shear+.094)/.131))*band;
    let exposed=smoothstep(4.16,5.16,z)*smoothstep(-.73,.11,-across);
    let poolShape=exp(-sq((z-5.209+.074*across)/.112)-sq((across+.339)/.278));
    let glisten=.65+.154*lobe+.096*ridge+.069*sin(34.7*z+11.*across+.94*ripple);
    let sky=vec3f(.762,.652,.657)*poolShape*glisten*(.21+.79*facing);
    let crestLight=vec3f(.257,.164,.144)*foldRise*(.8+.142*ridge+.134*lobe);
    let hue=mix(vec3f(.71,.476,.426),vec3f(1.04,.90,.86),exposed);
    let creased=rolledBlade*hue*(1.-.37*slot);
    let reach=mix(rolledBlade,creased,rollLight);

    // The muzzle shades a downward lick. The wet fold still reflects sky.
    let downward=smoothstep(.476,.732,-bones[25].z);
    let clearing=smoothstep(-3.04,-1.68,skull.y);
    let thinEdge=smoothstep(.19,.68,-across)*smoothstep(4.36,5.16,z);
    let edgeScatter=.12*thinEdge*(1.-smoothstep(1.15,2.36,angle));
    let shadow=mix(vec3f(.337,.348,.322),vec3f(.582,.64,.588),clearing);
    let shelter=mix(vec3f(1.),shadow,downward);
    let rimExposure=smoothstep(.219,.56,angle)*(1.-smoothstep(.96,1.7,angle));
    let translucent=smoothstep(4.49,5.17,z+.286*flank)*(1.-smoothstep(.51,.986,-up));
    let transmittedEdge=vec3f(.543,.442,.39)*translucent*(.71+.29*facing)*rimExposure*(1.-downward);
    let warmRim=vec3f(.146,.024,.013)*rimExposure*(1.-downward)*smoothstep(4.85,5.39,z);
    let clearTip=mix(reach,beneath,venous*extended)+extended*(edge+transmittedEdge+warmRim);
    let catchlight=(.129+.871*facing)*(1.-.757*smoothstep(1.14,1.96,abs(end.x)));
    let lickLight=clearTip*shelter+rollLight*catchlight*(crestLight+.81*sky)+vec3f(1.,.828,.778)*downward*edgeScatter;
    // The lifted edge turns obliquely towards the sky in the downward wipe.
    // Keep the wet ridge on the membrane as it pulls round the right lip.
    let rightWipe=smoothstep(.702,.757,-bones[25].z)*lean*smoothstep(6.48,7.38,end.z)*(1.-smoothstep(.016,.035,hinge));
    let pastLip=-end.x+.57*max(0.,-end.y-1.82);
    let sliding=smoothstep(1.02,2.20,angle)*(1.-smoothstep(1.42,2.18,pastLip));
    let undersideWet=rightWipe*sliding*smoothstep(-.37,.74,-up);
    let crestMask=exp(-sq((shear+.023)/.091)-sq((across-.013)/.445))*band;
    let creaseFlash=vec3f(.254,.123,.125)*crestMask*(.75+.18*lobe+.174*ridge);
    let liftedFilm=exp(-sq((z-5.314+.124*torque+.057*across)/.128)-sq((across+.116+.207*torque)/.319));
    let filmColour=vec3f(.594,.455,.489)*liftedFilm*(.82+.152*ripple+.173*ridge);
    let translucence=vec3f(.938,.776,.831)*(1.-.337*slot);
    let wetCrease=lickLight*translucence+(creaseFlash+filmColour)*(.17+.83*facing);
    let passingLip=rightWipe*(1.-sliding)*smoothstep(3.18,4.26,z);
    let edgeThrough=smoothstep(4.44,5.37,z+.28*abs(across))*(.51+.49*flank);
    let catchEdge=vec3f(.246,.158,.173)*edgeThrough*(.76+.24*ridge);
    let grazing=mix(lickLight*vec3f(.624,.448,.46),1.122*lickLight+catchEdge,edgeThrough);
    let rollingLight=mix(mix(lickLight,grazing,passingLip),wetCrease,undersideWet);
    // The edge catches the sky when it rolls round the far lip.
    // Near the nostril the pale wet fold borders a thin ventral crease.
    let tiltAxis=-bones[24].z+.8*bones[25].z;
    let acrossLight=smoothstep(-.041,.008,tiltAxis)*smoothstep(.274,.361,-bones[25].z);
    let outstretched=acrossLight*smoothstep(7.04,7.77,end.z)*(1.-smoothstep(.022,.046,hinge));
    let press=smoothstep(2.19,3.06,angle);
    let returning=smoothstep(1.31,1.81,end.x);
    let farCheek=smoothstep(.47,1.25,end.x)*(1.-returning);
    let pulled=smoothstep(.16,.576,end.x);
    let rimThrough=smoothstep(4.19,5.08,z+.228*flank);
    let pinched=across-.016+.263*(z-4.924)+.021*lobe+.015*ripple;
    let thinLine=exp(-sq(pinched/.102)-sq((z-4.963)/.476))*pulled;
    let curvedEdge=exp(-sq((z-5.062+.133*across-.021*ridge+.017*ripple)/.094));
    let wetLight=curvedEdge*exp(-sq((across+.36)/.486));
    let welt=exp(-sq((across+.76)/.374)-sq((z-4.566)/.736));
    let reflectedWet=(.271*dewy+vec3f(.272,.196,.228))*(.82+.22*lobe+.09*ridge)*wetLight*(.28+.72*facing);
    let undersideRed=mix(vec3f(.844,.696,.622),vec3f(1.08,.769,.737),smoothstep(.04,.81,-across));
    let snoutShadow=mix(undersideRed,vec3f(.679,.542,.467),farCheek);
    let wetTongue=rollingLight*(1.-.092*pulled-.336*thinLine)+reflectedWet+welt*vec3f(.139,.063,.075);
    let moistEdge=rollingLight*vec3f(.96,1.07,1.185)+vec3f(.055,.123,.15)*rimThrough*(.58+.42*facing);
    let passingLight=mix(rollingLight*snoutShadow,wetTongue,press);
    let swept=mix(passingLight,moistEdge,returning);
    let layer=mix(rollingLight,swept,outstretched*smoothstep(.22,.92,angle)*smoothstep(3.28,4.46,z));
    // The lower edge of the pad shields the returning sweep. Red light
    // travels through the thin side before the folded rim clears the lip.
    let hood=smoothstep(.42,.491,-bones[25].z)*smoothstep(.097,.56,end.x);
    let pressDepth=smoothstep(-.128,.747,bones[37].y);
    let curved=mix(vec3f(1.071,.811,.833),vec3f(.657,.406,.442),pressDepth);
    let pressure=4.*pressDepth*(1.-pressDepth)*smoothstep(.18,.83,turn)*(1.-smoothstep(.607,1.132,end.x));
    let overNose=curved+vec3f(.295,-.133,-.117)*pressure;
    let rollingBack=smoothstep(.597,1.752,end.x)*(1.-smoothstep(-3.49,-2.11,end.y));
    let litLip=smoothstep(-.376,.374,chart.x+.131*(z-4.69)+.048*rippleField.x);
    let foldLight=mix(vec3f(.453,.463,.431),vec3f(1.33,1.44,1.53),litLip);
    let tipLine=exp(-sq((z-5.088+.192*chart.x+.028*ripple)/.061));
    let lightRibbon=vec3f(.078,.063,.068)*tipLine*(.27+.73*facing)*(.5+.34*litLip+.16*ripple);
    let hoodLight=mix(overNose,foldLight,rollingBack);
    let rosy=layer*mix(vec3f(1.),hoodLight,.928*hood)+lightRibbon*(hood*rollingBack);
    let lipGlow=rollingBack*rimThrough*(1.-hood)*(.61+.39*smoothstep(.08,.65,-chart.x));
    let returnLight=vec3f(.157,.119,.113)*lipGlow;
    // A narrow strip of light passes through the back of the advancing
    // edge. It moves across the fold as the tip turns out of the lips.
    let flatReach=lifted*extended*smoothstep(-5.32,-4.36,end.y)*(1.-smoothstep(.847,1.32,angle));
    let ventral=smoothstep(.362,.517,bones[37].z);
    let sweptSide=smoothstep(.127,.424,end.x);
    let endShadow=1.-smoothstep(-4.12,-3.655,end.y);
    let path=smoothstep(-.357,.129,chart.x+.143*(z-4.932)+.021*ripple);
    let aperture=smoothstep(4.661,5.134,z+.304*chart.x+.066*rippleField.x);
    // At a grazing angle more light travels through the exposed rim.
    let edgeView=1.-.854*smoothstep(.571,.873,-dot(v,dorsalAxis));
    let escape=(.57+.561*endShadow)*(1.-.785*sweptSide)*ventral*edgeView;
    let lineLight=vec3f(.227-.068*path,.344,.359)*path*aperture*escape;
    let underside=1.-smoothstep(-.29,.159,chart.x+.421*(z-5.068));
    let covered=vec3f(1.)-vec3f(.248,.621,.814)*underside*sweptSide;
    let overhang=mix(vec3f(.383,.514,.526),covered,ventral);
    let passed=rosy*overhang+lineLight*(.894+.184*ripple+.114*ridge);
    // As the lower membrane unwinds, the lip leaves a narrow ridge
    // carrying light down the middle of the broad wet fold.
    let unwind=smoothstep(.58,1.21,end.x)*(1.-smoothstep(2.29,3.04,angle))*
        smoothstep(1.35,1.89,angle)*(1.-rollingBack)*smoothstep(4.51,4.88,z);
    let foldLine=chart.x+.114*(z-4.88)+.042*lobe+.023*ripple;
    let torn=exp(-sq(foldLine/.039)-sq((z-5.025)/.283));
    let bowl=exp(-sq((z-5.121-.28*sq(chart.x-.326)+.044*ripple)/.063)-sq((chart.x-.32)/.233));
    let liftedEdge=smoothstep(4.83,5.41,z+.272*abs(chart.x));
    let windowLight=(.474+.526*facing)*max(.29,.76+.331*ridge+.31*ripple+.184*surfaceRelief);
    let foldShine=unwind*windowLight*(.242*torn+.248*bowl+.045*liftedEdge);
    let flankShade=unwind*smoothstep(.18,.663,-chart.x);
    let foldWarm=vec3f(.284,.578,.613)*flankShade;
    let rimGlow=unwind*flank*smoothstep(.58,.869,abs(chart.x));
    let emerging=rosy*(1.-foldWarm)+vec3f(.977,.933,.891)*foldShine+vec3f(.183,.012,.006)*rimGlow;
    let crossed=mix(emerging,passed,flatReach)+returnLight;

    // Daylight through the blade as the mouth opens. The central
    // depression falls into shade ahead of the two thin raised margins.
    let foldAngle=cupped*smoothstep(.011,.104,hinge)*(1.-smoothstep(.123,.226,hinge));
    let bladeExposure=lifted*cupped*smoothstep(.022,.176,hinge)*(1.-smoothstep(.94,1.36,hinge));
    let depression=exp(-sq((x-.193-.075*lobe)/.14))*(1.-smoothstep(2.86,4.4,z));
    let curve=smoothstep(.87,2.86,z)*(1.-.23*sq(ripple))*(1.-.71*depression);
    let lightEdge=smoothstep(.58,1.02,ax+.041*lobe);
    let bladeLight=vec3f(.184,.098,.096)*bladeExposure*(.603+.397*curve)*(1.+.26*lightEdge);
    let foldExposure=lifted*foldAngle*smoothstep(3.09,4.83,z+.253*ridge);
    let backlight=vec3f(.49,.41,.399)*foldExposure*(.58+.42*overhead)*(.961+.081*ridge+.09*lobe);
    // As the tongue clears the teeth the narrow hollow between its
    // rising sides receives very little of the overhead light.
    let trough=exp(-sq((x-.097-.018*ripple)/.142))*smoothstep(-.24,.63,z)*(1.-smoothstep(2.96,4.68,z));
    let channel=mix(depression,trough,smoothstep(.09,.22,hinge));
    let exposedSides=entry*(1.-smoothstep(.435,.929,hinge));
    let inlet=smoothstep(.075,.396,ax+.037*lobe)*smoothstep(-.473,1.7,z);
    let lateral=vec3f(.152,.087,.073)*inlet*exposedSides*(.923+.133*ridge+.091*ripple);
    let shadowBand=vec3f(1.)-vec3f(.771,.988,.961)*channel*max(bladeExposure,.976*exposedSides);
    // An irregular thin film catches the broad canopy and the small
    // openings above it. The highlights travel, the tissue stays put.
    let r=reflect(-v,unit(mix(reliefFilm,n,.267*wide)));
    let canopy=pow(max(vec3f(0.),axisLight(r)),vec3f(12.,19.,11.));
    let skyFilm=dot(canopy*vis,vec3f(.127,.108,.089));
    let grazingFilm=sq(1.-sat(dot(reliefFilm,v)))*smoothstep(-.15,.637,r.y);
    let breakUp=.61+.24*rippleField.x+.31*surfaceRelief;
    let window=unit(r+vec3f(0.,0.,1.));
    let oblique=eyePatch(window.xy-vec2f(-.179,.396),vec2f(.33,.123),.00017);
    let leaf=eyePatch(window.xy-vec2f(.232,.252),vec2f(.113,.09),.00018);
    let canopyGap=eyePatch(window.xy-vec2f(-.41,.169),vec2f(.104,.038),.00018);
    let glare=.048*oblique+.067*leaf+.118*canopyGap;
    let filmLight=skyFilm+.092*grazingFilm+glare*(.29+.71*light);
    let reflectionFilm=(.817-.718*compressed)*dewy+vec3f(.921,.967,1.)*filmLight;
    let wetMask=apron*max(1.317*out*(1.-.51*thin),.071*wide+.136*skyAccess+.117*roll);
    let localGlaze=reflectionFilm*breakUp*wetMask;
    let tissue=mix(yawn,crossed,out)+bladeLight+lateral;
    let colourRelief=vec3f(.92,1.06,1.114)*surfaceRelief*mix(.19,.434,max(out,.717*bladeExposure));
    let film=(tissue*shadowBand+backlight)*(1.+colourRelief)+localGlaze;
    let bright=max(vec3f(0.),film-vec3f(.691,.482,.506));
    return film-bright*bright/(1.16+bright);
}
// Film camera only. The atlas axes are the original two sensor axes.
// The tracked lens already includes pan, roll and scaling at the current key.
@group(0) @binding(15) var wood: texture_2d<f32>;
@group(0) @binding(16) var litter: texture_2d<f32>;
fn plateUv(px:vec2f)->vec2f {
    let uv=px/g.size.xy;
    let screen=(vec2f(uv.x-.5,.5-uv.y)-g.size.zw)*g.size.xy/g.aim.w;
    let axis=g.X.xy*screen.x+g.Y.xy*screen.y;
    let px0=vec2f(480.,500.-35.7*4270./454.)+axis*vec2f(1.,-1.)*(4270./454.);
    return (px0+vec2f(336.,224.))/vec2f(1632.,896.);
}
fn validAtlas(uv:vec2f)->bool {
    return all(uv>vec2f(0.)) && all(uv<vec2f(1.));
}
// A planted pad displaces the loose layer around its front rim. Reconstruct
// the camera ray in cm. The cropped film and the full take share these axes.
fn leafRay(uv:vec2f)->vec2f {
    return (uv*vec2f(1632.,896.)-vec2f(816.,724.-35.7*4270./454.))*vec2f(1.,-1.)/4270.;
}
fn fleck(x:f32)->f32 {
    let i=u32(max(0.,floor(x)+8192.));
    return mix(fraction(i),fraction(i+1u),smoothstep(.02,.98,fract(x)))-.5;
}
// A few curled leaves at the brows of the hollows can be levered upward
// when the toes press their lower ends. The roots stay in the terrain.
fn leafLoad(root:vec2f)->f32 {
    var load=0.;
    for(var k=0u;k<4u;k++){
        let n=5u*k;
        let toes=.5*(g.pads[n+2u]+g.pads[n+3u]);
        let force=1.-smoothstep(.05,1.02,toes.y-g.feet[k].y);
        load=max(load,force*(1.-smoothstep(.79,3.65,distance(toes.xz,root))));
    }
    return load;
}
// The right forepaw crosses this bank once. The depth of its heel
// gives a continuous stroke and holds the set on subsequent plants.
fn bankStroke()->f32 {
    return smoothstep(54.,56.74,g.feet[1].z);
}
// The broken turf at the outer edge of the hollow crosses in front
// of the low muzzle. Its near face is visible in the undisturbed plate.
fn outerBank(ray:vec2f)->f32 {
    let p=ray*378.+vec2f(0.,35.7);
    if(p.x<1.45 || p.x>12.11 || p.y< -.77 || p.y>3.16){return 0.;}
    let ridge=1.63-.176*(p.x-7.)+.28*(1.-smoothstep(5.1,7.,p.x));
    let crest=ridge+.217*fleck(1.89*p.x)+.143*fleck(4.6*p.x);
    let side=smoothstep(1.46,3.92,p.x)*(1.-smoothstep(10.67,12.1,p.x));
    return side*smoothstep(-.76,-.31,p.y)*smoothstep(-.13,.12,crest-p.y);
}
// Return each local ledge's depth, cover and height in centimetres.
fn foldedTip(ray:vec2f,spread:f32)->vec3f {
    // The thin amber leaf bridges the mouth of the hollow. Its upper
    // edge lies in front of the advancing paw and behind the next plant.
    let amber=ray*393.+vec2f(0.,35.7);
    if(abs(amber.x-17.4)<2.26 && amber.y> -.51 && amber.y<1.23){
        let hinge=leafLoad(vec2f(18.11,55.88));
        let rim=.66+.12*fleck(3.16*amber.x)+.089*fleck(9.27*amber.x);
        let level=smoothstep(-.11,.14,rim-amber.y)*smoothstep(-.49,-.15,amber.y);
        let edges=1.-smoothstep(1.26,2.22,abs(amber.x-17.4));
        if(hinge>.001){return vec3f(61.,level*edges*hinge,amber.y);}
    }
    // This loose shelf stands above the hollow by the falling branch.
    // Its ragged crest is visible until the nearer pad drives it down.
    let shelf=ray*407.+vec2f(0.,35.7);
    if(abs(shelf.x-6.68)<2.51 && shelf.y<3.35 && shelf.y> -2.42){
        let bend=bankStroke();
        let clearing=.79*(1.-smoothstep(5.08,6.18,shelf.x));
        let rim=2.03+clearing-.38*smoothstep(6.37,7.94,shelf.x)+.16*fleck(3.77*shelf.x)+.12*fleck(9.72*shelf.x);
        let level=smoothstep(-.12,.14,rim-5.44*bend-shelf.y);
        let edges=1.-smoothstep(1.55,2.50,abs(shelf.x-6.68));
        return vec3f(47.,level*edges,shelf.y);
    }
    let point=ray*379.+vec2f(0.,35.7);
    if(abs(point.x-16.25)<.98 && point.y<1.96 && point.y>.54){
        let lift=leafLoad(vec2f(16.05,71.25));
        let crest=1.59-.88*abs(point.x-16.25)+.23*fleck(3.31*point.x);
        let amount=smoothstep(-.12,.12,crest-point.y)*smoothstep(.56,.91,point.y);
        return vec3f(75.,amount*lift,point.y);
    }
    let curl=ray*410.+vec2f(0.,35.7);
    if(abs(curl.x-14.61)<1.36 && curl.y<2.76 && curl.y> -.91){
        let lift=leafLoad(vec2f(14.22,40.33));
        let crest= -.54+2.93*smoothstep(14.18,14.69,curl.x)+.25*fleck(3.73*curl.x)+.13*fleck(9.8*curl.x);
        let taper=1.-smoothstep(15.14,15.65,curl.x);
        let lip=taper*(crest+.66)-.66+spread;
        let amount=smoothstep(-.11-spread,.14,lip-curl.y)*smoothstep(-.89,-.57,curl.y);
        return vec3f(44.,amount*lift,curl.y);
    }
    return vec3f(-64.,0.,0.);
}
// Model a roughly 6.5 cm lever in the central clump. The lip settles
// as the foot releases the load. Keep the undisturbed colour plate fixed.
fn bentClump(uv:vec2f)->vec2f {
    // There is also a small opening below the hooked seed head. Its
    // outline stays fixed when the twig turns over the rear shelf.
    let hook=leafRay(uv)*436.+vec2f(5.39,34.32);
    if(abs(hook.x)<.72 && abs(hook.y)<.60){
        let d=length(hook/vec2f(.71,.59));
        return uv-vec2f(0.,.23*(1.-smoothstep(.14,1.,d))*4270./436./896.);
    }
    let centre=vec3f(9.78,1.48,47.);
    let q=leafRay(uv)*(454.-centre.z)+vec2f(0.,35.7)-centre.xy;
    let d=length(q/vec2f(2.34,2.12));
    // The adjoining hollow slopes toward the back. A second root
    // behind this shelf depresses the broken fringe when loaded.
    let seat=length((q+vec2f(2.67,1.17))/vec2f(2.04,2.55));
    if(g.gaze.w<.5){return uv;}
    var drop=0.;
    if(min(d,seat)<1.){
        let lip=.91*(1.-leafLoad(centre.xz-vec2f(0.,6.5)))*(1.-smoothstep(.07,1.,d));
        let heel=.87*leafLoad(vec2f(7.28,29.55))*(1.-smoothstep(.12,1.,seat));
        drop=max(lip,heel);
    }
    // The inner ledge does not spring back after the forepaw passes.
    // Compact the raised clump, retaining its uneven surface.
    if(abs(q.x+.59)<3.49 && abs(q.y)<4.83){
        let yielded=bankStroke();
        let side=1.-smoothstep(.78,3.48,abs(q.x+.59));
        let wall=smoothstep(-4.72,-2.46,q.y)*(1.-smoothstep(-2.47,3.75,q.y));
        drop=max(drop,3.22*side*wall*yielded);
    }
    return uv-vec2f(0.,drop*4270./(454.-centre.z)/896.);
}
// The amber strip also has a backing ridge. After the forward
// step, only the low part remains above the rear pads. The crossing
// blade and the broad foreground leaf lie on a separate depth layer.
fn bedDepth(uv:vec2f)->f32 {
    let v=textureSampleLevel(litter,blur,bentClump(uv),0.).r;
    let z=v*192.-64.;
    if(g.gaze.w<.5 || g.feet[0].z<61. || z>63.5 || z<27.){return v;}
    let p=leafRay(uv)*404.+vec2f(0.,35.7);
    if(abs(p.x-17.22)>2.84 || p.y< -1.69 || p.y>.88){return v;}
    let bend=smoothstep(61.,68.85,g.feet[0].z)*(1.-smoothstep(.92,2.82,abs(p.x-17.22)));
    let lip=smoothstep(-1.68,-.91,p.y)*(1.-smoothstep(-.12,.86,p.y));
    let shift=vec2f(0.,1.02*lip*bend*4270./404./896.);
    return min(v,textureSampleLevel(litter,blur,uv-shift,0.).r);
}
// The height is in world cm with a soft transition for stems and soft debris.
fn raisedRim(ray:vec2f,i:u32)->vec3f {
    let p=g.feet[i];
    let n=5u*i;
    let heel=g.pads[n];
    let toes=.5*(g.pads[n+2u]+g.pads[n+3u]);
    let sole=mix(heel.xyz,toes.xyz,.57);
    // The rear shelf is firm and screened by a separate distant bank.
    let pressure=smoothstep(7.,14.,sole.z)*(1.-smoothstep(.04,1.03,min(heel.y,toes.y)-p.y));
    let x=ray.x*(454.-sole.z)-sole.x;
    if(abs(x)>3.66 || pressure<=0.){return vec3f(-64.,0.,0.);}
    let z=max(toes.z+2.17,heel.z+2.66)-.089*x*x;
    let q=ray*(454.-z)+vec2f(0.,35.7);
    let y=q.y-p.y;
    if(y>4.1 || y< -1.35){return vec3f(-64.,0.,0.);}
    // Loose duff thins toward the sunken foreground. A sloping edge with
    // stems at two scales is rooted in the soil.
    let thick=1.-smoothstep(18.,40.,z);
    let stem=q.x-.18*z;
    let relief=.49*fleck(1.77*stem)+.31*fleck(4.82*stem+712.);
    // Greater displacement on the advancing side of the foot. Two
    // footprints pressing close together keep the layer between them low.
    let other=g.feet[i^1u];
    let crowd=(1.-smoothstep(.1,1.08,other.w))*(1.-smoothstep(3.,6.,abs(p.z-other.z)))
             *(1.-smoothstep(2.,3.64,abs(q.x-other.x)));
    let edge=q.x-heel.x;
    let sector=sat(.5+.43*edge*(toes.x-heel.x));
    let lap=smoothstep(.79,2.08,abs(edge))*(.39+.92*sector);
    let lift=.37+.90*thick+1.81*lap*(1.-crowd)+relief;
    // The trough behind the central clump is worn thin. Its low lip
    // stays close to the ground as the exposed heel takes the load.
    let floorDepth=1.-smoothstep(2.7,9.,abs(sole.z-29.));
    let floorWidth=1.-smoothstep(2.1,5.,abs(sole.x-7.35));
    let height=lift*pressure*(1.-.64*floorDepth*floorWidth)*(1.-smoothstep(2.53,3.56,abs(x)));
    let side=smoothstep(0.,.32,height);
    let cover=side*smoothstep(-.12,.10,height-y);
    let width=pressure*(exp2(-sq(x/1.97)-sq((y-.31)/.96))
               +.84*exp2(-sq(x/2.25)-sq((y-1.58)/1.06))*smoothstep(.7,1.58,height));
    return vec3f(z,cover,width);
}
fn litterFocus(uv:vec2f,z:f32,base:vec3f)->vec3f {
    // Subtract the defocus already in the ground plate. Sample the extra
    // pupil footprint at the registered resolution, independent of export size.
    let coc=g.sweep.w*4270./(454.-z)*max(0.,g.lens.z-z)/max(1.,g.lens.w-g.lens.z);
    let radius=min(2.23,sqrt(max(0.,sq(coc)-sq(1.12))));
    if(radius<.19){return base;}
    let dx=radius/vec2f(1632.,896.);
    let a=vec2f(.77,.22)*dx;
    let b=vec2f(-.22,.77)*dx;
    var col=base;
    col+=textureSampleLevel(wood,blur,uv+a,0.).rgb+textureSampleLevel(wood,blur,uv-a,0.).rgb;
    col+=textureSampleLevel(wood,blur,uv+b,0.).rgb+textureSampleLevel(wood,blur,uv-b,0.).rgb;
    col+=textureSampleLevel(wood,blur,uv+a+b,0.).rgb+textureSampleLevel(wood,blur,uv-a-b,0.).rgb;
    col+=textureSampleLevel(wood,blur,uv+a-b,0.).rgb+textureSampleLevel(wood,blur,uv-a+b,0.).rgb;
    return col/9.;
}
// A thin twig pivots against the dry hummock. Track only its free-end
// elevation in cm, measured from the moving dark ridge. The root stays
// anchored and the projected length shortens as the end climbs.
fn twigHeight(t:f32)->f32 {
    if(t<66. || t>468.){return 0.;}
    let kick=4.42*smoothstep(67.12,68.95,t)-1.17*smoothstep(69.,70.7,t)
            +.22*smoothstep(70.7,73.4,t)-1.36*smoothstep(73.6,77.9,t);
    let settle=.49*smoothstep(99.,112.,t)+.50*smoothstep(134.,162.,t)
              +1.02*smoothstep(311.,411.,t)-.37*smoothstep(416.,444.,t);
    let release=.35*smoothstep(453.,459.,t)+.89*smoothstep(461.,463.8,t);
    return (kick+settle+release)*(1.-smoothstep(464.7,466.51,t));
}
// Radius and luminance along the kinked stalk. The dark underside and
// short bright ledge across the top are visible when it crosses a leg.
fn twigSurface(ray:vec2f,z:f32,t:f32)->vec4f {
    let centre=vec2f(4.906,.721);
    let r=ray*419.+vec2f(0.,35.7);
    let x=centre.x-r.x;
    if(z>37. || x< -.19 || x>14.31 || r.y< -.38 || r.y>6.74){return vec4f(0.);}
    let lift=twigHeight(t);
    let raised=smoothstep(.25,1.62,lift);
    let slope=lift/14.13;
    let co=sqrt(1.-slope*slope);
    let arc=x/co;
    let v=smoothstep(0.,1.,arc/14.13);
    let rest=.26+.069*exp2(-sq((arc-3.49)/2.4));
    let bend=.085+.061*smoothstep(6.,12.,arc)+.11*exp2(-sq((arc-2.01)/1.28))-.11*exp2(-sq((arc-5.61)/1.14))
           +.12*smoothstep(9.37,12.6,arc)-.10*exp2(-sq((arc-6.8)/.58))
           +.035*fleck(2.29*arc)+.009*fleck(6.42*arc);
    let y=centre.y+arc*slope+mix(rest,bend,raised);
    let d=(r.y-y)*co;
    if(abs(d)>.43){return vec4f(0.);}
    let distanceZ=35.+.265*r.x;
    let tip=mix(7.56,14.13,raised);
    let root=mix(.74, .42,raised)+.42*smoothstep(463.,467.,t);
    let extent=smoothstep(root,root+1.22,arc)*(1.-smoothstep(tip-.31,tip,arc));
    let knee=exp2(-sq((arc-7.25)/.41));
    let bud=exp2(-sq((arc-11.77)/.16));
    let radius=(.106-.052*v+.050*knee+.048*bud+.024*fleck(6.53*arc))*extent;
    let occlusion=smoothstep(.0,.42,distanceZ-z);
    let cover=occlusion*extent*(1.-smoothstep(-.058,.092,abs(d+.056*bud)-radius));
    let glint=exp2(-sq((d-.57*radius)/.044));
    let logColor=vec3f(.028,.016,.010)+vec3f(.086,.096,.079)*glint;
    let variation=1.+.53*fleck(arc*5.22)+.22*fleck(arc*18.7);
    return vec4f(logColor*variation,cover);
}
fn reedLine(b:vec2f,a:vec2f,c:vec2f,delta:f32,width:f32)->f32 {
    let d=c-a;
    let u=sat(dot(b-a,d)/dot(d,d));
    let bend=delta*(4.*u*(1.-u))+.034*fleck(3.29*u*length(d)+a.y*28.)+.013*fleck(7.*b.y+2.*b.x);
    let m=b-a-d*u-vec2f(-d.y,d.x)*bend*inverseSqrt(dot(d,d));
    let taper=1.-.73*u*u;
    let edge=width*(taper+.27*fleck(11.2*b.x+2.6*b.y)+.32*fleck(4.42*b.y+1.43*b.x));
    return (1.-smoothstep(-.035,.069,length(m)-edge))*(1.-smoothstep(.89,1.,u));
}
// When the twig drops, a small thatch is freed above the rear shelf.
// Its straw runs in front of the heel but behind the passing muzzle.
fn reedSurface(ray:vec2f,z:f32,t:f32)->vec4f {
    let q=ray*393.+vec2f(0.,35.7);
    if(t<457. || z>61. || q.x<1.2 || q.x>10.21 || q.y< -.65 || q.y>6.98){return vec4f(0.);}
    let rise=smoothstep(457.,467.,t);
    let p=vec2f(q.x,.4+(q.y-.4)/(.24+.76*rise));
    // These branches share one tuft. The sunlit upper tips fork.
    let a=reedLine(p,vec2f(3.31,.51),vec2f(6.87,6.62),-.125,.032);
    let b=reedLine(p,vec2f(3.33,.02),vec2f(8.12,4.38),-.20,.041);
    let c=reedLine(p,vec2f(2.48,.39),vec2f(8.87,2.58),.29,.036);
    let d=reedLine(p,vec2f(1.95,.92),vec2f(9.72,-.25),-.08,.032);
    let e=reedLine(p,vec2f(2.72,.23),vec2f(5.58,1.73),.14,.039);
    let f=reedLine(p,vec2f(7.69,3.87),vec2f(9.46,5.34),.14,.030);
    let h=reedLine(p,vec2f(7.69,3.87),vec2f(8.82,5.43),.054,.033);
    let i=reedLine(p,vec2f(2.21,.66),vec2f(4.97,.27),-.15,.026);
    let j=reedLine(p,vec2f(3.35,.65),vec2f(1.92,1.04),.1,.031);
    let mass=max(max(a,b),max(max(c,d),max(e,max(max(i,j),max(f,h)))));
    let occlusion=smoothstep(.0,.6,61.-z);
    let fibre=vec3f(.59,.585,.529)*(1.+.65*fleck(6.*p.y+3.13*p.x));
    return vec4f(fibre,.48*rise*mass*occlusion);
}
fn groundStem(uv:vec2f,z:f32)->vec4f {
    if(z>84. || uv.y<.76 || uv.y>.89 || uv.x<.436 || uv.x>.592){return vec4f(0.);}
    let ray=leafRay(uv);
    if(uv.x>.572){
        // A split stalk rises between the feet and the pale foreground leaf.
        let p=ray*370.+vec2f(0.,35.7);
        if(abs(p.x-12.24)>.78 || abs(p.y-1.49)>1.){return vec4f(0.);}
        let stem=reedLine(p,vec2f(12.11,.78),vec2f(11.98,1.77),-.042,.101);
        let top=reedLine(p,vec2f(11.98,1.72),vec2f(12.57,2.04),.02,.043);
        let light=.61+.22*fleck(15.68*p.x+4.2*p.y);
        return vec4f(vec3f(.82,.68,.49)*light,max(stem,top)*.76*smoothstep(0.,.6,84.-z)*leafLoad(vec2f(12.68,68.23)));
    }
    if(z>61.){return vec4f(0.);}
    let twig=twigSurface(ray,z,g.phase.w);
    let reed=reedSurface(ray,z,g.phase.w);
    return select(twig,reed,reed.a>twig.a);
}
fn underLeaf(pos:vec4f)->bool {
    if(g.woods.x<=.5){return false;}
    // Match the recorded blur on the near edge without moving the depth
    // atlas. Integrate across the exposure taps in world centimetres.
    let offset=g.phase.xy*vec2f(-1.,1.)*(.88+.255*g.aim.w);
    let p=plateUv(pos.xy+offset);
    if(p.y<.72 || !validAtlas(p)){return false;}
    let cover=bedDepth(p);
    let z=(.5-pos.z)*452.;
    let rand=fract(52.982*fract(dot(pos.xy,vec2f(.06711056,.00583715))+g.phase.z*.574));
    if(g.gaze.w>.5 && z<84.){
        let stem=groundStem(plateUv(pos.xy+g.phase.xy*vec2f(-1.,1.)),max(z,cover*192.-64.));
        if(stem.a>rand){return true;}
    }
    if(cover<.002){return false;}
    var a=smoothstep(-1.,1.,cover*192.-64.-z);
    if(a<1. && g.gaze.w>.5){
        let ray=leafRay(p);
        a=max(a,outerBank(ray)*smoothstep(.0,.83,76.-z));
        let tip=foldedTip(ray,0.);
        a=max(a,tip.y*smoothstep(.03,.56,tip.x-z));
        for(var k=0u;k<4u;k++){
            let dz=g.feet[k].z-z;
            if(dz< -5.){continue;}
            let rim=raisedRim(ray,k);
            a=max(a,rim.y*smoothstep(.0,.74,rim.x-z));
        }
    }
    return a>rand;
}
// Project diffuse contact onto a small patch of photographed ground.
// Weight the real receivers before integrating their light. Interpolating
// heights between a blade and its backing would create a phantom crease
// wherever that artificial surface intersected a pad or the muzzle.
fn bedResponse(uv:vec2f,z:f32,d:vec2f,nose:bool)->f32 {
    let cell=uv*vec2f(textureDimensions(litter))-.5;
    let middle=vec2i(round(cell));
    let ray=leafRay(uv);
    let scale=454./(454.-z);
    var weight=0.;
    var sum=0.;
    for(var j=-3;j<=3;j++){
        for(var i=-3;i<=3;i++){
            let ij=middle+vec2i(i,j);
            let distance=(vec2f(ij)-cell)/min(3.5,3.04*scale);
            let radius=dot(distance,distance);
            let area=1.-smoothstep(.0,1.,radius);
            let surface=textureLoad(litter,ij,0).r*192.-64.;
            let dz=surface-z;
            if(nose){
                let q=d-ray*dz;
                let rr=dot(q,q)+dz*dz;
                weight+=area*(.83*exp2(-rr/sq(2.6))+.31*exp2(-rr/sq(5.1)));
            }else{
                let inside=.31+.69*exp2(-sq(min(0.,dz+2.)/6.5));
                let visible=1.-smoothstep(.38,3.33,dz);
                weight+=area*inside*visible;
            }
            sum+=area;
        }
    }
    return weight/max(.001,sum);
}
fn padReturn(ray:vec2f,uv:vec2f,index:u32)->f32 {
    let paw=g.feet[index];
    let gap=max(0.,paw.w);
    let q=ray*(454.-paw.z)+vec2f(0.,35.7)-paw.xy;
    if(abs(q.x)>7.2 || abs(q.y)>5.7 || gap>5.8){return 0.;}
    let rim=raisedRim(ray,index);
    let support=paw.z+1.93;
    let visible=bedResponse(uv,support,vec2f(0.),false);
    if(visible<=0.){return 0.;}
    let thickness=clamp(q.y,-.28,.29);
    let plane=454.+(35.7-paw.y-thickness)/min(-.01,ray.y);
    let p=vec2f((454.-plane)*ray.x,plane);
    let n=5u*index;
    let sole=mix(g.pads[n].xz,.5*(g.pads[n+2u].xz+g.pads[n+3u].xz),.56);
    let v=(p-sole)/vec2f(2.43,3.12);
    let seat=exp2(-dot(v,v)-gap*1.6);
    var deepest=0.;
    for(var j=0u;j<5u;j++){
        let pad=g.pads[n+j];
        let h=max(0.,pad.y-paw.y);
        let radius=pad.w+.19+.23*h;
        let d=(p-pad.xz)/(radius*vec2f(.94,1.15));
        let area=exp2(-dot(d,d)-3.5*h);
        deepest=max(deepest,area);
    }
    let wide=.47*exp2(-sq(q.x/2.36)-sq(q.y/1.88)-1.09*gap)
            +.16*exp2(-sq(q.x/3.54)-sq(q.y/2.41)-.66*gap);
    let edge=(1.-smoothstep(6.2,7.2,abs(q.x)))*(1.-smoothstep(4.7,5.7,abs(q.y)));
    return visible*edge*(.54*rim.z+.37*seat+.98*deepest+wide);
}
fn woodland(px:vec2f,plane:vec2f)->vec3f {
    let uv=plateUv(px);
    if(!validAtlas(uv)){return vec3f(.0026,.0037,.0034);}
    var bg=textureSampleLevel(wood,blur,uv,0.).rgb;
    if(uv.y<.435){return bg;}
    let v=bedDepth(uv);
    if(g.gaze.w<.5){return bg;}
    let stem=groundStem(uv,v*192.-64.);
    if(v<.002){return mix(bg,stem.rgb,stem.a);}
    // Reconstruct the visible leaf in world centimetres. The recorded
    // camera rotates about its optical axis as the image is reframed.
    // Filtering a leaf with the empty code invents a surface behind
    // the ground. The farthest solid texel has code 95. Below this
    // value, fade the lighting by coverage and retain the surveyed depth.
    let floorCode=95./255.;
    let coverage=min(1.,v/floorCode);
    let plate=bg;
    var z=max(floorCode,v)*192.-64.;
    bg=litterFocus(uv,z,bg);
    let rr=leafRay(uv);
    let tip=foldedTip(rr,.12);
    let seen=tip.y*smoothstep(.12,3.7,tip.x-z);
    // The shelf itself is captured at rest. Keep its photographed
    // material on the exposed face. The amber strip is also in the plate.
    let inPlate=tip.x==47. || tip.x==61.;
    if(seen>.001 && inPlate){
        z=mix(z,tip.x,seen);
    }else if(seen>.001){
        // Continue the material from the same ridge up the exposed fold.
        // The underside of the dry bank receives less light from the sky.
        let raised=tip.x>60.;
        let sourceY=select(.12+.72*tip.z,.57+.14*tip.z,raised);
        let dv=(tip.z-sourceY)*4270./(454.-tip.x)/896.;
        let surface=textureSampleLevel(wood,blur,uv+vec2f(0.,dv),0.).rgb;
        bg=mix(bg,surface*select(.51,.97,raised),seen);
        z=mix(z,tip.x,seen);
    }
    let bank=outerBank(rr);
    z=mix(z,max(z,76.),bank);
    let p=g.aim.xyz+(g.X.xyz*plane.x+g.Y.xyz*plane.y)*(1.-z/g.base.w)+g.Z.xyz*z;

    // Project a broad opening through the two trunk centres. Its elevation
    // and azimuth relative to the key follow the observed sweep across the
    // litter. The opening turns with the key. Only the shadow travels with the pose.
    let axis=-g.sky[0].L.xz;
    let slope=vec2f(dot(axis,vec2f(2.13,.68)),dot(axis,vec2f(-.68,2.13)));
    let chest=g.shapes[0];
    let hip=g.shapes[1];
    let a=chest.xz-p.xz+slope*max(0.,chest.w+9.-p.y);
    let b=hip.xz-p.xz+slope*max(0.,hip.w+9.-p.y);
    let t=sat(-dot(a,b-a)/max(.001,dot(b-a,b-a)));
    let q=mix(a,b,t);
    // The survey ends in distant litter and a vertical fence. Fade the
    // broad cast against the continuous ground plane there. Using the
    // discontinuous foreground depth as a boundary creates a hard seam.
    let ray=g.X.xyz*plane.x+g.Y.xyz*plane.y;
    let station=g.base.w*(1.+g.aim.y/min(-1.,ray.y));
    let side=abs(g.aim.x-ray.x*g.aim.y/min(-1.,ray.y));
    let support=smoothstep(31.,54.,station)*(1.-smoothstep(26.,33.,side));
    let shade=exp(-.5*dot(q,q)/sq(12.8))*support;

    // Diffuse contact belongs to the actual surface. A raised blade several
    // centimetres in front of a foot must not acquire its pressure mark.
    var contact=0.;
    let bed=bentClump(uv);
    let high=select(0.,seen,inPlate);
    for(var k=0u;k<4u;k++){
        let blocked=max(high*smoothstep(2.92,5.61,tip.x-g.feet[k].z),
                        bank*smoothstep(2.92,5.61,76.-g.feet[k].z));
        contact+=(1.-blocked)*padReturn(rr,bed,k);
    }
    let nose=vec4f(g.base.xyz+vec3f(0.,-2.61,7.55),1.)*joint(8u);
    let d=rr*(454.-nose.z)+vec2f(0.,35.7)-nose.xy;
    if(dot(d,d)<210.){
        let deep=bedResponse(bed,nose.z,d,true);
        let m=d-rr*(76.-nose.z);
        let r=dot(m,m)+sq(76.-nose.z);
        let top=.83*exp2(-r/sq(2.6))+.31*exp2(-r/sq(5.1));
        contact+=mix(deep,top,bank);
    }
    // The broad foreground leaf carries more transmitted sky than the dry
    // litter. Preserve its texture, including the dark side of each crease.
    let green=smoothstep(.024,.090,bg.g-.5*(bg.r+bg.b))*smoothstep(.065,.21,bg.g);
    let attenuation=vec3f(1.04,.99,.93)*(.99*shade+contact);
    let lit=bg*(1.+.245*green)*exp(-min(vec3f(2.33),attenuation));
    return mix(mix(plate,lit,coverage),stem.rgb,stem.a);
}

// Finite pupil sampling leaves high-frequency replicas at large defocus.
// Store the local correction in resolved alpha. Each covered sample
// remains in [.8125,1], above the previous coverage level of 4x MSAA.
fn lensMark(z:f32,fur:bool)->f32{
    if(g.X.w<=0.){return 1.;}
    let v=(.5-z)*452.;
    let radius=g.sweep.w*abs(g.lens.z-v)*magnify(v)/max(1.,g.lens.w-g.lens.z);
    let wide=smoothstep(.068,.182,radius);
    if(g.style.z>.5){
        var weight=select(.09,g.X.w,fur);
        if(g.Y.w!=0.){
            // A single pass cannot sample the pupil. Vary the existing
            // filter to approximate the change in projected disk variance.
            let old=g.lens.z+g.Y.w;
            let previous=g.sweep.w*abs(old-v)*magnify(v)/max(1.,g.lens.w-old);
            let delta=.25*sq(g.aim.w)*(sq(radius)-sq(previous));
            weight=sat(weight+clamp(delta/(.815-2.*g.woods.z),-.22,.25));
        }
        return 1.-.1875*max(wide,weight);
    }
    let fibre=select(0.,.22,fur)*(1.-smoothstep(.015,.053,radius))*smoothstep(.025,.102,g.woods.z);
    return 1.-.1875*g.X.w*max(wide,fibre);
}
fn unmark(a:vec4f)->vec4f{return vec4f(a.rgb,.25*ceil(4.*a.w));}
struct GeoOut{
    @builtin(position) pos:vec4f,
    @location(0) p:vec3f,
    // A thin triangle may cover only an edge of the pixel. Sample its
    // normal, occlusion and pigment inside the covered area, keeping the
    // position derivative at pixel centres for the wet surface normal.
    @location(1) @interpolate(perspective,centroid) n:vec4f,
    @location(2) @interpolate(perspective,centroid) c:vec4f,
    @location(3) @interpolate(flat) index:u32,
    @location(4) @interpolate(perspective,centroid) fold:vec3f,
}
@vertex fn modelVS(@builtin(vertex_index) i:u32)->GeoOut{
    let v=skin[i];
    let a=i*6u;
    var rest=vec3f(0.);
    var p=v.P.xyz;
    if(v.P.w==9. && g.style.y==0.){
        // Preserve the dark stem through linear-light multisampling at
        // portrait and whole-body distances. Bound the subpixel allowance.
        let px=g.aim.w*magnify(dot(p-g.aim.xyz,g.Z.xyz));
        let width=clamp(.192/max(1.,px)-.001,0.,.010);
        // The shorter, fair feelers and pale tips need less coverage.
        let allowance=width*(1.-.52*smoothstep(.267,.424,v.C.r));
        var offset=allowance;
        if(g.gaze.w>.5){
            let b=neutralPoint(data[a],data[a+1u],data[a+5u])-g.base.xyz;
            if(b.y<0.){
                // The nearer neighbour stays on the same ring even at the
                // duplicate seam. Long shafts have five sides. Ease back
                // the film coverage as the lens resolves the real tube.
                let chord=min(distance(p,skin[i-1u].P.xyz),distance(p,skin[i+1u].P.xyz));
                let radius=.851*chord;
                let x=abs(b.x);
                let close=smoothstep(22.,62.,px);
                let away=smoothstep(2.10,3.83,x);
                let tip=1.-smoothstep(.0018,.009,radius);
                let trim=radius*(.105+.086*away)+allowance*(.39+.53*tip);
                offset-=close*trim;
                // Carry a broad break in the reflected light with the tube.
                let gleam=.5+.5*sin(dot(b,vec3f(2.17,6.7,-.71)));
                rest=vec3f(close,x,gleam);
            }
        }
        p+=v.N.xyz*offset;
    }
    // Keep the small patches of bare, pigmented skin attached to the
    // eyelids, even when the two joints are rotating in opposite directions.
    let lid=data[a+3u]>>24u;
    if(lid>=15u && lid<=18u && g.gaze.w>.5){
        rest=neutralPoint(data[a],data[a+1u],data[a+5u])-g.base.xyz;
    }
    return GeoOut(project(p),p,v.N,v.C,u32(v.P.w),rest);
}
// Irregular grain stays fixed to dry pad leather in the folded paw.
fn padNoise(q:vec3f)->f32{
    let cell=bitcast<vec3u>(vec3i(floor(q)));
    let key=cell.x+cell.y*1619u+cell.z*31337u;
    let t=fract(q);
    let f=t*t*(3.-2.*t);
    let a=mix(vec2f(fraction(key),fraction(key+1u)),
              vec2f(fraction(key+1619u),fraction(key+1620u)),f.y);
    let k=key+31337u;
    let b=mix(vec2f(fraction(k),fraction(k+1u)),
              vec2f(fraction(k+1619u),fraction(k+1620u)),f.y);
    let c=mix(a,b,f.z);
    return mix(c.x,c.y,f.x);
}
fn dryPad(p:vec3f,n:vec3f,v:vec3f,c:vec3f,vis:vec3f,bone:u32)->vec3f{
    let view=sat(dot(n,v));
    let reach=dot(vis,vec3f(.4,.31,.29));
    let px=g.aim.w*magnify(dot(p-g.aim.xyz,g.Z.xyz))*sqrt(view);
    var wear=0.;
    if(px>18. && bone!=28u && bone!=34u){
        let frame=joint(bone);
        let q=(frame*(p-vec4f(0.,0.,0.,1.)*frame)).xyz;
        let pebbles=padNoise(15.7*q);
        let pits=padNoise(27.1*q+vec3f(3.15,1.6,.48));
        let dimple=smoothstep(.23,.51,pebbles);
        wear=(dimple-.74)*.46*smoothstep(18.,51.,px)+
              (smoothstep(.31,.70,pits)-.5)*.66*smoothstep(34.,80.,px);
    }
    let skyward=sat(reflect(-v,n).y*.68+.32);
    let bounce=vec3f(.0041,.00365,.00319)*(.7+.3*reach);
    let film=vec3f(.77,.87,1.)*(.0009+.0054*skyward+.007*sq(1.-view))*(.63+.37*reach);
    return (1.+.395*wear)*(.99*c+bounce)+film*(1.+.575*wear);
}
// A dry keratin sheath has a softer, narrower reflection than a pad.
// Use the toe frame only for rigid claws. The dewclaw bends with the wrist.
fn horn(p:vec3f,n:vec3f,v:vec3f,c:vec3f,ao:f32,vis:vec3f,bone:u32)->vec3f{
    let view=sat(dot(n,v));
    let px=g.aim.w*magnify(dot(p-g.aim.xyz,g.Z.xyz))*sqrt(view);
    var ridge=0.;
    var worn=0.;
    if(bone!=28u && bone!=34u){
        let frame=joint(bone);
        let q=(frame*(p-vec4f(0.,0.,0.,1.)*frame)).xyz;
        worn=1.-smoothstep(.33,.58,q.y);
        if(px>31.){
            let along=vec3f(29.3*q.x,23.6*(q.y+.78*q.z),3.62*(q.y-q.z));
            ridge=(padNoise(along)-.5)*smoothstep(31.,79.,px);
        }
    }
    let r=reflect(-v,n);
    let window=pow(max(vec3f(0.),axisLight(r)),vec3f(21.,17.,14.));
    let gleam=dot(window*vis,vec3f(.054,.024,.016));
    let lip=.0053+.017*sq(1.-view);
    let spread=lip*smoothstep(-.36,.83,r.y)*(.57+.43*dot(vis,vec3f(.38,.34,.28)));
    let shade=smoothstep(.76,1.,ao);
    let fibre=c*vec3f(.75,.79,.81)*(1.+.36*ridge+.31*worn);
    return fibre+vec3f(.866,.927,1.)*(gleam+spread)*shade*(1.+.24*ridge-.42*worn);
}
// Water pools in the pale crease just below the contact line. The
// crease follows the lower lid. Its glint travels with the sky and view.
fn lidPool(q:vec3f,v:vec3f,px:f32)->vec3f{
    let side=sign(q.x);
    let r=vec3f(abs(q.x),q.yz)-vec3f(2.1584,-.49291,-.96740);
    let u=dot(r,vec3f(.84167,-.24516,-.48113));
    let h=dot(r,vec3f(0.,.89101,-.45399));
    if(abs(u+.145)>.56 || h>-.42 || h<-.96){return vec3f(0.);}
    let skull=joint(8u);
    let turn=-side*(skull*v).x;
    let grazing=smoothstep(.15,.36,turn)*(1.-smoothstep(.49,.72,turn));
    let openLid=1.-smoothstep(.049,.34,lidAngle(g.base.xyz+vec3f(side,0.,0.)));
    if(grazing*openLid<=0.){return vec3f(0.);}
    // A shallow, elongated opening seen in the rounded edge of the pool.
    let ray=(skull*unit(v+g.sky[0].L.xyz)).xyz;
    let tilt=side*ray.x-.064;
    let sky=exp(-sq(tilt/.137)-sq((ray.z-.47)/.174))*smoothstep(.57,.77,ray.y);
    let arc=select(-.737+u*(.104+.26*u),-.706+u*(.191+.322*u),side>0.);
    let fold=padNoise(18.*q)-.5;
    let ripple=padNoise(47.*q)-.5;
    let depth=h-arc+.016*fold+.006*ripple;
    let width=sqrt(sq(.019)+sq(.34/max(1.,px)));
    let strip=.019/width*exp(-.5*sq(depth/width));
    let reach=exp(-sq((u+.139-.56*tilt)/.316))*(1.-smoothstep(.38,.56,abs(u+.145)));
    let strength=0.5100*strip*reach*sky*grazing*openLid*(.95+.68*fold+.29*ripple);
    return vec3f(.895,.967,1.)*strength;
}

// Redistribute a small part of the lid's return between the darker
// depressions and the moist, raised areas around hair follicles. Use
// bind-space coordinates so these features fold up with the actual skin.
fn margin(q:vec3f,span:f32,c:vec3f,n:vec3f,v:vec3f,rim:bool)->vec3f{
    let detail=1.-smoothstep(.025,.081,span);
    let fine=1.-smoothstep(.008,.031,span);
    let pores=1.-smoothstep(.0049,.011,span);
    if(detail<=0.){return c;}
    let s=sign(q.x);
    let r=vec3f(abs(q.x),q.yz)-vec3f(2.1584,-.49291,-.96740);
    let u=dot(r,vec3f(.84167,-.24516,-.48113));
    let h=dot(r,vec3f(0.,.89101,-.45399));
    let slant=h-.22*u;
    let radius=length(r);
    let x=u+.51*slant*slant+3.74*s;
    let nest=padNoise(17.31*q)-.50;
    let hollow=padNoise(vec3f(x*29.,44.*slant,37.*radius))-.5;
    let bend=padNoise(vec3f(x*22.,94.*slant+1.76*nest,37.*radius))-.5;
    let mottled=padNoise(74.9*q)-.5;
    let micro=padNoise(q*149.1)-.5;
    let rough=.72*hollow+.37*nest+.66*fine*bend+.846*fine*mottled+.77*pores*micro;
    let pelt=.73+.27*smoothstep(.11,.46,abs(u));
    let valley=smoothstep(-.02,.81,-rough);
    let crest=smoothstep(.083,.811,rough);
    let film=select(.52,1.,rim);
    let l=lum(c);
    let ink=1.-smoothstep(.019,.111,l);
    let activeSkin=ink*(1.-smoothstep(1.611,1.923,radius));
    let mapped=reflect(-v,n);
    let window=smoothstep(-.36,.61,mapped.y+.251*rough);
    let side=smoothstep(-.39,.41,dot(g.sky[0].L.xyz,mapped)+.37*bend);
    let rimLight=sq(1.-sat(dot(v,n)));
    let wetRise=(.37+.4*side+.53*window+.29*rimLight)*(.59+.26*nest+.44*crest);
    let splits=smoothstep(.003,.726,hollow+.46*fine*mottled+.72*bend*fine+.44*nest);
    let line=1.-smoothstep(.026,.21,radius-1.389);
    let seep=film*sq(splits)*wetRise*(.29+.71*line);
    let base=c*(1.+0.71*pelt*(.66*crest-.51*valley));
    let scale=detail*(.31+.69*fine);
    let diffuse=vec3f(.69,.526,.459)*0.00269*crest*(.36+.64*wetRise);
    let glaze=vec3f(.769,.838,.937)*0.00676*seep;
    // Keep the centre of the bright tear line. The tiny intervening
    // troughs break the long reflection into adjoining pools.
    let trough=select(.0,.28,rim)*valley*smoothstep(.008,.034,l);
    return mix(c,base+diffuse+glaze,activeSkin*scale)-trough*c*scale;
}

@fragment fn modelFS(m:GeoOut)->@location(0) vec4f{
    let geometric=cross(dpdx(m.p),dpdy(m.p));
    let chartSpan=fwidth(vec2f(4.*m.n.w,m.c.a));
    let foldSpan=length(fwidth(m.fold));
    if(underLeaf(m.pos)){discard;}
    let i=m.index&255u;
    let v=g.Z.xyz;
    var n=unit(m.n.xyz);
    if(dot(n,v)<0.){n=-n;}
    // A folded tongue can turn faster than its two blended normals.
    // Near the silhouette follow the actual surface instead of switching
    // abruptly from one side of the wet film to the other.
    if(i==6u && m.c.a>34. && g.gaze.w>.5){
        let face=unit(select(geometric,-geometric,dot(geometric,v)<0.));
        n=unit(mix(face,n,.72*smoothstep(.025,.36,dot(n,v))));
    }
    let grey=g.style.y>.5 && g.style.y<1.5;
    if(g.style.y==2.){return vec4f(.722,.746,.70,1.);}
    let coat=i==0u && g.style.y==0. && g.counts.y>0.;
    let ao=m.n.w;
    let albedo=linear(m.c.rgb);
    let vis=sky(m.p,n,.87);
    var c=albedo*irradiance(n,vis,select(.13,.74,coat))*pow(ao,1.63);
    if(coat){
        let vLight=penetration(optical(m.p+n*.061),albedo);
        let density=dot(vLight,vec3f(.44,.31,.25));
        c*=.695*m.c.a*mix(1.,.585+.617*density,g.look.y);
        let ground=min(g.shapes[0].y,g.shapes[1].y);
        c+=litterBounce(m.p.y-ground)*g.gaze.w*.68;
    }
    if(i==3u){
        // Grazing sun reveals the warm lower half of the far iris on a turn.
        // Align the key opening with the recorded sun azimuth of -0.87 rad.
        let u=g.sky[0].U.xz;
        let keyDir=.06416*u+.99794*vec2f(-u.y,u.x);
        let azimuth=dot(g.gaze.xz,keyDir);
        let turn=smoothstep(.11,.305,azimuth)*(1.-smoothstep(.44,.78,azimuth));
        let px=g.aim.w*magnify(dot(m.p-g.aim.xyz,v));
        let eye=eyeLayer(m.p,n,v);
        let paint=eyePaint(eye,m.c.rgb,px);
        let warm=smoothstep(.03,.104,paint.r-paint.g);
        let rise=smoothstep(.53,.798,g.gaze.y);
        let sun=smoothstep(.405,.876,dot(n.xz,keyDir))*smoothstep(-.05,.365,g.gaze.y)*(1.-.84*rise);
        let pigment=(.49+.49*sat(n.y+.4))*mix(.86,1.,vis.y);
        let response=vec3f(.874)+vec3f(1.13,1.,.877)*(1.24+.85*turn)*sun*warm;
        let sclera=smoothstep(.41,.72,paint.g);
        let shade=mix(.44,1.,smoothstep(-.045,.3,g.gaze.y))*(1.-.53*m.c.a*(1.-sclera));
        let outer=1.-.589*sclera*(1.-smoothstep(.017,.245,m.c.a));
        let diffuse=linear(paint)*pow(ao,1.62)*pigment*response*shade*outer;
        let base=scleralLight(diffuse,eye,n,v,px);
        // The last slit is shaded by the upper lid before the margins touch.
        let aperture=(1.-smoothstep(.77,.994,m.c.a))*(1.-.72*m.c.a);
        let film=eyeGloss(base,eye,n,v,m.p,px,sun*turn,keyDir);
        c=mix(base,film,aperture*(1.-.21*rise));
    }
    if(i==4u && g.gaze.w>.5){c+=tearLine(m.p,n,v);}
    if(i==2u && ao<.98){c=noseLight(c,n,v,ao,noseLocal(m.p),m.c.r);}
    if(g.gaze.w>.5 && g.style.y==0.){
        if(i==2u && m.c.a< -27.){
            c=dryPad(m.p,n,v,c,vis,u32(round(-m.c.a)));
        }else if(i==10u && m.c.a< -27.){
            c=horn(m.p,n,v,c,ao,vis,u32(round(-m.c.a)));
        }
    }
    if(i==1u && m.c.a<0.){
        let through=albedo*vec3f(.486,.458,.4)+vec3f(.069,.045,.021);
        c+=through*(-m.c.a);
    }
    if(i==4u||i==6u){c=wetLight(n,v,c,ao,i,vis);}
    // A little warm reflected light reaches the upper lip below the
    // septum. The narrow centre of the philtrum stays occluded.
    if(i==4u || i==0u || i==1u){
        let p=noseLocal(m.p);
        if(abs(p.x)<1.7 && p.z>-.96 && abs(p.y)<2.21){
            let d=length(p*vec3f(.834,1.12,1.14));
            c*=.488+.512*smoothstep(.943,1.275,d);
            let w=smoothstep(.022,.224,p.z)*smoothstep(.54,1.05,-p.y)*(1.-smoothstep(1.69,2.18,-p.y));
            let cleft=1.-smoothstep(.13,.627,abs(p.x));
            let groove=.709+.291*smoothstep(.017,.136,abs(p.x));
            let bounced=vec3f(.028,.019,.015)*(.57+.72*smoothstep(.78,1.651,-p.y));
            c+=bounced*(w*cleft*groove);
        }
    }
    if(i==4u && g.gaze.w>.5){
        let head=joint(8u);
        let q=(head*(m.p-vec4f(g.base.xyz,1.)*head)).xyz;
        let gape=3.-dot(bones[24].xyz,bones[27].xyz)-dot(bones[25].xyz,bones[28].xyz)-dot(bones[26].xyz,bones[29].xyz);
        let wet=smoothstep(.18,.66,gape)*smoothstep(-8.15,-5.41,q.y)*(1.-smoothstep(-3.02,-2.39,q.y));
        if(wet>0.){
            let corner=smoothstep(1.06,2.26,abs(q.x))*(1.-smoothstep(4.53,6.04,q.z));
            c=mix(c,vaultLight(c,q,n,v,vis),wet*corner);
        }
    }
    if(i==9u){
        let exposed=sat(m.c.a);
        let shine=pow(sat(dot(unit(v+g.sky[0].L.xyz),n)),14.);
        let skyFill=dot(vis,vec3f(.34,.27,.39));
        let broad=skyFill*(.068+.107*sq(1.-sat(dot(n,v))));
        let streak=vis.x*shine*(.053+.074*exposed);
        c=.76*c+vec3f(.88,.952,1.)*(broad*exposed+streak);
        if(m.fold.y>0. && m.fold.x>0.){
            // The pale pad returns a little warm light into the foot.
            // Only the free end sees the full cool edge of the sky.
            let away=smoothstep(2.24,5.46,m.fold.y);
            let edge=sq(1.-sat(dot(n,v)));
            let pad=(.023+.036*sq(m.fold.z))*(1.-.83*away);
            let rim=(.043+.114*edge)*exposed*skyFill;
            let fill=vec3f(1.,.93,.84)*pad*(.61+.43*skyFill);
            c+=m.fold.x*(fill+vec3f(.88,.952,1.)*rim);
        }
    }
    if((i==5u || i==6u) && m.c.a>4. && g.gaze.w>.5){
        c=oralLight(m.p,n,v,vis,albedo,ao,m.c.a,i,chartSpan);
    }else if(i==5u){
        let w=dot(n,v);
        let d=dot(n,g.sky[0].L.xyz);
        let facing=pow(sat(w),.85);
        let b=.28+.33*facing+.31*sat(d+.16);
        let f=pow(sat(dot(n,unit(v+vec3f(-.43,.84,.18)))),62.);
        let body=albedo*mix(vec3f(1.,.77,.68),vec3f(1.),facing);
        c=body*(b+.14*irradiance(n,vis,.2))+vec3f(.26,.276,.295)*f;
    }
    else if(i==8u || i==6u){
        let depth=1.-ao;
        let deep=dot(vis,vec3f(.43,.29,.28));
        let base=albedo*(.47+ao*.118)*(1.15-.5*deep);
        let gloss=unit(reflect(-v,n)+vec3f(0.,.06,1.));
        let t=eyePatch(gloss.xy-vec2f(-.31,.46),vec2f(.16,.071),.00012);
        let reflection=smoothstep(.17,.6,gloss.y)*.29+.71*t;
        let fresnel=.026+.067*sq(1.-sat(dot(n,v)));
        c+=base+vec3f(.019,.009,.008)*fresnel+
             vec3f(.895,.934,1.)*reflection*fresnel*ao;
        // The lower arcade turns away from the canopy in the first yawn.
        // Limit attenuation to the inner cheek and tongue.
        let gape=3.-dot(bones[24].xyz,bones[27].xyz)-dot(bones[25].xyz,bones[28].xyz)-dot(bones[26].xyz,bones[29].xyz);
        let below=(1.-smoothstep(.43,.77,g.gaze.y))*smoothstep(.28,1.28,gape)*g.gaze.w;
        c*=mix(vec3f(1.),vec3f(.255,.235,.216),below);
        if(i==6u && g.gaze.w>.5){
            c=lowerArch(c,m.p,n,v,vis,i,gape,0.);
        }
        if(i==8u && g.gaze.w>.5){
            let jaw=joint(9u);
            let skull=joint(8u);
            let under=(jaw*(m.p-vec4f(g.oral.xyz,1.)*jaw)).xyz;
            let above=(skull*(m.p-vec4f(g.oral.xyz,1.)*skull)).xyz;
            let lipBase=smoothstep(-5.05,-4.62,under.y)*(1.-smoothstep(-4.06,-3.76,under.y))
                *smoothstep(3.78,5.17,under.z)*(1.-smoothstep(6.72,7.08,under.z));
            if(lipBase>0.){c=mix(c,lowerArch(c,m.p,n,v,vis,i,gape,0.),lipBase);}
            let back=1.-smoothstep(-1.37,2.85,max(under.z,above.z));
            c*=1.-.516*back*smoothstep(.16,.62,gape);
            let opened=smoothstep(.18,.66,gape)*smoothstep(-8.15,-5.41,above.y)
                *(1.-smoothstep(.1,1.46,under.z));
            if(opened>0.){c=mix(c,vaultLight(c,above,n,v,vis),opened);}
            // The return of the inner lip remains under the tongue
            // while the chin is near the nose.
            let chin=smoothstep(7.008,7.342,under.z)*(1.-smoothstep(.62,1.15,abs(under.x)));
            let shelter=.963*chin*(1.-smoothstep(.035,.24,gape));
            c=mix(c,vec3f(.011,.007,.006),shelter);
        }
        // When the tongue reaches over the incisors, light at the free lip
        // falls off rapidly into the pocket between the teeth and the cheek.
        // The pink lining and its darker outer return share one damp edge.
        if(g.gaze.w>.5 && i==6u && m.c.a<4.){
            let lower=joint(9u);
            let loc=(lower*(m.p-vec4f(g.oral.xyz,1.)*lower)).xyz;
            let reach=joint(12u);
            let tip=(lower*(vec4f(g.oral.xyz+vec3f(0.,-4.24,5.45),1.)*reach-vec4f(g.oral.xyz,1.)*lower)).xyz;
            let roof=smoothstep(5.003,6.777,tip.z)*(1.-smoothstep(.032,.167,gape));
            let side=abs(loc.x);
            let front=loc.z+.43*side;
            let fall=smoothstep(3.77,5.928,front)*smoothstep(-5.19,-4.66,loc.y)
                 *(1.-smoothstep(-3.47,-3.063,loc.y))*(1.-smoothstep(1.21,1.93,side));
            if(roof*fall>0.){
                let ripple=sin(18.47*loc.x+1.27*cos(23.1*loc.z))+sin(7.11*loc.y-32.*loc.x)*.51;
                let edge=smoothstep(5.83,6.83,front+.023*ripple);
                let lift=(lower*n).xyz;
                let opening=smoothstep(-.47,.81,lift.z+.51*lift.y+.1*ripple);
                let cheek=.36+.64*smoothstep(.02,1.021,abs(loc.x-.36*tip.x));
                let place=(.17+.83*edge)*(.41+.59*opening)*(.49+.51*cheek);
                let red=vec3f(.014,.004,.004)+vec3f(.057,.017,.013)*place;
                let crimp=unit(n+vec4f(.087*ripple,.068*cos(48.2*loc.y),0.,0.)*lower);
                let sheen=saliva(crimp,v,vis,.43)*(.39+.52*edge)*(.43+.57*opening);
                let undulation=cos(11.2*loc.y+18.2*loc.x+.29*ripple);
                let damp=red*(1.+.164*ripple+.102*undulation)+sheen+.078*c;
                c=mix(c,damp,roof*fall*1.);
            }
        }

    }
    // In a narrow opening the rolled cheek also screens the upper light
    // around the lower tooth row. The tip of the tongue remains outside.
    if((i==8u || i==5u || i==6u) && m.c.a<34. && g.gaze.w>.5){
        let jaw=joint(9u);
        let q=(jaw*(m.p-vec4f(g.oral.xyz,1.)*jaw)).xyz;
        let hinge=3.-dot(bones[24].xyz,bones[27].xyz)-dot(bones[25].xyz,bones[28].xyz)-dot(bones[26].xyz,bones[29].xyz);
        let tight=1.-smoothstep(.022,.123,hinge);
        if(tight>0. && q.z<6.21 && q.y< -3.05){
            let x=abs(q.x);
            let reach=smoothstep(-.26,2.03,q.z)*(1.-smoothstep(4.69,6.21,q.z));
            let pocket=smoothstep(.68,1.18,x)*(1.-smoothstep(1.78,2.17,x));
            let zone=smoothstep(-5.21,-4.623,q.y)*(1.-smoothstep(-3.86,-3.05,q.y));
            let margin=sin(11.2*q.z+23.69*q.x+cos(33.4*q.y));
            let shade=vec3f(.013,.004,.0036)*(.83+.16*margin)+c*.182;
            c=mix(c,shade,tight*pocket*zone*reach*.927);
        }
    }
    if((m.index==256u||i==4u||i==8u) && g.gaze.w>.5){
        let jaw=joint(9u);
        let q=(jaw*(m.p-vec4f(g.oral.xyz,1.)*jaw)).xyz;
        // When the mouth rolls back, the tongue and the thin return
        // of the lower lip share a meniscus of reflected sky.
        if(q.z>5.94 && abs(q.x)<1.51 && q.y> -4.81 && q.y< -2.60){
            let lip=joint(70u);
            let pad=vec4f(g.oral.xyz+vec3f(0.,-4.22,7.12),1.);
            let lift=(jaw*(pad*lip-pad*jaw)).y;
            let crest=joint(12u);
            let past=(jaw*(vec4f(g.oral.xyz+vec3f(0.,-4.24,5.45),1.)*crest-vec4f(g.oral.xyz,1.)*jaw)).xyz;
            let hinge=3.-dot(bones[24].xyz,bones[27].xyz)-dot(bones[25].xyz,bones[28].xyz)-dot(bones[26].xyz,bones[29].xyz);
            let raised=smoothstep(.087,.511,lift);
            let covered=smoothstep(6.09,7.59,past.z)*(1.-smoothstep(.024,.119,hinge))*smoothstep(-3.87,-1.18,past.y);
            let tuck=mix(.65*covered,1.,raised);
            if(tuck>0.){
                let x=abs(q.x);
                let wall=(jaw*n).xyz;
                let roll=smoothstep(.36,1.12,x);
                let heel=q.z+.403*x;
                let line=.131*(1.+.18*sin(8.*q.x))*(.966+.034*cos(6.*q.x));
                let draw=sat((lift-.305)/.305)*(1.-smoothstep(.09,.50,x));
                let high=q.y+3.803-lift*.483-.135*smoothstep(.384,.673,x)
                     -mix(.205,.291,raised)*smoothstep(.596,1.18,x)+.012*(1.-raised)+.58*line*draw;
                let span=smoothstep(6.13,6.668,heel)*(1.-smoothstep(1.04,1.47,x));
                let area=smoothstep(-4.766,-4.271,q.y)*(1.-smoothstep(-2.97,-2.7,q.y))*span;
                let wave=sin(23.1*q.x+cos(14.5*q.y+13.8*q.z))+.29*sin(41.1*q.y-34.81*q.x);
                let curl=high+.016*wave+.011*sin(5.*q.x+8.7*q.z);
                let fold=smoothstep(-.264,-.044,curl)*(1.-smoothstep(.066,.247,curl));
                let film=exp(-sq((curl+.096-.014*wave)/.044))*(.63+.28*sin(q.x*21.+q.y*23.+wave));
                let border=exp(-sq((curl-.021)/.029))*(.69+.41*cos(47.33*q.x+13.6*q.z));
                let outer=smoothstep(.061,.716,wall.z);
                let exposed=.29+.71*sat(.65*wall.y+.82*wall.z+.15);
                let blade=past.x;
                let near=smoothstep(-.69,.61,q.x*sign(blade));
                let slope=.101*sin(52.81*curl+11.1*q.x);
                let surface=unit(n+vec4f(.116*wave,slope,0.,0.)*jaw);
                let gloss=saliva(surface,v,vis,.69);
                let shelter=(.85+.15*near)*(.933+.07*wave);
                let pigment=vec3f(.041,.017,.013)*(.43+.57*outer)*(.96+.04*near)*shelter;
                let warm=vec3f(.081,.03,.023)*(.79+.21*roll);
                let translucent=(pigment+warm*fold)*exposed;
                let scatter=vec3f(.086,.051,.043)*(.21+.33*roll+.09*wave);
                let light=smoothstep(.16,.48,dot(n,g.sky[0].L.xyz));
                let sheen=gloss*(.34+1.13*film+border)+scatter*film + border*vec3f(.154,.102,.076)*(.27+.73*near)*(.27+.73*light);
                let lamina=(translucent+sheen)*mix(.63,1.,raised)+.23*c;
                let broad=max(fold,smoothstep(-.736,-.214,curl));
                c=mix(c,lamina,tuck*area*broad);
            }
        }
        if(q.z>5.81 && abs(q.x)<1.67 && q.y> -5.12 && q.y< -3.62){
            // Warm lower lip. Saliva and scattered light move with the
            // rim as the chin tilts forward. Preserve the closed dark seam.
            let gape=3.-dot(bones[24].xyz,bones[27].xyz)-dot(bones[25].xyz,bones[28].xyz)-dot(bones[26].xyz,bones[29].xyz);
            let w=smoothstep(.009,.055,gape)*smoothstep(.243,.531,g.gaze.y);
            let front=smoothstep(6.88,7.247,q.z+.334*abs(q.x));
            let margin=smoothstep(-4.686,-4.272,q.y)*(1.-smoothstep(-3.837,-3.648,q.y));
            let light=vec3f(.206,.048,.036)*(1.+.146*sin(15.6*q.y+6.*q.x));
            let shine=saliva(n,v,vis,.47);
            // The lower lip rolls back over the front of the chin.
            // A thin irregular strand of saliva follows the raised margin.
            let release=lipRelease(jaw);
            let loose=smoothstep(.023,.094,release);
            let crest=q.y+4.022+.69*release-.135*abs(q.x);
            let edge=exp(-sq((crest+.052)/.205));
            let wave=sin(16.*q.x+.91*sin(27.*q.y)+.67*cos(9.1*q.z));
            let line=exp(-sq((crest+.021*wave)/.051));
            let centre=1.-smoothstep(.557,1.052,abs(q.x));
            let open=1.-smoothstep(.091,.716,gape);
            let area=smoothstep(7.019,7.31,q.z+.362*abs(q.x));
            let gloss=vec3f(.307,.171,.176)*line*(.43+.251*wave+.44*open);
            let sheen=vec3f(.19,.167,.157)*exp(-sq((q.x+.117+.03*wave)/.131))*line;
            let wet=vec3f(.374,.078,.071)*edge*(.91+.063*wave)+gloss+sheen+2.13*shine*edge;
            let wrap=loose*centre*area*(.108+.892*open)*(1.-.374*(1.-smoothstep(.031,.049,gape)));
            c+=w*front*margin*(light+.53*shine)*(1.-.57*wrap)+smoothstep(.004,.029,gape)*wet*wrap*smoothstep(.244,.461,g.gaze.y);
        }
    }
    if(grey){c=vec3f(.607,.55,.479)*irradiance(n,vis,0.);}
    if(abs(m.fold.x)>.5 && g.style.y==0. && (i==0u || i==4u)){
        c=margin(m.fold,foldSpan,c,n,v,i==4u);
        if(i==0u){
            let px=g.aim.w*magnify(dot(m.p-g.aim.xyz,v));
            c+=lidPool(m.fold,v,px);
        }
    }
    return vec4f(c,lensMark(m.pos.z,false));
}

// Estimate the solid angle blocked by the opposite paw at a short fibre.
// The two segments rotate with the wrist and toe, independent of the lens.
fn rimBlock(P:vec3f,N:vec3f,a:vec3f,b:vec3f,r:f32)->f32{
    let e=b-a;
    let d=a+sat(dot(P-a,e)/max(dot(e,e),.001))*e-P;
    let c=sat(dot(unit(d),N)*.79+.21);
    let proximity=sat(r*r/max(.001,dot(d,d)));
    return c*proximity;
}
fn pairShade(q:vec3f,P:vec3f,N:vec3f,ao:f32)->vec2f{
    if(g.gaze.w<.5 || q.y>6.2 || abs(q.x)>8.1 || abs(q.z)<10.7 || abs(q.z)>26.){
        return vec2f(1.);
    }
    let base=1.-smoothstep(2.2,6.2,q.y);
    let rear=q.z<0.;
    let j=select(select(29u,35u,q.x>0.),select(40u,45u,q.x>0.),rear);
    let x=-sign(q.x)*select(4.55,5.,rear);
    let z=select(17.,-19.78,rear);
    let heel=vec4f(x,1.61,z+.51,1.)*joint(j);
    let toe=vec4f(x,1.24,z+3.17,1.)*joint(j+1u);
    let ankle=vec4f(x,4.65,z-1.1,1.)*joint(j-1u);
    let shadow=max(rimBlock(P,N,heel,toe,1.58),rimBlock(P,N,heel,ankle,1.3));
    let attenuation=1.-.87*base*shadow;
    // Diffuse ground return is screened by fur in the interdigital folds.
    let ground=.765-.208*N.y;
    let bounce=mix(1.,ground*(.37+.63*smoothstep(.53,.97,ao)),base);
    return vec2f(attenuation,bounce);
}

// Prefer the low part of the opening at grazing incidence. Occlusion
// follows the pose and the three world-space shadow maps, even on orbit.
fn coatShelter(p:vec3f,vis:vec3f)->vec2f{
    let hip=vec3f(g.shapes[1].x,g.shapes[1].w+9.,g.shapes[1].z);
    let chest=vec3f(g.shapes[0].x,g.shapes[0].w+9.,g.shapes[0].z);
    let axis=chest-hip;
    let t=sat(dot(p.xz-hip.xz,axis.xz)/max(.01,dot(axis.xz,axis.xz)));
    let delta=hip+axis*t-p;
    let h=p.y-mix(g.shapes[1].y,g.shapes[0].y,t);
    // Approximate solid angle of the hindquarters and belly. Taper toward
    // the exposed breast and ease the shadow out near the lower hocks.
    let zenith=smoothstep(1.8,7.5,delta.y)*(1.-smoothstep(4.2,10.5,length(delta.xz)));
    let canopy=zenith*sat(137./max(1.,dot(delta,delta)))*(1.-smoothstep(.61,1.,t));
    let cover=canopy*smoothstep(6.,15.,h)*(1.-smoothstep(.06,.87,max(vis.x,vis.z)));
    let opening=sat(dot(vis,vec3f(.58,.22,.2)));
    return vec2f(1.-cover*(.68+.025*(1.-smoothstep(0.,.15,opening))),h);
}
fn coatSky(n:vec3f,vis:vec3f,c:vec3f)->f32{
    let low=unit(g.sky[0].L.xyz*vec3f(1.,.11,1.));
    let lateral=vis.x*sat((dot(n,low)+.57)/1.57);
    let secondary=vis.y*sat(dot(n,unit(g.sky[1].L.xyz*vec3f(1.,.24,1.)))+.34);
    let pale=smoothstep(.41,.79,c.b);
    let level=1.-smoothstep(-.21,.66,n.y);
    let side=level*(.84*lateral+.58*secondary)*(1.-.94*pale*vis.y);
    // Pale fibres return more diffuse light from adjacent exposed locks.
    let bounced=(1.-smoothstep(-.38,.05,n.y))*(.26*vis.y+.67*vis.x+.58*vis.z);
    let transfer=pale*(bounced*(1.-.77*vis.y)+.33*vis.x*(1.-vis.y)-.146*vis.y*vis.y);
    let gain=smoothstep(.096,.26,lum(c))*(side+transfer);
    return 1.+gain-.148*smoothstep(.44,.89,n.y);
}
fn gloss(T:vec3f,V:vec3f,L:vec3f,shift:f32)->f32{
    let sV=clamp(dot(V,T),-.999,.999);
    let sL=clamp(dot(L,T),-.999,.999);
    let cosPhi=sqrt((1.-sV*sV)*(1.-sL*sL))-sV*sL;
    return exp2(-sq((sV+sL+shift)*2.68))*max(0.,cosPhi);
}
// Body fibres only. Exclude roots blended with paws, head and brush.
fn trunkStroke(p:vec3f,indices:u32,weights:u32)->f32{
    if(g.gaze.w<.5 || p.y<6.4 || p.y>37.8 || p.z< -23. || p.z>26.6){return 0.;}
    let j=(vec4u(indices)>>vec4u(0u,8u,16u,24u))&vec4u(255u);
    let w=(vec4u(weights)>>vec4u(0u,8u,16u,24u))&vec4u(255u);
    let head=(j>=vec4u(8u))&(j<=vec4u(24u));
    let brush=(j>=vec4u(47u))&(j<=vec4u(70u));
    let foot=(j==vec4u(29u))|(j==vec4u(30u))|(j==vec4u(35u))|(j==vec4u(36u))|
        (j==vec4u(40u))|(j==vec4u(41u))|(j==vec4u(45u))|(j==vec4u(46u));
    if(any((head|brush|foot)&(w>vec4u(0u)))){return 0.;}
    return smoothstep(6.4,8.,p.y)*(1.-smoothstep(35.4,37.8,p.y))*smoothstep(-23.,-20.5,p.z)*(1.-smoothstep(24.,26.6,p.z));
}
// All samples of a quadratic strand lie inside its control polygon.
// Bound perspective using its nearest and farthest depths. Include the
// maximum off-axis aperture shear and one pixel of temporal jitter.
fn missesFrame(p:vec3f,d:vec3f,b:vec3f,width:f32)->bool{
    let a=camera(p-g.aim.xyz);
    let v=camera(d);
    let q=a+v*.5+camera(b);
    let lo=min(a,min(a+v,q));
    let hi=max(a,max(a+v,q));
    let s=vec2f(magnify(lo.z),magnify(hi.z))*g.aim.w;
    let shear=g.sweep.w*max(abs(g.lens.z-lo.z),abs(g.lens.z-hi.z))/max(1.,g.lens.w-g.lens.z);
    let safe=2.4+(width+shear)*s.y;
    let upper=max(hi.xy*s.x,hi.xy*s.y)+g.size.xy*g.size.zw+safe;
    let lower=min(lo.xy*s.x,lo.xy*s.y)+g.size.xy*g.size.zw-safe;
    return any(lower>g.size.xy*.5)||any(upper<g.size.xy*(-.5));
}
// Keep the original, reproducible order at equal depth. A group writes
// two masks and the number of visible fibres. Entry zero is drawIndirect.
@group(0) @binding(34) var<storage,read_write> groups:array<vec4u>;
@group(0) @binding(35) var<storage,read_write> entries:array<u32>;
@group(0) @binding(36) var<storage,read> drawable:array<u32>;
var<workgroup> visibleBits:array<atomic<u32>,6>;
// Signed response of exposed locks to a change of orientation or elevation.
@group(0) @binding(21) var normalGain:texture_3d<f32>;
@group(0) @binding(22) var guardGain:texture_3d<f32>;
@group(0) @binding(23) var upwardGain:texture_3d<f32>;
@group(0) @binding(24) var forwardGain:texture_3d<f32>;
fn daylight(p:vec3f,n:vec3f,t:vec3f,P:vec3f,m:mat3x4f)->vec3f{
    let uv=((p-vec3f(-14.040000,-7.560000,-68.040001))/1.0800000+vec3f(.5))/vec3f(27.000000,56.000000,109.000000);
    let q=(P-vec3f(0.,26.,40.))/vec3f(35.,23.,65.);
    let r0=textureSampleLevel(normalGain,blur,uv,0.)*vec4f(0.540000,0.370000,0.370000,0.370000);
    let r1=textureSampleLevel(guardGain,blur,uv,0.)*vec4f(0.320000,0.320000,0.320000,0.460000);
    let r2=textureSampleLevel(upwardGain,blur,uv,0.)*vec4f(0.390000,0.390000,0.390000,0.390000);
    let r3=textureSampleLevel(forwardGain,blur,uv,0.)*vec4f(0.390000,0.390000,0.390000,0.390000);
    let up=vec3f(m[0].y,m[1].y,m[2].y);
    let front=vec3f(m[0].z,m[1].z,m[2].z);
    let a=dot(r0,vec4f(1.,n))+dot(r1,vec4f(t,q.y))
         +dot(r2,vec4f(up,q.x))+dot(r3,vec4f(front,q.z));
    let keep=.29+.71*smoothstep(.5,.98,dot(g.sky[0].L.xyz,vec3f(-.5989,.8,-.0347)));
    // Changes on the trunk and face have a cooler daylight component.
    // More light reflected by the warm leaf bed reaches the legs.
    let high=smoothstep(11.,21.,p.y)*smoothstep(-23.,-15.,p.z)*(1.-smoothstep(37.,43.,p.y));
    let tint=mix(vec3f(.931,1.014,1.079),vec3f(.83,1.029,1.205),high);
    return exp(tint*2.890000*g.gaze.w*keep*a*inverseSqrt(1.+8.6505190*a*a));
}
@group(0) @binding(25) var lobe0:texture_3d<f32>;
@group(0) @binding(26) var lobe1:texture_3d<f32>;
@group(0) @binding(27) var lobe2:texture_3d<f32>;
@group(0) @binding(28) var lobe3:texture_3d<f32>;
// Directional correction changes with the orientation and height of the lock.
@group(0) @binding(29) var kelvin0:texture_3d<f32>;
@group(0) @binding(30) var kelvin1:texture_3d<f32>;
@group(0) @binding(31) var kelvin2:texture_3d<f32>;
@group(0) @binding(32) var kelvin3:texture_3d<f32>;
fn whitePoint(p:vec3f,q:vec3f,up:vec3f,front:vec3f)->vec3f{
    let uv=((p-vec3f(-12.640000,-7.110000,-67.150002))/0.7900000+vec3f(.5))/vec3f(33.000000,75.000000,147.000000);
    let c0=textureSampleLevel(kelvin0,blur,uv,0.)*vec4f(0.480000,0.480000,0.480000,0.480000);
    let c1=textureSampleLevel(kelvin1,blur,uv,0.)*vec4f(0.480000,0.480000,0.480000,0.480000);
    let c2=textureSampleLevel(kelvin2,blur,uv,0.)*vec4f(0.480000,0.480000,0.480000,0.480000);
    let c3=textureSampleLevel(kelvin3,blur,uv,0.)*vec4f(0.480000,0.480000,0.480000,0.480000);
    let b0=vec4f(1.,q);
    let b1=vec4f(up.z,front);
    let r=dot(c0,b0)+dot(c1,b1);
    let b=dot(c2,b0)+dot(c3,b1);
    let g0=-(r*.223+b*.082)/.695;
    let tint=vec3f(r,g0,b);
    return tint*inverseSqrt(vec3f(1.)+34.1985568*tint*tint);
}
fn fleckLight(p:vec3f,n:vec3f,t:vec3f,P:vec3f,m:mat3x4f)->vec3f{
    let uv=((p-vec3f(-12.920000,-6.840000,-66.879997))/0.7600000+vec3f(.5))/vec3f(35.000000,77.000000,152.000000);
    let q=(P-vec3f(0.,26.,40.))/vec3f(35.,23.,65.);
    let s0=textureSampleLevel(lobe0,blur,uv,0.)*vec4f(1.812500,1.450000,1.450000,1.450000);
    let s1=textureSampleLevel(lobe1,blur,uv,0.)*vec4f(1.450000,1.450000,1.450000,1.450000);
    let s2=textureSampleLevel(lobe2,blur,uv,0.)*vec4f(1.450000,1.450000,1.450000,1.450000);
    let s3=textureSampleLevel(lobe3,blur,uv,0.)*vec4f(1.450000,1.450000,1.450000,1.450000);
    let up=vec3f(m[0].y,m[1].y,m[2].y);
    let front=vec3f(m[0].z,m[1].z,m[2].z);
    let u=dot(s0,vec4f(1.,cross(up,front)))+dot(s1,vec4f(vec3f(q.x*q.z,q.x*q.y,q.y*q.z),q.y))
          +dot(s2,vec4f(up,q.x))+dot(s3,vec4f(front,q.z));
    let a=u*inverseSqrt(1.+4.725898*u*u);
    let keep=.21+.79*smoothstep(.47,.98,dot(g.sky[0].L.xyz,vec3f(-.5989,.8,-.0347)));
    let tint=vec3f(.865,1.015,1.155);
    // The reference light was observed towards fixed world +Z. Fade
    // uncertain extrapolation onto unseen surfaces in any camera.
    let frontness=smoothstep(-.14,.5,n.z);
    let trust=.035+.965*frontness;
    let exposure=2.930000*tint*a+2.810000*whitePoint(p,q,up,front);
    return exp(exposure*g.gaze.w*g.woods.w*keep*trust);
}
// Directional response of the short facial coat under the gaps in the canopy.
// All terms live on the animal. No time, camera axis or projected coordinates.
@group(0) @binding(33) var browResponse:texture_3d<f32>;
fn browBounce(p:vec3f,n:vec3f)->vec3f{
    let size=vec3f(37.000000,35.000000,54.000000);
    let q=(p-vec3f(-7.600000,27.500000,23.299999))/0.42800000;
    if(any(q<vec3f(0.))||any(q>size-1.)){return vec3f(1.);}
    let coord=(q+.5)/size;
    let a0=textureSampleLevel(browResponse,blur,vec3f((coord.x+0.)*.25,coord.yz),0.)*vec4f(0.182526,0.150514,0.110484,0.136913);
    let a1=textureSampleLevel(browResponse,blur,vec3f((coord.x+1.)*.25,coord.yz),0.)*vec4f(0.162478,0.077471,0.179681,0.126381);
    let a2=textureSampleLevel(browResponse,blur,vec3f((coord.x+2.)*.25,coord.yz),0.)*vec4f(0.184026,0.076131,0.100670,0.105982);
    let a3=textureSampleLevel(browResponse,blur,vec3f((coord.x+3.)*.25,coord.yz),0.)*vec4f(0.240565,0.141095,0.163280,0.186514);
    let ax=(g.gaze.x+.13)*1.65;
    let ay=(g.gaze.y-.26)*2.15;
    let az=(g.gaze.z-.84)*2.30;
    let roll=bones[25].x*2.4;
    let turn=(bones[24].z+.17)*1.68;
    let base=vec4f(.425,ax,ay,roll);
    let extra=vec4f(az,turn,ax*ay,ay*ay-.26);
    let estimate=vec3f(dot(a0,base)+dot(a1,extra),dot(a2,base),dot(a3,base));
    let t=estimate/vec3f(0.218000,0.072000,0.083520);
    let value=estimate*inverseSqrt(vec3f(1.)+t*t);
    let tint=vec3f(value.y,-(.223*value.y+.082*value.z)/.695,value.z);
    let keep=smoothstep(.40,.98,dot(g.sky[0].L.xyz,vec3f(-.5989,.8,-.0347)));
    let fade=smoothstep(-.20,.25,n.z)*smoothstep(25.2,27.,p.z);
    return exp((vec3f(.87,1.015,1.19)*value.x+tint)*2.900000*keep*fade);
}
// Directional sky correction from pairs of the same material seen
// under different angles. Constant in world space as the camera turns.
fn clearing(p:vec3f,n:vec3f,d:vec3f,P:vec3f)->vec3f{
    let q=(P-vec3f(0.,26.,40.))/vec3f(35.,23.,65.);
    let head=smoothstep(25.,29.,p.z)*smoothstep(25.,29.,p.y);
    let ear=head*smoothstep(37.8,40.2,p.y);
    let tail=1.-smoothstep(-23.,-14.,p.z);
    let leg=(1.-smoothstep(12.,21.,p.y))*(1.-tail);
    var shift=vec3f(0.);
    let zone0=1.-head-tail-leg;
    if(zone0>0.){
        let sky=vec3f(-0.006399,-0.009477,-0.011590)
            +vec3f(-0.031699,-0.030831,-0.034795)*(n.x)
            +vec3f(0.004194,0.010689,0.014750)*(n.y)
            +vec3f(-0.007941,-0.006504,-0.005599)*(n.z-.6)
            +vec3f(-0.060385,-0.063850,-0.066376)*(2.*n.x*n.y)
            +vec3f(-0.022956,-0.022973,-0.021953)*(2.*n.x*n.z)
            +vec3f(-0.021592,-0.019368,-0.018220)*(2.*n.y*n.z)
            +vec3f(-0.033957,-0.023235,-0.013479)*(n.x*n.x-n.y*n.y)
            +vec3f(-0.012434,-0.007031,-0.002541)*(2.*n.z*n.z-.75)
            +vec3f(0.014781,0.013074,0.012620)*(d.x)
            +vec3f(-0.035321,-0.037923,-0.039682)*(d.y)
            +vec3f(-0.013114,-0.017048,-0.022154)*(d.z)
            +vec3f(-0.001630,-0.000992,-0.000227)*(2.*d.x*d.y)
            +vec3f(0.012791,0.015715,0.019142)*(2.*d.x*d.z)
            +vec3f(-0.006292,-0.008281,-0.007508)*(2.*d.y*d.z)
            +vec3f(-0.005293,-0.009630,-0.012785)*(d.x*d.x-d.y*d.y)
            +vec3f(-0.008162,-0.003643,0.000896)*(2.*d.z*d.z-.63)
            +vec3f(-0.035622,-0.034679,-0.032294)*(q.x)
            +vec3f(0.052523,0.054351,0.056081)*(q.y)
            +vec3f(0.016994,0.021718,0.031927)*(q.z)
            +vec3f(-0.010796,-0.009587,-0.008173)*(q.x*q.y)
            +vec3f(-0.003931,-0.002272,-0.001355)*(q.x*q.z)
            +vec3f(-0.000231,0.001168,0.002590)*(q.y*q.z)
            +vec3f(-0.008629,-0.007660,-0.007030)*(q.x*q.x)
            +vec3f(-0.008780,-0.006184,-0.004250)*(q.y*q.y)
            +vec3f(0.002362,0.002857,0.002512)*(q.z*q.z);
        shift+=sky*zone0;
    }
    let zone1=head-ear;
    if(zone1>0.){
        let sky=vec3f(-0.012627,-0.002556,0.009239)
            +vec3f(0.006442,0.012336,0.015908)*(n.x)
            +vec3f(-0.022296,-0.014570,-0.004888)*(n.y)
            +vec3f(-0.009427,-0.014947,-0.021488)*(n.z-.6)
            +vec3f(0.052233,0.044412,0.032607)*(2.*n.x*n.y)
            +vec3f(-0.040326,-0.034255,-0.023800)*(2.*n.x*n.z)
            +vec3f(-0.016354,-0.026626,-0.040549)*(2.*n.y*n.z)
            +vec3f(0.076310,0.067817,0.054356)*(n.x*n.x-n.y*n.y)
            +vec3f(-0.054860,-0.062024,-0.068473)*(2.*n.z*n.z-.75)
            +vec3f(-0.003624,-0.003764,-0.003886)*(d.x)
            +vec3f(-0.011748,-0.012568,-0.014587)*(d.y)
            +vec3f(-0.030572,-0.031305,-0.030637)*(d.z)
            +vec3f(-0.038742,-0.037750,-0.035260)*(2.*d.x*d.y)
            +vec3f(0.003546,0.004040,0.006327)*(2.*d.x*d.z)
            +vec3f(0.033532,0.037285,0.043092)*(2.*d.y*d.z)
            +vec3f(0.002043,-0.001491,-0.004274)*(d.x*d.x-d.y*d.y)
            +vec3f(-0.028183,-0.022624,-0.012256)*(2.*d.z*d.z-.63)
            +vec3f(-0.027759,-0.027977,-0.029208)*(q.x)
            +vec3f(-0.021834,-0.023450,-0.027839)*(q.y)
            +vec3f(0.040470,0.037853,0.036136)*(q.z)
            +vec3f(0.005552,0.003524,0.001143)*(q.x*q.y)
            +vec3f(0.003427,0.000469,-0.002968)*(q.x*q.z)
            +vec3f(-0.020892,-0.019898,-0.020046)*(q.y*q.z)
            +vec3f(-0.007908,-0.005855,-0.003781)*(q.x*q.x)
            +vec3f(0.004577,0.000868,-0.002816)*(q.y*q.y)
            +vec3f(0.004246,0.003029,0.002524)*(q.z*q.z);
        shift+=sky*zone1;
    }
    let zone2=ear;
    if(zone2>0.){
        let sky=vec3f(0.032201,0.032349,0.028949)
            +vec3f(-0.061313,-0.056212,-0.049441)*(n.x)
            +vec3f(-0.024637,-0.032158,-0.049617)*(n.y)
            +vec3f(-0.002251,-0.004465,-0.005599)*(n.z-.6)
            +vec3f(0.000926,0.010002,0.028374)*(2.*n.x*n.y)
            +vec3f(-0.037556,-0.032693,-0.026376)*(2.*n.x*n.z)
            +vec3f(-0.105250,-0.100480,-0.095411)*(2.*n.y*n.z)
            +vec3f(0.010622,0.018080,0.027224)*(n.x*n.x-n.y*n.y)
            +vec3f(0.023021,0.030494,0.042286)*(2.*n.z*n.z-.75)
            +vec3f(-0.005952,-0.005974,-0.007181)*(d.x)
            +vec3f(-0.025103,-0.027476,-0.028940)*(d.y)
            +vec3f(-0.037072,-0.051594,-0.064799)*(d.z)
            +vec3f(0.008251,0.009001,0.009757)*(2.*d.x*d.y)
            +vec3f(0.002454,0.002551,0.007482)*(2.*d.x*d.z)
            +vec3f(0.031519,0.039738,0.047605)*(2.*d.y*d.z)
            +vec3f(0.004280,0.005445,0.006255)*(d.x*d.x-d.y*d.y)
            +vec3f(0.038251,0.033356,0.028273)*(2.*d.z*d.z-.63)
            +vec3f(-0.052260,-0.048830,-0.046397)*(q.x)
            +vec3f(-0.031456,-0.030520,-0.032695)*(q.y)
            +vec3f(0.024193,0.012766,0.003595)*(q.z)
            +vec3f(0.008185,0.003374,-0.002602)*(q.x*q.y)
            +vec3f(0.010768,0.005703,0.000881)*(q.x*q.z)
            +vec3f(-0.020693,-0.021445,-0.022355)*(q.y*q.z)
            +vec3f(-0.020006,-0.012338,-0.005546)*(q.x*q.x)
            +vec3f(0.007335,0.002843,0.001583)*(q.y*q.y)
            +vec3f(-0.000586,-0.003501,-0.005977)*(q.z*q.z);
        shift+=sky*zone2;
    }
    let zone3=leg;
    if(zone3>0.){
        let sky=vec3f(-0.008665,-0.014198,-0.017749)
            +vec3f(-0.059986,-0.055667,-0.054188)*(n.x)
            +vec3f(-0.010597,-0.010252,-0.012426)*(n.y)
            +vec3f(0.002198,0.002166,0.001779)*(n.z-.6)
            +vec3f(0.008461,0.003742,0.004567)*(2.*n.x*n.y)
            +vec3f(-0.022831,-0.021493,-0.022992)*(2.*n.x*n.z)
            +vec3f(-0.008733,-0.014124,-0.020217)*(2.*n.y*n.z)
            +vec3f(0.040721,0.044710,0.047802)*(n.x*n.x-n.y*n.y)
            +vec3f(0.002687,0.004386,0.004196)*(2.*n.z*n.z-.75)
            +vec3f(0.011187,0.013286,0.013545)*(d.x)
            +vec3f(-0.002359,-0.002607,-0.003289)*(d.y)
            +vec3f(0.006970,0.008562,0.008179)*(d.z)
            +vec3f(-0.015094,-0.017653,-0.017645)*(2.*d.x*d.y)
            +vec3f(0.002257,0.002548,0.002295)*(2.*d.x*d.z)
            +vec3f(-0.008543,-0.008708,-0.006879)*(2.*d.y*d.z)
            +vec3f(-0.011263,-0.014211,-0.016702)*(d.x*d.x-d.y*d.y)
            +vec3f(-0.008878,-0.011688,-0.014239)*(2.*d.z*d.z-.63)
            +vec3f(-0.007592,-0.007857,-0.007476)*(q.x)
            +vec3f(0.011606,0.009348,0.008475)*(q.y)
            +vec3f(0.067717,0.076809,0.083890)*(q.z)
            +vec3f(-0.002183,-0.001244,-0.000754)*(q.x*q.y)
            +vec3f(-0.005606,-0.004097,-0.003131)*(q.x*q.z)
            +vec3f(-0.020310,-0.023933,-0.027083)*(q.y*q.z)
            +vec3f(0.004099,0.006069,0.007597)*(q.x*q.x)
            +vec3f(-0.008700,-0.006893,-0.006136)*(q.y*q.y)
            +vec3f(-0.004319,-0.004782,-0.005724)*(q.z*q.z);
        shift+=sky*zone3;
    }
    let zone4=tail;
    if(zone4>0.){
        let sky=vec3f(0.027123,0.039917,0.046282)
            +vec3f(0.043947,0.047645,0.047976)*(n.x)
            +vec3f(-0.052655,-0.051802,-0.052890)*(n.y)
            +vec3f(0.002972,0.001749,0.000617)*(n.z-.6)
            +vec3f(-0.006191,-0.006167,-0.007228)*(2.*n.x*n.y)
            +vec3f(0.053907,0.056617,0.056175)*(2.*n.x*n.z)
            +vec3f(-0.036531,-0.038582,-0.043591)*(2.*n.y*n.z)
            +vec3f(-0.014969,-0.009998,-0.004934)*(n.x*n.x-n.y*n.y)
            +vec3f(0.002835,-0.003938,-0.007944)*(2.*n.z*n.z-.75)
            +vec3f(-0.017929,-0.007811,-0.001233)*(d.x)
            +vec3f(0.012986,0.009859,0.006711)*(d.y)
            +vec3f(-0.007119,-0.012698,-0.015734)*(d.z)
            +vec3f(-0.018780,-0.014560,-0.009581)*(2.*d.x*d.y)
            +vec3f(0.011433,0.019598,0.023140)*(2.*d.x*d.z)
            +vec3f(-0.012573,-0.020328,-0.025466)*(2.*d.y*d.z)
            +vec3f(0.009501,0.001106,-0.006580)*(d.x*d.x-d.y*d.y)
            +vec3f(0.017619,0.018620,0.021152)*(2.*d.z*d.z-.63)
            +vec3f(0.030913,0.036259,0.038118)*(q.x)
            +vec3f(0.029126,0.039327,0.044762)*(q.y)
            +vec3f(-0.002486,0.001363,0.004594)*(q.z)
            +vec3f(-0.003837,-0.010100,-0.014933)*(q.x*q.y)
            +vec3f(-0.014681,-0.016147,-0.016541)*(q.x*q.z)
            +vec3f(-0.007614,-0.010076,-0.011831)*(q.y*q.z)
            +vec3f(-0.010021,-0.009798,-0.010213)*(q.x*q.x)
            +vec3f(0.007360,0.002424,0.000321)*(q.y*q.y)
            +vec3f(0.000877,-0.001315,-0.003162)*(q.z*q.z);
        shift+=sky*zone4;
    }
    let light=g.sky[0].L.xyz;
    let keep=.46+.54*smoothstep(.41,.96,dot(light,vec3f(-.5989,.8,-.0347)));
    let offset=shift*inverseSqrt(vec3f(1.)+shift*shift*11.8906);
    return exp(offset*2.380000*keep*g.gaze.w);
}
// End of directional sky
@compute @workgroup_size(64)
fn groom(@builtin(global_invocation_id) coord:vec3u,@builtin(local_invocation_index) lane:u32){
    let i=coord.x;
    if(i<u32(g.counts.y)){
        if(shadeLock(i)){
            let bit=1u<<(lane&31u);
            atomicOr(&visibleBits[lane>>5u],bit);
            let info=updateLocks[i].T.w;
            if(info<0.){atomicOr(&visibleBits[2u+(lane>>5u)],bit);}
            if(info< -1.0001){atomicOr(&visibleBits[4u+(lane>>5u)],bit);}
        }
    }
    workgroupBarrier();
    if(lane==0u){
        let a=atomicLoad(&visibleBits[0]);
        let b=atomicLoad(&visibleBits[1]);
        let c=atomicLoad(&visibleBits[2]);
        let d=atomicLoad(&visibleBits[3]);
        let a2=atomicLoad(&visibleBits[4]);
        let b2=atomicLoad(&visibleBits[5]);
        let extra=countOneBits(c)+countOneBits(d)+countOneBits(a2)+countOneBits(b2);
        let idx=(i>>6u)+1u;
        groups[idx]=vec4u(a,b,countOneBits(a)+countOneBits(b)+extra*2u,0u);
        let batches=(u32(g.counts.y)+63u)>>6u;
        groups[idx+batches]=vec4u(c,d,a2,b2);
    }
}
var<workgroup> running:array<u32,256>;
@compute @workgroup_size(256)
fn sumGroups(@builtin(local_invocation_index) i:u32){
    let count=(u32(g.counts.y)+63u)/64u;
    let span=(count+255u)/256u;
    let first=1u+span*i;
    let last=min(first+span,count+1u);
    var n=0u;
    for(var k=first;k<last;k++){n+=groups[k].z;}
    running[i]=n;
    workgroupBarrier();
    for(var d=1u;d<256u;d*=2u){
        let m=running[(i-d)&255u];
        workgroupBarrier();
        if(i>=d){n+=m;}
        running[i]=n;
        workgroupBarrier();
    }
    if(i==255u){groups[0]=vec4u((u32(g.style.w)+1u)*2u,n,0u,0u);}
    var base=select(0u,running[(i-1u)&255u],i>0u);
    for(var k=first;k<last;k++){
        groups[k].w=base;
        base+=groups[k].z;
    }
}
@compute @workgroup_size(64)
fn drawList(@builtin(global_invocation_id) coord:vec3u){
    let i=coord.x;
    let info=groups[(i>>6u)+1u];
    if(info.z==0u){return;}
    let lane=i&31u;
    let high=(i&32u)>0u;
    let mask=select(info.x,info.y,high);
    let bit=1u<<lane;
    if((mask&bit)==0u){return;}
    let lower=select(0u,countOneBits(info.x),high);
    let wings=groups[(i>>6u)+1u+((u32(g.counts.y)+63u)>>6u)];
    let subset=select(wings.x,wings.y,high);
    let prior=select(0u,countOneBits(wings.x),high)+countOneBits(subset&(bit-1u));
    let other=select(wings.z,wings.w,high);
    let n=select(0u,countOneBits(wings.z),high)+countOneBits(other&(bit-1u));
    let row=info.w+lower+countOneBits(mask&(bit-1u))+2u*(prior+n);
    entries[row]=i;
    if((subset&bit)>0u){
        entries[row+1u]=i|0x20000000u;
        entries[row+2u]=i|0x40000000u;
        if((other&bit)>0u){
            entries[row+3u]=i|0x60000000u;
            entries[row+4u]=i|0x80000000u;
        }
    }
}

fn shadeLock(i:u32)->bool{
    let refIndex=reference(i);
    let id=refIndex&0x7fffffffu;
    let detailed=refIndex!=id;
    let a=i*9u;
    let w0=dual(data[a]); let w1=dual(data[a+1u]); let w2=dual(data[a+2u]);
    let w3=dual(data[a+3u]); let w4=dual(data[a+4u]);
    let na=unpack4x8snorm(data[a+5u]);
    let p0=unloadPaw(vec3f(w0,w1.x)/256.);
    let m=blendRig(data[a+7u],data[a+8u]);
    let P=vec4f(p0,1.)*m;
    let skinAxis=unit(vec4f(na.xyz,0.)*m);
    let V=g.Z.xyz;
    let facing=dot(skinAxis,V);
    let parted=thighRun(p0,vec3f(w1.y,w2)/1024.,vec3f(w3,w4.x)/2048.,a,id);
    let seated=foldRun(p0,parted,a,m,id);
    let crease=calfRipple(p0,seated,a,m,id);
    let delta=vec4f(crease[0],0.)*m;
    if(facing<-.68||dot(delta,delta)<.000001){
        return false;
    }
    let lock=mobileBrush(p0,a,P,mat2x3f(crease[0],crease[1]),m);
    let v=lock[0];
    let b=lock[1];
    let width=w4.y/16000.*select(g.counts.z,1.,detailed);
    if(missesFrame(P,v,b,width*6.+length(v)*.226)){return false;}
    let fibrePigment=unpack4x8unorm(data[a+6u]).xyz;
    let c=earLight(fibrePigment,data[a+7u]&255u,m);
    let albedo=linear(c);
    let velocity=unit(v);
    let gate=smoothstep(.29,2.92,length(v));
    var face=brow(p0)*localLight(p0,data[a+7u]&255u,c);
    let skin0=data[a+7u]&255u;
    let lid=select(skin0,(data[a+7u]>>8u)&255u,skin0==8u);
    if(g.gaze.w>.5 && lid>=15u && lid<=18u){
        face*=lidIllumination(p0,lidAngle(p0),lid<=16u);
    }
    let baseAO=f32(data[a+5u]>>24u)/255.;
    let ao=baseAO*crease[3].x;
    let tipAO=mix(baseAO,1.,crease[3].y)*crease[3].x;
    var N=skinAxis;
    if(any(crease[2]!=vec3f(0.))){
        let slope=vec4f(crease[2],0.)*m;
        N=unit(skinAxis+(slope-skinAxis*dot(skinAxis,slope)));
    }
    let T=unit(v-b*1.15);
    let near=sky(P+.12*v+.19*b,N,.71);
    var far=near;
    if(g.style.z<.5){far=sky(P+.83*v+.282*b,N,1.08);}
    let L=g.sky[0].L.xyz;
    let A=irradiance(N,near,1.);
    let direct=irradiance(N,far,1.);
    let reflected=gloss(T,V,L,.089)*far.x;
    let along=gloss(T,V,g.sky[1].L.xyz,.16)*far.y;
    let scatter=(1.-sq(dot(velocity,L)))*sat(.5+.52*dot(N,L));
    let longitudinal=dot(velocity,N);
    let nL=sat(.45+.55*dot(N,L));
    let rim=pow(sat(.81-facing),2.05)*(.15+.85*nL);
    let brightness=smoothstep(.015,.31,lum(c));
    let nearShade=pow(ao,1.75)*face;
    let farShade=pow(tipAO,1.48)*face;
    let rad=albedo*(direct*.95+far.x*scatter*.116);
    let glint=vec3f(1.,.956,.933)*(.012*reflected*(.29+.71*nL)+.0041*along)*(1.+.39*abs(longitudinal));
    let trans=(albedo*.31+vec3f(.072,.058,.046))*far.x*rim;
    let sheen=(glint+trans)*(.055+.945*brightness);
    let seed=fraction(id+391u);
    let guard=.76+.43*seed;
    let midTau=optical(P+.326*v+.437*b);
    let tipTau=optical(P+.863*v+.243*b);
    let midLamp=penetration(midTau,albedo);
    let tipLamp=penetration(tipTau,albedo);
    let weights=vec3f(.448,.298,.254);
    let depth=dot(midLamp,weights);
    let surface=dot(tipLamp,weights);
    let weighted=irradiance(N,near*midLamp,1.);
    let diffuse=irradiance(N,far*tipLamp,1.);
    let scatterLight=far.x*scatter*.116*tipLamp.x;
    let baseOcclusion=(.88+.325*depth)*mantle(albedo,1.-depth);
    let tipOcclusion=(.966+.29*surface)*mantle(albedo,1.-surface);
    let dark=(albedo*weighted*.722+sheen*midLamp.x*.27)*baseOcclusion;
    let light=(albedo*(diffuse*.95+scatterLight)*1.157+sheen*tipLamp.x*guard)*tipOcclusion;
    let low=mix(albedo*A*.558+sheen*.27,dark,g.look.y)*nearShade;
    let high=mix(rad*1.123+sheen*guard,light,g.look.y)*farShade;

    // The shorter trunk and leg coat lies between the separately lit mask
    // and brush. A smooth blend avoids a discontinuity at both transitions.
    let body=g.gaze.w*(1.-smoothstep(-10.,-5.,p0.z-g.base.z));
    let tail=1.-smoothstep(-26.,-13.,p0.z);
    let incoming=mix(near,far,.68);
    let support=coatShelter(P+.54*v+.33*b,incoming);
    let contact=mix(.36+.64*smoothstep(.1,3.9,support.y),.33+.67*smoothstep(1.,11.,support.y),tail);
    let horizon=mix(coatSky(N,incoming,c)*support.x,1.,tail);
    // A second reflection on the curved end of each guard hair. Keep its
    // roughness fixed on the shaft as the camera orbits.
    let grain=fraction(id+30143u);
    let reflectance=.34+13.25*sq(sq(sq(sq(grain))));
    let end=gloss(unit(v-b*1.82),V,L,-.133)*far.x*tipLamp.x;
    let lobes=.51*end+.77*reflected*tipLamp.x+.28*along*tipLamp.y;
    let grazing=smoothstep(.014,.67,1.-abs(facing));
    let silver=vec3f(.948,.982,1.021)*lobes*reflectance*(.012+.039*grazing)*(.008+.992*brightness);
    let clarity=sat(1.1*(surface-depth)+.48);
    let root=low*mix(1.,mix(.68+.30*depth,1.,tail)*horizon*contact,body);
    let shine=high*(.75+.46*clarity)+silver*farShade;
    let response=mix(shine,high,tail)*horizon*contact;
    // Only attenuate extra energy in pale, already illuminated fibres.
    // Preserve darker tips and shadow response. The global film curve
    // still runs after pixel coverage and temporal integration.
    let extra=max(0.,lum(response-high));
    let limit=smoothstep(.29,.75,c.b)*smoothstep(.28,.80,lum(high)+.44*extra);
    let lit=mix(high,response,body*(1.-limit*smoothstep(0.,.10,extra)));
    var factor=1.;
    var secondary=vec3f(0.);
    let bone=data[a+7u]&255u;
    if(bone>=21u&&bone<=24u){
        // The folded helix shields the cavity even where the outer hairs
        // see sky. Estimate its taper from the ear's rest coordinates.
        let upper=smoothstep(38.7,42.7,p0.y);
        let opening=unit(vec4f(0.,0.,1.,0.)*m);
        let spread=smoothstep(3.22,4.95,abs(p0.x)-.145*(p0.y-42.));
        let fold=(1.-smoothstep(-.83,-.46,opening.y))*(.24+.76*incoming.x);
        let edge=smoothstep(30.,31.26,p0.z)*(1.-smoothstep(44.5,46.5,p0.y));
        let cavity=smoothstep(4.76,6.31,abs(p0.x)-.17*(p0.y-42.))*edge;
        let high=smoothstep(-.43,-.08,bones[25].z);
        let under=spread*incoming.x*edge*high;
        let reflected=.52*(1.-spread)*edge*(1.-fold)*(1.-.97*incoming.x);
        let cavityShade=(1.-smoothstep(-.175,.08,g.gaze.y))*upper*(.44+.56*incoming.x);
        factor=1.-.31*cavity-.445*fold*upper-.76*under+reflected-.30*cavityShade;
        factor=max(.245,factor);
        // Light returned through the pale lining. The thin lip transmits
        // most light as the opening swings into the skylight. Derive both
        // angles in the ear frame so the light stays on the hair in orbit.
        let bindPoint=p0-g.base.xyz;
        let socket=vec3f(abs(bindPoint.x),bindPoint.yz)-vec3f(4.10,2.46,-4.81);
        let axial=dot(socket,vec3f(.4536,.8907,-.0330));
        let local=dot(socket,vec3f(.8912,-.4533,.0168));
        let inside=smoothstep(-.069,.53,na.z)*smoothstep(1.14,2.30,axial)
                *(1.-smoothstep(7.09,8.21,axial));
        let ivory=smoothstep(.48,.85,c.b);
        let wall=smoothstep(.61,1.46,local);
        let brow=vec3f(bones[24].z,bones[25].z,bones[26].z);
        let admitted=smoothstep(-.34,.15,dot(L,brow));
        let key=smoothstep(.012,.22,dot(L,opening))*admitted;
        let baseReturn=1.-smoothstep(2.66,4.26,axial);
        let glint=smoothstep(6.86,8.16,axial)*smoothstep(.16,.65,lum(lit)*factor);
        factor*=1.-.31*glint*smoothstep(.14,.49,c.b)*(1.-smoothstep(-.15,.10,brow.y));
        let bias=baseReturn*(.012*ivory+.011*wall*sat(c.g));
        let veil=(.57+.43*ivory)*(1.-.59*wall);
        // At oblique incidence, a key ray reaching the lining has
        // crossed the rolled margin. The opposite wall is still open.
        let incidence=dot(L,opening);
        let oblique=smoothstep(.025,.212,incidence)*smoothstep(-.245,-.12,opening.y);
        let path=(.69+.31*smoothstep(-1.97,-1.13,local))*(1.-smoothstep(.57,1.68,local));
        let crossing=oblique*path*smoothstep(.12,.38,c.b)*(1.-.94*smoothstep(-.19,.014,brow.y));
        factor*=1.-.52*crossing;
        // On the backlit half of a raised head, the thin lining
        // scatters part of the shaft highlights back into the bowl.
        let sheet=earWall(opening,na.z,fibrePigment.b);
        factor*=1.-.53*sheet;
        // The exposed lip carries pale guard hairs beyond the cavity.
        // At its foot the short doubled fold scatters the blue sky fill
        // through a thicker layer of warm fur.
        let rim=wall*ivory*smoothstep(2.92,3.93,axial)*(1.-smoothstep(5.21,6.31,axial));
        let cuff=wall*smoothstep(.37,.68,c.b)*smoothstep(.88,1.54,axial)*(1.-smoothstep(3.25,4.12,axial));
        let throughFold=cuff*smoothstep(5.23,6.22,-bindPoint.x)*smoothstep(1.47,2.44,face);
        factor*=1.-.69*throughFold;
        // A lowered cheek blocks the sky return. Light diffuses through
        // the outer leaf even near grazing incidence. On the side facing
        // the sun it penetrates farther, into the foot of the bowl.
        let skyView=smoothstep(-.718,-.509,brow.y)*smoothstep(-.793,-.534,opening.y);
        let margin=smoothstep(1.9,2.61,local)*smoothstep(1.24,1.86,axial)*(1.-smoothstep(3.57,4.75,axial));
        let doubled=margin*smoothstep(.44,.79,c.b);
        let lining=smoothstep(-2.16,-1.23,local)*(1.-smoothstep(.06,1.18,local));
        let concha=lining*smoothstep(.21,.70,axial)*(1.-smoothstep(1.31,2.16,axial));
        let scatter=.125*doubled+.506*concha*key*smoothstep(-.04,.31,na.z)*smoothstep(.16,.49,c.b);
        let sheltered=doubled*(1.-key)*skyView*(1.-smoothstep(.23,.52,lum(lit)*factor));
        factor*=1.-.47*doubled*smoothstep(.385,.94,lum(lit)*factor);
        // Lowered leaves still transmit light at the thin ivory edge.
        let pale=smoothstep(.39,.78,fibrePigment.b);
        let lip=smoothstep(1.69,2.22,abs(local)+.16*(axial-4.));
        let dipped=smoothstep(.85,.972,-opening.y);
        let lowered=smoothstep(.71,.87,-brow.y)*(1.-smoothstep(.6,.78,-opening.y));
        let across=vec4f(sign(bindPoint.x),0.,0.,0.)*m;
        let strength=smoothstep(.04,.48,dot(across,L));
        let fan=lining*inside*smoothstep(.26,.67,fibrePigment.b)*sat(1.+incidence);
        let scatterEdge=strength*(lip*pale*dipped*smoothstep(.81,1.71,axial)*(.51+.49*wall)
                                 +.255*lowered*fan);
        factor*=1.-.28*lowered*smoothstep(.56,.88,-incidence)*pale;
        // The inner roll and comb see the bright rim of the sky
        // through the ear. Light returns through the pale ridges of
        // the comb, dropping away along the exposed longer guards.
        let returned=skyView*(1.-smoothstep(-.368,-.25,brow.y))*(1.-smoothstep(-.21,-.11,incidence));
        let sideKey=smoothstep(-.285,-.131,dot(L,brow));
        let crest=smoothstep(1.47,2.49,axial)*(1.-smoothstep(6.21,7.65,axial))
                 *smoothstep(-.72,-.07,na.z)*smoothstep(1.57,2.07,-local+.197*(axial-4.));
        let brush=inside*smoothstep(-1.81,-1.27,local)*(1.-smoothstep(-1.,-.39,local))
                 *smoothstep(1.89,3.23,axial)*(1.-smoothstep(4.06,5.72,axial));
        let tuft=smoothstep(.542,.858,fibrePigment.b)*(1.-smoothstep(.62,1.21,length(v)));
        let tips=brush*sideKey*smoothstep(-.436,-.264,incidence)*(1.-strength);
        // Dense short pile below the notch scatters direct highlights.
        let foot=wall*smoothstep(.77,1.37,axial)*(1.-smoothstep(3.06,4.19,axial))*strength;
        let directLevel=lum(lit)*factor;
        let hot=smoothstep(.11,.53,directLevel);
        factor*=1.+1.24*returned*pale*crest*sideKey*(1.-.65*hot);
        factor/=1.+5.4*returned*foot*directLevel;
        let diffuseReturn=returned*(.57*tips*tuft+.085*foot*pale*(1.-hot));
        let energy=((bias+.525*key*veil)*inside*(.84+.16*incoming.x)+.123*rim+skyView*scatter)
                  *(1.-.84*crossing)+.272*sheet+.323*scatterEdge+diffuseReturn;
        let room=max(0.,.735-lum(lit)*factor);
        let transfer=room*(1.-exp2(-1.4427*energy/max(.001,room)));
        secondary=vec3f(.996,.965,.916)*transfer+vec3f(.175,.151,.125)*throughFold
                 +vec3f(.139,.142,.122)*sheltered;
    }else if(p0.z>12. && p0.y>14. && p0.y<36. && body>.01){
        // Soft illumination on the long throat fibres. A high skull
        // clears the opening and lights the exposed side of the breast.
        let band=smoothstep(12.,17.,p0.z)*smoothstep(14.,19.,p0.y)
            *(1.-smoothstep(28.,34.,p0.y))*body;
        let skull=vec4f(g.base.xyz,1.)*joint(8u);
        let ruff=vec4f(0.,24.,21.,1.)*joint(4u);
        // Apply the head shadow only when it overlaps the secondary
        // opening. A turned or lowered head often leaves this sky clear.
        let overlap=smoothstep(.46,.80,dot(unit(skull-ruff),g.sky[1].L.xyz));
        let exposed=smoothstep(-.70,-.315,bones[25].z);
        let open=smoothstep(-.55,-.36,bones[25].z)*(1.-overlap*(1.-exposed));
        let slit=smoothstep(.17,.87,incoming.x)*(1.-smoothstep(.11,.72,incoming.y));
        let pale=smoothstep(.32,.71,lum(c));
        let outside=smoothstep(1.8,5.22,abs(p0.x));
        let up=smoothstep(-.72,-.18,N.y);
        let occlusion=smoothstep(.015,.76,incoming.y+.32);
        let shadow=overlap*(1.-exposed)*(1.-slit)*(.73-.055*up)*occlusion;
        factor=1.-band*shadow;
        let reach=smoothstep(.19,.84,dot(incoming,vec3f(1.,.26,.18)));
        let value=(.235+.61*outside)*(1.-.31*up);
        let lift=slit*reach*open*pale*value*band;
        // With the chin clear, the lower bib also admits indirect light
        // into pale outward-facing tips. Shadowed roots receive less.
        let chinClear=smoothstep(8.5,14.3,skull.y-ruff.y)*open;
        let exposedTip=smoothstep(.59,.88,lum(c))*(1.-smoothstep(21.,27.,p0.y));
        let lower=.38*chinClear*exposedTip*band*(1.-.64*reach);
        // Remaining headroom decreases with the tip radiance. Absorption
        // must be monotone so darker hairs never overtake brighter ones.
        let room=max(0.,.84-lum(lit)*factor);
        let absorbed=1.-exp2(-1.94*(lift+lower)/max(.001,room));
        secondary=vec3f(.951,1.,1.026)*room*absorbed;
    }else if(p0.y<16.&&p0.z> -26.){
        // At grazing angles even dark keratin catches a broad sky return.
        // Keep the ambient term away from the contact patch.
        let height=smoothstep(.66,5.1,support.y)*(1.-smoothstep(11.,16.,p0.y));
        let darkShaft=1.-smoothstep(.15,.35,lum(c));
        let port=dot(incoming,vec3f(.14,.53,.33));
        let ground=smoothstep(6.,10.,p0.y)*(1.-smoothstep(12.,14.,p0.y));
        factor=1.-.39*ground*smoothstep(.61,.82,c.b)*(.37+.63*incoming.x);
        let scatterLobe=.49+.41*sat(1.-sq(dot(T,V)))+.52*grazing;
        secondary=vec3f(.94,.99,1.04)*.0094*height*darkShaft*port*scatterLobe*contact;
    }
    let correction=clearing(p0,N,unit(.54*v+.36*b),P+.54*v+.36*b);
    let restN=na.xyz;
    let pre=.54*vec3f(w1.y,w2)/1024.+.36*vec3f(w3,w4.x)/2048.;
    let pigmentPoint=p0+pre-dot(pre,restN)*restN;
    let lifted=daylight(pigmentPoint,N,unit(.54*v+.36*b),P+.54*v+.36*b,m);
    var extraSky=fleckLight(pigmentPoint,N,unit(.54*v+.36*b),P+.54*v+.36*b,m);
    if(g.woods.w>.5&&g.gaze.w>.5&&(skin0==8u||skin0==13u||skin0==14u)){
        extraSky*=browBounce(pigmentPoint,N);
    }
    let attenuation=mix(1.,factor,g.gaze.w)*mix(vec3f(1.),correction*lifted,g.woods.w);
    let fill=secondary*g.gaze.w;
    let groundReturn=litterBounce(support.y)*g.gaze.w*body;
    let screen=pairShade(p0,P+.49*v+.29*b,N,ao);
    let wrapLight=groundReturn*screen.y;
    // The fitted fill overlaps the key on the short hairs of the mask.
    // Estimate the available diffuse return before applying either field.
    // The directional fit is best constrained on the forward hemisphere.
    var allowance=0.;
    let pinna=skin0>=21u && skin0<=24u;
    if(g.gaze.w>.5 && (pinna || (skin0==8u && (lid<15u || lid>18u)))){
        let q=p0-g.base.xyz;
        let crown=smoothstep(-.08,1.66,q.y);
        let temple=smoothstep(2.1,4.18,abs(q.x))*smoothstep(-2.27,-.34,q.y);
        let maskEdge=smoothstep(-9.,-5.3,q.z)*(1.-smoothstep(.98,2.75,q.z));
        let region=select(max(crown,temple)*maskEdge,1.,pinna);
        let original=smoothstep(.46,.98,dot(L,vec3f(-.599,.8,-.038)));
        let known=smoothstep(-.28,.48,N.z)*smoothstep(.09,.74,g.gaze.z)*original;
        let bare=mix(root,lit,.73)/max(.38,face);
        let level=max(lum(bare),.66*bare.r);
        let ash=smoothstep(.28,.67,c.b);
        let budget=.043+.088*ash+level*(.93+1.32*known)+.35*known*known;
        // Count the light transmitted through the inner lining once
        // when limiting the direct reflection of the guard hairs.
        let through=select(0.,.63*lum(secondary),pinna);
        allowance=region/(budget+through);
    }
    let coat=trunkStroke(p0,data[a+7u],data[a+8u]);
    let guidePx=width*g.aim.w*magnify(dot(P-g.aim.xyz,V));
    let lengthCm=length(v);
    // Keep mouth, lids, paws and inner ear on the original fine guides.
    let tailZone=tail*smoothstep(25.,29.,p0.y)*g.gaze.w;
    let layers=max(coat,tailZone)*smoothstep(7.,13.,p0.y);
    let bundle=layers*smoothstep(.20,.85,lengthCm);
    let finer=smoothstep(.49,1.08,guidePx)*bundle;
    if(g.style.z<.5 && finer>.001){allowance=-finer*(1.+smoothstep(1.24,2.17,guidePx));}
    let hairSeed=select(seed,-seed,coat>.5 && g.style.z>.5);
    // Pale guard hairs on the brow and outer cheek are lit through the
    // ends. The copper undercoat remains visible down at the roots.
    var guardTip=vec3f(0.);
    if (skin0==8u && g.gaze.w>.5) {
        let Psk=p0-g.base.xyz;
        let x=abs(Psk.x);
        let altitude=dot(Psk,vec3f(0.,.891,-.454));
        let flank=smoothstep(2.45,4.44,x);
        let faceEdge=smoothstep(-7.45,-4.93,Psk.z)*(1.-smoothstep(.44,1.58,Psk.z));
        let browLine=.63+.61*smoothstep(.62,2.42,x)-1.61*flank;
        let line=altitude-browLine;
        let arch=smoothstep(-.45,.98,line)*(1.-smoothstep(2.48,5.02,line));
        let rim=faceEdge*arch*(.82+.48*flank+.21*smoothstep(.4,1.94,x));
        let mist=smoothstep(.32,.66,c.b)*smoothstep(.25,.66,c.b/max(.118,c.r));
        let lengthGate=smoothstep(.103,.285,length(v));
        let silver=mist*lengthGate*rim*(.64+.53*seed);
        let skyFill=(.67*tipLamp.x+.33*tipLamp.y)*(.23+.77*surface)*(.39+.61*nL);
        let sunlight=(.17+.50*skyFill+.23*lobes)*(.49+.51*smoothstep(.019,.30,lum(lit)));
        let returnRatio=silver*sunlight*min(1.,1.34*max(0.,.877-lum(lit)));
        guardTip=vec3f(.971,1.,1.007)*returnRatio*1.0800;
    }
    updateLocks[i]=Lock(vec4f(P,width),vec4f(v,hairSeed),vec4f(b,gate),vec4f((root*attenuation+fill*.54+wrapLight*.75+guardTip*.12)*screen.x*extraSky,coat),vec4f((lit*attenuation+fill+wrapLight+guardTip)*screen.x*extraSky,allowance));
    // The inward pile and the narrow underside receive cooler reflected
    // light than the exposed copper coat. Work in the bind frame.
    if(coat>0. && p0.y>11. && p0.y<26. && p0.z<8. && abs(p0.x)<6.){
        let medial=smoothstep(.06,.68,-sign(p0.x)*na.x)*(1.-smoothstep(-9.,-4.,p0.z));
        let belly=(1.-smoothstep(2.7,4.6,abs(p0.x)))*smoothstep(.52,.93,-na.y);
        let zone=coat*max(medial,belly)*smoothstep(11.,16.,p0.y)*(1.-smoothstep(23.,26.,p0.y))
            *(1.-smoothstep(3.,8.,p0.z))*(1.-smoothstep(5.,6.,abs(p0.x)));
        let palePile=smoothstep(.46,.75,c.b)*(1.-smoothstep(.12,.28,c.r-c.b));
        let shade=1.-smoothstep(.14,.86,incoming.x);
        let returnTint=vec3f(1.)+zone*palePile*shade*vec3f(-0.03850,0.02500,0.02300);
        updateLocks[i].A=vec4f(updateLocks[i].A.rgb*returnTint,coat);
        updateLocks[i].T=vec4f(updateLocks[i].T.rgb*returnTint,allowance);
    }
    // Through a grazing view the light from the pale ends of the long
    // back hairs passes through more copper filaments before escaping.
    // Bound the return progressively with path length and keep the
    // skinned fibres in the middle of the lobe unchanged.
    if(p0.y>17. && p0.z<22. && p0.z> -23. && g.gaze.w>.5){
        let slab=smoothstep(17.,25.,p0.y)*smoothstep(-23.,-17.,p0.z)*(1.-smoothstep(15.,22.,p0.z));
        let pale=smoothstep(.21,.72,c.b);
        let grazingPath=1.-smoothstep(.02,.53,abs(facing));
        let outside=1.-smoothstep(-12.,-3.,p0.z);
        let weight=slab*(.07+.93*smoothstep(.47,1.42,lengthCm));
        let underlight=updateLocks[i].A.rgb;
        let highlight=updateLocks[i].T.rgb;
        let energy=lum(mix(underlight,highlight,.83));
        let sky=smoothstep(.16,.64,energy);
        let extension=.16+.84*smoothstep(.34,1.04,1.-abs(facing));
        let edge=(1.-smoothstep(28.5,32.7,p0.y))+.36*smoothstep(33.,36.,p0.y);
        let transfer=weight*sky*(.21*grazingPath+.39*outside*edge+.22*pale*extension*edge);
        let gain=exp2(-transfer*vec3f(.88,1.,1.08));
        updateLocks[i].T=vec4f(highlight*gain,allowance);
        updateLocks[i].A=vec4f(underlight*mix(vec3f(1.),gain,.46),coat);
    }
    // Film calibration on the bridge includes the exposed undercoat.
    // Let the denser resolved guard hairs retain part of their measured
    // incident light. Use the same tint on the root and the tip.
    if(skin0==8u && g.gaze.w>.5 && (lid<15u || lid>18u)){
        let q=p0-g.base.xyz;
        let crest=(1.-smoothstep(.81,1.65,abs(q.x)))*smoothstep(.14,1.1,q.z)
            *(1.-smoothstep(5.36,6.82,q.z))*smoothstep(-2.76,-1.68,q.y);
        if(crest>0.){
            let under=updateLocks[i].A.rgb;
            let endLight=updateLocks[i].T.rgb;
            let shaft=mix(under,endLight,.68);
            let local=mix(root,lit,.68)*screen.x;
            let direct=smoothstep(.14,.56,lum(shaft));
            let returnLight=.18*(1.-nL)*surface;
            let ratio=clamp((local+.012)/(shaft+.012),vec3f(1.-.46*direct),vec3f(1.71));
            let gain=mix(vec3f(1.),ratio,.59*crest)*(1.+returnLight*crest);
            updateLocks[i].A=vec4f(under*gain*(1.-.16*crest),coat);
            updateLocks[i].T=vec4f(endLight*gain*(1.+.046*crest),allowance);
        }
    }
    // The crest sits behind the short brow hairs. Warm light can
    // pass through the tuft as it lifts clear of the skin. Short
    // copper fibres between these tufts receive less of that light.
    if(skin0==8u && g.gaze.w>.5){
        let q=p0-g.base.xyz;
        let forelock=(1.-smoothstep(1.68,3.31,abs(q.x)))*smoothstep(3.03,4.09,q.y)
                    *smoothstep(-8.31,-6.21,q.z)*(1.-smoothstep(-4.15,-2.26,q.z));
        if(forelock>.001){
            let foot=updateLocks[i].A.rgb;
            let endLight=updateLocks[i].T.rgb;
            let halo=dot(N,vec3f(0.,1.,0.));
            let along=smoothstep(.22,.98,lengthCm);
            let comb=padNoise(vec3f(13.4*q.x,3.1*q.y,5.01*q.z))-.5;
            let tufts=smoothstep(.075,.535,comb+.43*(seed-.31));
            let top=along*(.13+.87*smoothstep(.14,.81,halo));
            let headroom=1.-smoothstep(.061,.331,lum(endLight));
            let skyGlow=top*(.17+.83*tipLamp.y);
            let light=vec3f(1.,.463,.287)*(.32+.68*c.r)*skyGlow*headroom*0.155;
            let pale=vec3f(1.,.886,.741)*(.11+.89*headroom)*0.128*tufts*top*(.39+.61*surface);
            let gain=forelock*(.70+.55*grain+.59*comb);
            updateLocks[i].A=vec4f(foot+.22*gain*light,coat);
            updateLocks[i].T=vec4f(endLight+gain*(pale+light),allowance);
        }
    }
    // The low copper hairs retain more red and less blue than the
    // light guard hairs. Vary absorption smoothly towards the cheeks.
    // The hood above the clearing shelters the forehead when it lifts
    // out of low cover, while the short sunward ridge catches side light.
    if(skin0==8u && g.gaze.w>.5 && (lid<15u || lid>18u)){
        let q=p0-g.base.xyz;
        let side=abs(q.x);
        let height=.695*q.y-.719*q.z;
        let broad=1.-smoothstep(2.64,4.91,side);
        let rootMask=smoothstep(-7.8,-5.85,q.z)*(1.-smoothstep(3.04,5.97,q.z));
        let field=broad*rootMask*smoothstep(-2.59,.12,q.y);
        if(field>.001){
            let core=smoothstep(.021,.211,c.r-c.b)*(1.-smoothstep(.44,.74,c.b));
            let copper=.12+.88*core;
            let bridge=1.-smoothstep(.78,1.55,side);
            let temple=smoothstep(1.08,2.78,-q.x)*smoothstep(.57,1.68,q.y);
            let high=smoothstep(2.72,4.13,q.y);
            let grass=smoothstep(.28,.48,g.gaze.y)*(1.-smoothstep(.516,.736,g.gaze.y));
            let axis=vec4f(g.base.xyz,1.)*joint(8u);
            let sky=smoothstep(.471,.92,dot(L,vec3f(-.599,.8,-.038)));
            let under=smoothstep(5.8,14.1,axis.y)*(1.-smoothstep(19.,34.6,axis.y));
            let east=smoothstep(.037,.293,g.gaze.y)*(1.-smoothstep(.272,.411,g.gaze.y))*smoothstep(.69,.964,g.gaze.z);
            let facing=smoothstep(.29,.93,g.gaze.z);
            let dose=smoothstep(.146,.39,g.gaze.y)*(1.-smoothstep(.58,.776,g.gaze.y));
            let mill=dot(N,L);
            let crown=high*(1.-smoothstep(2.26,4.51,side));
            let lift=bridge*(1.-smoothstep(-1.12,.47,height));
            let hood=(.27+.73*facing)*sky*grass*under*(.86+.14*copper);
            let amber=vec3f(.084,.017,-.137)*copper*0.98*dose*(.31+.69*facing);
            let burn=vec3f(.27,.17,.084)*sky*east*copper*1.22*(.53*crown+1.43*temple+.721*lift+.017);
            let shade=vec3f(.381,.437,.511)*hood*1.27*(1.-.397*lift)*(1.-.361*crown);
            let value=vec3f(1.)+field*(amber+burn-shade);
            let tip=updateLocks[i].T.rgb;
            let foot=updateLocks[i].A.rgb;
            let sunward=smoothstep(.236,.793,mill)*(.23+.77*tipLamp.y);
            let silvery=vec3f(.0235,.0173,.0138)*sky*east*temple*sunward*0.94*field;
            let factor=mix(vec3f(1.),value,1.-.51*smoothstep(.29,.64,lum(tip)));
            updateLocks[i].A=vec4f(foot*value,coat);
            updateLocks[i].T=vec4f(tip*factor+silvery,allowance);
        }
        // Diffuse sky return through the short copper coat and pale cheek.
        // Estimate the tint before adding individual specular flecks.
        let forehead=field*(1.-smoothstep(2.87,4.21,side))*
            (1.-smoothstep(3.29,4.79,height));
        let fan=smoothstep(2.36,3.81,side)*(1.-smoothstep(4.83,5.84,side))*
            smoothstep(-4.47,-2.27,q.y)*(1.-smoothstep(-.84,.64,q.y))*
            smoothstep(-4.65,-2.61,q.z)*(1.-smoothstep(1.92,3.61,q.z))*smoothstep(.24,.61,c.b);
        if(forehead+fan>.001){
            let baseLight=updateLocks[i].A.rgb;
            let guardLight=updateLocks[i].T.rgb;
            let dye=mix(baseLight,guardLight,.68)*g.look.x;
            let russet=smoothstep(.123,.426,dye.r-dye.b);
            let narrow=(1.-smoothstep(.79,1.66,side))*(1.-smoothstep(.21,1.26,height));
            let diffuse=(1.-smoothstep(.12,.28,dye.r))*smoothstep(.08,.23,c.r-c.b);
            let tint=mix(vec3f(-.029,.082,.161),vec3f(-.021,.053,.142),narrow)*russet
                    +vec3f(.101,.082,.059)*diffuse*(1.-.84*narrow);
            // The short coat above the eyes reflects less sky than the
            // saddle between them. Follow its curvature in bind space.
            let shaftPoint=q+.54*crease[0]+.36*crease[1];
            let h=dot(shaftPoint.yz,vec2f(.695,-.719));
            let w=abs(shaftPoint.x);
            let upper=smoothstep(1.64,2.35,h);
            let saddle=smoothstep(.04,1.02,h)*(1.-smoothstep(1.42,2.21,h))*
                       (1.-smoothstep(1.52,2.46,w));
            let arch=smoothstep(-1.97,-1.26,h)*(1.-smoothstep(-.62,.48,h))*
                     (1.-smoothstep(.72,1.24,w));
            let ridge=smoothstep(-4.35,-3.33,h)*(1.-smoothstep(-2.5,-1.33,h))*
                      (1.-smoothstep(.81,1.4,w));
            let copperLight=smoothstep(.22,.64,dye.r);
            let browTint=mix(vec3f(.098,.058,-.03),vec3f(-.091,-.122,-.106),smoothstep(.14,.45,dye.r));
            let saddleTint=mix(vec3f(.133,.16,.173),vec3f(.01,.062,.156),copperLight);
            let archTint=mix(vec3f(-.046,-.061,-.071),vec3f(.015,-.064,-.074),copperLight);
            // A paler run down one flank of the ridge. Keep headroom
            // where the shafts are already in full light.
            let streak=smoothstep(.02,.85,-shaftPoint.x);
            let ridgeTint=mix(vec3f(.042,.043,.113)+streak*vec3f(.344,.313,.251),
                              vec3f(.018,.027,.15)+streak*vec3f(.087,.16,.18),smoothstep(.42,.85,dye.r));
            let balance=upper*browTint+saddle*saddleTint+arch*archTint+ridge*ridgeTint;
            let gain=vec3f(1.)+forehead*(tint+balance)+fan*vec3f(.036,.047,.071);
            updateLocks[i].A=vec4f(baseLight*gain,coat);
            updateLocks[i].T=vec4f(guardLight*gain,allowance);
        }
    }
    // At the inner ear attachment the wall shades the base of the
    // longer russet guards, leaving the pale curled lining clear.
    if((skin0==21u || skin0==22u) && g.gaze.w>.5){
        let q=p0-g.base.xyz;
        let amber=smoothstep(.041,.32,c.r-c.b)*(1.-smoothstep(.31,.62,c.b));
        let low=smoothstep(2.56,3.22,q.y)*(1.-smoothstep(4.18,5.47,q.y));
        let foot=low*(1.-smoothstep(3.02,3.94,abs(q.x)))*smoothstep(-5.62,-4.33,q.z);
        let light=updateLocks[i].T.rgb;
        let open=smoothstep(.031,.38,lum(light));
        let warm=foot*amber*smoothstep(.39,.94,lengthCm)*(.41+.59*open);
        let shelter=select(0.533,.128,q.x>0.)*warm;
        let dye=vec3f(1.)-vec3f(.98,.82,.36)*shelter;
        updateLocks[i].A=vec4f(updateLocks[i].A.rgb*dye,coat);
        updateLocks[i].T=vec4f(light*dye,allowance);
    }
    // Recessed undercoat and short, curved guard hairs on the face.
    // Use the fibre's bind coordinates for its group. Light reaches
    // each tip according to the new shaft direction in the posed frame.
    if(g.gaze.w>.5 && (skin0==8u || (skin0>=15u && skin0<=18u))){
        let q=p0-g.base.xyz;
        let x=abs(q.x);
        let t=.695*q.y-.719*q.z;
        let bridge=1.-smoothstep(.75,1.51,x);
        let rise=mix(-1.12,-5.27,bridge);
        let upper=smoothstep(rise-.89,rise,t)*(1.-smoothstep(3.65,5.69,t));
        let mask=upper*smoothstep(-5.43,-3.77,q.z)*(1.-smoothstep(4.26,5.38,x))*
                 smoothstep(.048,.093,lengthCm)*(1.-smoothstep(.58,1.36,lengthCm));
        if(mask>.001){
            let start=updateLocks[i].A.rgb;
            let finish=updateLocks[i].T.rgb;
            let loft=.54*v+.36*b;
            let under=sat(dot(N,loft)/max(.031,lengthCm));
            let wood=smoothstep(.11,.372,lengthCm);
            let exposed=smoothstep(.039,.72,surface);
            let hairLight=gloss(unit(v-b*1.56),V,L,-.122)*far.x*tipLamp.x;
            let satin=gloss(unit(v-b*1.39),V,g.sky[1].L.xyz,.055)*far.y*tipLamp.y;
            // Scattered light along parallel fibres. Adjacent tips catch
            // the same patch of sky, interrupted by slight pigment changes.
            let rootPoint=q+.54*crease[0]+.36*crease[1];
            let coord=vec2f(rootPoint.x,dot(rootPoint.yz,vec2f(.695,-.719)));
            let lane=coord.x-.219*coord.y*clamp(.73*coord.x,-1.,1.);
            let bend=padNoise(vec3f(8.8*lane,4.31*coord.y,3.1*rootPoint.z))-.5;
            let group=padNoise(vec3f(19.42*lane+1.66*bend,6.36*coord.y,6.12*rootPoint.z))-.5;
            let bundleNoise=bend+.69*group;
            let shafts=grain-.5;
            let guardMask=smoothstep(-.32,.63,bundleNoise+.636*shafts+.38*wood);
            let gateLight=(.22+.77*surface+.25*under)*(.54+.46*wood);
            let pale=smoothstep(.073,.47,c.b);
            let taper=smoothstep(.044,.254,c.g);
            let sweep=(.32*lobes+.36*hairLight+.39*satin)*gateLight;
            let sparkle=(.11+3.82*sq(sq(grain)))*(.18+.93*guardMask);
            let pearl=vec3f(1.,.979,.938)*sweep*sparkle*(.061+.023*pale)*taper;
            let shadow=1.-0.42*(.65+.38*exposed)*(1.-.23*guardMask);
            let fleck=clamp((.72*bundleNoise+.29*shafts+.23*under-.051)*0.687,-.57,.85);
            let band=1.+fleck;
            let lift=0.215*(guardMask-.45)*(.47+.53*exposed);
            let rim=vec3f(1.,.943,.864)*0.93*pow(max(0.,4.5*grain-3.55),2.)*
                  (.089+.24*pale)*(.44+.56*nL)*(.37+.63*tipLamp.x)*wood*taper;
            let light=finish*max(.31,band+lift)+pearl*1.49+rim;
            let baseLight=start*shadow*(1.+.68*fleck);
            // At a distance several short hairs share a single pixel.
            // Integrate the light across an entire tuft. Let the pale
            // guard break away from the dark heel once it is resolved.
            let footprint=g.aim.w*magnify(dot(P-g.aim.xyz,V));
            let resolved=smoothstep(0.47,1.76,guidePx+.0073*footprint);
            let detail=mix(mix(0.52,0.24,bridge),1.,resolved);
            let clump=1.-0.026*(1.-resolved)*bridge*mask;
            let value=mask*detail;
            updateLocks[i].A=vec4f(mix(start,baseLight,value),coat);
            updateLocks[i].T=vec4f(mix(finish*clump,light,value),allowance);
        }
    }
    // A broad facial guide can cover several hairs at a close focal
    // distance. Resolve the outer pair only as the lens separates them.
    // The fan is bounded by the same quadratic hull as the lid test.
    if(g.gaze.w>.5 && g.style.z<.5 && guidePx>.64 &&
       (skin0==8u || (skin0>=15u && skin0<=18u))){
        let q=p0-g.base.xyz;
        let cheek=smoothstep(-5.,-1.61,q.z)*(1.-smoothstep(6.35,7.52,q.z))
             *smoothstep(-3.51,-1.64,q.y)*(1.-smoothstep(2.58,4.31,q.y))
             *(1.-smoothstep(5.28,6.18,abs(q.x)));
        let fine=cheek*(1.-smoothstep(1.11,2.36,lengthCm));
        if(fine>.001){
            let start=updateLocks[i].A.rgb;
            let finish=updateLocks[i].T.rgb;
            updateLocks[i].A=vec4f(start,-fine);
            var amount=fine*smoothstep(1.67,2.82,guidePx)*smoothstep(.017,.047,lengthCm);
            if(amount>.001){
                // The corneal shell follows the skull even in a blink.
                // A plane separating the parent from the sphere must also
                // clear both child control polygons at maximum excursion.
                let centre=g.base.xyz+vec3f(2.15839*sign(q.x),-.49292,-.96740);
                let offset=P-vec4f(centre,1.)*joint(8u);
                let dir=unit(offset);
                let clearance=length(offset)+min(0.,min(dot(v,dir),dot(v*.5+b,dir)));
                let sweep=4.16*width+.228*lengthCm+.28*length(b);
                let room=sat((clearance-1.3802-.5*width)/max(.0001,sweep));
                amount*=smoothstep(.057,.31,room);
                if(amount>.001){
                    let light=mix(start,finish,.73);
                    let extra=max(0.,allowance*max(lum(light),.66*light.r)-1.);
                    let thru=1./(1.+.71*extra*extra/(.24+extra));
                    updateLocks[i].T=vec4f(finish*thru,-amount);
                    if(room<1.){updateLocks[i].B=vec4f(b,-room);}
                    updateLocks[i].A=vec4f(start*thru,-fine);
                }
            }
        }
    }
    return true;
}
// A broad strand represents a lock of undercoat or a guard with its
// neighbours. Resolve the outer shafts in model space when the lens
// can separate them. Keep shadows and total projected width tied to
// their common guide and use no camera direction in the offsets.
fn fan(source:Lock,wing:u32)->Lock{
    var lock=source;
    // B.w is usually a gate on the banded shaft colour. A negative
    // value carries the fraction of the fan's safe displacement.
    let span=select(1.,-source.B.w,source.B.w<0.);
    if(source.B.w<0.){lock.B.w=smoothstep(.29,2.92,length(source.D.xyz));}
    let amount=min(1.,-lock.T.w);
    let extra=max(0.,-lock.T.w-1.);
    let key=u32(abs(lock.D.w)*16777216.);
    let salt=hash(key+wing*3749u);
    let g1=f32(salt&255u)*(.00392156862745);
    let g2=f32((salt>>8u)&255u)*(.00392156862745);
    let g3=f32((salt>>16u)&255u)*(.00392156862745);
    let g4=f32(salt>>24u)*(.00392156862745);
    var child=lock;
    child.T.w=0.;
    if(wing==0u){
        child.P.w*=(1.-amount*(.542+.166*g3))*(1.-.37*extra);
        child.T=vec4f(child.T.rgb*(1.+.076*amount*(g4-.35)),0.);
        return child;
    }
    // The bend and tangent share the articulated local frame of the
    // parent. A small phase difference separates the two side curves.
    let t=unit(lock.D.xyz);
    let s=unit(cross(lock.D.xyz,lock.B.xyz));
    let h=cross(s,t);
    let sign=select(-1.,1.,(wing&1u)==0u);
    let width=lock.P.w;
    let size=length(lock.D.xyz);
    let root=width*sign*(.264+.394*g1)*s;
    let step=sign*(width*(.50+2.17*g2)+size*.023*g3);
    let tip=(s*step+h*((g4-.46)*.052*size))*(.66+.88*g1);
    let end=lock.D.xyz*(.773+g3*.235)+tip-root;
    let arch=lock.B.xyz*(.731+.334*g3)+sign*s*(.52-.94*g3)*.082*size;
    let seed=select(1.,-1.,lock.D.w<0.)*fraction(salt);
    let gain=(.723+.425*g4)*(.89+.18*g1);
    let dim=mix(vec3f(.926,1.,1.113),vec3f(1.054,.99,.897),g2);
    child.P=vec4f(lock.P.xyz+root*span,width*(.291+.111*g1)*amount*select(1.-.409*extra,.643*extra,wing>2u));
    child.D=vec4f(mix(lock.D.xyz,end,span),seed);
    child.B=vec4f(mix(lock.B.xyz,arch,span),lock.B.w);
    child.A=vec4f(lock.A.rgb*(.8+.39*g2)*dim,lock.A.w);
    child.T=vec4f(lock.T.rgb*gain*dim,0.);
    return child;
}

struct HairOut{
    @builtin(position) pos:vec4f,
    @location(0) @interpolate(linear,centroid) color:vec4f,
    @location(1) @interpolate(flat) seed:f32,
}
@vertex fn coatVS(@builtin(vertex_index) i:u32,@builtin(instance_index) k:u32)->HairOut{
    let index=drawable[k];
    var v=fibres[index&0x1fffffffu];
    let fibreWeight=sat(-v.T.w);
    if(v.T.w<0.){v=fan(v,index>>29u);}
    if(v.P.w<=0.){return HairOut(vec4f(3.,3.,3.,1.),vec4f(0.),0.);}
    let t=f32(i>>1u)/g.style.w;
    let p=v.P.xyz+v.D.xyz*t+v.B.xyz*(2.*t*(1.-t));
    var clip=project(p);
    let d=camera(v.D.xyz+v.B.xyz*(2.-4.*t)).xy;
    let normal=vec2f(-d.y,d.x)*inverseSqrt(max(.000001,dot(d,d)));
    let raster=g.aim.w*magnify(dot(p-g.aim.xyz,g.Z.xyz));
    // Vary the point where the buried end rises above the undercoat.
    // Keep the full resolved shaft within its original diameter.
    let px=raster*v.P.w;
    let mask=sat(-v.A.w)*smoothstep(1.18,2.24,px);
    let lift=smoothstep(-.024,.227,t);
    let spread=fract(abs(v.D.w)*141.06);
    let rise=mix(.09+.17*spread,1.,lift);
    let detail=rise*(1.-t*t)*(1.-(.02+.14*spread)*t*t);
    let width=px*mix(1.-.925*t*t,detail,mask);
    let footprint=mix(1.27,1.37,g.style.z);
    let thick=max(mix(.82,footprint,sat(v.A.w)),width);
    let signX=select(-1.,1.,(i&1u)==1u);
    let offset=normal*(thick*signX)/g.size.xy;
    clip.x+=offset.x;clip.y+=offset.y;
    let guard=smoothstep(.3,.8,abs(v.D.w))*v.B.w;
    let band=1.+guard*(.14*smoothstep(.33,.65,t)-.23*smoothstep(.73,.99,t));
    // Use one transmission for the whole lock, including both ends.
    // Leave fine striations and colour ratios in the observed pigment.
    var transmission=1.;
    if(v.T.w>0.){
        let shaft=mix(v.A.rgb,v.T.rgb,.73);
        let extra=max(0.,v.T.w*max(lum(shaft),.66*shaft.r)-1.);
        transmission=1./(1.+.71*extra*extra/(.24+extra));
    }
    let c=mix(v.A.rgb,v.T.rgb,t*(1.42-.42*t))*(band*transmission);
    let excess=max(0.,max(c.r,max(c.g,c.b))-.58);
    let value=c/(1.+fibreWeight*.638*excess*excess/(.31+excess));
    return HairOut(clip,vec4f(value,sat(width/thick)),v.D.w);
}
struct HairSample{ @location(0) rgba:vec4f, @builtin(sample_mask) mask:u32 }
@fragment fn coatFS(v:HairOut)->HairSample{
    if(underLeaf(v.pos)){discard;}
    // Dither the last fractional sample of a tapered fibre and rotate the
    // sample pattern for each lock. Write opaque coverage to the linear plate.
    // Keep subpixel coverage tied to the moving fibre in playback.
    let pattern=select(dot(v.pos.xy,vec2f(.376885,.56984)),0.,v.seed<0.);
    let seed=fract(abs(v.seed)*68.193+pattern+g.phase.z*.4385);
    let count=u32(clamp(4.*v.color.w+seed,0.,4.));
    let mask0=(1u<<count)-1u;
    let offset=u32(4.*abs(v.seed))&3u;
    let mask=((mask0<<offset)|(mask0>>(4u-offset)))&15u;
    return HairSample(vec4f(v.color.rgb,lensMark(v.pos.z,true)),mask);
}
@vertex fn screenVS(@builtin(vertex_index) i:u32)->@builtin(position) vec4f{
    return vec4f(select(-1.,3.,i==1u),select(-1.,3.,i==2u),0.,1.);
}
fn shadowEllipse(t:vec2f,c:vec3f,r:vec2f)->f32{
    let v=camera(c-g.aim.xyz);
    let q=(t/magnify(v.z)-v.xy)/r;
    return exp2(-dot(q,q));
}
// Project the softbox and sky onto a gently tilted studio floor. A fourth
// view from underneath captures proximity where the key only sees the back.
const inverseSpan=1./176.;
@group(0) @binding(17) var underside: texture_depth_2d;
@group(0) @binding(18) var writeFloor: texture_storage_2d<rgba8unorm,write>;
@group(0) @binding(19) var readFloor: texture_2d<f32>;
@vertex fn belowVS(@builtin(vertex_index) i:u32)->@builtin(position) vec4f{
    let q=skin[i].P.xyz-g.origin.xyz;
    return vec4f(q.xz*vec2f(2.,-2.)*inverseSpan,.5+q.y*g.origin.w,1.);
}
fn blocker(p:vec3f,k:u32)->f32{
    let v=shadowPoint(p,k);
    let uv=vec2f(.5+v.x,.5-v.y);
    if(any(abs(uv-.5)>vec2f(.5))){return 0.;}
    let depth=textureLoad(distances,vec2i(uv*vec2f(textureDimensions(distances))),i32(k),0);
    if(depth>=1.){return 0.;}
    return max(0.,(.5-v.z-depth)*g.sky[k].L.y/g.origin.w);
}
// Sample the same optical depth field as the coat. Only the lowest few
// centimetres of the soft brush, seat and toes can screen the local fill.
fn floorFur(p:vec3f)->vec2f{
    let co=grid(p);
    let size=vec3f(resolution);
    if(g.counts.y<.5 || any(co<vec3f(.5)) || any(co>size-.5)){return vec2f(0.);}
    let step=vec3f(0.,1.,0.);
    let a=thickness(co+.48*step);
    let b=thickness(co+1.52*step);
    let c=thickness(co+2.84*step);
    let d=thickness(co+4.82*step);
    let e=thickness(co+7.45*step);
    let dark=vec2f(a+.68*b+.43*c+.17*d,.64*(a+b+c+1.73*d+1.53*e));
    return 1.-exp(-dark);
}
@compute @workgroup_size(8,8)
fn spill(@builtin(global_invocation_id) id:vec3u){
    let pixel=vec2i(id.xy);
    let st=(vec2f(id.xy)+.5)/vec2f(textureDimensions(writeFloor));
    let offset=(st-.5)/inverseSpan;
    let limits=vec2f(g.shapes[0].y,g.shapes[1].y);
    let y=clamp(g.sweep.z+dot(offset,g.sweep.xy),min(limits.x,limits.y),max(limits.x,limits.y));
    let p=vec3f(g.origin.x+offset.x,y,g.origin.z+offset.y);
    // WebGPU stores nearest depth along each light direction. Smoothly
    // split the cast by blocker height. The underside supplies skin clearance.
    let d=textureLoad(underside,pixel,0);
    let gap=select(max(0.,(d-.5)/g.origin.w+g.origin.y-y-.42),2048.,d>=1.);
    let h=blocker(p,0u);
    let direct=smoothstep(.04,.37,h);
    let mid=smoothstep(2.6,11.,h);
    let far=smoothstep(13.,31.,h);
    let fur=floorFur(p);
    let near=1.-(1.-exp2(-gap*.71))*(1.-.91*fur.x);
    let contact=1.-(1.-near)*(1.-.51*direct*(1.-mid));
    let close=1.-(1.-exp2(-gap*.105))*(1.-.84*fur.y);
    let floorFill=.66*direct*(mid-far)+.34*close;
    let zenith=.62*exp2(-gap*.029);
    let sky=zenith+.21*smoothstep(.02,.68,blocker(p,1u))+.17*smoothstep(.02,.68,blocker(p,2u));
    textureStore(writeFloor,pixel,vec4f(contact,floorFill,direct*far,sky));
}
// Gaussian widths near .62, 2.9, 9.7 and 11.8 cm. Keep adjoining pairs in
// the core and take slightly wider steps through the low-frequency tail.
fn spread(id:vec2u,direction:vec2f){
    let size=vec2f(textureDimensions(readFloor));
    let uv=(vec2f(id)+.5)/size;
    let axis=direction/size;
    var sum=textureSampleLevel(readFloor,blur,uv,0.);
    var weights=vec4f(1.);
    for(var i=1.5;i<45.;i+=2.){
        let t=max(0.,i-13.);
        let x=i+sq(t)/65.;
        let w=(2.+4.*t/65.)*exp2(-x*x*vec4f(.568,.02595,.00232,.001567));
        sum+=w*(textureSampleLevel(readFloor,blur,uv+x*axis,0.)+textureSampleLevel(readFloor,blur,uv-x*axis,0.));
        weights+=2.*w;
    }
    textureStore(writeFloor,vec2i(id),sum/weights);
}
@compute @workgroup_size(8,8)
fn across(@builtin(global_invocation_id) id:vec3u){spread(id.xy,vec2f(1.,0.));}
@compute @workgroup_size(8,8)
fn along(@builtin(global_invocation_id) id:vec3u){spread(id.xy,vec2f(0.,1.));}
fn floorPair(uv:vec2f,d:vec2f)->vec4f{
    return textureSampleLevel(readFloor,blur,uv-d,0.)+textureSampleLevel(readFloor,blur,uv+d,0.);
}
fn footing(t:vec2f)->vec3f{
    if(g.gaze.w<.5 || g.look.z>.5){return vec3f(1.);}
    let offset=g.X.xyz*t.x+g.Y.xyz*t.y;
    let ray=g.Z.xyz-offset*select(0.,1./max(1.,g.base.w),g.base.w>.1);
    let e=ray.y-dot(ray.xz,g.sweep.xy);
    let cone=sqrt(sq(max(0.,ray.y))+.00023);
    let incidence=.5*(e+sqrt(e*e+.00076));
    if(ray.y<-.06){return vec3f(1.);}
    let r=g.aim.xyz+offset;
    let y=g.sweep.z+dot(r.xz-g.origin.xz,g.sweep.xy);
    // Analytic intersection of the sloped strip between the pairs of feet
    // and its level continuations. Extending the hill would sink the seat.
    let ends=(vec2f(g.shapes[0].y,g.shapes[1].y)-r.y)/cone;
    let depth=clamp((y-r.y)/incidence,min(ends.x,ends.y),max(ends.x,ends.y));
    let hit=(r.xz-g.origin.xz)+ray.xz*depth;
    let uv=hit*inverseSpan+.5;
    var shade=vec3f(0.);
    let edge=max(abs(uv.x-.5),abs(uv.y-.5));
    if(edge<.5){
        // Resolve the contact on the actual support plane first. At a
        // grazing angle the projected return of the large sources also
        // includes the small vertical extent of the studio sweep.
        let coc=.5*g.sweep.w*(g.lens.z-depth)/max(1.,g.lens.w-g.lens.z);
        let width=sqrt(sq(.081)+sq(coc)+sq(.41/(g.aim.w*magnify(depth))));
        let dir=inverseSpan*(g.Y.xz-ray.xz*(g.Y.y/max(.033,e)));
        let c=textureSampleLevel(readFloor,blur,uv,0.);
        let a=width*dir;
        let tight=.375*c+.25*floorPair(uv,a)+.0625*floorPair(uv,2.*a);
        let axis=sqrt(sq(width)+.33)*dir;
        let b=axis*min(1.,.071/max(.001,length(axis)));
        let wide=.3125*c+.234375*floorPair(uv,b)+.09375*floorPair(uv,2.*b)+.015625*floorPair(uv,3.*b);
        let mask=mix(tight,wide,vec4f(0.,.37,1.,1.));
        // Treat key, ambient and contact as separate attenuations. The
        // neutral return of the pale floor lifts the deepest shade slightly.
        let key=vec3f(1.037,.996,.936)*(.66*mask.g+.7*mask.b);
        let sky=vec3f(.944,1.,1.064)*(.78*mask.a);
        let light=(1.-key)*(1.-sky)*exp2(-2.41*mask.r);
        let loss=1.-light;
        let weight=select(1.10,1.,g.style.x==1.);
        shade=loss*weight*(1.-smoothstep(.415,.5,edge))*smoothstep(-.009,.043,ray.y);
    }
    // Contact is sampled separately at each support height to keep a real
    // separation on slopes. Lifting the toes during a step removes pressure.
    var pads=0.;
    let el=abs(ray.y);
    for(var j=0u;j<4u;j++){
        let paw=g.feet[j];
        let v=camera(paw.xyz-g.aim.xyz);
        let q=(t/magnify(v.z)-v.xy)/vec2f(3.4,.78+3.5*el);
        let d=dot(q,q);
        if(d>7.){continue;}
        pads+=.81*exp2(-1.71*d-.93*max(0.,paw.w));
        if(d>2.8){continue;}
        for(var k=0u;k<5u;k++){
            let pad=g.pads[5u*j+k];
            let h=max(0.,pad.y-paw.y);
            let centre=camera(vec3f(pad.x,paw.y,pad.z)-g.aim.xyz);
            let radius=vec2f(pad.w,.119+pad.w*el)+h*.32;
            // Broaden a defocused pressure mark with its pad, conserving
            // integrated density. Convert variance for a base-two Gaussian.
            let mag=magnify(centre.z);
            let coc=.5*g.sweep.w*(g.lens.z-centre.z)/max(1.,g.lens.w-g.lens.z);
            let footprint=sqrt(radius*radius+1.38629*(sq(coc)+sq(.288675/(g.aim.w*mag))));
            let density=radius.x*radius.y/(footprint.x*footprint.y);
            let z=(t/mag-centre.xy)/footprint;
            pads+=3.85*density*exp2(-dot(z,z)-h*3.65);
        }
    }
    let transmission=max(vec3f(.065),1.-shade)*exp2(-pads);
    return mix(vec3f(1.),transmission,smoothstep(-.055,.047,ray.y));
}
// Matte cyclorama. The paper around the feet sees both the key and the
// fill. At grazing angles the sweep curves upward behind the animal.
fn floorLight(t:vec2f,base:vec3f)->vec3f{
    if(g.gaze.w<.5 || g.look.z>.5){return base;}
    let mean=.5*(g.shapes[0].y+g.shapes[1].y);
    let centre=camera(vec3f(g.origin.x,mean,g.origin.z)-g.aim.xyz);
    let q=t/magnify(centre.z)-centre.xy;
    let el=g.Z.y;
    let support=smoothstep(-.039,.093,el);
    let width=sqrt(44.+sq(49.*el));
    let pool=exp2(-sq(q.x/60.)-sq(q.y/width));
    let fill=exp2(-sq(q.x/95.)-sq(q.y/45.))*(1.-smoothstep(-1.,1.65*width,q.y));
    let flux=support*(.64*pool+.56*fill);
    let pine=base+vec3f(.0185,.0210,.0203)*flux;
    let paper=mix(base,vec3f(.956,.938,.883),flux*.40);
    return select(pine,paper,g.style.x==1.);
}
fn background(px:vec2f)->vec3f{
    let uv=px/g.size.xy;
    let plane=(vec2f(uv.x-.5,.5-uv.y)-g.size.zw)*g.size.xy/g.aim.w;
    if(g.woods.x>.5){return woodland(px,plane);}
    let d=(uv-vec2f(.445,.48))*vec2f(min(1.55,g.size.x/g.size.y),1.);
    let halo=exp(-3.56*dot(d,d));
    var c=mix(vec3f(.044,.061,.063),vec3f(.208,.247,.236),halo);
    if(g.style.x==1.){c=mix(vec3f(.749,.741,.701),vec3f(.961,.955,.92),halo);}
    if(g.style.x==2.){return vec3f(0.);}
    if(g.style.x==3.){return linear(vec3f(.063,.82,.166));}
    return floorLight(plane,linear(c))*footing(plane);
}
fn tone(c:vec3f)->vec3f{
    let x=max(vec3f(0.),c*g.look.x);
    let white=.676;
    let y=max(vec3f(0.),x-white);
    return min(vec3f(white),x)+.324*y/(y+.324);
}
struct Output{ @location(0) screen:vec4f, @location(1) accumulation:vec4f }
@fragment fn finishFS(@builtin(position) pos:vec4f)->Output{
    let px=vec2i(pos.xy);
    var current=textureLoad(hdr,px,0);
    // Filter premultiplied sensor coverage exactly as before. Normalise
    // the extra radiance filter to avoid changing the outline.
    let src=unmark(current);
    let strength=(src.a-current.a)/.1875;
    current=src;
    if(g.woods.z>0.||strength>.003){
        let hi=vec2i(g.size.xy)-vec2i(1);
        let h=vec2i(1,0); let v=vec2i(0,1);
        let L=max(px-h,vec2i(0)); let R=min(px+h,hi);
        let U=max(px-v,vec2i(0)); let D=min(px+v,hi);
        let near=unmark(textureLoad(hdr,L,0))+unmark(textureLoad(hdr,R,0))
                +unmark(textureLoad(hdr,U,0))+unmark(textureLoad(hdr,D,0));
        current+=g.woods.z*(near-4.*current);
        if(strength>.003){
            let diag=unmark(textureLoad(hdr,vec2i(L.x,U.y),0))+unmark(textureLoad(hdr,vec2i(R.x,D.y),0))
                    +unmark(textureLoad(hdr,vec2i(L.x,D.y),0))+unmark(textureLoad(hdr,vec2i(R.x,U.y),0));
            let far=unmark(textureLoad(hdr,max(L-h,vec2i(0)),0))+unmark(textureLoad(hdr,min(R+h,hi),0))
                   +unmark(textureLoad(hdr,max(U-v,vec2i(0)),0))+unmark(textureLoad(hdr,min(D+v,hi),0));
            let soft=.15*src+.0975*near+.075*diag+.04*far;
            let coat=soft.rgb*(current.a/max(.01,soft.a));
            current=vec4f(mix(current.rgb,coat,strength),current.a);
        }
    }
    // With a moving camera the woodland and the contact shadow must be
    // sampled at the same shutter instant as the fur. Average exposures in
    // linear light before transfer to the display.
    if(g.woods.y>.5){
        let animal=tone(current.rgb/max(.0001,current.w))*current.w;
        if(g.look.z>.5){
            // Apply the same per-sample shoulder as opaque movies. Carry
            // coverage with linear radiance until the canvas transfer.
            var matte=vec4f(animal,current.w);
            if(g.phase.z>.5){matte=mix(textureLoad(history,px,0),matte,1./(1.+g.phase.z));}
            let straight=matte.rgb/max(.0001,matte.a);
            return Output(vec4f(display(straight)*matte.a,matte.a),matte);
        }
        let combined=animal+background(pos.xy)*(1.-current.w);
        var shutter=vec4f(combined,1.);
        if(g.phase.z>.5){shutter=mix(textureLoad(history,px,0),shutter,1./(1.+g.phase.z));}
        let grain=fract(52.982*fract(dot(pos.xy,vec2f(.06711056,.00583715))))-.5;
        return Output(vec4f(display(shutter.rgb)+grain*select(.0046*g.look.w,0.,g.style.x>=2.),1.),shutter);
    }
    var mean=current;
    if(g.phase.z>.5){mean=mix(textureLoad(history,px,0),current,1./(1.+g.phase.z));}
    let a=mean.a;
    let image=tone(mean.rgb/max(.0001,a))*a;
    let bg=background(pos.xy);
    let grain=fract(52.982*fract(dot(pos.xy,vec2f(.06711056,.00583715))))-.5;
    if(g.look.z>.5){
        let straight=tone(mean.rgb/max(.0001,a));
        return Output(vec4f(display(straight)*a,a),mean);
    }
    let c=display(image+bg*(1.-a))+grain*select(.0046*g.look.w,0.,g.style.x>=2.);
    return Output(vec4f(c,1.),mean);
}
