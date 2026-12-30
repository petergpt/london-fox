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
struct Tri3 {
 V a,b,c;
 BB box()const{BB q;q.take(a);q.take(b);q.take(c);return q;}
 bool seg(V p,V r,V &out) const{
  V e=b-a,h=c-a,d=r-p,y=cross(d,h);
  float den=dot(e,y);
  if(abs(den)<1e-12f)return false;
  V q=p-a;
  float s=1.f/den, u=dot(q,y)*s;
  if(u<0.f||u>1.f)return false;
  V z=cross(q,e);
  float v=dot(z,d)*s;
  if(v<0.f||u+v>1.f)return false;
  float t=dot(z,h)*s;
  if(t<0.f||t>1.f)return false;
  out=p+d*t;return true;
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
