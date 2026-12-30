#pragma once
#include "coat.hpp"
#include "eyelight.hpp"
#include <png.h>
void pngwrite(string path,const vector<uint8_t> &rgb,int w,int h,int channels=3){
 png_image image{};image.version=PNG_IMAGE_VERSION;
 image.width=w;image.height=h;image.format=channels==3?PNG_FORMAT_RGB:PNG_FORMAT_RGBA;
 if(!png_image_write_to_file(&image,path.c_str(),0,rgb.data(),0,NULL))throw runtime_error(image.message);
}
struct Camera{
 int W,H;float scale;V target;Mat view;
 float D=0,cx=0,cy=0;
 V pos(V v) const{
  V p=view*(v-target);
  if(D>0){
   float a=scale*D/(D-p.z);
   return {cx+p.x*a,cy-p.y*a,p.z*scale};
  }
  return V(W*.5f+p.x*scale,H*.5f-p.y*scale,p.z*scale);
 }
};
struct Hit{V c,n;float depth=-1e6f,ao=.99,alpha=0;int part=0;};
struct Projected{V v,n,color;};
struct Film{
 Camera cam; vector<Hit> pixels;
 Film(Camera cam):cam(cam),pixels(cam.W*cam.H){}
 void mesh(const Pose &pose){
  vector<Projected> screen;
  screen.reserve(pts.size());
  // Preserve the same oral pigment relationships in the CPU review camera.
  auto head=pose[Skull]; auto local=head.r.transpose();
  auto turn=[](Mat a, Mat b){auto m=a.transpose()*b;return 3.f-m.x.x-m.y.y-m.z.z;};
  const float jawTurn=turn(head.r,pose[Jaw].r);
  const float bend=turn(head.r,pose[TongueTip].r);
  const float tipRoll=turn(pose[Jaw].r,pose[TongueTip].r);
  const float wide=smooth(.025f,.36f,jawTurn);
  const float up=(head.r*V(0,.741f,.671f)).y;
  const float lifted=smooth(.409f,.744f,up);
  const float gap=smooth(1.19f,1.74f,jawTurn);
  const float vault=.094f+.631f*gap*(1.f-smooth(.45f,.61f,up))+
    1.177f*lifted*(1.f-.916f*smooth(.86f,1.68f,tipRoll));
  const float fan=smooth(.81f,1.49f,bend)*(1.f-smooth(.033f,.094f,jawTurn));
  for(auto &p:pts){
   Xf m=p.skin(pose);
   V q=m*p.p;
   int j=p.skin.j[0];
   V color=auricle::skylight(p.c,j,m,pose);
   if(jointCount>LowerArcade&&(p.part==Teeth||p.part==Tongue||p.part==Interior)){
    // The standalone portrait mesh uses an eye-centred rest frame.
    const V centre=p.p.y>18.f?V(0,36.3f,36.41f):V();
    float z=p.p.z-centre.z;
    if((p.part==Teeth||p.part==Tongue)&&(j==UpperArcade||j==LowerArcade)){
     bool low=j==LowerArcade;
     float front=smooth(4.67f,6.46f,z);
     float open=low?mix(vault,.775f+.215f*lifted,front):.17f+.69f*lifted+.13f*gap;
     float entry=mix(low?.111f:.045f,open,wide)*(.469f+.531f*smooth(-.84f,2.77f,z));
     if(p.part==Teeth)color=color*mix(V(1.09f,.93f,.91f),V(1),smooth(.072f,.49f,entry))*sqrtf(entry);
     else color*=sqrtf(.1f+.57f*entry);
    }else if(p.part==Tongue&&((j==Jaw&&p.skin.j[1]==TongueBase)||j==TongueBase||j==TongueMid||j==TongueTip)){
     V b=local*(q-head*centre);
     float spread=fan*smooth(7.32f,7.92f,b.z)*smooth(.38f,.78f,abs(p.p.x));
     q+=m.r.x*(.25f*spread*p.p.x);
     float out=smooth(5.44f,7.5f,b.z)*(1.f-smooth(.06f,.26f,jawTurn));
     float blade=smooth(-.33f,3.8f,z);
     float access=mix(.146f+.223f*blade,1.f,lifted)*(.75f+.25f*blade);
     float curl=lifted*smooth(2.26f,4.68f,z)*smooth(.29f,.94f,pose[TongueTip].r.y.y)*smooth(.21f,.87f,tipRoll);
     V resting=(color+V(24,8,8)*blade)*sqrtf(access)+V(26,63,66)*curl;
     V rolling=color*(.56f+.58f*smooth(-3.97f,-1.69f,b.y))+V(0,24,23)*smooth(-2.81f,-1.64f,b.y);
     color=mix(resting,rolling,out);
    }else if(p.part==Interior&&j==Jaw){
     color=mix(color,V(29,21,18),smooth(7.008f,7.342f,z)*(1.f-smooth(.035f,.24f,jawTurn)));
    }
   }
   screen.push_back({cam.pos(q),norm(cam.view*(m.r*p.n)),color});
  }
  for(auto [a,b,c]:tris){
   auto [p,n,ca]=screen[a];auto [q,h,cb]=screen[b];auto [r,k,cc]=screen[c];V u=q-p,v=r-p;
   float d=u.x*v.y-u.y*v.x;
   if(abs(d)<.000001f)continue;
   int l=max(0,int(ceilf(min({p.x,q.x,r.x})))), m=min(cam.W-1,int(floorf(max({p.x,q.x,r.x}))));
   int t=max(0,int(ceilf(min({p.y,q.y,r.y})))), y1=min(cam.H-1,int(floorf(max({p.y,q.y,r.y}))));
   float dx=v.y/d,dy=-v.x/d,bx=-u.y/d,by=u.x/d;
   for(int y=t;y<=y1;y++){
    float e=dx*(l-p.x)+dy*(y-p.y),f=bx*(l-p.x)+by*(y-p.y);
    for(int x=l;x<=m;x++,e+=dx,f+=bx){
     if(e<-.0001f||f<-.0001f||e+f>1.0001f)continue;
     float z=p.z+e*u.z+f*v.z;
     auto& hit=pixels[y*cam.W+x];if(z<hit.depth)continue;
     float g=1-e-f;
     hit.alpha=1;hit.depth=z;hit.c=ca*g+cb*e+cc*f;
     hit.ao=pts[a].ao*g+pts[b].ao*e+pts[c].ao*f;
     hit.n=norm(n*g+h*e+k*f);if(hit.n.z<0)hit.n=-hit.n;
     hit.part=pts[a].part;
    }
   }
  }
 }
 V light(V c,V n,float ao,int part) const{
  V l=norm(V(-.71f,.82f,.61f)),h=norm(l+V(0,0,1));
  float a=dot(n,l),b=clamp1(dot(n,h));
  float edge=sq(1-n.z);
  float diff=.776f+.265f*a+.054f*n.y+.138f*edge;
  V col=c*(V(diff)+V(.028f,.007f,-.013f)*a)*ao;
  if(part==Leather&&ao<.98f)return noseGloss(col,n,ao,cam.scale,cam.view);
  if(part==Cornea)return eyeGloss(col,n,cam.scale,cam.view);
  if(part==Teeth){
    float ray=powf(b,122.f)+.46f*powf(clamp1(dot(n,norm(V(.21f,.37f,1)))),205.f);
    col+=V(61,68,76)*(ray*smooth(48,227,c.x));
  }
  if(part==Leather||part==Rim||part==Tongue){
    V R=refl({0,0,1},n);
    float e=part==Leather?.54f:.27f;
    float shine=powf(b,36);
    float env=(smooth(.12f,.65f,R.y)*smooth(.94f,.65f,R.y))*(.62f+.38f*smooth(.64f,-.61f,R.x));
    col+=V(.89f,.96f,1)*(31*shine+35*env+16*edge)*e;
    col+=V(.94f,.985f,1)*e*(154*powf(b,253)+56*powf(clamp1(dot(n,norm(V(.23f,.18f,1)))),630));
    if(part==Leather){
     V a=norm(V(-.12f,.194f,1.f)),b1=norm(V(.094f,.137f,1.f));
     float sun=dot(a,n),halo=clamp1(dot(n,norm(V(-.33f,.35f,.94f))));
     V cast=V(.88f,.94f,1.f);
     float window=smooth(.052f,-.005f,fabsf(n.y-.174f))*smooth(.28f,.04f,fabsf(n.x+.031f));
     float varnish=.95f*smooth(.22f,.59f,ao);
     if(part==Leather){
      col+=V(.73f,.87f,.93f)*(21*smooth(-.05f,.48f,n.y)+138*powf(clamp1(dot(n,norm(V(-.55f,.24f,1)))),38.f));
     }
     col+=cast*(211*powf(clamp1(sun),932)+83*powf(clamp1(dot(b1,n)),1400)+45*powf(halo,18)+56*window)*varnish;
     col+=V(9,14,16)*smooth(.0f,.4f,n.y);
    }
  }
  return col;
 }
 void shade(){
  // Local contact and diffuse occlusion measured against the continuous coat
  // surface, before integrating the individually groomed guard hairs.
  for(int y=0;y<cam.H;y++)for(int x=0;x<cam.W;x++){
   auto &p=pixels[y*cam.W+x];
   if(p.depth<-1.e5f)continue;
   float occ=0;
   uint32_t k=hash32(y*cam.W+x);
   float phi=tau*hashf(k);
   float c=cosf(phi),s=sinf(phi);
   constexpr int taps=14;
   for(int j=0;j<taps;j++){
    float r=cam.scale*(.07f+4.3f*sq((j+hashf(k+j))/taps));
    int u=int(r*c),v=int(r*s);
    float tmp=-.737369f*c-.67549f*s;s=.67549f*c-.737369f*s;c=tmp;
    if(x+u<0||x+u>=cam.W||y+v<0||y+v>=cam.H)continue;
    float dz=pixels[(y+v)*cam.W+x+u].depth-p.depth;
    V d(float(u),float(-v),dz);
    float lenD=len(d);
    occ+=clamp1(dot(p.n,d)/max(.01f,lenD)-.04f)*smooth(6.f,.15f,lenD/cam.scale);
   }
   p.ao*=1.f-1.05f*occ/taps;
   p.c=light(p.c,p.n,p.ao,p.part);
   if(p.part==Coat)p.c*=.89f;
  }
 }
 // Rasterise in screen space with fractional pixel coverage. A line follows
 // a quadratic in 3-D, with a smoothly thinning section from root to tip.
 void strandLine(V a,V b,float wa,float wb,V ca,V cb){
  V d=b-a;
  bool alongX=fabsf(d.x)>fabsf(d.y);
  int i=alongX?0:1,j=1-i;
  if(fabsf(d[i])<.001f)return;
  int x0=max(0,int(ceilf(min(a[i],b[i])))),x1=min((alongX?cam.W:cam.H)-1,int(floorf(max(a[i],b[i]))));
  float f=1.f/d[i],slope=d[j]*f,r=sqrtf(1+slope*slope)*.5f;
  for(int x=x0;x<=x1;x++){
   float t=(float(x)-a[i])*f;
   float y=a[j]+t*d[j],z=a.z+t*d.z;
   float w=mix(wa,wb,t)*r;
   V c=mix(ca,cb,t);
   int lo=max(0,int(ceilf(y-w-.5f))),hi=min((alongX?cam.H:cam.W)-1,int(floorf(y+w+.5f)));
   for(int yy=lo;yy<=hi;yy++){
    auto &p=pixels[alongX?yy*cam.W+x:x*cam.W+yy];
    if(z<p.depth-.014f*cam.scale)continue;
    float aalpha=min(min(1.f,w*2),.5f+w-fabsf(y-yy));
    if(aalpha<=0)continue;
    if(p.depth<-1.e5f)p.c=ground(alongX?x:yy,alongX?yy:x);
    p.c=mix(p.c,c,aalpha);
    p.alpha+=(1-p.alpha)*aalpha;
    if(aalpha>.19f || p.depth<-1.e5f)p.depth=z;
   }
  }
 }
 V ground(int x,int y) const{
  return mix(V(27,34,37),V(60,73,72),clamp1(1-sq(x/float(cam.W)-.42f)*1.8f-sq(y/float(cam.H)-.51f)*1.9f));
 }
 void strands(const Pose &pose){
  V lightDir=norm(V(-.71f,.82f,.61f));
  for(auto &h:fur){
   Xf m=h.skin(pose);
   V p=cam.pos(m*h.root),n=norm(cam.view*(m.r*h.n));
   if(n.z<-.66f)continue;
   V span=cam.view*(m.r*h.delta),bend=cam.view*(m.r*h.bow);
   V dir=norm(span);
   float l=dot(n,lightDir),back=powf(clamp1(.78f-n.z),2.f);
   V c=light(auricle::skylight(h.c,h.skin.j[0],m,pose),n,h.ao,Coat);
   V spec=V(17,14,10)*powf(max(0.f,1-sq(dot(dir,norm(lightDir+V(0,0,1))))),7.f)*(.5f+.5f*l);
   c+=spec+V(35,28,18)*back;
   float scale=cam.scale;
   if(cam.D>0){
    scale*=cam.D/(cam.D-p.z/scale);
    span=cam.pos(m*(h.root+h.delta))-p;
    bend=2.f*(cam.pos(m*(h.root+(h.delta+h.bow)*.5f))-p)-span;
   }else{
    span*=scale;bend*=scale;span.y*=-1;bend.y*=-1;
   }
   float width=h.width*scale*powf(groomQuality,-.4f);
   V prev=p;
   int seg=clamp(1+int(sqrtf(len(bend)*1.07f)),2,7);
   for(int j=1;j<=seg;j++){
    float a=(j-1.f)/seg,b=float(j)/seg;
    V q=p+span*b+bend*(2*b*(1-b));
    strandLine(prev,q,width*(1-.89f*a*a),width*(1-.89f*b*b),c*(.69f+.47f*a),c*(.69f+.47f*b));
    prev=q;
   }
  }
 }
 void draw(const Pose &pose){mesh(pose);shade();strands(pose);}
 void write(string path,int aa=2,bool alpha=false){
  int w=cam.W/aa,h=cam.H/aa;
  int stride=alpha?4:3;
  vector<uint8_t> rgb(w*h*stride);
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){
   V col{};float coverage=0;
   for(int i=0;i<aa;i++)for(int j=0;j<aa;j++){
    auto &hit=pixels[(y*aa+j)*cam.W+x*aa+i];
    coverage+=hit.alpha;
    if(hit.depth<-1.e5f){
     col+=ground(x*aa,y*aa);
    }else col+=hit.c;
   }
   col=capped(col/(aa*aa));
   for(int i=0;i<3;i++)rgb[stride*(y*w+x)+i]=uint8_t(col[i]+.5f);
   if(alpha)rgb[stride*(y*w+x)+3]=uint8_t(255*clamp1(coverage/(aa*aa))+.5f);
  }
  pngwrite(path,rgb,w,h,stride);
 }
};
