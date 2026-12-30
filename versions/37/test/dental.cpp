// Single-thread numerical checks. A separate immutable dental tree for each
// handle. Only the tongue positions and the moving tree are refreshed.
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
struct Leaf {int id;Tri vx;Tri3 geom[2];BB box;};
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
 void refresh(const vector<V> &A,const vector<V>& B,bool fixed){
  for(auto &t:leaf){
   auto [x,y,z]=t.vx;
   t.geom[0]={A[x],A[y],A[z]};
   t.box=t.geom[0].box();
   if(!fixed){
    t.geom[1]={B[x],B[y],B[z]};
    t.box.take(t.geom[1].box());
   }
  }
  for(int i=(int)nodes.size()-1;i>=0;--i){
    auto &n=nodes[i];
    if(n.l<0){n.box=leaf[n.lo].box;for(int j=n.lo+1;j<n.hi;j++)n.box.take(leaf[j].box);}
    else{n.box=nodes[n.l].box;n.box.take(nodes[n.r].box);}
  }
 }
};
// 0 tongue, 1 upper enamel, 2 lower enamel, 3 gum, 4 upper lip, 5 chin and lining, 6 nose.
struct Sweep {
 Tree t[2];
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
     if(!s.box.near(h.box))continue;
     V v;
     if(!s.geom[0].pierce(h.geom[0],v))continue;
     if(n>=maxn){n++;continue;}
     float* q=dst+7*n++;
     q[0]=ta;q[1]=tb;q[2]=s.id;q[3]=h.id;q[4]=v.x;q[5]=v.y;q[6]=v.z;
   }
 }
};

extern "C" void* dental_new(int nv, const V* p, int nt, const Tri* tri,int tongueFaces) {
  auto a=new Sweep;
  a->p.assign(p,p+nv);
  for(int i=0;i<nt;i++)a->t[i<tongueFaces?0:1].leaf.push_back({i,tri[i],{}, {}});
  for(auto& t:a->t){t.init(a->p);t.refresh(a->p,a->p,true);}
  return a;
}
extern "C" void dental_destroy(Sweep*a){delete a;}
extern "C" int dental_hits(Sweep*a,int n,const V* xyz,int capacity,float* out) {
  copy(xyz,xyz+n,a->p.begin());
  a->t[0].refresh(a->p,a->p,true);
  a->dst=out;a->n=0;a->maxn=capacity;
  a->search(0,0,1,0);
  return a->n;
}
float boxdist(const BB& b,V p) {
  float w=0;
  for(int j=0;j<3;j++){
    float x=max({0.f,b.lo[j]-p[j],p[j]-b.hi[j]});w+=x*x;
  }
  return w;
}
// Orthogonal projection onto a triangle, falling back to the nearest
// point on one of its bounding edges when the projection lies outside.
V edge(V p,V a,V u) {
  float t=dot(p-a,u)/max(len2(u),1.e-18f);
  return a+u*clamp(t,0.f,1.f);
}
V nearest(V p,const Tri3& t,V u,V v,V n) {
  V d=p-t.a;
  float z=len2(n);
  float a=dot(cross(d,v),n),b=dot(cross(u,d),n);
  if(z>1.e-18f && min(a,b)>=0.f && a+b<=z)return t.a+u*(a/z)+v*(b/z);
  V q=edge(p,t.a,u),r=edge(p,t.a,v),s=edge(p,t.b,t.c-t.b);
  if(len2(p-r)<len2(p-q))q=r;
  if(len2(p-s)<len2(p-q))q=s;
  return q;
}
struct Nearest{
  V p,delta{};
  float best,orientation=1;
  int id=-1;
  void test(const Tree&tree,int i,float distance) {
    if(distance>=best)return;
    const auto& b=tree.nodes[i];
    if(b.l<0){
      for(int k=b.lo;k<b.hi;k++){
        auto& h=tree.leaf[k];
        if(boxdist(h.box,p)>=best)continue;
        auto& f=h.geom[0];V u=f.b-f.a,v=f.c-f.a,n=cross(u,v);
        V r=p-nearest(p,f,u,v,n);
        float e=len2(r);
        if(e<best){best=e;orientation=dot(r,n)<0?-1.f:1.f;delta=r;id=h.id;}
      }
    }else{
      float l=boxdist(tree.nodes[b.l].box,p),r=boxdist(tree.nodes[b.r].box,p);
      if(l<r){test(tree,b.l,l);test(tree,b.r,r);}
      else{test(tree,b.r,r);test(tree,b.l,l);}
    }
  }
};
extern "C" void dental_nearest(Sweep*a,int n,const V* xyz,float limit,float* out) {
  const auto& fixed=a->t[1];
  for(int i=0;i<n;i++){
    Nearest q{xyz[i],{},limit*limit};
    q.test(fixed,0,0.f);
    *out++=q.orientation*sqrtf(q.best);
    *out++=float(q.id);
    *out++=q.delta.x;*out++=q.delta.y;*out++=q.delta.z;
  }
}
