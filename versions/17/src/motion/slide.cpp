// Spatio-temporal tissue solve. A normal system with a full 2x2 block
// at each visible contour match and an optical velocity term between
// keys. Matrices are sparse in skin adjacency and banded in time.
// One worker deliberately. No threading framework or renderer required.
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cassert>
#include <cstring>
#include <cstdio>
using std::vector;
using std::max;
using std::min;
namespace {
struct X {
 float x=0,y=0;
 X operator+(X b) const{return {x+b.x,y+b.y};}
 X operator-(X b) const{return {x-b.x,y-b.y};}
 X operator*(float k) const{return {x*k,y*k};}
 void operator+=(X b){x+=b.x;y+=b.y;}
 void operator-=(X b){x-=b.x;y-=b.y;}
};
inline float dot(X a,X b){return a.x*b.x+a.y*b.y;}
struct Sym{
 float xx=0,xy=0,yy=0;
 X operator*(X b)const{return {xx*b.x+xy*b.y,xy*b.x+yy*b.y};}
 Sym operator*(float b)const{return {b*xx,b*xy,b*yy};}
 void operator+=(Sym b){xx+=b.xx;xy+=b.xy;yy+=b.yy;}
};
struct Edge{int i,j;Sym value;};
struct Iso{int i,j,lag;float w;};
struct Disc{int i,j;float stiffness;};
// Each sample uses at most four bone influences. Index -1 indicates
// a rigid anchor. d is a unit normal or a 2D relative observation.
struct Pixel{int32_t j[4];float w[4];X d;float target,precision;};
static_assert(sizeof(Pixel)==48,"sample format");
struct Cholesky{float root=0,sub=0,low=0;};
using Column=vector<X>;
struct System {
 int n,m,count;
 vector<Sym> block;
 vector<Edge> shape,links;
 vector<Disc> graph;
 vector<Iso> velocity;
 vector<Cholesky> ld;
 Column goal,temp,gather;
 float speed,bend,harmonic;
 vector<Sym> local;
 vector<float> iso;
 vector<int> active;
 void touch(int i){
   if(local[i].xx==0 && local[i].yy==0 && iso[i]==0)active.push_back(i);
 }
 System(int frames,int joints,float s,float a,float h):
   n(frames),m(joints),count(m*n),block(count),ld(count),goal(count),
   temp(count),gather(count),speed(s),bend(a),harmonic(h),local(m*m),iso(m*m){}
 void obs(int countPixels,int k,int l,const Pixel* data){
  // Collapse observations that have the same binding. This also
  // converts millions of strands into a small per-frame stiffness.
  active.clear();
  int base=k*m,end=l*m;
  bool flow=k!=l;
  for(int f=0;f<countPixels;f++){
   auto& r=data[f];
   if(r.precision<=0)continue;
   for(int i=0;i<4;i++){
    int a=r.j[i]; if(a<0||r.w[i]<=0)continue;
    float w=r.w[i]*r.precision;
    if(flow){
     goal[base+a]-=r.d*w;
     goal[end+a]+=r.d*w;
    }else goal[base+a]+=r.d*(w*r.target);
    for(int j=i;j<4;j++){
     int b=r.j[j]; if(b<0||r.w[j]<=0)continue;
     int idx=min(a,b)*m+max(a,b);
     float v=w*r.w[j]*(i!=j&&a==b?2.f:1.f);
     if(v<1.e-10f)continue;
     if(flow){touch(idx);iso[idx]+=v;}
     else if(r.d.x!=0||r.d.y!=0){
      touch(idx);
      local[idx]+=Sym{r.d.x*r.d.x,r.d.x*r.d.y,r.d.y*r.d.y}*v;
     }
    }
   }
  }
  for(int idx:active){
   int a=idx/m,b=idx%m;
   if(flow){
    float q=iso[idx];
    if(q>1e-7){
     velocity.push_back({base+a,base+b,end-base,q});
     if(a==b){
      ld[base+a].root+=q;ld[end+a].root+=q;
      ((l==k+1)?ld[end+a].sub:ld[end+a].low)-=q;
     }
    }
    iso[idx]=0;
   }else{
    if(a==b)block[base+a]+=local[idx];
    else shape.push_back({base+a,base+b,local[idx]});
    local[idx]={};
   }
  }
 }
 void factor(const float* pin,const float* graphWeights,const X* centers,const float* slide,float tension,float shear){
  for(int i=0;i<count;i++){
   float v=pin[i];
   block[i]+={v,0,v};
   ld[i].root+=.5f*(block[i].xx+block[i].yy);
  }
  vector<float> diag(m);
  for(int i=0;i<m;i++)for(int j=0;j<i;j++){
   float q=graphWeights[i*m+j];
   if(q<.0001f)continue;
   graph.push_back({i,j,q});diag[i]+=q;diag[j]+=q;
   for(int k=0;k<n;k++){
    int a=k*m+i,b=k*m+j;
    X r=centers[a]-centers[b];
    float v=dot(r,r)+.68f;
    Sym K=Sym{tension+shear*r.x*r.x/v,shear*r.x*r.y/v,tension+shear*r.y*r.y/v}*q;
    links.push_back({a,b,K});
    float mean=.5f*(K.xx+K.yy);
    ld[a].root+=mean;ld[b].root+=mean;
   }
  }
  for(int i=0;i<count;i++){
   ld[i].root+=harmonic*diag[i%m]*diag[i%m];
   if(i>=m){
    ld[i].root+=speed;ld[i-m].root+=speed;ld[i].sub-=speed;
   }
   if(i>=2*m){
    ld[i].root+=bend;ld[i-m].root+=4*bend;ld[i-2*m].root+=bend;
    ld[i].sub-=2*bend;ld[i-m].sub-=2*bend;ld[i].low+=bend;
   }
  }
  // Cholesky factor of the temporal band for each skin point. Store
  // the inverse diagonal. "sub" addresses t-1 and "low" t-2.
  for(int i=0;i<count;i++){
   Cholesky &p=ld[i];
   if(i>=2*m){p.low*=ld[i-2*m].root;p.sub-=ld[i-m].sub*p.low;}
   if(i>=m)p.sub*=ld[i-m].root;
   p.root=1.f/std::sqrt(max(1.e-6f,p.root-p.low*p.low-p.sub*p.sub));
  }
 }
 void product(const Column& x,Column& y){
  for(int i=0;i<count;i++)y[i]=block[i]*x[i];
  for(const auto& e:shape){y[e.i]+=e.value*x[e.j];y[e.j]+=e.value*x[e.i];}
  for(const auto& e:links){
    X v=e.value*(x[e.i]-x[e.j]);y[e.i]+=v;y[e.j]-=v;
  }
  for(const auto& e:velocity){
   int a=e.i,b=e.j,t=e.lag;
   X v=(x[b]-x[b+t])*e.w;
   y[a]+=v;y[a+t]-=v;
   if(a!=b){v=(x[a]-x[a+t])*e.w;y[b]+=v;y[b+t]-=v;}
  }
  for(int i=m;i<count;i++){
   X v=(x[i]-x[i-m])*speed;
   y[i]+=v;y[i-m]-=v;
  }
  for(int i=m;i<count-m;i++){
   X v=(x[i-m]+x[i+m]-x[i]*2.f)*bend;
   y[i-m]+=v;y[i+m]+=v;y[i]-=v*2.f;
  }
  if(harmonic>0){
   std::fill(temp.begin(),temp.end(),X{});
   for(int k=0;k<n;k++){
    int offset=k*m;
    for(auto& e:graph){
      int i=offset+e.i,j=offset+e.j;
      X v=(x[i]-x[j])*e.stiffness;
      temp[i]+=v;temp[j]-=v;
    }
    for(auto& e:graph){
      int i=offset+e.i,j=offset+e.j;
      X v=(temp[i]-temp[j])*(harmonic*e.stiffness);
      y[i]+=v;y[j]-=v;
    }
   }
  }
 }
 double ip(const Column& a,const Column& b)const{
  double sum=0;
  for(int i=0;i<count;i++)sum+=dot(a[i],b[i]);
  return sum;
 }
 void precondition(const Column& u,Column& v){
  for(int i=0;i<count;i++){
   X a=u[i];
   if(i>=m)a-=v[i-m]*ld[i].sub;
   if(i>=2*m)a-=v[i-2*m]*ld[i].low;
   v[i]=a*ld[i].root;
  }
  for(int i=count-1;i>=0;i--){
   X a=v[i];
   if(i+m<count)a-=v[i+m]*ld[i+m].sub;
   if(i+2*m<count)a-=v[i+2*m]*ld[i+2*m].low;
   v[i]=a*ld[i].root;
  }
 }
 float solve(X* xout,int steps,float stop){
  Column r=goal,z(count),x(count),d(count),q(count);
  precondition(r,z);d=z;
  double v=ip(r,z);
  if(v<1.e-16)return 0;
  double scale=v;
  for(int step=0;step<steps;step++){
   product(d,q);
   double denom=ip(d,q);
   if(denom<=0)return -1;
   float alpha=float(v/denom);
   for(int i=0;i<count;i++){x[i]+=d[i]*alpha;r[i]-=q[i]*alpha;}
   precondition(r,z);
   double next=ip(r,z);
   float h=float(next/v);v=next;
   if(v<stop*stop*scale)break;
   for(int i=0;i<count;i++)d[i]=z[i]+d[i]*h;
  }
  std::copy(x.begin(),x.end(),xout);
  return std::sqrt(float(v/scale));
 }
};
}
extern "C" {
void* start_slide(int n,int m,float speed,float bend,float smooth){
 if(n<=0||m<=0)return nullptr;
 return new System(n,m,speed,bend,smooth);
}
int slide_observe(System* p,int count,int k,int l,const Pixel* data){
 if(k<0||l<k||l-k>2||l>=p->n)return -1;
 for(int t=0;t<count;t++)for(int j:data[t].j)if(j>=p->m)return -2;
 p->obs(count,k,l,data);
 return 0;
}
float slide_solve(System* p,const float* pin,const float* adjacency,const X* centers,const float* reserved,
 float tension,float shear,int steps,float tolerance,X* out){
 p->factor(pin,adjacency,centers,reserved,tension,shear);
 return p->solve(out,steps,tolerance);
}
void slide_close(System* p){delete p;}
}

