#pragma once
// Lip surface adjustments in skull-local cm. Apply at the end of jaw()
// before tooth, tongue, whisker and fur construction. Chart sizes, point
// order and the two rigid dental attachments remain unchanged.
namespace mouthfit {
void upper(Point &point,float u){
 V &p=point.p;
 float x=fabsf(p.x),y=p.y,z=p.z,s=sgn(p.x);
 if(z< -3.41f||u<.355f)return;
 // Keep the lip close to the gum along the canine. Round the upper
 // margin of the pad continuously into the corner of the mouth.
 float margin=smooth(.535f,.676f,u)*smooth(.826f,.71f,u);
 float tuft=bell((z-6.635f)/.707f)*smooth(.75f,1.5f,x);
 float roll=bell((z-4.57f)/1.144f);
 p.y+=margin*(.082f*roll-.051f*tuft)*smooth(7.38f,6.89f,z);
 float front=smooth(4.69f,6.45f,z);
 float seal=smooth(4.29f,5.62f,z)*smooth(7.52f,6.82f,z)*bell((u-.718f)/.098f);
 p.x-=s*.082f*seal*smooth(.94f,1.59f,x);
 float rim=smooth(.607f-.021f*front,.678f-.016f*front,u)*smooth(.793f,.713f,u)
          *smooth(-.52f,1.58f,z)*smooth(7.71f,7.13f,z);
 if(rim>0){
  float wet=smooth(.69f,.76f,u);
  V tint=mix(V(67,54,49),V(115,64,55),wet)*(1.f+.127f*noise(p*4.6f));
  point.c=mix(point.c,tint,.68f*rim);
  point.fur.length*=1.f-.68f*rim;
  if(rim>.691f)point.part=Rim;
 }
 // Round the return of the cheek behind the last upper tooth.
 float fan=bell((z-.11f)/1.75f)*bell((u-.654f)/.145f);
 p.x+=s*.128f*fan*smooth(1.82f,2.7f,x);
 float vault=smooth(-3.33f,-.63f,z)*smooth(2.41f,.68f,z)*smooth(.51f,.72f,u);
 p.y+=.303f*vault*smooth(3.41f,2.16f,x);
 // Close the pocket at the outside of the last molar at rest.
 float closure=bell((z-.61f)/1.15f)*bell((u-.714f)/.078f)*smooth(1.94f,2.63f,x);
 p.y-=.141f*closure;
 float line=smooth(-2.76f,-1.02f,z)*smooth(2.04f,.78f,z)
            *smooth(.664f,.751f,u)*smooth(3.51f,2.67f,x);
 point.c=mix(point.c,V(96,50,45)*(1.f+.159f*noise(p*4.46f)),line);
 point.ao=mix(point.ao,.845f,line);
 point.fur.length*=1.f-line;
 if(line>.57f)point.part=Interior;
 // The lining rolls behind the last upper molar as the lips draw apart.
 // Carry the colour of the side wall into the darker roof and keep the
 // outer coat, including the short roots along its edge, out of the fold.
 float pocket=.724f+.106f*smooth(-1.56f,-3.39f,z);
 if(z< -.99f&&z> -3.35f&&u>=pocket){
  float returnLip=smooth(.881f,.806f,u)*smooth(-3.23f,-2.63f,z)*smooth(-.97f,-1.62f,z);
  V lining=mix(V(74,35,33),V(108,51,44),smooth(2.36f,2.94f,x));
  point.c=mix(point.c,lining*(1.f+.113f*noise(p*4.47f)),.924f*returnLip);
  point.part=Interior;
  point.fur.length=point.fur.density=0.f;
 }
 // The lip overhang shelters the upper half of this fold.
 if(point.part==Interior){
  float shade=smooth(.695f,.742f,u)*smooth(1.83f,2.33f,x)
             *smooth(-2.12f,-1.18f,z)*smooth(1.54f,.54f,z);
  point.c=point.c*mix(V(1),V(.662f,.638f,.552f),shade);
  point.ao*=1.f-.122f*shade;
 }
 // The edge moves with the pull at the mouth corner. Leave the dental
 // shelf and the bridge between the nose and the eyes anchored.
 float rear=smooth(-3.41f,.69f,z)*smooth(4.985f,2.66f,z);
 float support=smooth(.366f,.645f,u)*smooth(.826f,.723f,u);
 float grip=rear*support*smooth(-.38f,-4.27f,y)*smooth(1.39f,2.14f,x);
 point.skin=blend(point.skin,Skin(s>0?LipL:LipR),(.418f+.108f*smooth(.563f,.667f,u))*grip);
 // Shape the soft return behind the upper molars. Only the inner
 // lining moves. The sockets and the hair-bearing rim stay in place.
 if(point.part==Interior){
  float recess=smooth(-2.67f,-1.83f,z)*smooth(.89f,-.27f,z)*smooth(1.91f,2.60f,x);
  float hem=smooth(.71f,.77f,u)*smooth(.876f,.806f,u);
  float wave=bell((z+.83f+.34f*(x-2.45f))/.322f);
  p.y+=hem*recess*(.209f-.078f*wave);
 }
 // The inner return of the lip meets the lower margin behind
 // the canine. Keep the outside of the pad and the bite fixed.
 float cuff=smooth(.720f,.780f,u)*smooth(.858f,.807f,u);
 float ridge=smooth(2.16f,3.63f,z)*smooth(5.13f,4.49f,z);
 p.y-=.117f*cuff*ridge;
 // Let short pale fur reach a little further over the lip at the front.
 // Keep the rolling edge clear of the tongue sweep and canine sockets.
 float tip=smooth(5.36f,6.31f,z)*smooth(7.55f,7.37f,z)*smooth(.66f,1.08f,x);
 if(tip>0.f&&u>.588f&&u<.828f){
  float edge=smooth(.588f,.650f,u)*smooth(.716f,.659f,u);
  p.y-=.086f*edge*smooth(5.91f,6.414f,z)*smooth(7.004f,6.667f,z);
  float hem=.057f*smooth(6.762f,7.36f,z);
  float light=tip*smooth(.619f,.661f,u)*smooth(.756f+hem,.705f+hem,u);
  V down=mix(V(220,209,193),V(102,86,79),smooth(.633f+1.35f*hem,.694f+.94f*hem,u));
  point.c=mix(point.c,down*(1.f+.055f*noise(p*5.36f)),light);
  point.ao=mix(point.ao,.914f,light);
  point.fur.length+=.064f*tip*bell((u-.652f-.778f*hem)/.024f);
  if(point.part==Rim&&u<.623f+(.019f+1.242f*hem)*tip)point.part=Coat;
 }
}
void lower(Point &point,float u,int j,int n){
 V &p=point.p;
 float turn=abs(2*u-1.f),z=p.z;
 if(z<-.91f)return;
 // Roll the lower lip up over the fronts of the canine sockets.
 float shelter=smooth(5.24f,6.34f,z)*smooth(7.373f,7.161f,z);
 float roll=smooth(.217f,.418f,turn)*smooth(.681f,.482f,turn);
 p.y+=.217f*shelter*roll;
 p.y+=.078f*bell((z-7.157f)/.23f)*bell((turn-.38f)/.126f);
 // Allow for the tip of the upper fang where the jaw closes over the bite.
 float sheath=bell((z-5.45f)/.82f)*bell((fabsf(p.x)-1.336f)/.579f);
 p.y-=.121f*sheath*smooth(-4.64f,-5.34f,p.y);
 // Ease the angular ends of the jaw and turn the chin under the top pad.
 float pad=smooth(6.91f,7.43f,z)*smooth(.31f,.85f,turn);
 p.y-=.036f*pad+.116f*bell((z-7.36f)/.342f)*smooth(.542f,.869f,turn);
 p.x*=1.f-.022f*pad;
 // Narrow the body of the jaw where the lower cheek teeth meet the lip.
 float hollow=smooth(.11f,1.76f,z)*smooth(5.25f,4.01f,z);
 p.x*=1.f-.062f*hollow*smooth(.25f,.475f,turn);
 float clasp=smooth(-.76f,.1f,z)*smooth(1.83f,.73f,z);
 p.x*=1.f-.023f*clasp*smooth(.23f,.498f,turn);
 p.y+=.108f*clasp*bell((turn-.39f)/.12f);
 float span=smooth(-.04f,1.55f,z)*smooth(7.366f,7.057f,z);
 float wave=noise(p*4.63f);
 float tight=smooth(5.48f,6.92f,z);
 float band=span*smooth(.365f,.47f,turn)
            *smooth(.713f+.008f*tight,.544f+.013f*tight,turn+.016f*wave);
 float crease=bell((turn-.505f)/.079f);
 V dark=mix(V(96,78,73),V(72,52,47),crease);
 dark*=1.f+.129f*wave+.083f*noise(p*12.f);
 point.c=mix(point.c,dark,band);
 point.fur.length*=1.f-.838f*band;
 point.ao*=1.f-.076f*band;
 if(band>.612f)point.part=Rim;
 // Where the lip ends, the external cheek wraps around the back of the jaw.
 float wrap=smooth(2.19f,2.84f,abs(p.x))*smooth(1.41f,.14f,z)*smooth(.281f,.483f,turn);
 point.c=mix(point.c,V(158,147,138)*(1.f+.147f*wave),wrap);
 point.fur.length=mix(point.fur.length,max(.285f,point.fur.length),wrap);
 if(wrap>.53f)point.part=Coat;
 // Stagger the last full contour by half a sample to balance the two
 // diagonals of the closing strip. Join the inner lip and underside along
 // a shared front edge without a visible opening below the incisors.
 if(j==n-1){
  float t=turn+sgn(u-.5f)*.0155f*bell((turn-.5f)/.174f);
  float side=smooth(.489f,.408f,turn);
  p.y=mix(-4.21f+.514f*cosf(PI*t),p.y,side);
 }
 if(j==n){
  float arc=1.f-abs(2.f*turn-1.f);
  p=V(sgn(u-.5f)*.22f*arc,-4.21f,7.43f);
  point.c=V(135,123,110)*(1.f+.061f*noise(p*9.45f));
  point.fur.length=.073f;
  point.part=Coat;
 }
 // Round the outer chin into its underside. The lower socket
 // walls and the pad below the upper canine stay at their original depth.
 if(j<n-1&&z>3.03f&&turn>.455f){
  float x=fabsf(p.x);
  float shoulder=smooth(3.03f,4.806f,z)*smooth(5.293f,4.976f,z);
  p.y+=.129f*shoulder*smooth(.193f,1.425f,x)*smooth(.535f,.752f,turn);
  float cover=smooth(.455f,.641f,turn)*smooth(.749f,.644f,turn)
              *smooth(5.05f,5.30f,z)*smooth(5.977f,5.419f,z);
  p.x-=sgn(p.x)*.065f*cover;
  p.y+=.091f*cover;
  float seat=smooth(5.96f,6.62f,z);
  float underside=smooth(.566f+.157f*seat,.743f+.141f*seat,turn);
  float rise=smooth(5.48f,6.075f,z)*smooth(7.325f,7.035f,z);
  p.y+=.192f*rise*underside*smooth(.106f,1.26f,x);
  float taper=smooth(5.465f,5.93f,z)*smooth(6.526f,6.075f,z);
  p.x*=1.f-.051f*taper*smooth(.518f,.677f,turn);
  // Expose the pale tips over the mentum. The outer edge lies flatter.
  float chin=smooth(5.07f,6.37f,z)*smooth(.54f,.693f,turn);
  point.c=point.c*(V(1.f)+V(.254f,.218f,.193f)*chin);
  point.ao*=1.f+.047f*chin;
  float trim=smooth(5.07f,5.59f,z)*smooth(7.32f,6.37f,z);
  point.fur.length*=1.f-.369f*trim*smooth(.6f,.76f,turn)*smooth(.6f,1.11f,x);
 }
}
void cheek(Point &point,float u,float v){
 V &p=point.p;
 float bend=sinf(PI*v),s=sgn(p.x);
 // Set the commissure behind the molars and roll the cheek into the ruff.
 float gain=smooth(.113f,.694f,v);
 float edge=smooth(.263f,.688f,u)*(1.f-.961f*smooth(.69f,.971f,u));
 float tuck=smooth(.734f,.97f,v);
 float returnFold=smooth(.636f,.854f,u)*smooth(.59f,.174f,v)*smooth(.03f,.196f,v);
 p.x+=s*((.892f-.579f*tuck)*edge*gain-.214f*returnFold);
 p.z-=gain*(1.02f+.139f*p.z);
 p.z-=.279f*edge*smooth(.026f,.221f,v)*smooth(.69f,.31f,v);
 p.y+=.181f*bend*edge;
 float seam=smooth(.64f,.725f,u)*smooth(.808f,.722f,u)*smooth(.46f,.17f,v);
 point.c=mix(point.c,V(88,68,60)*(1.f+.106f*noise(p*7.71f)),seam);
 point.fur.length*=1.f-.682f*seam;
 float fold=smooth(.717f,.773f,u)*smooth(.26f,.093f,v);
 p.x-=s*.079f*fold;
 point.c=mix(point.c,V(167,155,141)*(1.f+.11f*noise(p*3.15f)),fold);
 point.fur.length=mix(point.fur.length,.37f,fold);
 point.ao=mix(point.ao,.927f,fold);
 float pull=.565f*smooth(-2.4f,2.2f,p.z)*smooth(.21f,.679f,u);
 float grip=bell((u-.643f)/.195f)*smooth(.047f,.49f,v);
 float seat=mix(pull,.473f-.069f*tuck,grip);
 point.skin=blend(Skin(Jaw),Skin(Skull,s>0?LipL:LipR,seat),v);
 // Seat the lower end of the cheek inside the raised lip so the two
 // margins meet without a projecting tip at the corner of the mouth.
 float clasp=smooth(.535f,.688f,u)*smooth(.79f,.715f,u)*smooth(.34f,.042f,v);
 p.x-=s*.19f*clasp;
}
void shape(){
 for(const auto &ch:charts){
  bool mask=ch.name=="Mask",jaw=ch.name=="Mandible",fold=ch.name=="Cheeks";
  if(!mask&&!jaw&&!fold)continue;
  int sign=sgn(pts[ch.start+ch.u/2+(ch.u+1)*(ch.v/2)].p.x);
  for(int j=0;j<=ch.v;j++)for(int i=0;i<=ch.u;i++){
   Point &p=pts[ch.start+i+(ch.u+1)*j];
   float u=float(i)/ch.u,v=float(j)/ch.v;
   if(mask)upper(p,u);
   else if(jaw)lower(p,u,j,ch.v);
   else cheek(p,u,v);
  }
  oral::normals(ch,jaw?-1:mask?-sign:sign);
  if(jaw)for(int j=0;j<=ch.v;j++){
   int first=ch.start+(ch.u+1)*j,last=first+ch.u;
   pts[first].n=pts[last].n=norm(pts[first].n+pts[last].n);
  }
  if(jaw){
   int row=ch.start+(ch.u+1)*ch.v;
   for(int i=0;i<=ch.u/4;i++)for(int side:{-1,1}){
    auto &a=pts[row+ch.u/2+side*i],&b=pts[row+(side<0?i:ch.u-i)];
    b.p=a.p;
    a.n=b.n=norm(V(1.95f*a.p.x,0,1));
   }
   // The lower incisors stay in their sockets. The free part of the
   // lip can draw down from the crown to the cervical margin. Assess
   // the front seam after welding so both sides have equal weights.
   for(int i=ch.start;i<row+ch.u+1;i++){
    auto &a=pts[i];
    V p=a.p;
    float front=smooth(5.46f,6.52f,p.z);
    float top=smooth(-4.805f,-4.228f,p.y);
    float edge=smooth(6.735f,7.195f,p.z+.505f*abs(p.x));
    float rim=smooth(-4.315f,-3.68f,p.y);
    float pull=front*top*(.29f+.71f*edge)*(.64f+.36f*rim);
    // The lip edge rolls down most just in front of the canine.
    // Around the incisors the outer pad follows at half amplitude.
    float crest=smooth(6.27f,6.965f,p.z)*smooth(-4.143f,-3.58f,p.y)
               *smooth(.49f,1.36f,abs(p.x));
    a.skin=blend(a.skin,Skin(Jaw,LowerLip,.5f+.48f*crest),pull);
   }
  }
 }
}
}
