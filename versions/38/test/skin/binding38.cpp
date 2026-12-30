// Identical convention and orientation test to the paired skin regression.
#include "release_compare.cpp"
extern "C" void moving(int ns,int nt,int nj,const float* rest,const int* triangles,
                       int count,const float* poses,const float* flex,const float* stretch,
                       const int* side,const float* activation,double* out){
 std::vector<XYZ> p(ns),n(ns);
 int opposed=0,degenerate=0,frame=0,face=0;
 float score=1;
 for(int f=0;f<count;f++){
  const float* base=poses+f*nj*12;
  for(int i=0;i<ns;i++){
   const float* a=rest+19*i;
   float m[12]={};
   for(int k=0;k<4;k++){
    const float* b=base+int(a[11+k])*12;
    for(int j=0;j<12;j++)m[j]+=b[j]*a[15+k];
   }
   XYZ point=xyz(a);
   if(side[i]>=0){
    auto w=activation+f*4+2*side[i];
    point=point+xyz(flex+3*i)*w[0]+xyz(stretch+3*i)*w[1];
   }
   p[i]=mul(m,point,1);
   n[i]=mul(m,xyz(a+3),0).unit();
  }
  for(int i=0;i<nt;i++){
   auto t=triangles+i*3;
   int a=t[0],b=t[1],c=t[2];
   XYZ normal=(p[b]-p[a]).cross(p[c]-p[a]);
   float d=normal.unit().dot((n[a]+n[b]+n[c]).unit());
   degenerate+=normal.area()<1.e-8f;
   opposed+=!(d>0);
   if(d<score){frame=f;face=i;score=d;}
  }
 }
 out[0]=opposed;out[1]=degenerate;out[2]=score;out[3]=frame;out[4]=face;
}
