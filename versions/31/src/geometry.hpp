#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdlib>
#include <array>
#include <string>
#include <vector>
#include <utility>
#include <cstdint>
#include <stdexcept>
#include <iostream>
#include <fstream>
#include <sstream>
#include <functional>
#include <map>
#include <random>
using namespace std;
constexpr float PI=3.141592653589793f,rad=PI/180.f,tau=2*PI;
float clamp1(float f){return min(1.f,max(0.f,f));}
float sat(float a,float b,float v){return clamp1((v-a)/(b-a));}
float smooth(float a,float b,float t){t=sat(a,b,t);return t*t*(3-2*t);}
float sq(float f){return f*f;}
float bell(float f){return expf(-f*f);}
float sgn(float x){return x<0?-1.f:1.f;}
float spow(float a,float b){return sgn(a)*powf(fabsf(a),b);}
struct V{
 float x=0,y=0,z=0;
 V(){} V(float a,float b,float c):x(a),y(b),z(c){}
 explicit V(float a):x(a),y(a),z(a){}
 float &operator[](int i){return (&x)[i];}
 float operator[](int i)const{return (&x)[i];}
 V operator+(V b)const{return {x+b.x,y+b.y,z+b.z};}
 V operator-(V b)const{return {x-b.x,y-b.y,z-b.z};}
 V operator-()const{return {-x,-y,-z};}
 V operator*(V b)const{return {x*b.x,y*b.y,z*b.z};}
 V operator*(float b)const{return {x*b,y*b,z*b};}
 V operator/(float b)const{return *this*(1/b);}
 V operator/(V b)const{return {x/b.x,y/b.y,z/b.z};}
 V &operator+=(V b){x+=b.x;y+=b.y;z+=b.z;return *this;}
 V &operator-=(V b){x-=b.x;y-=b.y;z-=b.z;return *this;}
 V &operator*=(float b){x*=b;y*=b;z*=b;return *this;}
};
V operator*(float a,V b){return b*a;}
float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
float len2(V a){return dot(a,a);}
float len(V a){return sqrtf(len2(a));}
V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
V norm(V a){return a*(1.f/sqrtf(max(1.e-20f,len2(a))));}
V capped(V a,float m=255.f){return {clamp(a.x,0.f,m),clamp(a.y,0.f,m),clamp(a.z,0.f,m)};}
V proj(V v,V n){return v-dot(n,v)*n;}
V tangent(V n){return norm(cross(n,fabs(n.y)<.92f?V(0,1,0):V(1,0,0)));}
V refl(V v,V n){return n*(2.f*dot(v,n))-v;}
V color(int hex){return V((hex>>16)&255,(hex>>8)&255,hex&255);}
template<class T>T mix(T a,T b,float t){return a*(1-t)+b*t;}
template<class T>T bez(T a,T b,T c,float t){return mix(mix(a,b,t),mix(b,c,t),t);}
template<class T>T cubic(T a,T b,T c,T d,float t){return b+((c-a)+(a*2.f-b*5.f+c*4.f-d+(b*3.f-c*3.f+d-a)*t)*t)*(.5f*t);}
template<class T,size_t N>T curve(const array<T,N>& p,float t){
 t=clamp1(t)*(N-1);int i=min(int(N)-2,(int)t);
 return cubic(p[max(i-1,0)],p[i],p[i+1],p[min(i+2,int(N)-1)],t-i);
}
template<class T>T keys(float v,initializer_list<pair<float,T>> list){
 auto p=list.begin(),e=list.end()-1;
 if(v<=p->first)return p->second;
 while(p<e && v>p[1].first)p++;
 if(p==e)return p->second;
 auto a=(p>list.begin()?p-1:p),b=(p+1==e?e:p+2);
 auto h=p[1].first-p->first,u=(v-p->first)/h;
 auto m=(p[1].second-a->second)*(h/(p[1].first-a->first)),n=(b->second-p->second)*(h/(b->first-p->first));
 return mix(p->second,p[1].second,u*u*(3-2*u))+(m*(1-u)-n*u)*(u*(1-u));
}
float k(float v,initializer_list<pair<float,float>> list){return keys(v,list);}
struct Mat {
 V x={1,0,0},y={0,1,0},z={0,0,1};
 V operator*(V a)const{return x*a.x+y*a.y+z*a.z;}
 Mat operator*(Mat b)const{return {*this*b.x,*this*b.y,*this*b.z};}
 Mat transpose()const{return {{x.x,y.x,z.x},{x.y,y.y,z.y},{x.z,y.z,z.z}};}
 Mat operator*(float a)const{return {x*a,y*a,z*a};}
 Mat operator+(Mat a)const{return {x+a.x,y+a.y,z+a.z};}
};
Mat rx(float a){float c=cosf(a*rad),s=sinf(a*rad);return {{1,0,0},{0,c,s},{0,-s,c}};}
Mat ry(float a){float c=cosf(a*rad),s=sinf(a*rad);return {{c,0,-s},{0,1,0},{s,0,c}};}
Mat rz(float a){float c=cosf(a*rad),s=sinf(a*rad);return {{c,s,0},{-s,c,0},{0,0,1}};}
struct Xf {
 Mat r; V t;
 V operator*(V p)const{return r*p+t;}
 Xf operator*(Xf b)const{return {r*b.r,*this*b.t};}
 Xf operator*(float a)const{return {r*a,t*a};}
 Xf operator+(Xf b)const{return {r+b.r,t+b.t};}
};
Xf about(V pivot,Mat m){return {m,pivot-m*pivot};}
uint32_t hash32(uint32_t u){u^=u>>16;u*=0x7feb352d;u^=u>>15;u*=0x846ca68b;u^=u>>16;return u;}
float hashf(uint32_t u){return (hash32(u)>>8)*(1.f/16777216);}
struct Random{
 uint32_t seed;
 float operator()(){return hashf(seed++);}
 float pm(){return 2*(*this)()-1;}
 float normal(){return (pm()+pm()+pm());}
 V v(){return {pm(),pm(),pm()};}
};
float noise(V p){
 int x=floorf(p.x),y=floorf(p.y),z=floorf(p.z);
 float u=smooth(0,1,p.x-x),v=smooth(0,1,p.y-y),w=smooth(0,1,p.z-z);
 uint32_t i=x*108521u+y*9877789u+z*254133u;
 auto f=[&](uint32_t a){return mix(mix(hashf(a),hashf(a+108521),u),mix(hashf(a+9877789),hashf(a+9877789+108521),u),v);};
 return mix(f(i),f(i+254133),w)*2-1;
}
// All model-space coordinates are centimetres, +Z rostral, +X animal left.
enum Joint {Root,Hips,Loin,Rib,Chest,Withers,Throat,Nape,Skull,
 Jaw,TongueBase,TongueMid,TongueTip,LipL,LipR,LidUL,LidUR,LidLL,LidLR,GlobeL,GlobeR,EarL,EarR,EarTipL,EarTipR,
 FLBlade,FLArm,FLElbow,FLWrist,FLFoot,FLToe,
 FRBlade,FRArm,FRElbow,FRWrist,FRFoot,FRToe,
 HLThigh,HLKnee,HLHock,HLFoot,HLToe,HRThigh,HRKnee,HRHock,HRFoot,HRToe,
 Brush0,Brush1,Brush2,Brush3,Brush4,Brush5,Brush6,Brush7,Brush8,Brush9,Brush10,Brush11,UpperArcade,LowerArcade,NasalBridge,
 TongueBaseL,TongueBaseR,TongueMidL,TongueMidR,TongueTipL,TongueTipR,BuccalL,BuccalR,LowerLip,NJ};
constexpr int capacity=256;
int jointCount=NJ;
using Pose=array<Xf,capacity>;
enum Part {Coat,Soft,Leather,Cornea,Rim,Teeth,Tongue,Pupil,Interior,Whisker,Claw};
struct Skin{
 array<uint8_t,4> j={0,0,0,0};
 array<float,4> w={1,0,0,0};
 Skin(int joint=Skull){j[0]=joint;}
 Skin(int a,int b,float t){t=clamp1(t);j={uint8_t(a),uint8_t(b),0,0};w={1-t,t,0,0};}
 Skin(int a,int b,int c,float u,float v){j={uint8_t(a),uint8_t(b),uint8_t(c),0};w={1-u-v,u,v,0};}
 Xf operator()(const Pose &p)const{
  auto r=p[j[0]]*w[0];
  for(int i=1;i<4;i++)if(w[i]>0)r=r+p[j[i]]*w[i];
  return r;
 }
};
Skin blend(Skin a,Skin b,float f){
 if(f<=0)return a;if(f>=1)return b;
 Skin out(0);out.w[0]=0;int n=0;
 for(int i=0;i<8;i++){
  int j=i>3?b.j[i-4]:a.j[i];
  float w=i>3?b.w[i-4]*f:a.w[i]*(1-f);
  if(w<.00001f)continue;
  int l=0;while(l<n && out.j[l]!=j)l++;
  if(l>=4){
   l=min_element(out.w.begin(),out.w.end())-out.w.begin();
   if(out.w[l]>=w)continue;out.w[l]=0;
  }
  out.w[l]+=w;out.j[l]=j;n=min(4,max(l+1,n));
 }
 float d=0;for(float w:out.w)d+=w;for(float& w:out.w)w/=d;
 return out;
}
struct Fur{
 V dir={0,-1,0};
 float length=0, lift=.3, density=1, variation=.25, silver=0;
};
struct Point {
 V p,n,c;Skin skin;int part=Coat;Fur fur;float ao=1.f;
 Point()=default;
 Point(V p,V c,Skin skin=Skull,int part=Coat,Fur fur={},float ao=1):p(p),c(c),skin(skin),part(part),fur(fur),ao(ao){}
};
struct Tri {int a,b,c;};
struct Chart {int start,u,v;string name;};
vector<Point> pts;vector<Tri> tris; vector<Chart> charts;
string label="Head";
template<class Fn>void patch(int nu,int nv,Fn fn,int flip=1,bool loopU=false){
 int start=pts.size(),m=nu+1;
 charts.push_back({start,nu,nv,label});
 for(int j=0;j<=nv;j++){
  for(int i=0;i<=nu;i++){
   int a=pts.size();pts.push_back(fn(float(i)/nu,float(j)/nv));
   if(i*j==0)continue;
   int b=a-m-1,c=a-m,d=a-1;
   if(flip==1){tris.push_back({b,c,a});tris.push_back({b,a,d});}
   else{tris.push_back({b,a,c});tris.push_back({b,d,a});}
  }
 }
 for(int j=0;j<=nv;j++)for(int i=0;i<=nu;i++){
  auto &a=pts[start+j*m+i];if(len2(a.n)>.1f)continue;
  int il=(i==0 ? (loopU?nu-1:0):i-1),ir=(i==nu?(loopU?1:nu):i+1);
  V u=pts[start+j*m+ir].p-pts[start+j*m+il].p;
  V v=pts[start+min(j+1,nv)*m+i].p-pts[start+max(j-1,0)*m+i].p;
  if(len2(u)<1.e-12){int jj=j==0?1:nv-1;u=pts[start+jj*m+ir].p-pts[start+jj*m+il].p;}
  a.n=norm(cross(u,v))*float(flip);
  if(len2(a.n)<.5f)a.n={0,1,0};
 }
}
template<class Fn>void sphere(int u,int v,Fn fn){
 patch(u,v,[&](float s,float t){
  float a=s*tau,b=(t-.5f)*(PI-.0001f);
  return fn(V(sinf(a)*cosf(b),sinf(b),cosf(a)*cosf(b)));
 },1,true);
}
void blob(V center,V size,V c,Skin skin,int part,int nu=16,int nv=10,Mat r={}){
 sphere(nu,nv,[&](V v){Point f(center+r*(v*size),c,skin,part);f.n=r*norm(v/size);return f;});
}
template<class Fn>void tube(int nu,int nv,Fn fn,V ref={0,1,0}){
 patch(nu,nv,[&](float a,float t){
  auto [point,r]=fn(t);
  V dir=norm(fn(min(1.f,t+.001f)).first.p-fn(max(0.f,t-.001f)).first.p);
  V x=norm(cross(ref,dir));if(len2(x)<.1f)x=tangent(dir);
  V y=cross(dir,x);
  point.p+=(x*cosf(tau*a)+y*sinf(tau*a))*r;
  return point;
 },1,true);
}
template<class Fn>void tube(int nu,int nv,Fn fn,int part,Skin skin,V c,V ref={0,1,0}){
 tube(nu,nv,[&](float t){auto [p,r]=fn(t);return make_pair(Point(p,c,skin,part),r);},ref);
}
