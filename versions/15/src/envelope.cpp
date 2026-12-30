// Dense visibility pass used during inverse fitting. No lighting or colour.
// For each occupied pixel keep the skin binding of a nearby material point,
// so an image boundary residual produces forces on the 3-D deformation graph.
#include "geometry.hpp"
struct FilmGate{
 V shift;
 Mat basis;
 float D,f,cx,cy;
 V operator()(V p)const{
  V q=basis*(p-shift);
  float sc=f/(D-q.z);
  return {cx+q.x*sc-.25f,cy-q.y*sc-.25f,q.z};
 }
};
static Xf skin(const float* j,const Xf* m){
 Xf a=m[(int)j[0]]*j[4];
 for(int i=1;i<4;i++)if(j[4+i]>0)a=a+m[(int)j[i]]*j[4+i];
 return a;
}
extern "C" void envelope(int nv,int nt,int nh,const float* v,const unsigned* tri,const float* hairs,
                   const Xf* pose,const FilmGate* gate,int W,int H,float radius,float* alpha,float* depth,int* owner){
 const FilmGate &film=*gate;
 vector<V> proj(nv);
 for(int i=0;i<nv;i++){
  const float* a=v+i*19;
  proj[i]=film(skin(a+11,pose)*V(a[0],a[1],a[2]));
 }
 for(int k=0;k<nt;k++){
  int i=tri[k*3],j=tri[k*3+1],l=tri[k*3+2];
  V p=proj[i],q=proj[j],r=proj[l];
  int x0=max(0,int(ceilf(min({p.x,q.x,r.x})))),x1=min(W-1,int(floorf(max({p.x,q.x,r.x}))));
  if(x0>x1)continue;
  int y0=max(0,int(ceilf(min({p.y,q.y,r.y})))),y1=min(H-1,int(floorf(max({p.y,q.y,r.y}))));
  if(y0>y1)continue;
  V a=q-p,b=r-p;
  float d=a.x*b.y-b.x*a.y;
  if(fabsf(d)<1.e-8f)continue;
  float fu=b.y/d,fv=-a.y/d,gu=-b.x/d,gv=a.x/d;
  for(int y=y0;y<=y1;y++){
   float u=fu*(x0-p.x)+gu*(y-p.y),z=fv*(x0-p.x)+gv*(y-p.y);
   for(int x=x0;x<=x1;x++,u+=fu,z+=fv){
    if(u<-.00001f||z<-.00001f||u+z>1.00001f)continue;
    float hit=p.z+a.z*u+b.z*z;int index=y*W+x;
    if(hit>depth[index]){
     depth[index]=hit;alpha[index]=1;
     owner[index]=(1-u-z>max(u,z))?i:(u>z?j:l);
    }
   }
  }
 }
 // Mutually occluding hairs have the same total absorption independent
 // of order. Pick a representative handle by weighted reservoir sampling.
 vector<float> mass(W*H,0.f);
 for(int i=0;i<nh;i++){
  const float* h=hairs+25*i;
  Xf m=skin(h+17,pose);
  V n=film.basis*(m.r*V(h[9],h[10],h[11]));
  if(n.z<-.66f)continue;
  V root=m*V(h[0],h[1],h[2]);
  V p=film(root);
  float scale=film.f/(film.D-p.z);
  V e=m.r*V(h[3],h[4],h[5]);
  V b=m.r*V(h[6],h[7],h[8]);
  V d=film(root+e)-p,q=(film(root+(e+b)*.5f)-p)*2-d;
  float span=sqrtf(dot(d,d)+1.45f*dot(q,q));
  if(span<.04f)continue;
  int count=min(96,1+int(span*1.03f));
  float step=1.f/count,wa=radius*scale*h[15]*step;
  for(int a=0;a<count;a++){
   float t=(a+.5f)*step;
   V p1=p+t*d+(2*t*(1-t))*q;
   int x=floorf(p1.x),y=floorf(p1.y);
   if(x<0||y<0||x>=W-1||y>=H-1)continue;
   int index=y*W+x;
   if(min({alpha[index],alpha[index+1],alpha[index+W],alpha[index+W+1]})>.995f)continue;
   V v=d+(2.f-4.f*t)*q;
   float w=wa*sqrtf(v.x*v.x+v.y*v.y)*(1.f-.89f*t*t);
   float u=p1.x-x,s=p1.y-y;
   auto take=[&](int pos,float frac){
    if(alpha[pos]>=.995f||frac<.00003f)return;
    float part=frac*w;
    alpha[pos]=1.f-(1.f-alpha[pos])*max(0.f,1.f-part);
    mass[pos]+=part;
    if(mass[pos]*hashf(uint32_t(i)*47135u+uint32_t(pos)*143u)<=part){
     depth[pos]=p1.z;owner[pos]=nv+i;
    }
   };
   take(index,(1-u)*(1-s));take(index+1,u*(1-s));take(index+W,(1-u)*s);take(index+W+1,u*s);
  }
 }
}
