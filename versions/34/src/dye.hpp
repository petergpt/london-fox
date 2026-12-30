#pragma once
#include "coat.hpp"
// Residuals of the matched-camera colour fit. Values are in the undeformed
// body frame. Eye, tooth, claw, lip and whisker materials stay independent.
namespace dye {
struct Grid{
 V corner;
 float step;
 int nx,ny,nz;
 vector<int8_t> field;
 explicit Grid(istream& input){
  auto read=[&](auto& v){input.read((char*)&v,sizeof(v));};
  read(corner);read(step);read(nx);read(ny);read(nz);
  if(!input||nx<2||ny<2||nz<2||nx>300||ny>300||nz>300||step<.03f||step>5)
   throw runtime_error("Invalid coat volume");
  field.resize(3*nx*ny*nz);
  if(!input.read((char*)field.data(),field.size()))throw runtime_error("Incomplete coat volume");
 }
 V at(int x,int y,int z)const{
  const int8_t* a=field.data()+3*((x*ny+y)*nz+z);
  return V(a[0],a[1],a[2])*(1.f/320.f);
 }
 V operator()(V p)const{
  p=(p-corner)/step;
  if(p.x<0||p.y<0||p.z<0||p.x>=nx-1||p.y>=ny-1||p.z>=nz-1)return V();
  int i=p.x,j=p.y,k=p.z;
  auto line=[&](int a,int b){return mix(at(a,b,k),at(a,b,k+1),p.z-k);};
  auto plane=[&](int a){return mix(line(a,j),line(a,j+1),p.y-j);};
  return mix(plane(i),plane(i+1),p.x-i);
 }
};
struct Volume{
 Grid body,head;
 explicit Volume(istream& input):body(input),head(input){}
 V operator()(V p,V c)const{
  float gate=smooth(25.3f,29.f,p.y)*smooth(24.3f,28.2f,p.z);
  V v=body(p);
  if(gate>0)v=mix(v,head(p),gate);
  float lift=12.f;
  for(int k=0;k<3;k++)c[k]=(c[k]+lift)*expf(v[k])-lift;
  return capped(c);
 }
};
Volume load(const char* path){
 ifstream input(path,ios::binary);
 uint32_t magic=0;
 if(!input.read((char*)&magic,4)||magic!=0x31584f46)throw runtime_error("Missing FOX1 coat field");
 Volume volume(input);
 if(input.peek()!=EOF)throw runtime_error("Invalid coat field length");
 return volume;
}
void apply(const char* path){
 if(!path||!*path||string(path)=="off")return;
 Volume colour=load(path);
 for(auto& a:pts)if(a.part==Coat)a.c=colour(a.p,a.c);
 for(auto& a:fur)a.c=colour(a.root,a.c);
}
}
