#include "mouth.hpp"
#include "render.hpp"
int main(int argc,char **argv){
 buildHead();
 int aa=2,size=660;
 cout<<pts.size()<<" pts, "<<tris.size()<<" triangles\n";
 auto show=[&](string name,float yaw,float pitch,float roll,float jaw=0,float blink=0){
  Film film(Camera{aa*size,aa*size,aa*size/25.f,{0,1.47f-jaw*.043f,0},{}});
  film.mesh(testHead(yaw,pitch,roll,jaw,blink));
  film.write("work/"+name+".png",aa);
 };
 show("front",3,27,2.95);
 show("side",-81,27,0);
 show("three",-24,25,2);
 show("yawn",-20,-6,0,59,1);
}
