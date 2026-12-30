#pragma once
#include "coat.hpp"

// Neutral centimetres from the midpoint of the eyes. Keep the dental
// shelf, inner lip and whisker rows clear of these outer folds.
namespace lip27 {
V shift(V p,bool jaw){
 float x=fabsf(p.x),y=p.y,z=p.z;
 if(jaw){
  // At closure the upper canine rests immediately inside the
  // bulge around (1.34,-5.53,5.44). Taper to it from both sides.
  float seat=bell((z-5.42f)/.675f)*smooth(.735f,1.23f,x);
  float advance=smooth(5.51f,7.19f,z);
  float under=smooth(-4.78f+.275f*advance,-5.59f+.665f*advance,y)
             *smooth(3.84f,5.02f,z)*smooth(7.245f,7.02f,z);
  float lift=.059f*bell((z-5.19f)/.875f)+.121f*bell((z-7.12f)/.56f);
  return under*(1-seat)*V(-.009f*p.x*bell((z-5.87f)/.73f),lift,-.031f*advance);
 }
 float under=smooth(-4.00f,-4.43f,y);
 float muzzle=smooth(4.92f,5.89f,z)*smooth(1.789f,1.954f,x);
 float fold=smooth(.24f,1.03f,z)*smooth(2.81f,1.51f,z)*smooth(2.546f,2.779f,x);
 float side=bell((z-4.08f)/.946f)*smooth(2.04f,2.227f,x)*smooth(3.22f,3.77f,z);
 return under*V(-.042f*sgn(p.x)*side,.056f*muzzle-.136f*fold,.043f*side);
}
struct Surface{
 V step,normal;
 Surface(V p,V n,bool jaw){
  step=shift(p,jaw);
  normal=n;
  if(len2(step)<1.e-15f)return;
  // Transport authored normals through the local Jacobian.
  auto d=[&](V u){return u+(shift(p+u*.003f,jaw)-shift(p-u*.003f,jaw))/.006f;};
  V x=d({1,0,0}),y=d({0,1,0}),z=d({0,0,1});
  normal=norm(cross(y,z)*n.x+cross(z,x)*n.y+cross(x,y)*n.z);
 }
};
void roll(V p,bool jaw,V& c,float& ao){
 float x=fabsf(p.x),y=p.y,z=p.z;
 if(jaw){
  // A slim cream guard fringe over the warmer chin.
  float pad=smooth(5.71f,6.49f,z);
  float front=smooth(6.19f,7.32f,z)*smooth(1.27f,.62f,x);
  float chin=smooth(-4.67f+.23f*pad,-5.31f+.66f*pad,y)*pad;
  float throat=smooth(2.61f,3.54f,z)*smooth(5.58f,4.49f,z)*bell((y+5.18f)/.43f);
  float corner=smooth(.16f,1.16f,x)*bell((z-5.29f)/.87f)*smooth(-4.89f,-5.53f,y);
  float bib=front*smooth(-4.41f,-4.76f,y)*(.36f+.64f*smooth(-.72f,.23f,p.x));
  c=mix(c,V(172,143,123)*(1.f+.053f*noise(p*7.84f)),.46f*chin*(1-.83f*front));
  c=mix(c,V(228,220,202),.52f*corner);
  c=mix(c,V(204,186,168),.19f*bib);
  ao=min(1.f,ao*(1.f-.073f*chin-.067f*throat+.163f*corner+.203f*bib));
 }else{
  float seam=smooth(5.69f,6.86f,z)*smooth(7.71f,7.25f,z)
            *smooth(-3.85f,-4.32f,y)*smooth(.35f,.90f,x);
  float fold=smooth(6.96f,7.43f,z)*smooth(7.72f,7.55f,z)*smooth(-4.13f,-4.40f,y)*smooth(1.f,.37f,x);
  ao=min(1.f,ao*(1.f-.18f*seam+.14f*fold));
 }
}
// Reattach hairs to actual triangles. The inner lining stays still, so
// evaluating the continuous field at a root could detach it at the seam.
struct Offset{V step,turn;};
// A root stays on its source triangle as either lip changes contour.
// Slice in model depth, then interpolate the displacement and normal.
struct Attachment {
 const vector<Offset>& offsets;
 V eyes;
 array<vector<Tri>,86> rows;
 static int row(float z){return clamp(int(z*10.f),0,85);}
 V base(int i)const{return pts[i].p-offsets[i].step-eyes;}
 Attachment(const vector<Offset>& d,V e):offsets(d),eyes(e){
  for(Tri t:tris){
   if(len2(offsets[t.a].step)+len2(offsets[t.b].step)+len2(offsets[t.c].step)<1.e-16f)continue;
   float a=base(t.a).z,b=base(t.b).z,c=base(t.c).z;
   int hi=row(max({a,b,c})+.0001f);
   for(int i=row(min({a,b,c})-.0001f);i<=hi;i++)rows[i].push_back(t);
  }
 }
 Offset operator()(V p)const{
  Offset out;
  float limit=1.e-8f;
  for(Tri t:rows[row(p.z)]){
   V a=base(t.a),b=base(t.b),c=base(t.c),e=b-a,g=c-a,q=p-a;
   V n=cross(e,g);
   float den=len2(n),dist=sq(dot(q,n));
   if(den<1.e-15f||dist>=limit*den)continue;
   float v=dot(cross(q,g),n)/den,w=dot(cross(e,q),n)/den,u=1.f-v-w;
   if(min({u,v,w})<-.0002f)continue;
   limit=dist/den;
   const auto &A=offsets[t.a],&B=offsets[t.b],&C=offsets[t.c];
   out={A.step*u+B.step*v+C.step*w,A.turn*u+B.turn*v+C.turn*w};
  }
  return out;
 }
};
void finish(V eyes){
 vector<Offset> offsets(pts.size());
 for(const auto& ch:charts){
  bool jaw=ch.name=="Mandible";
  if(!jaw&&ch.name!="Mask")continue;
  for(int i=ch.start;i<ch.start+(ch.u+1)*(ch.v+1);i++){
   Point& a=pts[i];V p=a.p-eyes;
   if(p.y> -3.78f||p.z<.21f||a.part==Interior)continue;
   Surface s(p,a.n,jaw);
   offsets[i]={s.step,s.normal-a.n};
   a.p+=s.step;a.n=s.normal;
   roll(p,jaw,a.c,a.ao);
  }
  if(jaw){
   // Between the canine sockets and the centre seam the soft rim
   // narrows quickly. Keep its rolling crest above the incisors.
   int m=ch.u+1;
   for(int j=1;j<ch.v;j++)for(int i=1;i<ch.u;i++){
    int k=ch.start+i+m*j;
    V p=pts[k].p-eyes;
    if(p.z<=6.188f)continue;
    float t=abs(2.f*i/ch.u-1.f),front=smooth(6.628f,6.848f,p.z);
    // Leave the mobile canine sheath in place through the last wipe.
    float below=smooth(-4.15f,-4.51f,p.y);
    float zone=smooth(6.188f,6.58f,p.z)*smooth(7.265f,7.071f,p.z);
    float side=smooth(0.194f+.093f*front,0.453f+.102f*front,t);
    float compression=0.137f*zone*side*below;
    float move=-p.x*compression*(1.f-0.470f*smooth(.67f,.99f,t));
    pts[k].p.x+=move;
    offsets[k].step.x+=move;
   }
   // Use the same vertex offsets and normal corrections for the coat.
   for(int j=1;j<ch.v;j++)for(int i=1;i<ch.u;i++){
    int k=ch.start+i+m*j;
    if(pts[k].p.z<=eyes.z+6.12f||abs(offsets[k].step.x)<.00001f)continue;
    V n=cross(pts[k+m].p-pts[k-m].p,pts[k+1].p-pts[k-1].p);
    if(len2(n)<1.e-12f)continue;
    n=norm(n);
    offsets[k].turn+=n-pts[k].n;
    pts[k].n=n;
   }
  }
 }
 Attachment attach(offsets,eyes);
 for(auto& h:fur){
  if(h.root.z<eyes.z+.156f||h.root.y>eyes.y-3.71f||fabsf(h.root.x)>3.8f)continue;
  int j=h.skin.j[0];
  bool jaw=j==Jaw||j==LowerLip||j==BuccalL||j==BuccalR;
  if(!jaw&&j!=Skull&&j!=LipL&&j!=LipR)continue;
  // Groom roots start 0.13 mm below the skin.
  V p=h.root-eyes+.013f*h.n;
  Offset d=attach(p);
  if(len2(d.step)>0.f){
   V n=norm(h.n+d.turn);
   h.root+=d.step+.013f*(h.n-n);
   h.n=n;
  }
  roll(p,jaw,h.c,h.ao);
  if(jaw){
   float tuft=smooth(4.44f,5.43f,p.z)*smooth(-4.36f,-4.95f,p.y);
   float corner=bell((p.z-5.13f)/.69f)*smooth(.89f,1.33f,abs(p.x))*smooth(-5.12f,-5.38f,p.y);
   float tip=smooth(5.96f,7.07f,p.z)*smooth(-4.29f,-4.69f,p.y);
   h.delta*=1-.32f*tuft-.18f*tip;
   h.delta.z-=tip*.029f;
   h.delta+=corner*V(.018f*sgn(p.x),.024f,-.132f);
   h.bow+=corner*V(.017f*sgn(p.x),-.025f,-.028f);
   h.bow*=1-.17f*tuft;
  }else{
   // Let the short margin curl down with a variable length.
   float edge=smooth(.32f,1.28f,p.z)*smooth(4.13f,2.06f,p.z)*smooth(2.15f,2.56f,abs(p.x));
   float flank=smooth(1.91f,2.98f,p.z)*smooth(6.65f,5.31f,p.z)
              *smooth(1.66f,1.98f,abs(p.x))*smooth(-3.95f,-4.42f,p.y);
   float hook=edge*smooth(-3.83f,-4.29f,p.y)+1.28f*flank;
   float hem=smooth(6.0f,6.88f,p.z)*smooth(7.72f,7.46f,p.z)*smooth(-3.94f,-4.31f,p.y);
   h.delta+=hem*V(.010f*sgn(p.x),-.022f-.043f*noise(p*17.3f),-.011f);
   h.delta.y-=hook*(.078f+.052f*noise(p*7.5f)+.047f*noise(p*28.6f));
   h.delta.z-=hook*.038f;
   h.bow+=hook*V(.028f*sgn(p.x),-.034f,.047f);
  }
 }
}
}
