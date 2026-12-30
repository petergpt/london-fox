#pragma once

namespace earPile {
// Match the two pinnae by their named chart, independent of their
// absolute offset in a particular body build. Retain the original random
// sequence, strand count, barycentric roots and joint attachments.
constexpr int width=89,height=55;
inline bool supports(const Chart& chart){
 return chart.name=="Auricles"&&chart.u==width-1&&chart.v==height-1;
}

// The two 88 by 54 charts are welded at their seam. Interpolate the
// angle on its short arc around the roll. Coordinates stay on the skin.
struct Record{
 uint32_t index;
 float arc,t,micro,macro;
 bool guard,left;
 uint16_t va,vb,vc;
 float x,y;
};
vector<Record> records;
inline float station(float row){return 9.17f-11.96f*powf(max(0.f,1.f-row/(height-1)),1.17f);}
void record(size_t index,int a,int b,int c,float x,float y,float z,bool guard,float micro,float macro){
 if(min({a,b,c})<0||max({a,b,c})>=2*width*height)return;
 int i=a%width,j=b%width,k=c%width;
 if(max({i,j,k})==width-2){
  if(!i)i=width-1;
  if(!j)j=width-1;
  if(!k)k=width-1;
 }
 float arc=(i*x+j*y+k*z)*(22.f/(width-1));
 float row=((a/width)%height)*x+((b/width)%height)*y+((c/width)%height)*z;
 float t=station(row);
 // Include both basal leaves. Their normal updates extend one row
 // beyond the position changes. The right socket reaches deeper.
 if(t>0.f||a>=width*height){
  records.push_back({uint32_t(index),arc,t,micro,macro,guard,a<width*height,
                     uint16_t(a),uint16_t(b),uint16_t(c),x,y});
 }
}

// A low, bifurcating ridge rises on the inner surface of the ear. A
// shallower channel runs alongside it. Retain the back of the shell.
float ridgeHeight(float a,float t,bool left){
 if(t<=1.03f||t>=7.54f||a<=2.51f||a>=10.21f)return 0.f;
 const float rise=smooth(1.03f,2.20f,t)*smooth(7.54f,5.52f,t);
 const float span=smooth(2.51f,3.86f,a)*smooth(10.21f,8.72f,a);
 const float turn=bell((t-3.68f)/1.61f);
 const float step=a-(left?5.04f:5.15f)-.47f*turn-.16f*(t-3.16f);
 const float crest=bell(step/.72f);
 const float recess=bell((step-1.43f)/.88f);
 const float fork=bell((step-1.31f+1.21f*(t-3.06f))/.61f)*bell((t-2.8f)/1.24f);
 const float well=bell((a-8.14f)/1.11f)*bell((t-3.16f)/1.73f);
 return rise*span*(.159f*crest-.060f*recess+.135f*fork-.063f*well);
}

// Move each strand with its original attachment triangle, preserving
// stand-off and comb angle. Work on the rest pose so the two bend
// controllers carry the relief with the rest of the cartilage.
void shapeBowl(vector<Point>& pts,vector<Strand>& hairs,const vector<Chart>& charts){
 constexpr int count=width*height;
 struct Shift{V p,n;};
 vector<Shift> d(count*2);
 int base=0;
 for(const auto& chart:charts)if(supports(chart)){
  if(base>=count*2)break;
  const V forward=norm(V(0,.30f,8.09f));
  const bool left=base==0;
  const float side=left?1.f:-1.f;
  const V up=norm(V(side*4.12f,8.09f,-.30f));
  const V across=cross(up,forward)*side;
  for(int j=0;j<height;j++){
   // The left pouch flares at its foot. The right edge runs closer
   // to its shaft, with a narrower outside shoulder below the apex.
   // Stretch the entire ring, keeping the inner and outer skins paired.
   const float t=station(j);
   const float insert=smooth(.98f,2.24f,t)*smooth(9.04f,8.69f,t);
   const float medial=left?
       -.048f*bell((t-5.86f)/2.04f)+.022f*bell((t-8.55f)/.63f):
       -.072f*bell((t-4.21f)/.82f)+.065f*bell((t-6.90f)/1.71f);
   const float outer=left?
       .121f*bell((t-3.26f)/1.95f)+.130f*bell((t-8.18f)/.58f):
       -.154f*bell((t-3.53f)/2.48f)-.039f*bell((t-7.70f)/1.37f);
   float x[width],lo=1.e6f,hi=-lo;
   for(int i=0;i<width;i++){
    x[i]=dot(across,pts[chart.start+j*width+i].p);
    lo=min(lo,x[i]);hi=max(hi,x[i]);
   }
   for(int i=0;i<width;i++){
    const float offset=insert*mix(medial,outer,(x[i]-lo)/max(hi-lo,.01f));
    d[base+j*width+i].p=across*offset+forward*ridgeHeight(i*.25f,t,left);
    // The low right socket sits inside the cheek contour. Carry the
    // lateral wall and its roots inward, easing out below the white hem.
    if(!left){
     const float lateral=(x[i]-lo)/max(hi-lo,.01f);
     const float socket=smooth(-1.56f,-.135f,t)*smooth(1.026f,.257f,t);
     d[base+j*width+i].p.x+=.347f*socket*smooth(.47f,.953f,lateral);
    }
    // The front of the left pouch curls back under the short outer
    // leaf. The right fold is shorter with a rounder lower corner.
    const float a=i*.25f;
    if(left){
     const float leaf=smooth(8.84f,10.98f,a)*smooth(15.62f,12.83f,a);
     const float tuck=leaf*smooth(.27f,1.27f,t)*smooth(3.25f,2.08f,t);
     const float lower=smooth(.46f,1.28f,t)*smooth(2.28f,1.62f,t);
     const float pleat=bell((a-14.32f-.083f*(t-3.52f))/.44f)*smooth(2.15f,3.09f,t)*smooth(4.75f,4.18f,t);
     const float hem=lower*smooth(10.46f,12.57f,a)*smooth(15.53f,14.28f,a);
     d[base+j*width+i].p+=(-.298f*forward+.028f*up)*tuck+across*(.046f*hem-.095f*pleat);
    }else{
     const float leaf=smooth(9.74f,11.85f,a)*smooth(15.31f,13.49f,a);
     const float rise=leaf*smooth(.86f,1.88f,t)*smooth(3.78f,2.56f,t);
     const float heel=leaf*smooth(.27f,1.15f,t)*smooth(2.08f,1.47f,t);
     d[base+j*width+i].p+=up*(.084f*rise+.067f*heel);
     // The reverse wall of the inside roll clears the pale pile
     // as she turns the open cup away from the forehead.
     const float lip=smooth(17.38f,19.81f,a)*smooth(21.94f,20.18f,a);
     const float back=lip*smooth(2.04f,3.13f,t)*smooth(6.89f,5.21f,t);
     const float m=a>17.f?a-22.f:a;
     const float fold=smooth(-1.94f,-.76f,m)*smooth(3.48f,1.41f,m);
     const float curl=fold*smooth(1.51f,2.68f,t)*smooth(6.86f,5.49f,t);
     d[base+j*width+i].p+=(-.117f*across-.041f*forward)*back+across*(.102f*curl);
    }
   }
  }
  for(int j=1;j<height-1;j++)for(int i=0;i<width;i++){
   const int v=j*width+i,w=v+chart.start;
   const int low=i?v-1:v+width-2,high=i<width-1?v+1:v-width+2;
   V u=d[base+high].p-d[base+low].p;
   V t=d[base+v+width].p-d[base+v-width].p;
   if(len2(u)+len2(t)<1.e-13f)continue;
   V x=pts[chart.start+high].p-pts[chart.start+low].p,y=pts[w+width].p-pts[w-width].p;
   V prior=norm(cross(x,y));
   V turn=(norm(cross(x+u,y+t))-prior)*sgn(dot(prior,pts[w].n));
   d[base+v].n=norm(pts[w].n+turn)-pts[w].n;
  }
  for(int i=0;i<count;i++){
   pts[chart.start+i].p+=d[base+i].p;
   pts[chart.start+i].n+=d[base+i].n;
   d[base+i].n=pts[chart.start+i].n;
  }
  base+=count;
 }
 for(const auto& r:records){
  auto& h=hairs[r.index];
  const auto &a=d[r.va],&b=d[r.vb],&c=d[r.vc];
  const float z=1.f-r.x-r.y;
  const V move=r.x*a.p+r.y*b.p+z*c.p;
  const V next=norm(r.x*a.n+r.y*b.n+z*c.n);
  if(len2(move)+len2(next-h.n)<1.e-14f)continue;
  const V u=cross(h.n,next);
  auto rotate=[&](V v){
   V dv=cross(u,v);
   return v+dv+cross(u,dv)/(1.f+dot(h.n,next));
  };
  h.delta=rotate(h.delta);
  h.bow=rotate(h.bow);
  h.root+=move-(next-h.n)*.013f;
  h.n=next;
 }
}

// Use the same parting across the skin and the shafts. Apply after
// the coarser volume fields so the two leaves keep their own colour.
void apply(V& pigment,float& ao,Strand* h,float arc,float t,bool left,bool guard,float micro,float macro){
 // The pale inner hairs end just below the soot-coloured cap. Keep
 // this part of the pigment continuous over the welded final ring.
 if(t>8.33f){
  float tip=smooth(8.49f,8.97f,t+.184f*micro);
  float dark=tip*(left?.51f:.76f)*(guard&&macro>.15f?.45f:1.f);
  pigment=mix(pigment,V(44,40,34),dark);
 }
 if(t<.55f||t>9.03f)return;
 const float s=left?1.f:-1.f;
 const V axis=norm(V(s*4.12f,8.09f,-.30f));
 const V front=norm(cross(V(1,0,0),axis));
 const V side=cross(axis,front)*s;
 const float tuft=.61f*micro+.39f*macro;
 const float root=smooth(.55f,1.34f,t)*smooth(9.03f,8.72f,t);
 const float raised=guard?1.f:.34f;
 const float hair=root*(1.f+.28f*tuft);
 auto band=[](float u,float a,float b,float c,float d){
  return smooth(a,b,u)*smooth(d,c,u);
 };
 auto shade=[&](V colour,float amount){
  pigment=mix(pigment,colour*(1.f+.081f*tuft),clamp1(amount*root));
 };
 auto extend=[&](V v,float amount){
  if(!h||amount<=.001f)return;
  V move=v*(amount*hair*raised);
  h->delta+=move;
  h->bow+=h->n*(len(move)*.17f);
  h->delta+=h->n*max(0.f,-dot(h->delta,h->n));
 };
 // Distal fringe. The pale hairs grow on the crest, within the
 // larger roll. Break the fine edge with groups from the same guide.
 float m=arc>17.f?arc-22.f:arc;
 float run=band(t,.86f,1.94f,7.18f,8.60f);
 // The right roll is shallower. The white tips stop short of the
 // dark return, which remains visible between the two upright ears.
 float fold=left?1.f:smooth(-.92f,-.21f,m);
 float rim=bell((m+.46f-.09f*macro)/.68f)*run*fold;
 float lip=bell((m-1.24f)/.95f)*run*fold;
 shade(V(145,110,89),lip*(left?.52f:.24f));
 shade(V(250,245,228),rim*(guard?.92f:.58f));
 // A narrow ivory ridge shows along the medial edge. The fox's
 // right ear has longer flax hairs where the lip joins the brow.
 float white=band(t,1.06f,1.96f,left?4.65f:3.61f,left?6.16f:4.66f);
 float crest=band(m,-1.89f,-1.12f,left?.65f:1.12f,left?1.20f:1.89f);
 shade(V(255,254,235),white*crest*fold*(left?.99f:(guard?.91f:.61f)));
 extend(-side*.014f+axis*(.041f+.030f*macro),rim*white);
 float edge=band(arc,12.10f,12.81f,13.39f,left?13.74f:14.08f)*band(t,2.11f,3.15f,6.33f,7.86f);
 shade(V(251,249,226),edge*(guard?.91f:.68f));
 extend(side*(.015f+.014f*macro)+axis*(.019f+.049f*micro),edge);
 // A charcoal cap broken by a few white points at the apex.
 float cap=smooth(7.35f,8.58f,t+.18f*micro);
 float dark=max(smooth(3.9f,1.1f,fabsf(m))*fold,band(arc,8.75f,12.73f,14.44f,16.2f));
 shade(V(64,53,44),dark*cap*(guard&&micro>.09f?.07f:.64f));
 // Scattered warm guard groups on the dark back, growing toward its
 // centre seam. The charcoal shell falls away into the reddish socket.
 float back=band(arc,14.94f,15.85f,19.18f,left?20.5f:19.96f)*band(t,2.04f,3.37f,7.7f,8.76f);
 float soot=bell((arc-17.21f+.23f*(t-4.63f))/.74f);
 shade(V(45,41,37),back*(.39f+.18f*tuft));
 shade(V(66,58,53),back*(guard?.5f:.12f)*smooth(.31f,.87f,tuft));
 extend(axis*.07f+side*(.065f*(soot-.43f)),back);
 // Cinnamon shadow of the well. Short pale fingers from the inner
 // wall lie over the darker velvet lining.
 float well=band(arc,5.75f,7.29f,9.72f,10.86f)*band(t,.76f,1.92f,6.87f,8.35f);
 shade(V(143,102,82),well*(left?.55f:.52f));
 float comb=band(arc,2.71f,4.57f,6.24f,7.43f)*band(t,1.8f,2.93f,5.89f,7.37f);
 shade(V(240,225,199),comb*(guard?.43f:.13f));
 extend(side*.171f+axis*(.114f*macro-.067f),comb*max(.09f,.68f+tuft));
 if(arc>9.16f&&arc<16.f&&t<5.78f){
  // The two leaves of the marginal pouch. A short, angled parting
  // separates them. The fine fringe below it points down and out.
  float a=arc+.061f*micro;
  float cut=t-(left?2.700f:2.945f)-.319f*(a-10.53f)+.017f*macro;
  float slit=bell(cut/(left?.148f:.132f))*band(a,9.63f,10.50f,11.62f,left?12.59f:12.28f);
  float leaf=band(a,9.69f,10.82f,13.78f,14.31f)*smooth(.36f,-.08f,cut);
  float wing=band(a,9.73f,10.60f,11.33f,12.1f)*band(cut,.01f,.22f,1.26f,1.92f);
  float gap=bell((a-(left?11.22f:11.57f)-.27f*(t-2.2f))/.282f)*bell((cut+.685f)/.39f);
  float border=band(a,12.01f,12.93f,13.82f,14.34f)*band(t,.98f,1.71f,3.87f,4.83f);
  shade(left?V(196,184,165):V(143,129,120),wing*(left?.15f:.50f));
  shade(V(249,244,223),wing*bell((cut-.31f)/.27f)*(left?.95f:.22f));
  shade(left?V(248,247,232):V(215,211,196),leaf*(left?.73f:.89f));
  shade(V(247,244,221),border*(left?.90f:.47f));
  if(!left){
   // A short run of pale guards climbs out of the right pouch. Keep
   // the underlying cinnamon visible between groups on the return.
   float stripe=band(a,11.47f,12.43f,13.19f,13.56f)*band(t,2.84f,3.47f,4.98f,5.72f);
   shade(V(253,249,231),stripe*smooth(248.f,159.f,pigment.y)*(guard?.95f:.65f));
  }
  shade(V(104,83,68),gap*(left?.58f:.48f));
  // Pale undercoat grows below the slit on the short right leaf.
  float slope=bell((cut+.17f)/.294f)*band(a,10.25f,11.01f,12.f,12.77f);
  shade(V(233,229,210),slope*(left?.34f:.73f));
  shade(left?V(87,69,53):V(100,84,72),slit*(left?.98f:.77f));
  if(!left){
   // The lower turn on the short leaf is a warmer cream.
   // Keep both the dark dividing line and the pale tips intact.
   float wash=band(a,10.6f,11.65f,13.64f,14.36f)*band(t,1.02f,1.53f,3.42f,4.35f);
   pigment=pigment*mix(V(1,1,1),V(.994f,.966f,.885f),wash*smooth(95.f,194.f,pigment.y));
  }
  extend(side*(left?.061f:.066f)-axis*(left?.024f:.053f),border*leaf);
  extend(side*(left?.008f:.043f)+axis*.005f,border*(1.f-leaf));
  float valley=slit*(left?.88f:.67f);
  if(left){
   // The lower furrow opens above the reddish fringe.
   float part=bell((a-12.61f-.16f*(t-2.43f))/.275f)*band(t,1.35f,1.89f,3.43f,4.33f);
   shade(V(93,79,63),.53f*part);
   valley=max(valley,part);
   // The second lip wraps around the outside of the ear and only
   // becomes prominent as the fox turns its head.
   float groove=bell((a-14.36f-.079f*(t-3.61f))/.357f)*band(t,2.73f,3.32f,4.13f,4.74f);
   float hook=bell((a-14.34f)/.26f)*band(t,1.30f,1.58f,1.82f,2.07f);
   float ivory=band(a,13.31f,13.76f,14.04f,14.55f)*band(t,1.1f,2.07f,4.35f,5.18f);
   float rear=band(a,14.39f,14.78f,14.91f,15.19f)*band(t,1.71f,2.65f,3.80f,4.51f);
   float velvet=band(a,14.76f,15.18f,15.55f,15.91f)*band(t,2.37f,3.85f,4.39f,5.35f);
   shade(V(214,201,173),rear*.62f);
   shade(V(52,48,43),velvet*.55f);
   shade(V(250,250,229),ivory*.83f);
   shade(V(47,35,26),max(groove*.96f,hook*.98f));
   valley=max(valley,groove);
   // The lower leaves part above the short cinnamon hairs. The
   // longer pale fringe runs along their posterior edge.
   float lower=band(a,10.08f,11.18f,12.53f,13.27f)*band(t,.55f,1.08f,1.64f,2.46f);
   float red=band(a,13.82f,14.43f,15.18f,15.49f)*band(t,.55f,1.12f,2.05f,2.87f);
   float tail=band(a,12.4f,13.19f,13.74f,14.39f)*band(t,.68f,1.35f,2.17f,3.05f);
   shade(V(132,94,68),lower*.35f);
   shade(V(246,243,220),tail*.46f);
   shade(V(107,77,61),red*.72f);
   if(h){
    h->delta*=1.f-.49f*max(lower,red);
    h->bow*=1.f-.46f*max(lower,red);
   }
  }
  ao*=1.f-.155f*valley;
  if(h){
   h->delta*=1.f-.20f*valley;
   h->bow*=1.f-.19f*valley;
  }
 }
 // Comb the inside locks into smaller, branching groups. Distances are
 // measured on the ear. The two channels part toward the lateral wall.
 const float lining=band(arc,1.65f,3.26f,6.55f,7.80f)*band(t,1.18f,2.19f,6.92f,7.88f);
 if(lining>.001f){
  const float high=left?smooth(2.19f,4.66f,t):smooth(2.83f,5.29f,t);
  const float pitch=mix(left?.72f:.83f,left?-.176f:.206f,high)+.12f*smooth(5.83f,7.24f,t);
  const float d=arc-4.42f;
  const float lane=t-d*mix(.052f,left?-.093f:-.040f,high)+.011f*d*d;
  const float phase=18.95f*lane+1.14f*sinf(4.37f*lane+s)+.51f*sinf(2.41f*lane+.63f*d)+s;
  const float branch=1.564f*phase+.29f*d-.48f*lane;
  const float lock=.65f*sinf(phase)+.35f*sinf(branch)+.26f*sinf(7.11f*lane+.58f*d)+.29f*tuft;
  const float part=smooth(.15f,-.63f,lock);
  const float ridge=smooth(-.25f,.62f,lock);
  const float reach=bell((d-.21f)/1.37f);
  const V pale=mix(V(248,247,231),V(244,206,162),smooth(3.4f,5.77f,t));
  shade(pale,lining*(.155f+.51f*ridge)*(guard?1.f:.72f));
  shade(V(104,79,62),lining*part*(guard?.334f:.464f));
  ao*=1.f-.064f*lining*part;
  if(h){
   const float length=len(h->delta);
   const float group=.041f*cosf(phase)+.019f*cosf(branch);
   const float sweep=pitch+.171f*macro+.159f*micro-.026f*d;
   V dir=norm(side+axis*sweep+front*(-.19f+.15f*tuft));
   dir=norm(dir+h->n*max(0.f,.075f-dot(dir,h->n)));
   float reachTip=length*(.69f+.32f*ridge)+reach*(.038f+.072f*ridge)*(guard?1.f:.48f);
   V cut=dir*reachTip+axis*(group*smooth(.06f,.37f,reachTip));
   V delta=mix(h->delta*(.72f+.261f*ridge),cut,left?.57f:.67f);
   h->delta=mix(h->delta,delta,lining);
   h->delta+=h->n*max(0.f,-dot(h->delta,h->n));
   h->bow=mix(h->bow,h->n*(.129f*reachTip)+axis*(.033f*reachTip-.28f*group),lining*.46f);
  }
 }
 // A separate fringe grows back from the far lip. Leave a short
 // cinnamon pile at the bottom of the bowl between the two combs.
 const float recess=band(arc,6.50f,7.51f,9.20f,10.24f)*band(t,1.25f,2.24f,6.45f,7.73f);
 const float fringe=band(arc,9.27f,10.31f,11.06f,12.06f)*band(t,3.19f,4.06f,6.83f,7.89f);
 shade(V(145,109,89),recess*.33f);
 const float under=band(arc,5.69f,6.45f,9.26f,10.35f)*band(t,1.23f,1.91f,2.45f,3.71f);
 shade(V(211,204,187),under*(left?.10f:.28f));
 // The dark tips wrap over the last few pale hairs of the roll.
 const float crown=band(m,-2.31f,-1.47f,-.46f,.34f)*smooth(6.79f,7.96f,t);
 shade(V(65,55,47),crown*.59f);
 if(h){
  h->delta*=1.f-.14f*recess;
  h->bow*=1.f-.14f*recess;
 }
 if(fringe>.001f){
  const float wave=sinf(16.81f*(t+.053f*arc)+.94f*sinf(8.27f*t)+s);
  const float tips=smooth(-.45f,.77f,.65f*wave+.54f*tuft);
  shade(V(220,211,192),fringe*(.22f+.42f*tips)*(left?1.f:.53f)*(guard?1.f:.58f));
  extend(-side*(.039f+.126f*tips)+axis*(.060f*tuft-.072f),fringe);
 }
 // The light on the lateral margin catches a thin row of pale
 // hairs. Beyond it, the dark root shows through the short pile.
 float shadow=band(arc,10.11f,11.06f,11.77f,12.32f)*band(t,4.32f,5.13f,6.65f,7.51f);
 shade(V(100,75,60),shadow*(guard?.18f:.33f));
 float wisp=band(arc,12.10f,12.86f,13.57f,14.25f)*band(t,2.86f,3.74f,5.85f,6.65f);
 if(left)wisp=max(wisp,band(arc,12.99f,13.39f,13.86f,14.51f)*band(t,1.44f,2.34f,3.85f,4.66f));
 shade(V(249,247,226),wisp*(guard?.54f:.27f));
 extend(side*(.019f+.014f*macro)+axis*(.024f+.032f*tuft),wisp);
 if(left){
  // A short row of pale hairs lies above the longer rear fringe.
  // Under the lower leaf the guard hairs are much shorter.
  float returnEdge=band(arc,10.56f,11.91f,12.97f,13.86f)*band(t,3.64f,4.25f,4.82f,5.62f);
  shade(V(85,62,47),returnEdge*(guard?.11f:.36f));
  float lip=band(arc,13.15f,13.71f,14.04f,14.32f)*band(t,2.81f,3.46f,4.79f,5.31f);
  shade(V(251,249,227),lip*.84f);
  extend(side*.039f+axis*.043f,lip);
  float curl=band(arc,12.16f,12.86f,13.62f,14.17f)*band(t,1.12f,1.54f,2.59f,3.07f);
  shade(V(249,247,231),curl*.26f);
  extend(side*.029f-axis*.089f,curl);
  if(h){
   float foot=band(arc,9.86f,11.05f,13.13f,14.53f)*band(t,.55f,.74f,1.04f,1.52f);
   h->delta*=1.f-.63f*foot;
   h->bow*=1.f-.55f*foot;
  }
 }else{
  float brim=band(arc,11.54f,12.27f,13.53f,14.12f)*band(t,2.47f,3.45f,4.86f,5.63f);
  shade(V(252,250,236),brim*(guard?.85f:.65f));
  float turn=band(m,-.94f,-.27f,.61f,1.69f)*band(t,3.66f,4.79f,6.58f,7.93f);
  shade(V(131,98,74),turn*(guard?.26f:.46f));
  // A few backward-facing guard groups on the dark reverse edge
  // can project past the cream hairs when the open side turns away.
  float pale=band(m,-.47f,.04f,1.08f,1.65f)*band(t,1.69f,2.54f,5.08f,6.46f);
  float sootEdge=band(m,-3.2f,-2.47f,-2.02f,-1.36f)*band(t,1.81f,2.53f,5.04f,6.73f);
  shade(V(253,250,236),pale*(guard?.24f:.18f));
  extend(-side*.154f+axis*.023f-front*.074f,sootEdge*smooth(137.f,64.f,pigment.y));
 }
 float down=band(arc,5.44f,7.22f,9.85f,11.26f)*band(t,7.31f,8.11f,8.43f,8.83f);
 shade(V(230,208,173),down*(guard?.55f:.33f));
 // The short pale pile forms a dense roll. Broaden its base
 // without lengthening the guards or covering the dark return.
 const float welt=band(arc,11.82f,12.25f,13.31f,14.02f)*band(t,2.96f,3.52f,5.14f,6.55f);
 const float rail=band(m,-.87f,-.19f,.64f,1.42f)*band(t,1.95f,2.91f,5.71f,6.72f);
 const float nap=max(welt,.44f*rail)*smooth(94.f,171.f,pigment.z);
 shade(V(253,250,234),nap*(guard?.28f:.66f));
 if(h)h->width*=1.f+nap*(guard?.21f:.59f);
 pigment=capped(pigment);
}

// The short chestnut hairs under the right fold follow the outer wall
// down and back to the cheek. Retain the white return and the black back.
inline void cuff(Strand& h,float arc,float t) {
 const float warmth=(h.c.x-h.c.z)/(h.c.x+h.c.z+12.f);
 const float outer=smooth(6.69f,9.26f,arc)*smooth(17.78f,15.01f,arc);
 const float guard=outer*smooth(-1.62f,-.458f,t)*smooth(1.21f,.443f,t)*smooth(.14f,.26f,warmth);
 if(guard<.001f)return;
 const float L=len(h.delta);
 const V lay=proj(V(.25f,-.83f,-.95f)+h.delta*.53f,h.n);
 const V target=norm(lay)*(.068f+.257f*L)+h.n*(.035f+.053f*L);
 h.delta=mix(h.delta,target,guard);
 h.bow=mix(h.bow,.21f*h.bow+.022f*h.n,guard);
}

void finish(vector<Point>& points,vector<Strand>& fur,const vector<Chart>& charts){
 shapeBowl(points,fur,charts);
 for(const auto& r:records){
  auto& h=fur[r.index];
  apply(h.c,h.ao,&h,r.arc,r.t,r.left,r.guard,r.micro,r.macro);
  if(!r.left&&r.t<1.21f)cuff(h,r.arc,r.t);
 }
 int side=0;
 for(auto& chart:charts)if(supports(chart)){
  for(int row=0;row<height;row++)for(int col=0;col<width;col++){
   auto& p=points[chart.start+row*width+col];
   apply(p.c,p.ao,nullptr,(col%(width-1))*(22.f/(width-1)),station(row),side==0,false,0.f,0.f);
  }
  side++;
 }
 vector<Record>().swap(records);
}
}
