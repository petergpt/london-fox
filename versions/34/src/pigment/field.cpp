// Project a scalar measurement onto a spatially varying 16-term basis.
// Coupled trilinear least squares, robust weights, block-Jacobi preconditioning.
// Array order [x,y,z,basis], with z contiguous in voxel space.
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>
#include <numeric>
#include <cstdio>
#include <cassert>
using namespace std;
namespace {
constexpr int B=16;
struct Vec {
 float x[B];
 void add(float w,const Vec& a){for(int j=0;j<B;j++)x[j]+=w*a.x[j];}
 float dot(const Vec& v)const{float t=0;for(int j=0;j<B;j++)t+=x[j]*v.x[j];return t;}
};
struct Metric {
 Vec m[B];
 void add(float w,const Vec& x){for(int j=0;j<B;j++)m[j].add(w*x.x[j],x);}
 // L lower triangular, store reciprocals on the diagonal.
 void factor(const Vec& prior){
  for(int j=0;j<B;j++){
   float* r=m[j].x;
   for(int k=0;k<j;k++){
    const float* s=m[k].x;
    float z=r[k];
    for(int l=0;l<k;l++)z-=s[l]*r[l];
    r[k]=z*s[k];
   }
   float z=r[j]+prior.x[j];
   for(int k=0;k<j;k++)z-=r[k]*r[k];
   r[j]=1.f/sqrtf(max(z,1.e-7f));
  }
 }
 Vec solve(Vec v)const{
  for(int j=0;j<B;j++){
   const float* r=m[j].x;
   float z=v.x[j];
   for(int k=0;k<j;k++)z-=r[k]*v.x[k];
   v.x[j]=z*r[j];
  }
  for(int j=B-1;j>=0;j--){
   const float* r=m[j].x;
   v.x[j]*=r[j];
   float q=v.x[j];
   for(int k=0;k<j;k++)v.x[k]-=r[k]*q;
  }
  return v;
 }
};
struct Grid {
 int d[3],bias[8],total;
 Grid(const int* dim){
  d[0]=dim[1]*dim[2];d[1]=dim[2];d[2]=1;
  total=d[0]*dim[0];
  for(int k=0;k<8;k++)bias[k]=(k&4?d[0]:0)+(k&2?d[1]:0)+(k&1);
 }
 int place(const int* dim,float pitch,const float* origin,const float* xyz,float* f)const{
  float a[3][2];
  int i=0;
  for(int k=0;k<3;k++){
   float z=(xyz[k]-origin[k])/pitch;
   if(z<0||z>=dim[k]-1)return -1;
   int j=int(z);i+=j*d[k];
   a[k][1]=z-j;a[k][0]=1-a[k][1];
  }
  for(int k=0;k<8;k++)f[k]=a[0][k>>2]*a[1][(k>>1)&1]*a[2][k&1];
  return i;
 }
};
struct Fit {
 int cell,frame;
 float f[8];
 float y,w,g;
 Vec x;
};
struct Link {
 int a,b;
};
using Mat=vector<Vec>;
double dot(const Mat& a,const Mat& b){
 double r=0;
 for(size_t i=0;i<a.size();i++)r+=a[i].dot(b[i]);
 return r;
}
}
extern "C" int project(int n,const float* p,const int* key,const Vec* x,const float* y,const float* w,
                 const int* dim,const float* zero,float pitch,float huber,float saturation,
                 const Vec* ridge,const Vec* laplace,float density,int repeats,int iters,Vec* out){
 Grid grid(dim);
 vector<int> index(grid.total,-1),cells;
 vector<Fit> samples;
 samples.reserve(n);
 for(int i=0;i<n;i++)if(w[i]>0.f){
  Fit s{};
  s.cell=grid.place(dim,pitch,zero,p+3*i,s.f);
  if(s.cell<0)continue;
  for(int j:grid.bias)if(index[s.cell+j]<0){
    index[s.cell+j]=(int)cells.size();cells.push_back(s.cell+j);
  }
  s.frame=key[i];s.w=w[i];s.y=y[i];s.x=x[i];
  samples.push_back(s);
 }
 int count=int(cells.size());
 if(!count)return 0;
 // Limit the influence from a single large observation at one angle.
 vector<float> frameMass(count);
 for(int i=0;i<(int)samples.size();){
  int j=i;
  while(j<(int)samples.size()&&samples[j].frame==samples[i].frame){
   auto& s=samples[j++];
   for(int k=0;k<8;k++)frameMass[index[s.cell+grid.bias[k]]]+=s.f[k]*s.w;
  }
  for(int a=i;a<j;a++){
   auto& s=samples[a];float u=0;
   for(int k=0;k<8;k++)u+=s.f[k]*frameMass[index[s.cell+grid.bias[k]]];
   s.w*=1.f/sqrtf(1+u*u/(saturation*saturation));
  }
  for(int a=i;a<j;a++)for(int off:grid.bias)frameMass[index[samples[a].cell+off]]=0;
  i=j;
 }
 // Sort measurements into the cells they occupy. Work with one small
 // group of eight vertices at a time in both forward and reverse products.
 vector<int> bin(grid.total+1,0);
 for(auto& s:samples)bin[s.cell+1]++;
 partial_sum(bin.begin(),bin.end(),bin.begin());
 vector<Fit> sorted(samples.size());
 for(auto& s:samples)sorted[bin[s.cell]++]=s;
 samples.clear();samples.shrink_to_fit();
 vector<int> starts;
 for(int i=0;i<(int)sorted.size();i++)if(!i||sorted[i].cell!=sorted[i-1].cell)starts.push_back(i);
 starts.push_back((int)sorted.size());
 vector<array<int,8>> ids;
 for(size_t s=0;s+1<starts.size();s++){
  int i=sorted[starts[s]].cell;
  array<int,8> v;
  for(int k=0;k<8;k++)v[k]=index[i+grid.bias[k]];
  ids.push_back(v);
 }
 vector<Link> edges;
 vector<int> degree(count);
 for(int i=0;i<count;i++)for(int t=0;t<3;t++){
  int c=cells[i];
  if((c/grid.d[t])%dim[t]==dim[t]-1)continue;
  int j=index[c+grid.d[t]];
  if(j>=0){edges.push_back({i,j});degree[i]++;degree[j]++;}
 }

 Mat estimate(count),coeff(count),d(count),r(count),z(count),h(count),rhs(count);
 vector<Metric> local(count);
 auto apply=[&](const Mat& a,Mat& dest){
  for(int i=0;i<count;i++)for(int k=0;k<B;k++)dest[i].x[k]=coeff[i].x[k]*a[i].x[k];
  for(auto e:edges)for(int k=0;k<B;k++){
   float v=(a[e.a].x[k]-a[e.b].x[k])*laplace->x[k];
   dest[e.a].x[k]+=v;
   dest[e.b].x[k]-=v;
  }
  for(size_t s=0;s<ids.size();s++){
   Vec corner[8],inc[8]{};
   for(int k=0;k<8;k++)corner[k]=a[ids[s][k]];
   for(int i=starts[s];i<starts[s+1];i++){
    auto& u=sorted[i];
    Vec point{};
    for(int k=0;k<8;k++)point.add(u.f[k],corner[k]);
    float value=point.dot(u.x)*u.g;
    for(int k=0;k<8;k++)inc[k].add(value*u.f[k],u.x);
   }
   for(int k=0;k<8;k++)dest[ids[s][k]].add(1,inc[k]);
  }
 };
 auto precondition=[&](){
  for(int j=0;j<count;j++)z[j]=local[j].solve(r[j]);
  return dot(z,r);
 };
 for(int pass=0;pass<repeats;pass++){
  fill(local.begin(),local.end(),Metric{});
  fill(rhs.begin(),rhs.end(),Vec{});
  vector<float> mass(count);
  for(size_t s=0;s<ids.size();s++){
   Vec corner[8];
   for(int k=0;k<8;k++)corner[k]=estimate[ids[s][k]];
   for(int i=starts[s];i<starts[s+1];i++){
    auto& u=sorted[i];
    Vec point{};
    for(int k=0;k<8;k++)point.add(u.f[k],corner[k]);
    float t=(u.y-point.dot(u.x))/huber;
    u.g=u.w/sqrtf(1+t*t);
    for(int k=0;k<8;k++){
     float v=u.g*u.f[k];
     int j=ids[s][k];
     rhs[j].add(v*u.y,u.x);
     mass[j]+=v*u.f[k];
     local[j].add(v*u.f[k],u.x);
    }
   }
  }
  for(int j=0;j<count;j++){
   Vec diag{};
   for(int k=0;k<B;k++){
    coeff[j].x[k]=ridge->x[k]*(1+density*mass[j]);
    diag.x[k]=coeff[j].x[k]+degree[j]*laplace->x[k];
   }
   local[j].factor(diag);
  }
  r=rhs;
  if(pass){
   apply(estimate,h);
   for(int j=0;j<count;j++)r[j].add(-1,h[j]);
  }
  double num=precondition(),initial=num;
  d=z;
  int rep=0;
  while(rep<iters&&num>max(1.e-13,initial*1.e-6)){
   apply(d,h);
   double denom=dot(h,d);
   if(denom<1.e-16)break;
   double alpha=num/denom;
   for(int j=0;j<count;j++){
     estimate[j].add(float(alpha),d[j]);
     r[j].add(float(-alpha),h[j]);
   }
   double next=precondition();
   for(int j=0;j<count;j++)for(int k=0;k<B;k++)
      d[j].x[k]=z[j].x[k]+float(next/num)*d[j].x[k];
   num=next;rep++;
  }
  fprintf(stderr,"round %d · %d cells · %d directions · normal residual %.6g\n",
          pass+1,count,rep,sqrt(num/max(1.e-16,initial)));
 }
 for(int j=0;j<count;j++)out[cells[j]]=estimate[j];
 return count;
}
