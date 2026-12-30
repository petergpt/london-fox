// Estimate low-contrast residual pigment in a rest-pose lattice.
// One operator and one adjoint use the same eight trilinear weights.
// Bounded frame influence is estimated for each corner before IRLS.
#include <algorithm>
#include <vector>
#include <cmath>
#include <array>
using namespace std;
namespace {
struct V {
 float r,g,b;
 V operator+(V v)const{return {r+v.r,g+v.g,b+v.b};}
 V operator-(V v)const{return {r-v.r,g-v.g,b-v.b};}
 V operator*(float x)const{return {r*x,g*x,b*x};}
 V& operator+=(V v){return *this=(*this+v);}
 float energy() const{return r*r*.28f+g*g*.53f+b*b*.19f;}
};
struct Sample {
 int cell;
 float v[8],mass;
 V operator()(const V* val,const int* bias)const{
  V a={};if(!mass)return a;
  for(int j=0;j<8;j++)a+=val[cell+bias[j]]*v[j];
  return a;
 }
};
struct Stencil {
 int bias[8],dir[3],total;
 float step;
 const float* start;
 const int* dim;
 Stencil(float s,const float *corner,const int *dims):
 step(s),start(corner),dim(dims){
  dir[0]=dims[1]*dims[2];dir[1]=dims[2];dir[2]=1;
  total=dims[0]*dir[0];
  for(int u=0;u<8;u++)bias[u]=(u&4?dir[0]:0)+(u&2?dir[1]:0)+(u&1);
 }
 Sample locate(const float* pt)const{
  Sample s={};
  float w[3][2];
  for(int i=0;i<3;i++){
   float t=(pt[i]-start[i])/step;
   if(t<0||t>=dim[i]-1)return {};
   int l=int(t); s.cell+=dir[i]*l;
   w[i][0]=1-(t-l);w[i][1]=t-l;
  }
  for(int a=0;a<8;a++)s.v[a]=w[0][a>>2]*w[1][(a>>1)&1]*w[2][a&1];
  s.mass=1;
  return s;
 }
};
}
extern "C" void collect(int n,const float *p,float step,const int *dims,const float *lo,
                         const V *field,V *out){
 Stencil S(step,lo,dims);
 for(int i=0;i<n;i++)out[i]=S.locate(p+i*3)(field,S.bias);
}
extern "C" int develop(int n,const float* p,const float* conf,const V* rgb,const int* frame,
             float step,const int* dims,const float* lo,int rounds,float sat,float ridge,
             float coupling,float robust,float mirror,V* val,float *observed){
 Stencil S(step,lo,dims);
 int m=S.total;
 vector<Sample> A(n);
 vector<float> view(m);
 // Deposits are ordered by exposure. Divide the quadrature weights by
 // local sample density so one oblique patch cannot overwhelm all views.
 for(int b=0,e;b<n;b=e){
  e=b;while(e<n&&frame[e]==frame[b])++e;
  for(int i=b;i<e;i++){
   auto a=A[i]=S.locate(p+3*i);
   if(!a.mass)continue;
   for(int j=0;j<8;j++)view[a.cell+S.bias[j]]+=conf[i]*a.v[j];
  }
  for(int i=b;i<e;i++){
   auto& a=A[i];
   if(!a.mass)continue;
   float density=0;
   for(int j=0;j<8;j++)density+=view[a.cell+S.bias[j]]*a.v[j];
   a.mass=conf[i]/sqrtf(1+density*density/(sat*sat));
   for(int j=0;j<8;j++)observed[a.cell+S.bias[j]]+=a.mass*a.v[j];
  }
  for(int i=b;i<e;i++){
   auto& a=A[i];
   for(int j=0;j<8;j++)view[a.cell+S.bias[j]]=0;
  }
 }
 // Only run spatial regularisation near populated corners.
 vector<int> active;
 for(int i=0;i<m;i++)if(observed[i]>.000001f) {
  view[i]=1;
  for(int d:S.dir){
   if(i-d>=0)view[i-d]=1;
   if(i+d<m)view[i+d]=1;
  }
 }
 for(int i=0;i<m;i++)if(view[i])active.push_back(i);
 vector<V> accum(m);
 vector<float> denom(m);
 for(int it=0;it<rounds;it++){
  for(int j:active){accum[j]={};denom[j]=0;}
  for(int i=0;i<n;i++){
   const Sample& a=A[i];
   if(!a.mass)continue;
   V residual=rgb[i]-a(val,S.bias);
   float weight=a.mass/sqrtf(1+residual.energy()/(robust*robust));
   for(int j=0;j<8;j++){
    int k=a.cell+S.bias[j];
    float l=weight*a.v[j];
    accum[k]+=residual*l;
    denom[k]+=l;
   }
  }
  for(int j:active){
   float gain=denom[j]+ridge;
   V diff=accum[j]-val[j]*ridge;
   if(coupling>0)for(int d:S.dir){
    int a=j-d,b=j+d;
    if(a<0||b>=m)continue;
    // The lattice is padded by two empty cells on each axis.
    diff+=(val[a]+val[b]-val[j]*2)*coupling;
    gain+=2*coupling;
   }
   if(mirror>0){
    int x=j/S.dir[0];
    int k=j+(dims[0]-1-2*x)*S.dir[0];
    float link=mirror*min(1.f,observed[k]/ridge);
    diff+=(val[k]-val[j])*link;
    gain+=link;
   }
   accum[j]=val[j]+diff*(.87f/gain);
  }
  for(int j:active)val[j]=accum[j];
 }
 return int(active.size());
}

// Integrate first and second angular moments into local regression
// problems. Row 16 is the camera residual. Solve in double precision
// after centering each illuminated patch separately, in Python.
constexpr int C=16;
extern "C" void moments(int n,const float* p,const float* w,const float* y,const float* X,
    float pitch,const int *dims,const float *lo,float* G){
 Stencil S(pitch,lo,dims);
 for(int i=0;i<n;i++){
  Sample a=S.locate(p+3*i);
  if(!a.mass||!w[i])continue;
  auto row=X+i*C;
  for(int j=0;j<8;j++){
   float k=a.v[j]*w[i];
   if(k<1.e-5f)continue;
   float* acc=G+(a.cell+S.bias[j])*(C+1)*C;
   for(int r=0;r<C;r++){
    float h=k*row[r];
    for(int c=0;c<C;c++)acc[C*r+c]+=h*row[c];
   }
   float h=k*y[i];
   for(int c=0;c<C;c++)acc[C*C+c]+=h*row[c];
  }
 }
}
extern "C" void evalSky(int n,const float* p,const float* X,
    float pitch,const int *dims,const float *lo,const float* beta,float *result){
 Stencil S(pitch,lo,dims);
 for(int i=0;i<n;i++){
  Sample a=S.locate(p+3*i);
  float h=0;
  if(a.mass){
   auto x=X+i*C;
   for(int j=0;j<8;j++){
    auto src=beta+(a.cell+S.bias[j])*C;
    float v=0;
    for(int c=0;c<C;c++)v+=src[c]*x[c];
    h+=a.v[j]*v;
   }
  }
  result[i]=h;
 }
}
