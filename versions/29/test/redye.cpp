#include "../src/dye.hpp"
extern "C" int tint(const char* path, int count, int stride, float* p){
 try{
  auto stain=dye::load(path);
  for(int i=0;i<count;i++,p+=stride){
   if(stride==19 && p[10]!=Coat)continue;
   auto c=p+(stride==19?6:12);
   V v=stain({p[0],p[1],p[2]},{c[0],c[1],c[2]});
   c[0]=v.x;c[1]=v.y;c[2]=v.z;
  }
  return 0;
 }catch(...){return 1;}
}
