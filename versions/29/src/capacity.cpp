// Integrated signed volume of a skinned closed surface and its derivative
// with respect to translations of the deformation graph, one row per region.
// Artificial cap centres move with the boundary and enter the derivative too.
#include "geometry.hpp"
struct Weight { uint8_t j[4]; float w[4]; };
struct Rows {
 float a[3][4];
 V operator()(V p) const {
  auto mul=[&](int i){return p.x*a[i][0]+p.y*a[i][1]+p.z*a[i][2]+a[i][3];};
  return {mul(0),mul(1),mul(2)};
 }
};
extern "C" void capacity_gradient(int ns,int nv,int nj,int bands,int ncap,int nt,
 const V* rest,const Weight* w,const int* tri,const int* stops,const int* rims,
 const int* sizes,const Rows* poses,double* vol,double* grad) {
 vector<V> p(nv+ncap),dv(nv+ncap);
 for(int f=0;f<ns;f++){
  const Rows* M=poses+f*nj;
  for(int i=0;i<nv;i++){
   V q;
   for(int j=0;j<4;j++)if(w[i].w[j]>0)q+=M[w[i].j[j]](rest[i])*w[i].w[j];
   p[i]=q;
  }
  int r=0;
  for(int i=0;i<ncap;i++){
   V centre;
   for(int h=0;h<sizes[i];h++)centre+=p[rims[r++]];
   p[nv+i]=centre*(1.f/sizes[i]);
  }
  // The oriented volume gradient at a vertex equals one sixth the sum
  // of the double-area normals of all incident triangles.
  int t=0;
  for(int band=0;band<bands;band++){
   fill(dv.begin(),dv.end(),V());
   double value=0;
   auto g=grad+(f*bands+band)*nj*3;
   for(;t<stops[band];t++){
    auto a=tri[t*3],b=tri[t*3+1],c=tri[t*3+2];
    V n=cross(p[b]-p[a],p[c]-p[a]);
    value+=dot(n,p[a]-p[nv]);
    dv[a]+=n;dv[b]+=n;dv[c]+=n;
   }
   vol[f*bands+band]=value/6.;
   int off=0;
   for(int i=0;i<ncap;i++){
    V v=dv[nv+i]*(1.f/sizes[i]);
    for(int h=0;h<sizes[i];h++)dv[rims[off++]]+=v;
   }
   for(int i=0;i<nv;i++){
    if(len2(dv[i])<1.e-19f)continue;
    for(int j=0;j<4;j++)if(w[i].w[j]>0){
     double *dst=g+w[i].j[j]*3;
     V u=dv[i]*(w[i].w[j]*(1.f/6.f));
     dst[0]+=u.x;dst[1]+=u.y;dst[2]+=u.z;
    }
   }
  }
 }
}

#include "inside.hpp"
