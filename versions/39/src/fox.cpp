#include "oral.hpp"
#include "render.hpp"
#include "pigment.hpp"
#include "markings.hpp"
#include "body.hpp"
#include "archive.hpp"
#include "dye.hpp"
#include "dapple.hpp"
#include "socks.hpp"
#include "brush17.hpp"
#include "imprint.hpp"
#include "tailbrush.hpp"
#include "shank.hpp"
#include "digits21.hpp"
#include "digits23.hpp"
#include "digits27.hpp"
#include "load31.hpp"
#include "comb20.hpp"
#include "roan21.hpp"
#include "barbs24.hpp"
#include "haunch27.hpp"
#include "bib28.hpp"
#include "bib38.hpp"
#include "loft.hpp"
#include "guard35.hpp"
#include "hem30.hpp"
#include "muzzle21.hpp"
#include "temple22.hpp"
#include "lip27.hpp"
#include "pad34.hpp"
#include "brush28.hpp"
#include "flag33.hpp"
#include "socket36.hpp"
#include "brindle37.hpp"
#include "plume38.hpp"
#include "rostrum.hpp"
#include "fold37.hpp"
#include "crease30.hpp"
#include "lash30.hpp"
#include "down31.hpp"
#include "eyedown32.hpp"
#include "silk38.hpp"
#include "rim39.hpp"
#include "stripe33.hpp"
#include "temple34.hpp"
#include "crown37.hpp"
#include "fan38.hpp"
#include "vibrissa31.hpp"
Pose stand(float yaw=0,float pitch=20){
 Pose pose;
 Pose face=testHead(yaw,pitch,-1.f);
 Xf offset{Mat{},EYES},back{Mat{},-EYES};
 for(int i=Skull;i<=EarTipR;i++)pose[i]=offset*face[i]*back;
 pose[NasalBridge]=pose[Skull];
 for(int i=0;i<6;i++)pose[TongueBaseL+i]=pose[TongueBase+i/2];
 pose[LowerLip]=pose[BuccalL]=pose[BuccalR]=pose[Jaw];
 pose[UpperArcade]=offset*face[UpperArcade]*back;
 pose[LowerArcade]=offset*face[LowerArcade]*back;
 for(int i=Jaw;i<=LowerLip;i++)if(i<=LipR||i>=UpperArcade)
  pose[i].t+=pose[Skull].r*rostrum::travel-pose[i].r*rostrum::travel;
 pose[Nape]=about(EYES+V(0,-1,-7),ry(yaw*.36f)*rx((pitch-12)*.5f));
 V p=BRUSH;
 for(int i=0;i<12;i++){
  V b=BRUSH+V(0,0,-tailLength*i/12.f);
  Mat r=ry(-8-i*.95f)*rx(-33-28*sinf(PI*(i+.5f)/12));
  pose[Brush0+i]={r,p-r*b};
  p+=r*V(0,0,-tailLength/12);
 }
 return pose;
}
int runFox(int argc,char **argv){
 string op=argc>1?argv[1]:"study";
 if(op=="portrait"){buildHead();pigment();faceMarkings();}
 else {
  buildFox();
  if(const char* binding=getenv("FOX_WEIGHTS")){
   readMuscles(binding);
  }
 }
 int aa=2;
 auto cheek=op=="portrait"?vector<float>{}:fold37::field(EYES);
 grow(argc>2?atof(argv[2]):.59f,cheek);
 if(op!="portrait"){
  const char* atlas=getenv("FOX_DYE");
  dye::apply(atlas?atlas:"study/dye.bin");
  for(auto& h:fur)h.c=dapple::flank(h.root,h.delta,h.bow,h.n,h.c,h.ao);
  for(auto& h:fur)brush17::groom(h.root,h.n,h.delta,h.bow,h.c,h.ao,h.width);
  for(auto& a:pts)if(a.part==Coat)a.c=socks::tone(a.p,a.n,V(),a.c,false);
  for(auto& h:fur)h.c=socks::tone(h.root,h.n,h.delta,h.c,true);
  const char* marks=getenv("FOX_IMPRINT");
  imprint::apply(marks?marks:"study/reflectance.bin");
  earPile::finish(pts,fur,charts);
  for(auto& h:fur)tailbrush::settle(h,BRUSH);
  if(!fur.empty())shank::finish(pts,fur);
  if(!fur.empty())digits21::finish(pts,fur);
  if(pawRun.lastHair)digits23::finish(pts,fur,pawRun);
  if(pawRun.lastHair)digits27::finish(pts,fur,pawRun);
  for(auto& h:fur){comb20::refine(h);roan21::refine(h);barbs24::refine(h);haunch27::refine(h);bib28::refine(h);}
  if(!fur.empty())muzzle21::finish(EYES);
  for(auto& h:fur)temple22::refine(h,EYES);
  if(!fur.empty())shank::tarsals(pts,fur);
  const char* facial=getenv("FOX_BROW");
  imprint::mask(facial?facial:"study/frost26.bin");
  if(!fur.empty())lip27::finish(EYES);
  if(!fur.empty())brush28::finish(BRUSH);
  for(auto& h:fur)flag33::groom(h,BRUSH);
  rostrum::finish(EYES);
  const char* loftMap=getenv("FOX_LOFT");
  loft::apply(loftMap?loftMap:"study/loft.bin");
  for(auto& h:fur)hem30::refine(h);
  if(!fur.empty())crease30::finish(EYES);
  if(!fur.empty()){
   lash::finish(EYES);
   down31::grow(EYES);
   eyedown32::grow(EYES);
   for(auto& h:fur){
    stripe33::refine(h,EYES);
    temple34::crest(h,EYES);
   }
   pad34::finish(EYES);
   pad34::grow(EYES);
  }
  // The whisker shafts have their own weights even without the coat.
  vibrissa31::finish(EYES);
  if(pawRun.lastHair)load31::finish(pts,fur,pawRun);
  if(!fur.empty())guard35::finish();
  for(auto& h:fur)socket36::groom(h,BRUSH);
  if(!fur.empty())brindle37::finish(BRUSH);
  for(auto& h:fur)plume38::groom(h,BRUSH);
  for(auto& h:fur)crown37::refine(h,EYES);
  for(auto& h:fur)fan38::refine(h,EYES);
  fold37::finish(cheek);
  for(auto& h:fur)bib38::refine(h);
  if(!fur.empty())silk38::grow(EYES);
  if(!fur.empty())rim39::grow();
 }
 cout<<pts.size()<<" pts, "<<tris.size()<<" triangles\n"<<flush;
 if(op=="export"){dumpModel(argc>3?argv[3]:"work/model.raw");return 0;}
 auto show=[&](string path,int w,int h,float extent,V center,Mat rot,const Pose& pose){
  Film film(Camera{aa*w,aa*h,aa*h/extent,center,rot});
  film.draw(pose);film.write(path,aa);cout<<path<<endl;
 };
 if(op=="portrait"){
  auto face=[&](string name,float yaw,float pitch,float roll,float jaw=0,float blink=0){
   show("work/"+name+".png",660,660,25.f,{0,1.47f-jaw*.043f,0},{},testHead(yaw,pitch,roll,jaw,blink));
  };
  face("front",2,29,2.95);face("side",-81,27,0);face("three",-21,23,2);face("yawn",-11.5,-9.5,8.5,79.5,1);
 }else if(op=="study"){
  show("work/stand-side.png",1240,692,61,{0,23,-6},ry(-90),stand());
  show("work/stand-front.png",545,765,56,{0,23.4f,12},Mat{},stand());
  show("work/stand-turn.png",1024,754,63,{0,23,1},rx(6)*ry(43),stand(-34,22));
  show("work/stand-rear.png",980,618,62,{0,23,-9},rx(9)*ry(-138),stand(-10,22));
  dumpModel("work/model.raw");
  ofstream f("work/stand.pose",ios::binary);
  for(auto p:{stand(),stand(-34,22),stand(24,15)})savePose(f,p);
 }else if(op=="batch"||op=="match"){
  if(argc<5)return 1;
  ifstream data(argv[3],ios::binary);ifstream requests(argv[4]);
  int index,w,h;float span;V p;string path;Mat rot;
  while(requests>>index>>w>>h>>aa>>span>>p.x>>p.y>>p.z>>rot.x.x>>rot.x.y>>rot.x.z>>rot.y.x>>rot.y.y>>rot.y.z>>rot.z.x>>rot.z.y>>rot.z.z>>path){
   data.seekg(streamoff(index)*sizeof(float)*12*jointCount);
   auto pose=readPose(data);
   if(op=="match"){
    float d,x,y;requests>>d>>x>>y;
    Film film(Camera{aa*w,aa*h,aa*h/span,p,rot,d,aa*x,aa*y});
    film.draw(pose);
    film.write(path,aa,true); cout<<path<<endl;
   }else show(path,w,h,span,p,rot,pose);
  }
 }else return 2;
 return 0;
}
int main(int argc,char **argv){
 try {return runFox(argc,argv);}
 catch(const exception &e){cerr<<"Fox: "<<e.what()<<endl; return 3;}
}
