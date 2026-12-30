#pragma once
#include "coat.hpp"
// Root and all lengths in centimetres on the neutral animal.
namespace roan21 {
// Short anisotropic waves at the outer surface group adjoining guards.
// Each fades out after two or three flecks, offset from the next row.
float flecks(V q,V across,V along,V n){
 const float pitch=.257f;
 V p=q/pitch;
 int x=floorf(p.x),y=floorf(p.y),z=floorf(p.z);
 float sum=0.f,weight=.09f;
 for(int k=z-1;k<=z+1;k++)for(int j=y-1;j<=y+1;j++)for(int i=x-1;i<=x+1;i++){
  uint32_t h=hash32(i*376453u+j*545243u+k*257389u+273689);
  V v=V(i,j,k)+V(.11f)+V(hashf(h),hashf(h+1),hashf(h+2))*.78f-p;
  float u=dot(v,across),a=dot(v,along),b=dot(v,n);
  float distance=1.71f*u*u+1.43f*a*a+2.32f*b*b;
  if(distance>4.f)continue;
  float phase=(u+(.74f*hashf(h+4)-.37f)*a)*pitch*(3.52f+2.03f*hashf(h+5));
  float w=expf(-distance)-.01831564f;
  sum+=w*cosf(tau*(phase+hashf(h+3)));
  weight+=w*w;
 }
 return sum/sqrtf(weight);
}
void refine(Strand& h){
 const V p=h.root,n=h.n;
 const float x=fabsf(p.x),y=p.y,z=p.z,s=sgn(p.x);
 if(y<=17.25f||y>=37.7f||z<=-22.6f||z>=11.5f||x<=1.55f)return;
 for(int k=0;k<4;k++)if(h.skin.w[k]>0){
  auto j=h.skin.j[k];
  if((j>=Skull&&j<=EarTipR)||(j>=Brush0&&j<=NasalBridge))return;
 }
 // Free guards along the outer haunch. Keep the socket and all
 // brush-bound hairs entirely outside this treatment.
 if(x>5.42f&&z<-15.32f){
  float rim=smooth(5.42f,5.94f,x)*smooth(-22.6f,-20.61f,z)*smooth(-15.32f,-18.68f,z);
  rim*=smooth(20.1f,25.95f,y)*smooth(36.f,33.33f,y)*smooth(.74f,.99f,h.ao);
  float plume=noise(24.63f*p)+.17f*noise(2.9f*p);
  float fly=rim*smooth(.255f,.789f,plume);
  if(fly>.001f){
   V v=proj(h.delta,n);
   h.delta+=n*(.479f*fly)+v*(.096f*fly);
   h.bow+=n*(.045f*fly)+cross(n,v)*(.192f*fly*noise(9.63f*p));
   h.width*=1.f-.145f*fly;
  }
 }
 float hip=smooth(-4.1f,-11.1f,z),thigh=hip*smooth(31.25f,27.4f,y);
 float side=smooth(1.55f,3.7f,x)*smooth(-.12f,.40f,n.x*s);
 float cover=side*smooth(-18.f,-15.6f,z)*smooth(11.5f,6.3f,z);
 cover*=smooth(22.1f-4.85f*hip,25.1f-4.86f*hip,y)*smooth(37.7f,35.5f,y);
 if(cover<.001f)return;
 V along=proj(h.delta,n);
 float span=len(along);
 if(span<.075f)return;
 V dir=along/span;
 float rise=dot(h.delta,n);
 float guard=smooth(.77f,1.022f,h.ao)*smooth(.18f,.64f,span);
 float right=float(p.x<0);
 float high=smooth(27.4f,33.2f,y);
 // Evaluate the colour cluster on the upper part of the shaft, where
 // the wool opens. Across each fibre the light and dark tufts alternate.
 V outer=p+proj(.679f*h.delta+.376f*h.bow,n);
 V across=cross(n,dir);
 Guide small=cell(outer,.153f,dir);
 Guide lock=cell(outer,.312f,dir);
 float curl=noise(1.52f*p);
 V rear=norm(proj(V(0,0,-1),n)),down=cross(n,rear)*(-s);
 float ridgeAngle=bell((z+10.4f)/4.33f)*bell((y-31.1f)/2.68f);
 float slope=32.f+38.f*thigh-52.f*right*ridgeAngle;
 slope+=50.f*smooth(-11.f,-15.f,z)*bell((y-30.2f)/2.42f);
 float r=rad*slope;
 V flow=norm(.65f*(rear*cosf(r)+down*sinf(r))+.35f*dir);
 // The upper locks overlap on a shell about half a centimetre from
 // the skin. Wavy tips share a mark even when their follicles diverge.
 V shell=p+.637f*h.delta+.402f*h.bow;
 float bars=flecks(shell,cross(n,flow),flow,n);
 float a=noise(outer*6.45f);
 float v=a-.37f*noise(6.45f*(outer+.147f*across))-.37f*noise(6.45f*(outer-.147f*across));
 float grain=noise(29.23f*p);
 float key=clamp(.37f*small.pm(213)+.37f*v+.17f*lock.pm(716)+.057f*grain+.951f*bars,-1.f,1.f);
 // A line of cool silver tips runs forward and down from the high hip.
 // A second, narrow patch folds back above the stifle.
 float ridge=29.39f-.376f*max(z,-14.8f)+.28f*max(z,0.f)-.55f*(1.f-right);
 float grey=bell((y+.45f*curl-ridge)/(3.78f-.38f*hip))*smooth(10.f,1.f,z);
 float fall=bell((z+14.53f+.46f*curl-.19f*(y-29.5f))/1.24f)*bell((y-28.3f)/3.35f);
 float scallop=bell((z+12.71f-.24f*(y-28.3f)+.21f*curl)/1.41f)*bell((y-28.74f)/2.16f);
 float hem=bell((z+5.63f)/3.28f)*bell((y-26.34f)/1.82f);
 float frost=clamp1(.19f+.86f*grey+.75f*fall);
 float pallor=smooth(119.f,194.f,h.c.y);
 float soot=smooth(129.f,56.f,h.c.y);
 float central=smooth(-14.f,-8.f,z)*smooth(8.f,1.f,z)*bell((y-29.47f)/2.98f);
 float low=smooth(24.41f,20.8f,y);
 float area=.359f+.641f*right;
 float flank=smooth(-13.5f,-7.f,z)*smooth(9.f,4.f,z);
 float lip=bell((y-30.4f)/2.2f)*bell((z+15.45f)/1.84f);
 float trim=bell((y-23.7f)/2.f)*bell((z+13.7f)/2.4f);
 float amount=cover*clamp(.536f+.443f*hip+.288f*high-.111f*low-.393f*central-.266f*trim,.15f,.98f)*area;
 float accent=clamp1(1.f-.175f*lip-.11f*high-.066f*central);
 float line=key+(.204f+.27f*(1.f-high))*(pallor-soot)+.20f*lock.pm(46);
 float pale=smooth(.133f+.149f*high,.533f+.082f*high,line);
 float dark=smooth(-.067f,-.51f,line);
 float cream=max(frost,.68f*smooth(28.f,24.2f,y)*hip);
 V ivory=mix(V(253,197,148),V(251,241,229),cream);
 V ash=mix(V(93,43,20),V(45,27,22),cream);
 V c=mix(h.c,ivory,amount*pale*accent);
 c=mix(c,ash,amount*dark);
 float q=outer.z+13.05f+.498f*(outer.y-27.71f)+.26f*curl+.145f*lock.pm(601);
 float bend=sq(q/.94f)+sq((outer.y-27.79f)/1.55f);
 float hinge=bell(.81f*bend)*(.723f-.18f*pale+.117f*small.pm(36));
 float sweep=bell((q+1.53f)/.91f)*bell((outer.y-28.8f)/2.47f);
 float flame=bell((q-1.24f)/1.5f)*bell((outer.y-28.65f)/2.31f);
 c=mix(c,V(234,235,229),cover*right*max(.12f*fall,.74f*sweep)*pale);
 c=mix(c,V(230,137,81),cover*right*flame*(.438f-.27f*dark));
 c=mix(c,V(244,191,148),cover*.49f*hem*(1.f-pallor));
 c=mix(c,V(42,27,18),cover*right*max(.12f*scallop,hinge));
 float seam=bell((y-29.1f)/1.24f)*bell((z+15.21f)/1.51f);
 float light=bell((y-31.67f)/2.63f)*bell((z+11.37f)/1.11f);
 c*=1.f-cover*(.053f*hip*(1.f-thigh)+.032f*low+.024f*flank*central+right*(.068f*seam-.076f*light));
 h.c=capped(c);
 // The body retains the combed direction in its tangent plane.
 float surface=smooth(.13f,.47f,rise);
 float packet=guard*surface*max(pale,dark);
 float bud=smooth(-.23f,.67f,small.pm(38)+.41f*grain);
 float bundle=.775f+packet*(.57f+.866f*bud);
 h.width=mix(h.width,min(.067f,bundle*h.width),amount);
 float stray=guard*smooth(.62f,.889f,grain+.124f*lock.pm(836));
 float extent=.075f*small.pm(52)+.048f*lock.pm(47)-.087f*surface;
 float l=1.f+extent*amount+.224f*stray*cover;
 float lift=amount*(.049f*small.pm(711)+.103f*packet-.043f)+cover*.242f*stray;
 float limit=min(rise,dot(n,h.delta+2.f*h.bow)/1.34f);
 float add=max(-max(0.f,limit-.064f),lift);
 h.delta+=along*(l-1.f)+n*add;
 h.bow+=proj(h.bow,n)*(l-1.f)+n*(.17f*add)+across*(.054f*amount*grain*span);
}
}
