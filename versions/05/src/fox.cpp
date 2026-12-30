#include "mouth.hpp"
#include "render.hpp"
#include "pigment.hpp"
int main(int argc,char **argv){
 buildHead();pigment();
 int aa=2,size=660;
 grow(argc>1?atof(argv[1]):1.0f);
 cout<<pts.size()<<" pts, "<<tris.size()<<" triangles\n";
 auto show=[&](string name,float yaw,float pitch,float roll,float jaw=0,float blink=0){
  Film film(Camera{aa*size,aa*size,aa*size/25.f,{0,1.47f-jaw*.043f,0},{}});
  film.draw(testHead(yaw,pitch,roll,jaw,blink));
  film.write("work/"+name+".png",aa);
 };
 show("front",2,29,2.95);
 show("side",-81,27,0);
 show("three",-21,23,2);
 show("yawn",-11.5,-9.5,8.5,79.5,1);
}
