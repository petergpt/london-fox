// Two-surface distance, piercing count and conservative lower bound for an interval.
// Inputs at the midpoint and endpoints use centimeters and one shared vertex table.
#include <algorithm>
#include <cmath>
#include <vector>
#include <numeric>
using namespace std;
struct P{
  double v[3];
  double operator[](int k)const{return v[k];}
  P operator+(P b)const{return {v[0]+b[0],v[1]+b[1],v[2]+b[2]};}
  P operator-(P b)const{return {v[0]-b[0],v[1]-b[1],v[2]-b[2]};}
  P operator*(double w)const{return {v[0]*w,v[1]*w,v[2]*w};}
  double dot(P b)const{return v[0]*b[0]+v[1]*b[1]+v[2]*b[2];}
  P cross(P b)const{return {v[1]*b[2]-v[2]*b[1],v[2]*b[0]-v[0]*b[2],v[0]*b[1]-v[1]*b[0]};}
  double norm2()const{return dot(*this);}
};
struct Face{int v[3];};
struct Box{
  double lo[3]={1e30,1e30,1e30},hi[3]={-1e30,-1e30,-1e30};
  void add(P p){for(int i=0;i<3;i++){lo[i]=min(lo[i],p[i]);hi[i]=max(hi[i],p[i]);}}
  void add(const Box& b){for(int i=0;i<3;i++){lo[i]=min(lo[i],b.lo[i]);hi[i]=max(hi[i],b.hi[i]);}}
  Box()=default;
  Box(Face f,const P*x0,const P*x1){for(int k:f.v){add(x0[k]);add(x1[k]);}}
  double gap2(const Box& b)const{
    double d=0;
    for(int i=0;i<3;i++){double s=max(0.,max(b.lo[i]-hi[i],lo[i]-b.hi[i]));d+=s*s;}
    return d;
  }
};
struct Contact{
  double d2=1.e60;
  P h{},a{};
  void set(P p,P q){double d=(p-q).norm2(); if(d<d2){d2=d;h=p;a=q;}}
};
struct T{
  P p[3],e[3],n;
  T(Face f,const P*x){
    for(int i=0;i<3;i++)p[i]=x[f.v[i]];
    for(int i=0;i<3;i++)e[i]=p[(i+1)%3]-p[i];
    n=e[0].cross(e[1]);
  }
  bool inside(P x)const{
    for(int i=0;i<3;i++)if(e[i].cross(x-p[i]).dot(n)<0)return false;
    return true;
  }
  bool pierce(P a,P b,P& hit)const{
    double u=(a-p[0]).dot(n),v=(b-p[0]).dot(n);
    if(!((u<0&&v>0)||(v<0&&u>0)))return false;
    hit=a+(b-a)*(u/(u-v));
    return inside(hit);
  }
  P closest(P x)const{
    if(n.norm2()>1e-34&&inside(x))return x-n*((x-p[0]).dot(n)/n.norm2());
    P best{};double lo=1.e60;
    for(int i=0;i<3;i++){
      P r=x-p[i];
      P q=p[i]+e[i]*clamp(e[i].dot(r)/max(e[i].norm2(),1e-34),0.,1.);
      double d=(q-x).norm2();if(d<lo){lo=d;best=q;}
    }
    return best;
  }
  Contact nearest(const T& b)const{
    Contact c;P hit{};
    for(int i=0;i<3;i++)
      if(pierce(b.p[i],b.p[(i+1)%3],hit)||b.pierce(p[i],p[(i+1)%3],hit))return {0.,hit,hit};
    for(int i=0;i<3;i++){
      c.set(closest(b.p[i]),b.p[i]);
      c.set(p[i],b.closest(p[i]));
      for(int j=0;j<3;j++){
        P r=b.p[j]-p[i],v=e[i],w=b.e[j],q=v.cross(w);
        double det=q.norm2();
        if(det<1e-34)continue;
        double u=r.cross(w).dot(q)/det,t=r.cross(v).dot(q)/det;
        if(u>0&&u<1&&t>0&&t<1)c.set(p[i]+v*u,b.p[j]+w*t);
      }
    }
    return c;
  }
};
struct Node{
  Box box;
  int lo,hi,left=-1,right=-1;
};
struct Search{
  const Face* a;
  const P *x0,*x1,*xm;
  vector<Box> boxes;
  vector<Node> nodes;
  vector<int> order;
  double best,lower,pad;
  int count=0,hi=-1,ai=-1;
  P hp{},ap{};
  unsigned char *hm,*am;
  Search(const Face*A,int na,const P*X0,const P*X1,const P*XM,double cap,double pad,unsigned char *HM,unsigned char *AM):
    a(A),x0(X0),x1(X1),xm(XM),boxes(na),order(na),best(cap),lower(cap),pad(pad),hm(HM),am(AM){
    for(int i=0;i<na;i++){boxes[i]=Box(a[i],x0,x1);order[i]=i;}
    nodes.reserve(na*2);
    build(0,na);
  }
  int build(int lo,int hi){
    int ix=int(nodes.size());nodes.emplace_back(); Node& n=nodes[ix];n.lo=lo;n.hi=hi;
    for(int i=lo;i<hi;i++)n.box.add(boxes[order[i]]);
    if(hi-lo>6){
      int k=0;for(int j=1;j<3;j++)if(n.box.hi[j]-n.box.lo[j]>n.box.hi[k]-n.box.lo[k])k=j;
      int mid=(lo+hi)/2;
      nth_element(order.begin()+lo,order.begin()+mid,order.begin()+hi,[&](int i,int j){
        return boxes[i].lo[k]+boxes[i].hi[k]<boxes[j].lo[k]+boxes[j].hi[k];
      });
      n.left=build(lo,mid);n.right=build(mid,hi);
    }
    return ix;
  }
  double projected(Face h,Face arm,const P*x,P n){
    double l=1e30,r=-1e30;
    for(int v:h.v)l=min(l,x[v].dot(n));
    for(int v:arm.v)r=max(r,x[v].dot(n));
    return l-r;
  }
  void visit(int i,Face f,const Box& b,int node){
    const Node& n=nodes[node];
    double r=best+pad+1.e-10;
    if(b.gap2(n.box)>r*r)return;
    if(n.left>=0){visit(i,f,b,n.left);visit(i,f,b,n.right);return;}
    for(int u=n.lo;u<n.hi;u++){
      int j=order[u];double box2=b.gap2(boxes[j]);
      if(box2>r*r) continue;
      if(hm){hm[i]=1;am[j]=1;continue;}
      Contact c=T(f,xm).nearest(T(a[j],xm));
      double d=sqrt(c.d2);
      if(d<1.e-9){count++;d=0;}
      if(d<best){best=d;hi=i;ai=j;hp=c.h;ap=c.a;}
      if(x0==xm){lower=best;continue;}
      if(d==0){lower=0;continue;}
      P axis=(c.h-c.a)*(1./d);
      double projectedGap=min(projected(f,a[j],x0,axis),projected(f,a[j],x1,axis));
      lower=min(lower,max(0.,max(sqrt(box2),projectedGap)-pad));
    }
  }
};
extern "C" void inspect(int nh,const Face*H,int na,const Face*A,const P*x0,const P*x1,const P*xm,
                       double cap,double pad,unsigned char *hm,unsigned char *am,double*out){
  Search s(A,na,x0,x1,xm,cap,pad,hm,am);
  for(int i=0;i<nh;i++)s.visit(i,H[i],Box(H[i],x0,x1),0);
  out[0]=s.best;out[1]=min(s.best,s.lower);out[2]=s.count;out[3]=s.hi;out[4]=s.ai;
  for(int i=0;i<3;i++){out[5+i]=s.hp[i];out[8+i]=s.ap[i];}
}
extern "C" void skin(int n,const P*x,const int*ids,const double*w,const double*T,P*out){
  for(int i=0;i<n;i++){
    P X{};P p=x[i];
    for(int k=i*4;k<i*4+4;k++)if(w[k]){
      const double*m=T+ids[k]*12;
      for(int j=0;j<3;j++,m+=4)X.v[j]+=(m[0]*p[0]+m[1]*p[1]+m[2]*p[2]+m[3])*w[k];
    }
    out[i]=X;
  }
}
