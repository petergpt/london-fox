// Exact distance to the triangle containing the closest point. Compute the
// sign independently with three parity tests through the entire skin. Each
// dynamically bounded block is a small Morton run on the material surface.
#pragma once
namespace inside {
constexpr int batch=48;
struct Box {
 V lo=V(1.e7f),hi=V(-1.e7f);
 inline void add(V p){
  for(int a=0;a<3;a++){lo[a]=min(lo[a],p[a]);hi[a]=max(hi[a],p[a]);}
 }
};
struct Result {
 float d2=1.e10f;
 int face=-1;
 V bary;
 V delta;
 int votes[3]={0,0,0};
 void candidate(int t,V b,V q){
  float ds=len2(q);
  if(ds<d2){d2=ds;face=t;bary=b;delta=q;}
 }
 void nearFace(int t,V u,V v,V w){
  // All arguments already translated to the joint.
  V ab=v-u,ac=w-u;
  V n=cross(ab,ac);
  float den=len2(n);
  if(den>1.e-14f){
   float s=dot(n,cross(u,ab)), r=dot(n,cross(ac,u));
   if(s>=0&&r>=0&&s+r<=den){
    float y=r/den,z=s/den;
    candidate(t,V(1-y-z,y,z),u+ab*y+ac*z);
    return;
   }
  }
  for(int j=0;j<3;j++){
   V a=j==0?u:(j==1?v:w);
   V d=(j==0?v:(j==1?w:u))-a;
   float k=clamp1(-dot(a,d)/max(1.e-20f,len2(d)));
   V b;b[j]=1-k;b[(j+1)%3]=k;
   candidate(t,b,a+k*d);
  }
 }
 void votesFor(V a,V b,V c,int k){
  const int x=(k+1)%3,y=(k+2)%3;
  double i=(double)b[x]*c[y]-(double)b[y]*c[x];
  double j=(double)c[x]*a[y]-(double)c[y]*a[x];
  double h=(double)a[x]*b[y]-(double)a[y]*b[x];
  if(min({i,j,h})<0&&max({i,j,h})>0)return;
  double den=i+j+h;
  if(abs(den)<1.e-16)return;
  if((a[k]*i+b[k]*j+c[k]*h)/den>0)votes[k]^=1;
 }
};
}
extern "C" void moving_skin_depth(int nf,int nv,int nj,int nt,int ns,
 const V* rest,const Weight* w,const int* tri,const Rows* pose,const V* piv,float* answer){
 using namespace inside;
 const int nb=(nt+batch-1)/batch;
 vector<Box> blocks(nb);
 vector<V> p(nv);
 for(int f=0;f<nf;f++){
  const Rows* M=pose+f*nj;
  for(int i=0;i<nv;i++){
   V q;
   for(int j=0;j<4;j++)q+=M[w[i].j[j]](rest[i])*w[i].w[j];
   p[i]=q;
  }
  for(int h=0;h<nb;h++){
   Box b;
   for(int i=h*batch*3;i<min(nt,(h+1)*batch)*3;i++)b.add(p[tri[i]]);
   blocks[h]=b;
  }
  for(int i=0;i<ns;i++){
   V joint=piv[f*ns+i];
   Result r;
   float ub=1.e14f;
   int seed=-1;
   for(int a=0;a<nb;a++){
    V d=p[tri[3*a*batch]]-joint;
    if(len2(d)<ub){ub=len2(d);seed=a*batch;}
   }
   if(seed>=0)r.candidate(seed,V(1,0,0),p[tri[3*seed]]-joint);
   for(int h=0;h<nb;h++){
    V a=blocks[h].lo-joint,b=blocks[h].hi-joint;
    bool x=a.x<=0&&b.x>=0,y=a.y<=0&&b.y>=0,z=a.z<=0&&b.z>=0;
    bool rx=y&&z&&b.x>0,ry=z&&x&&b.y>0,rz=x&&y&&b.z>0;
    V d={max(0.f,max(a.x,-b.x)),max(0.f,max(a.y,-b.y)),max(0.f,max(a.z,-b.z))};
    bool test=len2(d)<=r.d2+1.e-7f;
    if(!test&&!rx&&!ry&&!rz)continue;
    for(int t=h*batch;t<min(nt,(h+1)*batch);t++){
     const int* face=tri+3*t;
     V u=p[face[0]]-joint,v=p[face[1]]-joint,w0=p[face[2]]-joint;
     if(test)r.nearFace(t,u,v,w0);
     if(rx)r.votesFor(u,v,w0,0);
     if(ry)r.votesFor(u,v,w0,1);
     if(rz)r.votesFor(u,v,w0,2);
    }
   }
   float* a=answer+9*(f*ns+i);
   int count=r.votes[0]+r.votes[1]+r.votes[2];
   a[0]=(count>1?1:-1)*sqrtf(r.d2);
   a[1]=r.face;a[2]=count;
   for(int k=0;k<3;k++){a[k+3]=r.bary[k];a[k+6]=r.delta[k];}
  }
 }
}
