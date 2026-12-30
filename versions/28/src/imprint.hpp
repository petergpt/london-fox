#pragma once
#include "coat.hpp"
// Low-bandwidth variation measured from the individual. Every lookup
// takes place in the rest mesh, along the surface tangent of a lock.
// The result is a change to pigment alone, before illumination.
namespace imprint {
template<class T> T read(istream& s){
 T a;
 if(!s.read(reinterpret_cast<char*>(&a),sizeof(T)))throw runtime_error("Truncated pigment record");
 return a;
}
struct Layer{
 V zero;
 int nx,ny,nz;
 float pitch,scale;
 vector<array<int8_t,3>> cells;
 explicit Layer(istream& s){
  zero=read<V>(s);
  nx=read<int>(s);ny=read<int>(s);nz=read<int>(s);
  pitch=read<float>(s);scale=read<float>(s);
  auto n=read<uint32_t>(s);
  if(nx<2||ny<2||nz<2||nx>160||ny>300||nz>600||nx*ny*nz>10000000
    ||n>uint32_t(nx*ny*nz)||pitch<=.08f||scale<1)
    throw runtime_error("Bad pigment layer");
  cells.resize(nx*ny*nz);
  vector<uint32_t> keys(n);
  if(!s.read(reinterpret_cast<char*>(keys.data()),n*4))throw runtime_error("Incomplete pigment atlas");
  uint32_t prev=0;
  for(uint32_t i=0;i<n;i++) {
   const auto k=keys[i];
   if(k>=cells.size()||(i&&k<=prev))throw runtime_error("Bad pigment address");
   cells[k]=read<array<int8_t,3>>(s);
   prev=k;
  }
 }
 V get(int i,int j,int k)const{
  auto u=cells[(i*ny+j)*nz+k];return V(u[0],u[1],u[2]);
 }
 V operator()(V a)const{
  V p=(a-zero)/pitch;
  if(p.x<0||p.y<0||p.z<0||p.x>=nx-1||p.y>=ny-1||p.z>=nz-1)return V();
  int i=p.x,j=p.y,k=p.z;
  auto z=[&](int x,int y){return mix(get(x,y,k),get(x,y,k+1),p.z-k);};
  auto y=[&](int x){return mix(z(x,j),z(x,j+1),p.y-j);};
  return mix(y(i),y(i+1),p.x-i)/scale;
 }
};
struct Atlas{
 vector<Layer> layers;
 float gain,limit;
 explicit Atlas(istream& s){
  if(read<uint32_t>(s)!=0x36323043)throw runtime_error("Expected C026 pigment");
  auto n=read<uint32_t>(s);
  gain=read<float>(s);limit=read<float>(s);
  if(n>6||gain<=0||limit<=.01f)throw runtime_error("Bad pigment header");
  for(unsigned j=0;j<n;j++)layers.emplace_back(s);
  if(s.peek()!=EOF)throw runtime_error("Unexpected end of pigment atlas");
 }
 static float cap(float v,float limit){return v/sqrtf(1.f+sq(v/limit));}
 V tone(V a,V rgb)const{
  V delta;
  for(auto& l:layers)delta+=l(a);
  delta*=gain;
  const float Y=dot(delta,{.223f,.695f,.082f});
  float l=cap(Y,limit);
  for(int k=0;k<3;k++){
   float c=cap(delta[k]-Y,.21f);
   rgb[k]=(rgb[k]+12.f)*expf(l+c)-12.f;
  }
  return capped(rgb);
 }
};
// Smaller, independent cells on the brow, cheek and muzzle. Run after
// the final comb so the tangent lookup agrees with the photographed fibres.
void mask(const char* path){
 if(!path||!*path||string(path)=="off"||fur.empty())return;
 ifstream input(path,ios::binary);
 if(!input)throw runtime_error("Missing facial pigment atlas");
 Atlas atlas(input);
 for(auto& h:fur){
  auto j=h.skin.j[0];
  if(j==Skull||j==LipL||j==LipR)
   h.c=atlas.tone(h.root+proj(.54f*h.delta+.36f*h.bow,h.n),h.c);
 }
}
void apply(const char* path){
 if(!path||!*path||string(path)=="off")return;
 ifstream input(path,ios::binary);
 if(!input)throw runtime_error("Missing pigment atlas");
 Atlas atlas(input);
 for(auto& a:pts)if(a.part==Coat)a.c=atlas.tone(a.p,a.c);
 for(auto& h:fur)h.c=atlas.tone(h.root+proj(.54f*h.delta+.36f*h.bow,h.n),h.c);
}
}
