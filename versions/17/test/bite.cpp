// Is any crown or exposed gum visible through the closed muzzle?
// Sample vertices and face centroids from below, the sides and the front.
#include "oral.hpp"
#include <map>
struct ABox{
 V lo=V(1.e6),hi=V(-1.e6);
 void include(V x){lo={min(lo.x,x.x),min(lo.y,x.y),min(lo.z,x.z)};hi={max(hi.x,x.x),max(hi.y,x.y),max(hi.z,x.z)};}
 bool hit(V p,V inv)const{
  V a=(lo-p)*inv,b=(hi-p)*inv;
  return min({max(a.x,b.x),max(a.y,b.y),max(a.z,b.z)})>=max({0.f,min(a.x,b.x),min(a.y,b.y),min(a.z,b.z)});
 }
};
struct BVNode {ABox box;int lo,hi,left=-1,right=-1;};
struct Triangle {V a,u,v,m;};
vector<Triangle> faceSet;
vector<BVNode> cells;
int build(int lo,int hi){
 int id=cells.size();
 BVNode n;n.lo=lo;n.hi=hi;
 for(int i=lo;i<hi;i++){
  auto& f=faceSet[i];n.box.include(f.a);n.box.include(f.a+f.u);n.box.include(f.a+f.v);
 }
 cells.push_back(n);
 if(hi-lo>10){
  V s=n.box.hi-n.box.lo;
  V axis=s.x>s.y&&s.x>s.z?V(1,0,0):s.y>s.z?V(0,1,0):V(0,0,1);
  int mid=(lo+hi)/2;
  nth_element(faceSet.begin()+lo,faceSet.begin()+mid,faceSet.begin()+hi,
        [&](const auto& a,const auto& b){return dot(a.m,axis)<dot(b.m,axis);});
  cells[id].left=build(lo,mid);
  cells[id].right=build(mid,hi);
 }
 return id;
}
bool hidden(int id,V p,V ray,V inv){
 const auto &n=cells[id];
 if(!n.box.hit(p,inv))return false;
 if(n.left>=0)return hidden(n.left,p,ray,inv)||hidden(n.right,p,ray,inv);
 for(int i=n.lo;i<n.hi;i++){
  auto& f=faceSet[i];
  V h=cross(ray,f.v);
  float a=dot(f.u,h);
  if(abs(a)<1.e-10)continue;
  float r=1/a;
  V s=p-f.a;
  float u=dot(s,h)*r;
  if(u<0||u>1)continue;
  V q=cross(s,f.u);
  float v=dot(ray,q)*r;
  if(v<0||u+v>1)continue;
  if(dot(f.v,q)*r>1.e-5)return true;
 }
 return false;
}
int main(int argc,char** argv){
 int stride=argc>1?max(1,atoi(argv[1])):1;
 bool packed=argc>2;
 buildHead();
 if(packed)for(auto& a:pts)a.p=V(roundf(a.p.x*256),roundf((a.p.y+36.3f)*256),roundf((a.p.z+36.41f)*256))/256.f-V(0,36.3f,36.41f);
 vector<int> labelOf(pts.size(),-1);
 for(int i=0;i<(int)charts.size();i++){
  const auto &c=charts[i];if(c.name!="Dentition"&&c.name!="Tongue")continue;
  fill(labelOf.begin()+c.start,labelOf.begin()+c.start+(c.u+1)*(c.v+1),i);
 }
 vector<pair<int,V>> sites;
 for(auto [a,b,c]:tris){
  V x=pts[a].p,y=pts[b].p,z=pts[c].p;
  if(labelOf[a]>=0){
   if(x.x>=-.05f){sites.push_back({a,x});sites.push_back({a,(x+y+z)/3.f});}
   continue;
  }
  faceSet.push_back({x,y-x,z-x,(x+y+z)/3.f});
 }
 build(0,faceSet.size());
 struct Hit{ABox box;int n=0;int ang[5]={0};};
 map<int,Hit> escapes;
 int sampleCount=0;
 for(int y:{-89,-55,-18,1,27,58}){
  int a=-1;for(int x:{1,40,74,90,111}){a++;
   V v=ry(x)*rx(-y)*V(.00001f,0,1);
   V rev(1/v.x,1/v.y,1/v.z);
   for(int n=0;n<(int)sites.size();n+=stride){
    auto [ix,p]=sites[n];
    sampleCount++;
    if(hidden(0,p,v,rev))continue;
    auto &rec=escapes[labelOf[ix]];rec.n++;rec.ang[a]++;rec.box.include(p);
   }
  }
 }
 cout<<sampleCount<<" lines, "<<escapes.size()<<" exposed patches\n";
 auto dump=[](V p){cout<<p.x<<" "<<p.y<<" "<<p.z;};
 for(auto [k,h]:escapes){
  auto i=charts[k].start;cout<<charts[k].name<<" "<<k<<" bone "<<int(pts[i].skin.j[0])<<" material "<<int(pts[i].part)<<" rays "<<h.n<<"  ";
  dump(h.box.lo);cout<<" / ";dump(h.box.hi);cout<<"  yaw:";for(int n:h.ang)cout<<" "<<n;cout<<"\n";
 }
 return int(escapes.size()>0);
}
