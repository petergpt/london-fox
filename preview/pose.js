const foxPose=(()=>{
 const controls=[
  ['turn','Head turn',-32,32],['raise','Chin lift',-20,24],['lean','Head tilt',-18,18],
  ['scan','Gaze across',-12,12],['glance','Gaze up',-8,8],
  ['left','Left ear',-24,33],['right','Right ear',-24,33],
  ['sweep','Tail sweep',-38,38],['plume','Tail lift',0,32]]
 const neutral=()=>controls.map(()=>0)
 const clamp=x=>Math.max(0,Math.min(1,x))
 const ease=x=>{const t=clamp(x);return t*t*(3-2*t)}
 const add=(a,b)=>a.map((x,i)=>x+b[i])
 const scale=(v,f)=>v.map(x=>f*x)
 const diff=(a,b)=>a.map((x,i)=>x-b[i])
 const cross=(a,b)=>[a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]]
 const unit=v=>scale(v,1/Math.max(.00001,Math.hypot(...v)))
 const direction=(g,j,col)=>[g[12*j+col],g[12*j+4+col],g[12*j+8+col]]
 const center=(g,j)=>direction(g,j,3)
 function allowed(s){
   const b=s?.joint
   return s?.n===1240&&s.j>=59&&b&&b[35]===7&&b[39]===8&&b[4*21+3]===8&&
     b[4*47+3]===1&&Math.abs(b[34]-36.41)<.01&&Math.abs(b[4*58+2]+58.45)<.01
 }
 function sample(t,f){
   if(!t||!t.enabled)return null
   const k=t.keys
   if(!k.length)return t.offset
   let i=0
   while(i<k.length&&k[i].frame<f)i++
   if(!i||i===k.length)return k[i?i-1:0].values
   const a=k[i-1],b=k[i]
   if(f===b.frame)return b.values
   const h=b.frame-a.frame,u=(f-a.frame)/h
   const prev=k[i-2],next=k[i+1]
   const before=prev?a.frame-prev.frame:0,after=next?next.frame-b.frame:0
   // A monotone Hermite curve preserves an uninterrupted sweep through
   // a middle key while easing into each actual change of direction.
   const slope=(x,y,p,q)=>x*y<=0?0:3*(p+q)/((2*q+p)/x+(q+2*p)/y)
   return a.values.map((v,j)=>{
     const w=b.values[j],speed=(w-v)/h
     const m=prev?slope((v-prev.values[j])/before,speed,before,h):0
     const n=next?slope(speed,(next.values[j]-w)/after,h,after):0
     const result=v+(w-v)*ease(u)+h*u*(1-u)*((1-u)*m-u*n)
     return Math.max(Math.min(v,w),Math.min(Math.max(v,w),result))
   })
 }
 function limits(s,f){
   const g=s.world
   const high=center(g,8)[1],pivot=center(g,47)[1]
   // Fold away the neck offset as the mandible approaches the legs or
   // litter. A raised head can take a larger turn than a sniffing one.
   const throat=ease((high-12)/13.8)*(1-ease((f-103)/17)*ease((159-f)/15))
   const tail=ease((pivot-8)/15)*ease((f-44)/18)
   return [throat,tail]
 }
 function pose(s,f,v){
   if(!v||!allowed(s)||!v.some(x=>x!==0))return null
   const g=s.world,b=s.joint,skin=s.bones
   const before=center(g,8)
   const [neck,tail]=limits(s,f)
   // A rotation is specified as a world axis-angle in degrees. Apply
   // it to each descendant, including the secondary skin controls.
   const use=new Uint8Array(s.j)
   function rotate(j,vector){
     const a=Math.hypot(...vector)
     if(a<1e-8)return
     const [x,y,z]=scale(vector,1/a)
     const h=a*Math.PI/180,c=Math.cos(h),sn=Math.sin(h),t=1-c
     const aa=c+x*x*t,ab=x*y*t-z*sn,ac=x*z*t+y*sn
     const ba=y*x*t+z*sn,bb=c+y*y*t,bc=y*z*t-x*sn
     const ca=z*x*t-y*sn,cb=z*y*t+x*sn,cc=c+z*z*t
     const [X,Y,Z]=center(g,j)
     use.fill(0)
     for(let i=j;i<s.j;i++){
       if(i!==j&&!use[b[i*4+3]])continue
       use[i]=1
       for(let k=0;k<4;k++){
         const u=i*12+k
         const p=g[u]-(k===3?X:0),q=g[u+4]-(k===3?Y:0),r=g[u+8]-(k===3?Z:0)
         g[u]=aa*p+ab*q+ac*r+(k===3?X:0)
         g[u+4]=ba*p+bb*q+bc*r+(k===3?Y:0)
         g[u+8]=ca*p+cb*q+cc*r+(k===3?Z:0)
       }
     }
   }
   const [yaw,raise,lean,scan,glance,left,right,swing,lift]=v
   const up=[0,1,0]
   const axes=()=>[direction(g,8,0),direction(g,8,1),direction(g,8,2)]
   const [rightward,,face]=axes()
   const turn=add(scale(up,yaw),add(scale(rightward,-raise),scale(face,-lean)))
   // Keep an oblique head turn inside the natural range of the neck.
   const neckGain=neck*Math.min(1,36/Math.max(.001,Math.hypot(...turn)))
   for(const [id,w]of [[6,.19],[7,.37],[8,.44]])rotate(id,scale(turn,neckGain*w))
   const [x,y,z]=axes()
   const eyes=add(scale(y,scan),scale(x,-glance))
   rotate(19,eyes);rotate(20,eyes)
   for(const [sidedness,j,degrees]of [[1,21,left],[-1,22,right]]){
     const gain=ease((before[1]-5)/9)
     const swivel=add(scale(y,degrees*sidedness),add(scale(z,-.30*degrees*sidedness),scale(x,-.13*degrees)))
     rotate(j,scale(swivel,gain*.84))
     rotate(j+2,scale(swivel,gain*.16))
   }
   if(tail>0&&(lift||swing)){
     // Distribute the bend over the brush, leaving the sacrum seated.
     // Rotate the tip up about the horizontal tangent of its own arc.
     const rear=diff(center(g,58),center(g,48))
     const axis=unit(cross(rear,up))
     const q=add(scale(up,-swing),scale(axis,lift))
     const weights=[.045,.104,.159,.174,.174,.132,.099,.061,.035,.017]
     for(let i=0;i<weights.length;i++)rotate(48+i,scale(q,weights[i]*tail))
   }
   for(let i=0;i<s.j;i++){
     const j=i*4
     for(let k=i*12;k<i*12+12;k+=4){
       skin[k]=g[k];skin[k+1]=g[k+1];skin[k+2]=g[k+2]
       skin[k+3]=g[k+3]-g[k]*b[j]-g[k+1]*b[j+1]-g[k+2]*b[j+2]
     }
   }
   return {offset:diff(center(g,8),before),neck,tail}
 }
 return {controls,neutral,allowed,sample,pose,limits}
})()

// WebGPU • London Fox. Local assets are compact rest-space attributes. We upload
// the new pose only. Reuse the shadow maps while the camera orbits a still.
