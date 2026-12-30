#pragma once
#include "lash30.hpp"
// Close guard hairs at the lateral canthus, with a shorter dark fringe
// below the eye. Keep the tear film and the free lid margin exposed.
namespace silk38 {
void grow(V eyes){
 int index=0;
 for(auto& ch:charts){
  if(ch.name!="Eyes"||ch.u!=84||ch.v!=39)continue;
  const float s=index<2?-1.f:1.f;
  const bool upper=index++%2==0;
  const V across=eyeAcross(s),up=eyeUp();
  auto at=[&](int x,int y)->const Point&{return pts[ch.start+85*y+x];};
  auto fill=[&](int i,int j,bool lower){
   const Point& a=at(i,j);
   const Point& b=at(i+1,j+1);
   const Point& c=lower?at(i,j+1):at(i+1,j);
   float area=.5f*len(cross(b.p-a.p,c.p-a.p));
   Random r{hash32(0x5f6b4371u+37003u*(2*(ch.start+i+j*85)+lower))};
   int total=int(area*groomQuality*6850.f+r());
   for(int sample=0;sample<total;sample++){
    float x=r(),y=r();
    if(x+y>1.f){x=1.f-x;y=1.f-y;}
    float z=1.f-x-y;
    float u=i+y+(lower?0.f:z),v=j+y+(lower?z:0.f);
    float angle=smooth(43.f,59.f,u)*smooth(83.f,70.f,u);
    float ridge=smooth(4.9f,7.5f,v)*smooth(15.f,10.6f,v);
    float rim=smooth(6.25f,9.94f,v)*smooth(19.f,13.7f,v);
    float amount=upper?ridge*(.345f*smooth(17.f,39.f,u)+.655f*angle)
                      :rim*(.334f+.275f*angle)*smooth(18.f,36.f,u);
    if(r()>=amount)continue;
    V p=x*a.p+y*b.p+z*c.p,n=norm(x*a.n+y*b.n+z*c.n);
    V arm=p-eyes-eyeCenter(s),out=norm(arm);
    if(dot(n,out)<.27f)continue;
    float seed=r.pm(),wave=noise((p-eyes)*V(5.6f,7.9f,4.2f));
    float rough=noise((p-eyes)*25.f);
    float corner=smooth(50.f,69.f,u),tip=smooth(.813f,.99f,r());
    float trail=(upper?-.235f:.04f)+(upper?-.325f:.284f)*corner+.487f*wave+.134f*rough+.278f*seed;
    V t=norm(proj(across+up*trail,n));
    V flank=cross(t,n);
    float size=(upper?.112f+.064f*angle:.081f+.028f*angle)*1.083f*
               (.955f+.178f*seed+.07f*rough+.21f*tip+.16f*wave);
    V end=(t+n*(.31f+.085f*r.pm()+.095f*tip)+flank*(.076f*rough+.17f*wave))*size;
    V mid=end*.5f+size*(n*.128f+flank*(.064f*r.pm()-.1f*wave));
    end+=out*max(.012f-dot(end,out),0.f);
    mid+=out*max(.011f-dot(mid,out),0.f);
    if(dot(n,end)<.011f||dot(n,mid)<.008f)continue;
    V base=x*a.c+y*b.c+z*c.c;
    float depth=smooth(6.f,15.f,v+.96f*wave+.44f*seed);
    V warm=mix(V(50,35,31),V(123,71,43),depth);
    V dye=mix(base,warm,upper?.321f:.249f);
    dye*=1.025f+.197f*rough+.273f*wave+.357f*r.pm()+.15f*tip;
    dye+=V(39,35,27)*tip*(.21f+.79f*depth);
    dye*=1.f-(upper?.33f:.226f)*(1.f-.61f*depth)*(.51f+.49f*corner);
    float ao=x*a.ao+y*b.ao+z*c.ao;
    float width=.00385f+.00253f*r()+.00088f*tip;
    Skin skin=rootSkin(a,b,c,x,y,z);
    // A common supporting plane for all three control points under
    // the worst permitted combination of upper and lower lid travel.
    V root=p-.003f*n;
    float gap=dot(root-eyes-eyeCenter(s),out)*lash::distanceScale(skin);
    if(gap>eyeR*ocular::globeScale+.015f+1.94f*width)
     fur.push_back({root,end,mid-end*.5f,n,capped(dye),skin,width,ao});
   }
  };
  for(int y=4;y<19;y++)for(int x=17;x<84;x++){
   fill(x,y,false);fill(x,y,true);
  }
 }
}
}
