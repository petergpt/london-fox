#pragma once
#include "geometry.hpp"
// Build one continuous skin around the thorax, abdomen and four muscle
// envelopes. Surface nets sample a soft minimum of signed distances to the
// original lofts. The input skin weights and hair data are carried across
// the blend at the shoulder, armpit and haunch, before hairs are rooted.
namespace muscle {
struct Bary { float a,b,c; };
struct Face{
 V p,u,v;
 float uu,vv,uv;
 Face(V a,V b,V c):p(a),u(b-a),v(c-a),uu(len2(u)),vv(len2(v)),uv(dot(u,v)){}
 Bary weights(V q)const{
  V t=q-p;
  float d=dot(t,u),e=dot(t,v);
  if(d<=0&&e<=0)return {1,0,0};
  float h=d-uu,k=e-uv;
  if(h>=0&&k<=h)return {0,1,0};
  float x=d*k-h*e;
  if(x<=0&&d>=0&&h<=0){float z=d/uu;return {1-z,z,0};}
  float f=d-uv,g=e-vv;
  if(g>=0&&f<=g)return {0,0,1};
  float y=f*e-d*g;
  if(y<=0&&e>=0&&g<=0){float z=e/vv;return {1-z,0,z};}
  float l=h*g-f*k;
  if(l<=0&&k>=h&&f>=g){float z=(k-h)/((k-h)+(f-g));return {0,1-z,z};}
  float v1=1.f/max(1e-24f,x+y+l);
  return {l*v1,y*v1,x*v1};
 }
 V get(Bary b)const{return p+b.b*u+b.c*v;}
};
struct Pick{
 float d=1000;
 int ti=-1;
};
struct Node{
 float d=1000,weight=1;
 int t0=-1,t1=-1;
};
struct Grid{
 float dx;
 V low;
 int nx,ny,nz;
 int nxy,n;
 vector<Node> grid;
 vector<Pick> near;
 vector<int> output;
 vector<Point> src;
 vector<Tri> ts;
 vector<Chart> pieces;
 V pos(int x,int y,int z)const{return low+V(float(x),float(y),float(z))*dx;}
 int index(int x,int y,int z)const{return x+y*nx+z*nxy;}
 Grid(float spacing,vector<Point> p,vector<Tri> t,vector<Chart> charts)
  :dx(spacing),low(-10.53f,-1.86f,-27.f),src(std::move(p)),ts(std::move(t)),pieces(std::move(charts)){
   nx=1+int(ceilf(-2*low.x/dx));ny=1+int(ceilf(45/dx));nz=1+int(ceilf(67/dx));
   nxy=nx*ny;n=nxy*nz;
   // Paired limbs use the same X samples to avoid a one-sided edge bias.
   nx|=1;low.x=-((nx-1)/2)*dx;
   nxy=nx*ny;n=nxy*nz;
   grid.resize(n);
   near.resize(n);
 }
 Face face(int t)const{auto [a,b,c]=ts[t];return {src[a].p,src[b].p,src[c].p};}
 V normal(int t,Bary f)const{
  auto [a,b,c]=ts[t];
  return src[a].n*f.a+src[b].n*f.b+src[c].n*f.c;
 }
 Point sample(int t,V p)const{
  auto [ia,ib,ic]=ts[t];
  auto u=face(t).weights(p);
  auto &a=src[ia],&b=src[ib],&c=src[ic];
  Point r;
  r.p=p;r.n=normal(t,u);
  r.c=a.c*u.a+b.c*u.b+c.c*u.c;
  r.ao=a.ao*u.a+b.ao*u.b+c.ao*u.c;
  r.skin=blend(blend(a.skin,b.skin,u.b/max(.000001f,u.a+u.b)),c.skin,u.c);
  auto &f=r.fur;
  f.dir=a.fur.dir*u.a+b.fur.dir*u.b+c.fur.dir*u.c;
  #define COMBINE(a0) f.a0=a.fur.a0*u.a+b.fur.a0*u.b+c.fur.a0*u.c
  COMBINE(length);COMBINE(density);COMBINE(variation);COMBINE(lift);COMBINE(silver);
  #undef COMBINE
  return r;
 }
 // Only the narrow band needs metric distances. Propagate their signs
 // along each line to determine the interior of each individual loft.
 void raster(int first,int count,bool hind,bool trunk){
  float band=1.08f;
  int xlo=nx-1,xhi=0,ylo=ny-1,yhi=0,zlo=nz-1,zhi=0;
  for(int i=first;i<first+count;i++){
   auto [a,b,c]=ts[i];Face f=face(i);
   if(len2(cross(f.u,f.v))<1.e-16f)continue;
   int l[3],r[3],lim[]={nx,ny,nz};
   for(int k=0;k<3;k++){
    float p=src[a].p[k],q=src[b].p[k],t=src[c].p[k];
    l[k]=max(0,int(ceilf((min(p,min(q,t))-band-low[k])/dx)));
    r[k]=min(lim[k]-1,int(floorf((max(p,max(q,t))+band-low[k])/dx)));
   }
   xlo=min(xlo,l[0]);xhi=max(xhi,r[0]);ylo=min(ylo,l[1]);yhi=max(yhi,r[1]);zlo=min(zlo,l[2]);zhi=max(zhi,r[2]);
   // Updating the closest distance directly keeps sharp silhouette lines
   // from turning into ridges between neighboring faces.
   for(int z=l[2];z<=r[2];z++)
   for(int y=l[1];y<=r[1];y++){
    V p=pos(l[0],y,z);int idx=index(l[0],y,z);
    for(int x=l[0];x<=r[0];x++,idx++,p.x+=dx){
     auto &hit=near[idx];
     auto bary=f.weights(p);
     V v=p-f.get(bary);
     float d=len2(v);
     if(d<min(fabsf(hit.d),band*band)){
      hit.d=copysignf(d,dot(v,normal(i,bary)));
      hit.ti=i;
     }
    }
   }
  }
  for(int z=zlo;z<=zhi;z++)for(int y=ylo;y<=yhi;y++){
   bool inside=false;
   float height=low.y+y*dx;
   float bridge=(hind?2.47f:2.56f)*smooth(14.f,27.f,height)+.065f;
   for(int x=xlo;x<=xhi;x++){
    int idx=index(x,y,z);
    auto hit=near[idx];near[idx]=Pick{};
    float d;
    if(hit.ti<0){
     if(!inside)continue;
     d=-band;
    }else{
     d=copysignf(sqrtf(fabsf(hit.d)),hit.d);
     inside=d<0;
    }
    auto &g=grid[idx];
    if(g.t0==-1 && g.d>0){
      g={d,1,hit.ti,-1};
    }else if(d>-band&&g.d>-band&&d<band&&g.d<band){
     float k=min(bridge,1.96f*min(band-d,band-g.d)+.6f);
     k=max(.01f,k);
     float weight=clamp1(.5f+.5f*(d-g.d)/k);
     float dist=mix(d,g.d,weight)-k*weight*(1-weight);
     if(weight<=0)g={d,1,hit.ti,-1};
     else if(weight<1)g={dist,weight,g.t0,hit.ti};
    }else if(d<g.d)g={d,1,hit.ti,-1};
   }
  }
 }
 void takeOver(){
  int tri=0;
  for(auto &c:pieces){
   int count=2*c.u*c.v;
   raster(tri,count,c.name.find("Hind")!=string::npos,c.name=="Torso");
   tri+=count;
  }
  vector<Pick>().swap(near);
 }
};


Point mergeSample(const Point &a,const Point &b,float w){
 Point q;
 q.p=mix(a.p,b.p,w);q.n=mix(a.n,b.n,w);q.c=mix(a.c,b.c,w);q.ao=mix(a.ao,b.ao,w);
 q.skin=blend(a.skin,b.skin,w);
 auto &f=q.fur;
 f.dir=mix(a.fur.dir,b.fur.dir,w);
 f.length=mix(a.fur.length,b.fur.length,w);
 f.lift=mix(a.fur.lift,b.fur.lift,w);
 f.density=mix(a.fur.density,b.fur.density,w);
 f.variation=mix(a.fur.variation,b.fur.variation,w);
 f.silver=mix(a.fur.silver,b.fur.silver,w);
 return q;
}
// Diffuse the original attachment fields over the intrinsic surface. This
// lets a muscle carry some nearby skin, without influencing a separate limb
// that only happens to be nearby in space. Keep exactly four weights for glTF.
void carrySkin(int offset,int beginFace){
 constexpr int channels=8+(HRToe-FLBlade+1);
 auto slot=[](int j){return j>=FLBlade?j-FLBlade+8:j-Hips;};
 auto joint=[](int t){return t>=8?t-8+FLBlade:t+Hips;};
 int n=pts.size()-offset;
 using Group=array<float,channels>;
 vector<Group> g(n),temp(n);
 vector<float> factor(n);
 vector<int> degree(n),ptr(n+1);
 for(int i=0;i<n;i++){
  auto &v=pts[i+offset];
  for(int j=0;j<4;j++)if(v.skin.w[j]){
   int c=slot(v.skin.j[j]);
   if(c<0||c>=channels)throw runtime_error("Unexpected weight");
   g[i][c]=v.skin.w[j];
  }
  factor[i]=.04f+.91f*smooth(9,20,v.p.y);
 }
 for(size_t i=beginFace;i<tris.size();i++){
  auto [a,b,c]=tris[i];degree[a-offset]++;degree[b-offset]++;degree[c-offset]++;
 }
 for(int i=0;i<n;i++)ptr[i+1]=ptr[i]+degree[i];
 vector<int> ne(ptr[n]);fill(degree.begin(),degree.end(),0);
 for(size_t i=beginFace;i<tris.size();i++){
  auto [a,b,c]=tris[i];
  auto add=[&](int j,int k){j-=offset;ne[ptr[j]+degree[j]++]=k-offset;};
  add(a,b);add(b,c);add(c,a);
 }
 // Repeated graph heat flow. Every pass reads the last completed iterate.
 for(int k=0;k<92;k++){
  for(int i=0;i<n;i++){
   Group sum{};
   for(int j=ptr[i];j<ptr[i+1];j++){
    auto &v=g[ne[j]];
    for(int m=0;m<channels;m++)sum[m]+=v[m];
   }
   float t=factor[i];auto &w=g[i];
   for(int m=0;m<channels;m++)temp[i][m]=(1-t)*w[m]+(t/degree[i])*sum[m];
  }
  temp.swap(g);
 }
 for(int i=0;i<n;i++){
  auto &w=g[i];
  Skin a{};a.w={};
  float threshold=0;
  for(int k=0;k<channels;k++){
   if(w[k]<=threshold)continue;
   int j=3;
   if(w[k]<a.w[j]){threshold=w[k];continue;}
   threshold=a.w[j];
   while(j>0&&w[k]>a.w[j-1]){a.w[j]=a.w[j-1];a.j[j]=a.j[j-1];j--;}
   a.w[j]=w[k];a.j[j]=joint(k);
  }
  float total=0;
  for(float &x:a.w){x=max(0.f,x-threshold);total+=x;}
  if(total<1.e-6f)throw runtime_error("Indeterminate skin group");
  for(float &x:a.w)x/=total;
  pts[i+offset].skin=a;
 }
}

void polygonize(Grid &g){
 int offset=pts.size(),beginFace=tris.size();
 g.output.assign(g.n,-1);
 int step[]={1,g.nx,g.nxy};
 auto &out=g.output;auto &grid=g.grid;
 int diff[8]={0,1,g.nx,g.nx+1,g.nxy,g.nxy+1,g.nxy+g.nx,g.nxy+g.nx+1};
 V deltas[]={{1,0,0},{0,1,0},{0,0,1}};
 for(int z=0;z<g.nz-1;z++)for(int y=0;y<g.ny-1;y++)for(int x=0;x<g.nx-1;x++){
  int idx=g.index(x,y,z);
  int mask=0;
  for(int j=0;j<8;j++) if(grid[idx+diff[j]].d<0)mask|=1<<j;
  if(mask==0||mask==255)continue;
  V local;float count=0;
  for(int j=0;j<8;j++){
   for(int k=0;k<3;k++){
    if((j>>k)&1)continue;
    int other=j+(1<<k);
    if(!(((mask>>j)^(mask>>other))&1))continue;
    float a=grid[idx+diff[j]].d,b=grid[idx+diff[other]].d;
    local+=V(j&1,(j>>1)&1,(j>>2)&1)+deltas[k]*(a/(a-b));
    count++;
   }
  }
  local=local/count;
  V p=g.pos(x,y,z)+local*g.dx;
  Point v;float seen=0;
  for(int j=0;j<8;j++){
   auto &n=grid[idx+diff[j]];
   if(n.t0<0)continue;
   float w=((j&1)?local.x:1-local.x)*((j&2)?local.y:1-local.y)*((j&4)?local.z:1-local.z);
   if(w<.0001f)continue;
   Point a=g.sample(n.t0,p);
   if(n.t1>=0)a=mergeSample(a,g.sample(n.t1,p),1-n.weight);
   v=seen==0?a:mergeSample(v,a,w/(w+seen));
   seen+=w;
  }
  if(seen==0)throw runtime_error("No skin weights on surface at "+to_string(x)+","+to_string(y)+","+to_string(z));
  v.p=p;
  out[idx]=pts.size();pts.push_back(v);
  for(int k=0;k<3;k++){
   if(!((mask^(mask>>(1<<k)))&1))continue;
   int a=step[(k+1)%3],b=step[(k+2)%3];
   int A=out[idx],B=out[idx-a],C=out[idx-a-b],D=out[idx-b];
   if(min({A,B,C,D})<0)throw runtime_error("Corner sign mismatch on body at "+to_string(x)+","+to_string(y)+","+to_string(z));
   if(!(mask&1))swap(B,D);
   if(len2(pts[A].p-pts[C].p)<len2(pts[B].p-pts[D].p)){
    tris.push_back({A,B,C});tris.push_back({C,D,A});
   }else{
    tris.push_back({A,B,D});tris.push_back({D,B,C});
   }
  }
 }
 // A few passes remove voxel anisotropy and diffuse attachment weights
 // into the skin over muscles that slide visibly under the coat.
 int nn=pts.size()-offset,nt=tris.size()-beginFace;
 vector<V> sums(nn);
 vector<Skin> sk(nn);
 vector<int> degree(nn);
 for(int pass=0;pass<5;pass++){
  fill(sums.begin(),sums.end(),V{});
  fill(degree.begin(),degree.end(),0);
  for(size_t i=beginFace;i<tris.size();i++){
   auto [a,b,c]=tris[i];
   auto add=[&](int a,int b){
    int id=a-offset;
    sums[id]+=pts[b].p;
    int d=++degree[id];sk[id]=d>1?blend(sk[id],pts[b].skin,1.f/d):pts[b].skin;
   };
   add(a,b);add(b,c);add(c,a);
  }
  for(int j=0;j<nn;j++)if(degree[j]){
   auto &v=pts[offset+j];
   float trunk=smooth(12,24,v.p.y);
   if(pass<5)v.p=mix(v.p,sums[j]/degree[j],.31f+.25f*trunk);
   float w=pass<=2?.54f:.67f*trunk;
   v.skin=blend(v.skin,sk[j],w);
  }
 }
 fill(sums.begin(),sums.end(),V{});
 for(size_t i=beginFace;i<tris.size();i++){
  auto [a,b,c]=tris[i];
  V normal=cross(pts[b].p-pts[a].p,pts[c].p-pts[a].p);
  sums[a-offset]+=normal;sums[b-offset]+=normal;sums[c-offset]+=normal;
 }
 for(int j=0;j<nn;j++)pts[offset+j].n=norm(sums[j]);
 carrySkin(offset,beginFace);
 cout<<"skin: "<<nn<<" pts, "<<nt<<" faces\n";
}
template<typename Fn>void build(Fn loft,float spacing=.219f){
 vector<Point> previous;vector<Tri> oldtri;vector<Chart> oldcharts;
 pts.swap(previous);tris.swap(oldtri);charts.swap(oldcharts);
 loft();
 Grid skin(spacing,std::move(pts),std::move(tris),std::move(charts));
 pts.swap(previous);tris.swap(oldtri);charts.swap(oldcharts);
 skin.takeOver();
 polygonize(skin);
}
}

