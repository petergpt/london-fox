#include "geometry.hpp"
#include <cassert>
struct BB {
 V lo=V(1e9),hi=V(-1e9);
 void take(V p){for(int i=0;i<3;i++){lo[i]=min(lo[i],p[i]);hi[i]=max(hi[i],p[i]);}}
 void take(BB b){take(b.lo);take(b.hi);}
 bool near(BB b)const{
  for(int i=0;i<3;i++)if(lo[i]>b.hi[i]||hi[i]<b.lo[i])return false;
  return true;
 }
};
// The doubled edge of the lip closes onto a line. Even disjoint thin
// triangles sharing the same plane can produce a nonzero determinant
// in float. Subtract their stored coordinates in double precision.
struct Edge {
 double x,y,z;
 static Edge make(V p,V q){return {double(q.x)-p.x,double(q.y)-p.y,double(q.z)-p.z};}
 Edge cross(Edge v)const{return {y*v.z-z*v.y,z*v.x-x*v.z,x*v.y-y*v.x};}
 double dot(Edge v)const{return x*v.x+y*v.y+z*v.z;}
};
struct Tri3 {
 V a,b,c;
 BB box()const{BB q;q.take(a);q.take(b);q.take(c);return q;}
 bool seg(V p,V r,V &out) const{
  Edge e=Edge::make(a,b),h=Edge::make(a,c),d=Edge::make(p,r),y=d.cross(h);
  double den=e.dot(y);
  if(den*den<=1.e-26*e.dot(e)*h.dot(h)*d.dot(d))return false;
  Edge q=Edge::make(a,p);
  double s=1./den,u=q.dot(y)*s;
  if(u<0.||u>1.)return false;
  Edge z=q.cross(e);
  double v=z.dot(d)*s;
  if(v<0.||u+v>1.)return false;
  double t=z.dot(h)*s;
  if(t<0.||t>1.)return false;
  // Verify both parameterizations of the same point to a millionth
  // of a model millimetre, also at nearly coplanar contacts.
  double dx=(q.x+d.x*t)-(e.x*u+h.x*v);
  double dy=(q.y+d.y*t)-(e.y*u+h.y*v);
  double dz=(q.z+d.z*t)-(e.z*u+h.z*v);
  if(dx*dx+dy*dy+dz*dz>1.e-14)return false;
  out=p+(r-p)*float(t);return true;
 }
 bool pierce(Tri3 t,V &v)const{
  return seg(t.a,t.b,v)||seg(t.b,t.c,v)||seg(t.c,t.a,v)||
   t.seg(a,b,v)||t.seg(b,c,v)||t.seg(c,a,v);
 }
};
struct Leaf {int id;Tri vx;Tri3 geom;BB box;};
struct Node{BB box;int l=-1,r=-1,lo,hi;};
struct Tree {
 vector<Node> nodes;
 vector<Leaf> leaf;
 vector<int> verts;
 int split(int a,int b,const vector<V>& P){
  Node n;n.lo=a;n.hi=b;
  for(int j=a;j<b;j++){
   auto [x,y,z]=leaf[j].vx;n.box.take(P[x]);n.box.take(P[y]);n.box.take(P[z]);
  }
  int id=nodes.size();nodes.push_back(n);
  if(b-a<=6)return id;
  V d=n.box.hi-n.box.lo;
  int ax=d.x>d.y?(d.x>d.z?0:2):(d.y>d.z?1:2);
  int mid=(a+b)/2;
  auto proj=[&](const Leaf &j){auto [x,y,z]=j.vx;return P[x][ax]+P[y][ax]+P[z][ax];};
  nth_element(leaf.begin()+a,leaf.begin()+mid,leaf.begin()+b,[&](auto& x,auto& y){return proj(x)<proj(y);});
  int l=split(a,mid,P),r=split(mid,b,P);
  nodes[id].l=l;nodes[id].r=r;
  return id;
 }
 void init(vector<V> const &P){
  vector<bool> included(P.size());
  for(auto& j:leaf){auto [x,y,z]=j.vx;included[x]=included[y]=included[z]=true;}
  for(int i=0;i<(int)P.size();i++)if(included[i])verts.push_back(i);
  assert(!leaf.empty());split(0,leaf.size(),P);
 }
 void refresh(const vector<V> &A){
  for(auto &t:leaf){
   auto [x,y,z]=t.vx;
   t.geom={A[x],A[y],A[z]};
   t.box=t.geom.box();
  }
  for(int i=(int)nodes.size()-1;i>=0;--i){
    auto &n=nodes[i];
    if(n.l<0){n.box=leaf[n.lo].box;for(int j=n.lo+1;j<n.hi;j++)n.box.take(leaf[j].box);}
    else{n.box=nodes[n.l].box;n.box.take(nodes[n.r].box);}
  }
 }
};
// Only group 0 changes. Test it against itself and each other surface.
// Omit pairs sharing a vertex. The caller filters welded seam vertices.
struct Sweep {
 Tree t[8];
 vector<V> p;
 float* dst;
 int n,maxn;
 void search(int ta,int i,int tb,int j) {
   auto &a=t[ta],&b=t[tb];auto &f=a.nodes[i],&g=b.nodes[j];
   if(!f.box.near(g.box))return;
   if(g.l>=0&&(f.l<0||(f.hi-f.lo<g.hi-g.lo))){search(ta,i,tb,g.l);search(ta,i,tb,g.r);return;}
   if(f.l>=0){search(ta,f.l,tb,j);search(ta,f.r,tb,j);return;}
   for(int m=f.lo;m<f.hi;m++)for(int r=g.lo;r<g.hi;r++){
     auto &s=a.leaf[m],&h=b.leaf[r];
     if((ta==tb&&s.id>=h.id)||!s.box.near(h.box))continue;
     auto [a0,b0,c0]=s.vx;auto [a1,b1,c1]=h.vx;
     {
       auto same=[](int x,int y){return x==y;};
       if(same(a0,a1)||same(a0,b1)||same(a0,c1)||same(b0,a1)||same(b0,b1)||same(b0,c1)||same(c0,a1)||same(c0,b1)||same(c0,c1))continue;
     }
     V v;
     if(!s.geom.pierce(h.geom,v))continue;
     if(n>=maxn){n++;continue;}
     float* q=dst+7*n++;
     q[0]=ta;q[1]=tb;q[2]=s.id;q[3]=h.id;q[4]=v.x;q[5]=v.y;q[6]=v.z;
   }
 }
};
Sweep active;
extern "C" void set_mesh(int nv,const V* p,int nt,const Tri* tri,const int* kind){
 active=Sweep();
 active.p.assign(p,p+nv);
 for(int i=0;i<nt;i++)if(kind[i]>=0)active.t[kind[i]].leaf.push_back({i,tri[i],{},BB()});
 for(auto &t:active.t)t.init(active.p);
}
extern "C" int collisions(const V* p,int capacity,float* dst){
 auto &a=active;
 copy(p,p+a.p.size(),a.p.begin());
 for(auto &t:a.t)t.refresh(a.p);
 a.n=0;a.maxn=capacity;a.dst=dst;
 for(int j=0;j<8;j++)a.search(0,0,j,0);
 return a.n;
}

// Sample visibility of a reported point against the same subset of skin.
// An open direction here may still be covered by fur or an omitted patch.
static bool hidden(const Tree &t,int i,V start,V end,V inv){
 const Node &n=t.nodes[i];
 float a=0.f,b=1.f;
 for(int k=0;k<3;k++){
  if(inv[k]==0.f){
   if(start[k]<n.box.lo[k]||start[k]>n.box.hi[k])return false;
   continue;
  }
  float p=(n.box.lo[k]-start[k])*inv[k],q=(n.box.hi[k]-start[k])*inv[k];
  a=max(a,min(p,q));b=min(b,max(p,q));
  if(a>b)return false;
 }
 if(n.l>=0)return hidden(t,n.l,start,end,inv)||hidden(t,n.r,start,end,inv);
 V hit;
 for(int j=n.lo;j<n.hi;j++)if(t.leaf[j].geom.seg(start,end,hit))return true;
 return false;
}
extern "C" void occluders(int count,const V* points,int nr,const V* rays,int* dst){
 for(int j=0;j<count;j++)for(int i=0;i<nr;i++){
  const V ray=rays[i];
  V start=points[j]+ray*.001f,end=points[j]+ray*32.f,inv;
  for(int axis=0;axis<3;axis++){
   float t=end[axis]-start[axis];
   inv[axis]=t==0?0.f:1.f/t;
  }
  int group=-1;
  for(int k=0;k<8;k++)if(hidden(active.t[k],0,start,end,inv)){
   group=k;break;
  }
  dst[j*nr+i]=group;
 }
}
