#include <cmath>
#include <algorithm>
#include <vector>
#include <cstdint>
#include <cstdio>
namespace {
struct XYZ {
 float x,y,z;
 XYZ operator+(XYZ q)const{return {x+q.x,y+q.y,z+q.z};}
 XYZ operator-(XYZ q)const{return {x-q.x,y-q.y,z-q.z};}
 XYZ operator*(float s)const{return {x*s,y*s,z*s};}
 float dot(XYZ q)const{return x*q.x+y*q.y+z*q.z;}
 XYZ cross(XYZ q)const{return {y*q.z-z*q.y,z*q.x-x*q.z,x*q.y-y*q.x};}
 float area()const{return std::sqrt(dot(*this));}
 XYZ unit()const{return *this*(1.f/std::max(1.e-20f,area()));}
};
XYZ xyz(const float*p){return {p[0],p[1],p[2]};}
XYZ mul(const float*a,XYZ v,float w){
 XYZ q;
 q.x=a[0]*v.x+a[1]*v.y+a[2]*v.z+a[3]*w;
 q.y=a[4]*v.x+a[5]*v.y+a[6]*v.z+a[7]*w;
 q.z=a[8]*v.x+a[9]*v.y+a[10]*v.z+a[11]*w;
 return q;
}
}
extern "C" int stress(int ns,int nt,int nj,const float* before,const float* after,const int* triangles,int count,const float* poses,const float* newposes,double *out,float *issues,int cap){
 std::vector<XYZ> p(ns),q(ns),n(ns),v(ns);
 float change=1,lo=1.e10f,hi=0,base_dot=1,new_dot=1;
 int initial_inward=0,now_inward=0,added=0,changed=0,degenerate=0,written=0;
 for(int f=0;f<count;f++){
  auto pose=poses+f*nj*12;
  auto newpose=newposes+f*nj*12;
  for(int i=0;i<ns;i++){
   auto a=before+19*i,b=after+19*i;
   float m[12]={},m1[12]={};
   for(int k=0;k<4;k++){
    auto bone=pose+int(a[11+k])*12;
    auto bone1=newpose+int(b[11+k])*12;
    for(int j=0;j<12;j++)m1[j]+=bone1[j]*b[15+k];
    for(int j=0;j<12;j++)m[j]+=bone[j]*a[15+k];
   }
   p[i]=mul(m,xyz(a),1);q[i]=mul(m1,xyz(b),1);
   n[i]=mul(m,xyz(a+3),0).unit();v[i]=mul(m1,xyz(b+3),0).unit();
  }
  for(int i=0;i<nt;i++){
   auto t=triangles+i*3;
   auto a=t[0],b=t[1],c=t[2];
   XYZ u=(p[b]-p[a]).cross(p[c]-p[a]),w=(q[b]-q[a]).cross(q[c]-q[a]);
   bool tiny=u.area()<1.e-8f||w.area()<1.e-8f;degenerate+=tiny;
   float ratio=w.area()/std::max(1.e-20f,u.area());lo=std::min(lo,ratio);hi=std::max(hi,ratio);
   float cos=u.unit().dot(w.unit());change=std::min(change,cos);changed+=cos<=0;
   float x=u.unit().dot((n[a]+n[b]+n[c]).unit());
   float y=w.unit().dot((v[a]+v[b]+v[c]).unit());
   base_dot=std::min(base_dot,x);new_dot=std::min(new_dot,y);
   initial_inward+=x<=0;now_inward+=y<=0;added+=y<=0&&x>0;
   if(tiny||cos<=0||(y<=0&&x>0)){
    if(written>=cap)return -1;
    float s[]={float(f),float(i),x,y,ratio,cos,.5f*u.area(),.5f*w.area()};
    std::copy(s,s+8,issues+8*written++);
   }
  }
 }
 double stats[]={double(initial_inward),double(now_inward),double(added),double(changed),double(degenerate),change,lo,hi,base_dot,new_dot};
 std::copy(stats,stats+10,out);
 return written;
}
