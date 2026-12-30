// Smooth the deformation gradient without adding vertex influences.
// Each edge has a target: moving its midpoint with the two endpoint
// weight sets should give the same answer in representative poses.
// Keep the simplex constraints and the original support at every update.
#include <algorithm>
#include <vector>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <array>
using namespace std;
using V = float __attribute__((vector_size(16)));
struct M {V row[4]{};};
struct Edge {int to;M cross;};
static inline float sum4(V v){return (v[0]+v[1])+(v[2]+v[3]);}
static inline float dot4(V a,V b){return sum4(a*b);}
static inline V mul(const M& a,V v) {
 return V{dot4(a.row[0],v),dot4(a.row[1],v),dot4(a.row[2],v),dot4(a.row[3],v)};
}
static inline V packed(float const* x){return V{x[0],x[1],x[2],1.f};}
static inline V transform(float const *m,V p){
 V r{0,0,0,0};
 for(int d=0;d<3;d++){
  V row;memcpy(&row,m+d*4,16);
  r[d]=dot4(row,p);
 }
 return r;
}
static inline V local(const M& A,V b,int all){
 // Solve the reduced system in the current active set.
 int ids[4],m=0;
 for(int i=0;i<4;i++)if(all&(1<<i))ids[m++]=i;
 V z{};
 for(;m>1;--m){
  int last=m-1,l=ids[last];
  // a_i = w_i, w_l = 1 - sum(a_i) for i != l.
  V y[3]{};
  for(int i=0;i<last;i++){
   int u=ids[i];
   V d=A.row[u]-A.row[l];
   for(int k=0;k<last;k++)y[i][k]=d[ids[k]]-d[l];
   y[i][3]=b[u]-b[l]-d[l];
  }
  for(int i=0;i<last;i++){
   y[i]=y[i]*(1.f/max(y[i][i],1.e-9f));
   for(int j=i+1;j<last;j++)y[j]-=y[i]*y[j][i];
  }
  float rem=1,lo=0;int drop=-1;
  for(int i=last-1;i>=0;i--){
   float x=y[i][3];
   for(int j=i+1;j<last;j++)x-=y[i][j]*z[ids[j]];
   z[ids[i]]=x;rem-=x;
   if(x<lo){lo=x;drop=i;}
  }
  z[l]=rem;
  if(rem<lo)drop=last;
  if(drop<0)return z;
  z[ids[drop]]=0;swap(ids[drop],ids[last]);
 }
 z[ids[0]]=1;
 return z;
}
extern "C" void bindrelax(int n,int triangles,int frames,int joints,
 const float *pos,const int *tri,const uint8_t *ids,float *weights,
 const float *poses,int steps,float stiffness){
 vector<int> index(n+1),mask(n);
 vector<V> W(n),target(n);
 vector<M> diag(n);
 vector<Edge> graph(3*triangles);
 for(int i=0;i<3*triangles;i++)index[tri[i]+1]++;
 for(int i=1;i<=n;i++)index[i]+=index[i-1];
 auto curr=index;
 for(int i=0;i<n;i++){
  memcpy(&W[i],weights+i*4,16);
  mask[i]=0;
  for(int j=0;j<4;j++)if(W[i][j]>0.f)mask[i]|=1<<j;
  for(int j=0;j<4;j++)diag[i].row[j][j]=stiffness;
  target[i]=stiffness*W[i];
 }
 for(int t=0;t<3*triangles;t+=3)for(int e=0;e<3;e++){
  int i=tri[t+e],j=tri[t+(e+1)%3];
  if(i>=j)continue; // closed orientable surface
  auto &ij=graph[curr[i]++],&ji=graph[curr[j]++];
  ij.to=j;ji.to=i;
  if(mask[i]==1&&mask[j]==1)continue;
  V u=packed(pos+3*i),v=packed(pos+3*j),mid=.5f*(u+v);
  float c=.032f/max(.009f,dot4(u-v,u-v))/frames;
  M ai{},aj{},ab{};
  for(int f=0;f<frames;f++){
   auto p=poses+12*joints*f;
   V a[4],b[4];
   V origin=transform(p+12*ids[4*i],mid);
   for(int k=0;k<4;k++){
    a[k]=transform(p+12*ids[4*i+k],mid)-origin;
    b[k]=transform(p+12*ids[4*j+k],mid)-origin;
   }
   for(int k=0;k<4;k++)for(int l=0;l<4;l++){
    ai.row[k][l]+=dot4(a[k],a[l]);
    aj.row[k][l]+=dot4(b[k],b[l]);
    ab.row[k][l]+=dot4(a[k],b[l]);
   }
  }
  for(int k=0;k<4;k++){
   diag[i].row[k]+=ai.row[k]*c;
   diag[j].row[k]+=aj.row[k]*c;
   ij.cross.row[k]=ab.row[k]*c;
   for(int l=0;l<4;l++)ji.cross.row[k][l]=ab.row[l][k]*c;
  }
 }
 for(int i=0;i<n;i++)if(curr[i]!=index[i+1]){fprintf(stderr,"invalid half edges\n");return;}
 for(int it=0;it<steps;it++)for(int a=0;a<n;a++){
  int i=it%2?a:n-1-a;
  if(mask[i]==1)continue;
  V r=target[i];
  for(int l=index[i];l<index[i+1];l++){
   auto &e=graph[l];
   r+=mul(e.cross,W[e.to]);
  }
  W[i]=local(diag[i],r,mask[i]);
 }
 memcpy(weights,W.data(),n*16);
}
