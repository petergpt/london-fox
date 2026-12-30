#pragma once
#include "coat.hpp"
namespace haunch27 {
// Signed comb corrections in degrees. 1.5 cm knots per side of the body.
inline float comb(float y,float z,bool left){
 static constexpr signed char knots[2][12][10]={
  {
   { -2, -3, -8,-14, -5, -8, -6, -3,-15, -3},
   { -3,-10,-20,-14,  4,  8,  4,  5,-13,  0},
   { -8,-14,  4, -5,  7, 21, 27, 16,-23,  5},
   {-19, -6, -5, -1,  9, 18, 22, 10,  0,  3},
   {-14, -4,  2,  5, 21,  6,  7,  4, 17, -2},
   {  0,  2,  0, 10, 11,  8,-15,-30,-14,-17},
   {  4,  6, 14, 10, 16, -1,  6,  2,  6,-11},
   {  4, -1, 11, 14,  9, -9,  0, 24,-11,-12},
   { 10, 10,  0, 10, 19,-22, -5, 13, -1, -4},
   { 12,  5, -5,-17,-31,-16,  3, -6,  1, -4},
   { 12, 10, -3, -6,  6, 28, 16,-11, 13, 24},
   {  8,  8, 11, 14,  2,  0,  0, -1,  5, 12},
  },
  {
   {  2,  3,  5,  6, -2,  2,  4,  9, 10,  2},
   {  3, 10, 17,  5, -5, -6,-12,  3,  5,  1},
   {  6,  9,-19,-11, -8,-16,-21,  0,  5, 10},
   { 11, -6,-14,-10, -9,-24,-16,  2,  6,  5},
   {  9, -8,-11,  0, -8, -8, -2, -2,-10,  4},
   {  3, -5,-14, 11,  1, -4, 12,  2,  0, -5},
   { -2, -8,-12, -2, -1, 10, -1, -5, -9, -6},
   { -2, -5,  5,  0,  7, 20, -5,-31,-30, -8},
   {-11,  1,  0, 18, 28, 23,-14, -5,-14,  6},
   {-10,  0, 18, 25, 23, -1, -4, -3,  8,  6},
   { -6, -8, -2,  1, -4,-10, -9, -2,  3,  6},
   { -6,-18,-20,-20,-28,-15,-13,-10, -5, -6},
  },
 };
 const float u=clamp((y-19.5f)/1.5f,0.f,10.999f),v=clamp((z+21.f)/1.5f,0.f,8.999f);
 const int i=int(u),j=int(v);
 const auto& a=knots[left?1:0];
 float t=smooth(0.f,1.f,v-j);
 return mix(mix(float(a[i][j]),float(a[i][j+1]),t),
            mix(float(a[i+1][j]),float(a[i+1][j+1]),t),smooth(0.f,1.f,u-i));
}

// Continue the flank into the outer thigh. All measurements are in
// neutral skin space. Leave the caudal sleeve and seated underside alone.
void refine(Strand& h){
 const V p=h.root,n=h.n;
 const float x=fabsf(p.x),s=sgn(p.x),y=p.y,z=p.z;
 if(z>=-6.7f||z<=-24.5f||y<=19.4f||y>=38.3f)return;
 for(int k=0;k<4;k++)if(h.skin.w[k]>0){
  const int j=h.skin.j[k];
  if((j>=Skull&&j<=EarTipR)||(j>=Brush0&&j<=NasalBridge)||j==HLFoot||j==HRFoot||j==HLToe||j==HRToe)return;
 }
 const float cap=smooth(32.3f,35.1f,y)*smooth(-14.25f,-18.1f,z);
 const float skirt=max(smooth(-21.43f,-19.97f,z)*smooth(4.05f,5.42f,x),smooth(32.41f,34.7f,y));
 const float outsideSeat=smooth(-24.6f,-23.06f,p.z+h.delta.z);
 const float use=skirt*outsideSeat*smooth(19.4f,22.45f,y)*smooth(-6.7f,-9.95f,z)*smooth(38.3f,37.31f,y)*smooth(-24.5f,-22.77f,z);
 if(use<.001f)return;
 const V t=proj(h.delta,n);
 const float span=len(t);
 if(span<.094f)return;
 V along=t/span,side=cross(n,along);
 const V mid=p+.597f*h.delta+.426f*h.bow;
 const float field=noise(mid*1.17f),curl=noise(mid*3.15f),grain=noise(p*16.9f);
 const float u=y+.412f*field+.17f*curl,v=z+.384f*field+.141f*grain;
 const float g=smooth(.77f,1.f,h.ao);
 const float sidewall=smooth(3.7f,5.61f,x)*smooth(.05f,.54f,s*n.x);
 const float notch=sidewall*bell((v+12.2f-.29f*(u-29.f))/3.68f)*bell((u-29.44f)/4.4f);
 const float rear=smooth(-15.08f,-19.37f,v);
 const float rearward=rear*max(smooth(3.15f,5.2f,x),cap);
 const float ridge=bell((u-33.73f)/2.75f)*bell((v+14.27f)/2.87f);
 const float trousers=smooth(33.f,28.f,u)*smooth(-7.6f,-11.4f,v);
 // Comb the coarse part of the flow across the crown, keeping
 // the underlying variation among individual hair directions.
 const float fair=smooth(2.56f,5.03f,x)*(.34f+.66f*sidewall);
 const float seam=bell((v+13.61f+.53f*(u-31.44f))/3.58f)*bell((u-31.44f)/3.72f)*sidewall;
 const float rollEdge=bell((v+17.76f)/4.41f)*smooth(26.4f,30.8f,u)*smooth(2.6f,4.9f,x);
 const float seamSide=p.x<0.f?1.f:.55f;
 float a=rad*fair*comb(y+.11f*field,z+.069f*curl,p.x>0.f);
 // Interleave short locks on the upper rump and carry longer outer
 // ones backwards over them. No width, binding, root or dye changes.
 const V seed=p+.794f*h.delta+.308f*h.bow;
 const Guide tuft=cell(seed,.347f,along);
 const Guide roll=cell(seed,.537f,along);
 const Guide wisp=cell(seed,.207f,along);
 const float fold=sidewall*bell((u-29.6f)/3.32f)*bell((v+13.71f)/3.9f);
 const float apron=sidewall*bell((u-27.51f)/4.84f)*bell((v+17.61f)/3.09f);
 const float wool=.91f*rearward+.45f*ridge+.17f*trousers;
 const float layer=clamp1(.96f*fold+.58f*apron+.17f*trousers);
 const float crown=smooth(26.2f,31.38f,y)*smooth(-15.33f,-18.8f,z);
 const float gate=smooth(.881f,1.011f,h.ao);
 const float wave=noise(mid*1.99f);
 const float fan=smooth(-.59f,.47f,gate*.37f+wave+.39f*tuft.pm(712)-.23f);
 const float follow=(.18f+.82f*fan)*gate;
 const V target=proj(V(s*.27f,-.881f+.38f*field,-.44f+.64f*wave),n);
 const float bend=atan2f(dot(target,side),dot(target,along));
 a+=follow*clamp(bend,-1.11f,1.11f)*(.217f*seam*seamSide+.167f*rollEdge);
 a+=.031f*ridge*wave;
 float accent=clamp(1.18f*roll.pm(141)+.87f*tuft.pm(831)+.31f*curl,-1.f,1.f);
 float rollOut=clamp(1.16f*roll.pm(438)+.58f*field+.47f*noise(3.2f*seed),-1.f,1.f);
 float pad=clamp1(.4f*cap+.72f*rearward+.29f*apron);
 float pale=smooth(139.f,205.f,h.c.y);
 float dark=smooth(119.f,51.f,h.c.y);
 const float rake=clamp(.96f*tuft.pm(35)+.72f*noise(mid*2.48f)+.28f*field,-1.f,1.f);
 const float split=clamp(1.47f*tuft.pm(719)+.46f*wisp.pm(75)+.34f*curl,-1.f,1.f);
 const float twist=dot(.89f*tuft.offset+.52f*wisp.offset,side);
 a+=(.031f+.246f*wool)*rake+(.038f+.203f*wool)*grain+.187f*crown*rollOut+.048f*layer*accent+.097f*pad*wave;
 a+=((.184f+.636f*wool)*twist+(.48f*layer+1.21f*pad)*dot(roll.offset,side))/max(.46f,span);
 a*=use;
 const float limit=min(.738f,(.634f+.085f*pad)/max(.39f,span));
 a=clamp(a,-limit,limit);
 const float c=cosf(a),r=sinf(a);
 V guide=along*c+side*r,across=side*c-along*r;
 float guard=smooth(.58f,.96f,.39f*tuft.pm(147)+.83f*grain+.24f*curl)*g;
 // Let the guards overlap the crease while the shorter undercoat
 // retains the contour of the original thigh.
 float exposed=smooth(.89f,1.f,h.ao);
 float length=1.f+use*(.049f*notch+.07f*ridge-.145f*rearward+.026f*trousers
      +(.06f+.149f*wool)*split+.114f*guard
      +exposed*(.176f*layer+.095f*apron+.082f*trousers)*(.74f+.46f*accent)
      +.149f*follow*seam*seamSide+.112f*rollEdge*follow);
 // Alternate which of the original guard colours reaches the surface.
 float level=clamp(1.78f*tuft.pm(181)+.46f*wisp.pm(21)+.69f*curl,-1.f,1.f);
 float barbs=(.039f+.033f*sidewall+.193f*wool)*(pale-dark)*level;
 float lift=use*(barbs+.026f*ridge-.033f*notch+pad*(.095f+.13f*g)+.125f*guard
             +(.034f+.201f*wool)*split+.033f*grain+.126f*pad*rollOut
             +.084f*layer*(dark-pale*.295f)+.071f*apron*accent
             +.027f*follow*seam*seamSide+.075f*follow*rollEdge)*min(1.15f,span+.347f);
 lift=clamp(lift,-.268f*span,.384f*span);
 float gap=min(dot(h.delta,n),dot(h.delta+2.f*h.bow,n));
 lift=max(lift,-max(0.f,gap-.048f));
 V delta=span*(length*guide-along)+lift*n;
 V tangent=proj(h.bow,n);
 V bow=dot(tangent,along)*guide+dot(tangent,side)*across-tangent;
 bow+=use*min(1.24f,span)*((.018f+.106f*rearward)*grain+.042f*wisp.pm(843)-.215f*a+.064f*pad*accent+.094f*rollEdge*wave+.106f*pad*split)*across;
 bow+=n*(use*rearward*(.088f+.049f*curl+.038f*rake));
 float gain=min(1.f,.789f/max(.01f,len(delta)));
 h.delta+=gain*delta;
 h.bow+=gain*bow;
}
}
