// Export the historical models in their native bind coordinates with the four
// actual review poses. The selected build is resolved through the include path.
#include <mouth.hpp>
#ifndef BARE_SCULPT
#include <coat.hpp>
#endif
#ifdef PALETTE
#include <pigment.hpp>
#endif
#include "archive.hpp"
int main(int argc,char **argv){
 int ver=atoi(argv[1]);
 buildHead();
 #ifdef PALETTE
 pigment();
 #endif
 #ifndef BARE_SCULPT
 grow(atof(argv[2]));
 #endif
 dumpModel("mesh.raw");
 ofstream file("poses.raw",ios::binary);
 savePose(file,testHead(ver==2?3:2,ver==2?27:29,2.95));
 savePose(file,testHead(ver==2?-24:-21,ver==2?25:23,2));
 savePose(file,testHead(-81,27,0));
 if(ver==2)savePose(file,testHead(-20,-6,0,59,1));
 else if(ver==6)savePose(file,testHead(-14,-6,3,70,1));
 else if(ver<7)savePose(file,testHead(-15,-6,3,53,1));
 else savePose(file,testHead(-11.5,-9.5,8.5,79.5,1));
}
