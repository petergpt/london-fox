class FoxStage{
 static async create(canvas){
   if(!navigator.gpu)throw Error('This edition needs WebGPU. Turn on graphics acceleration in a WebGPU browser.')
   const adapter=await navigator.gpu.requestAdapter({powerPreference:'high-performance'})
   if(!adapter)throw Error('No WebGPU adapter. Check that browser graphics acceleration is enabled.')
   const device=await adapter.requestDevice({label:'London Fox'})
   const stage=new FoxStage(canvas,device,adapter.info)
   await stage.initialize()
   return stage
 }
 constructor(canvas,device,info){
   this.canvas=canvas
   this.device=device
   this.samples=4
   this.adapter=info
   this.errors=0
   this.inFlight=0; this.refining=false
   this.settledSamples=9
   this.captureSamples=25
   this.errorText=''
   device.onuncapturederror=e=>{
     this.errors++; this.errorText=e.error.message
     if(this.errors<4)error(Error('GPU error · '+this.errorText))
   }
   device.lost.then(e=>{
     if(e.reason!=='destroyed')error(Error('The GPU connection closed. Reload to restore 3D. '+e.message))
   })
   this.ctx=canvas.getContext('webgpu')
   this.format=navigator.gpu.getPreferredCanvasFormat()
   this.ctx.configure({device,format:this.format,alphaMode:'premultiplied'})
   this.modelBuffers=[]
   this.sizeTargets=[]
   this.currentKey=''
   this.resetHistory()
 }
 resetHistory(){
   this.staticKey=''
   this.iteration=0
   this.historyIndex=0
 }
 // Empty inputs for the optional woodland bindings.
 async habitat(){
    const view=format=>this.device.createTexture({size:[1,1,1],format,usage:GPUTextureUsage.TEXTURE_BINDING}).createView()
    this.woods=view('rgba8unorm-srgb')
    this.foreground=view('rgba8unorm')
 }

 async prepareDaylight(){
   const size=[27,56,109], d=this.device
   const packed=binary('daylight')
   const unpacked=new Blob([packed]).stream().pipeThrough(new DecompressionStream('gzip'))
   const a=new Uint8Array(await new Response(unpacked).arrayBuffer())
   const n=size[0]*size[1]*size[2]*4
   if(a.length!==4*n)throw Error('Incomplete daylight volume.')
   this.exposureField={}
   for(let i=0;i<4;i++){
     const cal=d.createTexture({label:'Local irradiance',dimension:'3d',size,format:'rgba8snorm',
       usage:GPUTextureUsage.TEXTURE_BINDING|GPUTextureUsage.COPY_DST})
     d.queue.writeTexture({texture:cal},a.subarray(i*n,i*n+n),
       {bytesPerRow:size[0]*4,rowsPerImage:size[1]},size)
     this.exposureField[21+i]=cal.createView()
   }
 }
 async prepareResponse(){
   const size=[35,77,152], d=this.device
   const packed=binary('response')
   const unpacked=new Blob([packed]).stream().pipeThrough(new DecompressionStream('gzip'))
   const a=new Uint8Array(await new Response(unpacked).arrayBuffer())
   const n=size[0]*size[1]*size[2]*4
   if(a.length!==4*n)throw Error('Incomplete daylight volume.')
   this.localField={}
   for(let i=0;i<4;i++){
     const cal=d.createTexture({label:'Local irradiance',dimension:'3d',size,format:'rgba8snorm',
       usage:GPUTextureUsage.TEXTURE_BINDING|GPUTextureUsage.COPY_DST})
     d.queue.writeTexture({texture:cal},a.subarray(i*n,i*n+n),
       {bytesPerRow:size[0]*4,rowsPerImage:size[1]},size)
     this.localField[25+i]=cal.createView()
   }
 }
 async prepareTint(){
   const size=[33,75,147], d=this.device
   const packed=binary('tint')
   const unpacked=new Blob([packed]).stream().pipeThrough(new DecompressionStream('gzip'))
   const a=new Uint8Array(await new Response(unpacked).arrayBuffer())
   const n=size[0]*size[1]*size[2]*4
   if(a.length!==4*n)throw Error('Incomplete daylight volume.')
   this.tintField={}
   for(let i=0;i<4;i++){
     const cal=d.createTexture({label:'Local irradiance',dimension:'3d',size,format:'rgba8snorm',
       usage:GPUTextureUsage.TEXTURE_BINDING|GPUTextureUsage.COPY_DST})
     d.queue.writeTexture({texture:cal},a.subarray(i*n,i*n+n),
       {bytesPerRow:size[0]*4,rowsPerImage:size[1]},size)
     this.tintField[29+i]=cal.createView()
   }
 }
 async prepareBrow(){
   const d=this.device, size=[148,35,54]
   const bytes=binary('brow')
   const stream=new Blob([bytes]).stream().pipeThrough(new DecompressionStream('gzip'))
   const texels=new Uint8Array(await new Response(stream).arrayBuffer())
   if(texels.length!==4*size[0]*size[1]*size[2])throw Error('Incomplete facial illumination')
   const texture=d.createTexture({label:'Light in the facial coat',dimension:'3d',size,format:'rgba8snorm',
      usage:GPUTextureUsage.TEXTURE_BINDING|GPUTextureUsage.COPY_DST})
   d.queue.writeTexture({texture},texels,{bytesPerRow:size[0]*4,rowsPerImage:size[1]},size)
   this.browResponse=texture.createView()
 }
 async initialize(){
   await this.prepareBrow()
   const tintReady=this.prepareTint()
   const responseReady=this.prepareResponse()
   const prepared=this.prepareDaylight()
   const habitat=this.habitat()
   const d=this.device
   const gpu=GPUBufferUsage
   const bed=new Float32Array(binary('ground').buffer)
   this.bed=d.createBuffer({label:'Ground relief',size:bed.byteLength,usage:gpu.STORAGE|gpu.COPY_DST})
   d.queue.writeBuffer(this.bed,0,bed)
   const module=d.createShaderModule({label:'Skin, light and coat',code:foxWGSL})
   const diagnostics=await module.getCompilationInfo()
   const fatal=diagnostics.messages.filter(m=>m.type==='error').map(m=>'Line '+m.lineNum+' · '+m.message)
   if(fatal.length)throw Error(fatal.join('\n'))
   const render=(vs,fs,settings,targets=[{format:'rgba16float'}])=>d.createRenderPipelineAsync({
     layout:'auto',label:vs,vertex:{module,entryPoint:vs},
     ...(fs?{fragment:{module,entryPoint:fs,targets}}:{}),...settings
   })
   const compute=entryPoint=>d.createComputePipelineAsync({layout:'auto',label:entryPoint,compute:{module,entryPoint}})
   const depthStencil={format:'depth24plus',depthWriteEnabled:true,depthCompare:'less-equal'}
   const settings={depthStencil,multisample:{count:this.samples}}
   ;[this.deform,this.shadow,this.light,this.groom,this.drawHair,this.finish,this.deposit,this.integrate,this.below,this.spill,this.across,this.along,this.sumGroups,this.drawList]=await Promise.all([
     compute('shape'),render('shadowVS',null,{depthStencil:{format:'depth32float',depthWriteEnabled:true,depthCompare:'less'}}),
     render('modelVS','modelFS',settings),compute('groom'),
     render('coatVS','coatFS',{...settings,primitive:{topology:'triangle-strip'}}),
     render('screenVS','finishFS',{},[{format:this.format},{format:'rgba16float'}]),
     compute('deposit'),compute('integrate'),
     render('belowVS',null,{depthStencil:{format:'depth32float',depthWriteEnabled:true,depthCompare:'less'}}),
     compute('spill'),compute('across'),compute('along'),compute('sumGroups'),compute('drawList')
   ])
   this.sunSize=1536
   this.shadows=d.createTexture({label:'Skylight',size:[this.sunSize,this.sunSize,3],format:'depth32float',
     usage:GPUTextureUsage.RENDER_ATTACHMENT|GPUTextureUsage.TEXTURE_BINDING})
   this.sunViews=[0,1,2].map(baseArrayLayer=>this.shadows.createView({baseArrayLayer,arrayLayerCount:1,dimension:'2d'}))
   this.skyView=this.shadows.createView({dimension:'2d-array'})
   this.compare=d.createSampler({compare:'less-equal',minFilter:'linear',magFilter:'linear'})
   this.scene=d.createBuffer({label:'Photographic settings',size:1024,usage:gpu.UNIFORM|gpu.COPY_DST})
   this.palette=d.createBuffer({label:'Pose',size:256*48,usage:gpu.UNIFORM|gpu.COPY_DST})
   this.lag=d.createBuffer({label:'Inertial response',size:256*48,usage:gpu.UNIFORM|gpu.COPY_DST})
   this.uniform=new Float32Array(220)
   // World-space optical depth. Rebuild only when the pose or density changes.
   this.grid=[176,144,264]
   this.extinction=d.createBuffer({label:'Fibre optical depth',size:4*this.grid.reduce((a,b)=>a*b),usage:gpu.STORAGE|gpu.COPY_DST})
   this.volume=d.createTexture({label:'Translucent fur',size:this.grid,dimension:'3d',format:'rgba8unorm',usage:GPUTextureUsage.STORAGE_BINDING|GPUTextureUsage.TEXTURE_BINDING})
   this.voxels=this.volume.createView()
   this.blur=d.createSampler({minFilter:'linear',magFilter:'linear'})
   this.bindIntegration=this.group(this.integrate,{11:this.extinction,12:this.voxels})
   // Cache the studio receiver in world space, independent of camera and export size.
   this.floorSide=320
   const floorView=(label,depth=false)=>d.createTexture({label,size:[this.floorSide,this.floorSide],format:depth?'depth32float':'rgba8unorm',
     usage:GPUTextureUsage.TEXTURE_BINDING|(depth?GPUTextureUsage.RENDER_ATTACHMENT:GPUTextureUsage.STORAGE_BINDING)}).createView()
   this.underside=floorView('Underside',true)
   this.floor=floorView('Studio irradiance')
   const temp=floorView('Penumbra')
   this.bindSpill=this.group(this.spill,{0:this.scene,5:this.skyView,13:this.voxels,14:this.blur,17:this.underside,18:this.floor})
   this.bindAcross=this.group(this.across,{14:this.blur,18:temp,19:this.floor})
   this.bindAlong=this.group(this.along,{14:this.blur,18:this.floor,19:temp})
   await Promise.all([prepared,responseReady,tintReady,habitat])
 }
 group(program,items){
   const entries=Object.entries(items).map(([i,x])=>({binding:+i,resource:x instanceof GPUBuffer?{buffer:x}:x}))
   return this.device.createBindGroup({label:program.label,layout:program.getBindGroupLayout(0),entries})
 }
 acquire(raw){
   this.ok=false
   const d=this.device,b=GPUBufferUsage
   for(const x of this.modelBuffers)x.destroy()
   this.modelBuffers.length=0
   const [tag,version,vc,tc,fc,j,n,extra]=new Uint32Array(raw,0,8)
   const bytes=version===2?j*16+n*j*28:n*j*48
   if(tag!==0x466f7833||![1,2].includes(version)||j>256||!n||!vc||!tc||32+vc*24+tc*12+fc*36+bytes+extra!==raw.byteLength)throw Error('The model data is incomplete.')
   let offset=32
   const buf=(label,bytes,usage=b.STORAGE,upload=true)=>{
     const obj=d.createBuffer({label,size:Math.max(80,bytes),usage,mappedAtCreation:upload})
     this.modelBuffers.push(obj)
     if(upload){
       new Uint8Array(obj.getMappedRange()).set(new Uint8Array(raw,offset,bytes))
       obj.unmap()
       offset+=bytes
     }
     return obj
   }
   this.source=buf('Skin',vc*24)
   this.index=buf('Triangles',tc*12,b.INDEX)
   // Keep nearby roots in the same compute group. Keep the short face
   // hairs and sparse ear rims at their original width during turns.
   const target=430000
   this.previewCount=0
   this.seedOffset=0
   if(fc>target&&j>70){
     const groom=new Uint32Array(raw,offset,fc*9)
     const zoneCount=1<<14
     const group=new Uint32Array(fc),next=new Uint32Array(6*zoneCount)
     let n=target
     for(let i=0;i<fc;i++){
       const a=i*9,k=groom[a+7]&255
       const x=groom[a]<<16>>16,y=groom[a]>>16,z=groom[a+1]<<16>>16
       const keep=(k>=8&&k<=18&&z>34*256)||(k>=21&&k<=24)
       const level=i<91000?0:i<150000?1:i<240000?2:i<target?3:keep?4:5
       const tile=((z>>10)&63)<<8|((y>>10)&15)<<4|(x>>10)&15
       const index=level*zoneCount+tile
       group[i]=keep?index|0x80000000:index
       next[index]++
       if(level===4)n++
     }
     let entry=0
     for(let i=0;i<next.length;i++){
       const size=next[i];next[i]=entry;entry+=size
     }
     this.fur=d.createBuffer({label:'Groom • tiled',size:fc*40,usage:b.STORAGE,mappedAtCreation:true})
     this.modelBuffers.push(this.fur)
     const mapped=new Uint32Array(this.fur.getMappedRange())
     for(let i=0;i<fc;i++){
       const t=group[i],row=next[t&0x7fffffff]++,base=row*9
       for(let a=0;a<9;a++)mapped[base+a]=groom[i*9+a]
       mapped[fc*9+row]=(t&0x80000000)|i
     }
     this.fur.unmap()
     this.seedOffset=fc*9
     this.previewCount=n
     offset+=fc*36
   }else this.fur=buf('Groom',fc*36)
   if(80*fc>d.limits.maxStorageBufferBindingSize)throw Error('The adapter cannot fit the complete coat in a single binding.')
   this.skinned=buf('Animated skin',vc*48,b.STORAGE,false)
   this.groupCounts=buf('Visible fibre masks',(1+Math.ceil(fc/64))*32,b.STORAGE|b.INDIRECT,false)
   this.drawOrder=buf('Visible fibres',fc*20,b.STORAGE,false)
   this.bindSum=this.group(this.sumGroups,{0:this.scene,34:this.groupCounts})
   this.bindList=this.group(this.drawList,{0:this.scene,34:this.groupCounts,35:this.drawOrder})
   this.locks=buf('Animated hairs',fc*80,b.STORAGE,false)
   this.joint=version===2?new Float32Array(raw,offset,j*4).slice():null
   this.world=new Float64Array(j*12)
   this.matrices=new Float32Array(raw,offset+(version===2?j*16:0),n*j*(version===2?7:12)).slice()
   offset+=bytes
   this.extra=extra?new Float32Array(raw,offset,extra/4).slice():null
   Object.assign(this,{vc,tc,fc,j,n})
   this.bones=new Float32Array(j*12)
   this.impulse=new Float32Array(j*12)
   this.bindSkin=this.group(this.deform,{0:this.scene,1:this.palette,2:this.source,3:this.skinned})
   this.bindShadow=this.group(this.shadow,{0:this.scene,4:this.skinned})
   this.bindLight=this.group(this.light,{16:this.foreground,0:this.scene,1:this.palette,2:this.source,4:this.skinned,5:this.skyView,6:this.compare,13:this.voxels,14:this.blur})
   this.bindDeposition=this.group(this.deposit,{0:this.scene,1:this.palette,2:this.fur,11:this.extinction,20:this.bed,37:this.lag})
   this.bindBelow=this.group(this.below,{0:this.scene,4:this.skinned})
   this.floorKey=''
   this.volumeKey=''
   this.bindGroom=this.group(this.groom,{33:this.browResponse,...this.exposureField,...this.localField,...this.tintField,0:this.scene,1:this.palette,2:this.fur,5:this.skyView,6:this.compare,7:this.locks,34:this.groupCounts,13:this.voxels,14:this.blur,20:this.bed,37:this.lag})
   this.bindCoat=this.group(this.drawHair,{14:this.blur,16:this.foreground,0:this.scene,8:this.locks,36:this.drawOrder})
   this.resetHistory();this.currentKey='';this.hairKey=''
   this.ok=true
 }
 // Use adjacent poses, including the director's edited controls. This is
 // a function of the sample time alone. A cut, a dropped frame or a
 // backwards scrub cannot affect the coat after it.
 inertialPose(frame,values,behind,ahead){
   const limited=t=>Math.min(this.n-1,Math.max(0,t))
   const f=limited(frame)
   const advance=(t,v)=>{this.pose(t);foxPose.pose(this,t,v)}
   const u=this.impulse
   if(this.n!==1240||!this.joint||f===0||f===this.n-1){
     u.fill(0)
   }else{
     advance(limited(f-1),behind)
     u.set(this.bones)
     advance(limited(f+1),ahead)
     // The first video exposure lasts 66 ms, all others 40 ms.
     // Interpolate the divided difference, tapering the two endpoints.
     const time=t=>t+.65*Math.min(t,1)
     const left=time(f)-time(limited(f-1)),right=time(limited(f+1))-time(f)
     const fade=Math.min(1,f,this.n-1-f)
     const k=2/(left+right)*fade*fade*(3-2*fade)
     const before=k/left,after=k/right
     for(let i=0;i<u.length;i++)u[i]=-before*u[i]-after*this.bones[i]
     this.pose(frame)
     this.editInfo=foxPose.pose(this,frame,values)
     const center=before+after
     for(let i=0;i<u.length;i++)u[i]+=center*this.bones[i]
     return
   }
   this.pose(frame)
   this.editInfo=foxPose.pose(this,frame,values)
 }
 pose(f){
   const a=Math.max(0,Math.min(this.n-1,f)),k=Math.floor(a),h=Math.min(k+1,this.n-1)
   const n=this.j*12,m=this.matrices,g=a-k
   if(this.joint)this.interpolate(k,h,g)
   else for(let i=0;i<n;i++)this.bones[i]=m[n*k+i]*(1-g)+m[n*h+i]*g
   this.frame=k;this.mix=g;this.next=h
   return this.bones
 }
 // Local translations and unit-quaternion SLERP. Build the world frames
 // in joint order, then translate each from its bind point for skinning.
 interpolate(k,h,t){
   const b=this.joint,m=this.matrices,g=this.world,skin=this.bones
   const d0=(1-t),stride=this.j*7
   for(let i=0;i<this.j;i++){
     const a=k*stride+7*i,c=h*stride+7*i,j=i*12,bind=i*4,parent=b[bind+3]*12
     const tx=m[a]*d0+m[c]*t,ty=m[a+1]*d0+m[c+1]*t,tz=m[a+2]*d0+m[c+2]*t
     const cos=m[a+3]*m[c+3]+m[a+4]*m[c+4]+m[a+5]*m[c+5]+m[a+6]*m[c+6]
     let l=d0,r=t
     if(Math.abs(cos)<.9996&&t){
       const theta=Math.acos(Math.abs(cos)),inv=1/Math.sin(theta)
       l=Math.sin(theta*d0)*inv;r=Math.sin(theta*t)*inv
     }
     if(cos<0)r=-r
     const x=l*m[a+3]+r*m[c+3],y=l*m[a+4]+r*m[c+4],z=l*m[a+5]+r*m[c+5],w=l*m[a+6]+r*m[c+6]
     const s=2/(x*x+y*y+z*z+w*w)
     const r00=1-s*(y*y+z*z),r01=s*(x*y-w*z),r02=s*(x*z+w*y)
     const r10=s*(x*y+w*z),r11=1-s*(x*x+z*z),r12=s*(y*z-w*x)
     const r20=s*(x*z-w*y),r21=s*(y*z+w*x),r22=1-s*(x*x+y*y)
     for(let row=0;row<3;row++){
       const ix=j+4*row,par=parent+4*row
       const u=parent<0?+(row===0):g[par],v=parent<0?+(row===1):g[par+1],q=parent<0?+(row===2):g[par+2]
       const X=u*r00+v*r10+q*r20,Y=u*r01+v*r11+q*r21,Z=u*r02+v*r12+q*r22
       const T=u*tx+v*ty+q*tz+(parent<0?0:g[par+3])
       skin[ix]=g[ix]=X;skin[ix+1]=g[ix+1]=Y;skin[ix+2]=g[ix+2]=Z
       g[ix+3]=T
       skin[ix+3]=T-X*b[bind]-Y*b[bind+1]-Z*b[bind+2]
     }
   }
 }

 read(index){
   if(!this.extra||index>=this.extra.length/this.n)return 0
   const s=this.extra.length/this.n
   return this.extra[this.frame*s+index]*(1-this.mix)+this.extra[this.next*s+index]*this.mix
 }
 point(j,x,y,z,t=1){
   const a=j*12,b=this.bones
   return [0,4,8].map(i=>x*b[a+i]+y*b[a+i+1]+z*b[a+i+2]+t*b[a+i+3])
 }
 targets(w,h){
   if(this.w===w&&this.h===h)return
   this.w=w;this.h=h;this.canvas.width=w;this.canvas.height=h
   for(const t of this.sizeTargets)t.destroy()
   this.sizeTargets.length=0
   const texture=(label,format='rgba16float',sampleCount=1)=>{
     const o=this.device.createTexture({label,format,size:[w,h],sampleCount,usage:GPUTextureUsage.RENDER_ATTACHMENT|(sampleCount>1?0:GPUTextureUsage.TEXTURE_BINDING)})
     this.sizeTargets.push(o)
     return o.createView()
   }
   this.multisample=texture('Plate • 4 samples','rgba16float',this.samples)
   this.depth=texture('Depth','depth24plus',this.samples)
   this.plate=texture('Linear light')
   this.hist=[texture('Accumulation A'),texture('Accumulation B')]
   this.outputs=this.hist.map(prev=>this.group(this.finish,{0:this.scene,1:this.palette,9:this.plate,10:prev,14:this.blur,15:this.woods,16:this.foreground,19:this.floor}))
   this.resetHistory()
 }
 parameters(o,quick,iteration){
   const w=this.w,h=this.h
   const f=this.uniform
   // Portraits and full foxes can both have 61 joints (versions 02–08).
   const body=model.type==='body'
   const lens=null
   const px=lens?lens.px:Math.min(w,h)/o.span*o.zoom
   const s=Math.sin(o.yaw),c=Math.cos(o.yaw),y=Math.sin(o.pitch),b=Math.cos(o.pitch)
   const X=lens?lens.X:[c,0,s],Y=lens?lens.Y:[s*y,b,-c*y],Z=lens?lens.Z:[-b*s,y,c*b]
   this.px=px;this.view=[...X,...Y,...Z]
   const put=(n,a)=>f.set(a,n*4)
   put(0,X);put(1,Y);put(2,Z)
   let aim=lens?lens.aim:o.target
   if(!lens&&this.editInfo&&o.poseAim)aim=aim.map((x,j)=>x+this.editInfo.offset[j]*o.poseAim)
   put(3,[...aim,px])
   put(4,[w,h,...(lens?lens.pan:o.pan)])
   const steps=quick?(px>38?3:2):px>54?4:3
   this.steps=steps
   put(5,[o.bg,o.style,+quick,steps])
   this.nLocks=o.style===0?(quick?Math.min(this.fc,this.quickBudget||430000):this.fc):0
   const factor=this.nLocks>0?Math.pow(this.fc/this.nLocks,.62):1
   put(6,[this.vc,this.nLocks,factor,this.nLocks?this.fc/this.nLocks:1])
   const portrait=quick&&this.nLocks===430000&&this.previewCount>0
   f[11]=portrait?this.seedOffset:-this.seedOffset
   if(portrait){this.nLocks=this.previewCount;f[25]=this.nLocks}
   const focus=this.extra?[this.read(0),this.read(1),this.read(2)]:(body?[0,22,-5]:[0,1,0])
   put(7,[...focus,1/(body?136:36)])
   // Orthonormal sky bases. Only the first opening turns with the key light.
   const axes=(j,angle,h)=>{
     const a=Math.sin(angle),b=Math.cos(angle),r=Math.sqrt(1-h*h)
     put(8+3*j,[b,0,-a])
     put(9+3*j,[-a*h,r,-b*h])
     put(10+3*j,[a*r,h,b*r])
   }
   axes(0,o.sun-.765,.80);axes(1,.892,.58);axes(2,2.71,.69)
   const q=this.point(body?8:0,0,.741,.671,0)
   put(17,[...q,+body])
   const sample=i=>i?[(.5+i*.7548776662466927)%1-.5,(.5+i*.5698402909980532)%1-.5]:[0,0]
   const taps=o.taps||0
   // Alpha sequences retain the recorded pupil and focus, without plate occlusion.
   const recordedCoat=!!(o.woodland&&lens?.D>0&&(!o.clear||o.sequenceLens)&&o.style===0)
   const natural=recordedCoat&&body&&o.aperture===1.6
   const pupil=natural?1.25:o.aperture||0
   const density=Math.min(w/960,h/540)
   const detail=Math.max(0,Math.min(1,density-1))
   // Camera rows occupy xyz. X.w carries only the recorded lens correction.
   f[3]=natural?(quick?.38+.30*detail:taps===25?.56:1):0
   let jitter=sample(iteration)
   if(taps===3){
     const theta=.413-iteration*(Math.PI*2/3)
     jitter=[Math.cos(theta)/Math.sqrt(6),Math.sin(theta)/Math.sqrt(6)]
   }
   // The four hardware samples already cover most of the pixel.
   // Distribute extra rays in opposite pairs within two crossed
   // squares. Every odd prefix has the same centroid. Full groups of
   // eight span all quadrants with equal horizontal and vertical variance.
   if(body && !quick && !recordedCoat && !pupil && !o.movingExposure && taps!==3 && iteration){
     const n=(iteration-1)>>1, turn=n&3
     const offset=0.212+turn*Math.PI/4+(n>>2)*2.3999632297
     const r=(iteration&1?1:-1)*(turn&1?0.294:0.133)
     jitter=[Math.cos(offset)*r,Math.sin(offset)*r]
   }
   put(18,[...jitter,iteration,o.frame])
   // Old plates have 0, 6 or 10 extras. read() returns zero for absent channels.
   put(54,[this.read(10),this.read(11),this.read(12),this.read(13)])
   const origin=body?[0,36.3,36.41]:[0,0,0]
   put(19,[...origin,lens?lens.D:((o.distance??0)||0)])
   // On earlier versions the upper dental reference coincides with Skull.
   const arch=this.j>59&&this.joint?.[4*59+3]===8?this.joint.subarray(4*59,4*59+3):null
   put(53,arch&&Math.abs(arch[2]-origin[2])<1&&Math.abs(arch[1]-origin[1])<1?arch:origin)
   if(body){
     const feet=[[29,4.55,17],[35,-4.55,17],[40,5,-19.78],[45,-5,-19.78]]
     for(let k=0;k<4;k++){
       const [j,x,z]=feet[k]
       const [u,p,v]=this.point(j,x,0,z+1.33)
       const base=this.read(6+k)
       put(20+k,[u,base,v,p-base])
       // Same contact points as the anatomical pads. The toes have a separate flex joint.
       put(33+5*k,[...this.point(j,x,0,z+.99),1.43])
       for(let r=0;r<4;r++){
         const t=r-1.5,X=x+Math.sign(x)*(k<2?1:.91)*.91*t,Z=z+3.67-.61*Math.abs(t)/1.5-.075*t
         put(34+5*k+r,[...this.point(j+1,X,0,Z),.69])
       }
     }
     const chest=this.point(4,0,26,13),hip=this.point(1,0,30,-16)
     const points=[chest,hip,this.point(53,0,32.2,-43),this.point(58,0,32.2,-59)]
     const v0=this.read(6)/2+this.read(7)/2,v1=this.read(8)/2+this.read(9)/2
     points.forEach(([x,y,z],j)=>put(24+j,[x,j===0?v0:v1,z,y-(j<2?9:2)]))
     const mid=(k,axis)=>(f[80+8*k+axis]+f[84+8*k+axis])*.5
     const dx=mid(0,0)-mid(1,0),dz=mid(0,2)-mid(1,2)
     const rise=(v0-v1)/Math.max(26*26,dx*dx+dz*dz)
     const h=(v0+v1)*.5+rise*((focus[0]-mid(1,0)-dx*.5)*dx+(focus[2]-mid(1,2)-dz*.5)*dz)
     put(32,[rise*dx,rise*dz,h,(quick&&!natural)||o.style===2?0:pupil])
   }
   else f[131]=quick?0:pupil
   const tap=natural&&quick?.095+.035*detail:recordedCoat&&pupil>0?Math.max(0,Math.min(.11,.035*(density-1))):0
   put(28,[o.exposure||1.05,o.volume??1,o.clear?1:0,o.grain??(recordedCoat ? .68 : 1)])
   const cell=body?.46:.204
   put(29,[...focus.map((c,i)=>c-cell*this.grid[i]*.5-(i===2&&body?6:0)),1/cell])
   // Each pass moves the pupil on a disk. Opposite pairs keep the
   // centre of mass stable when a progressive integration stops early.
   // The virtual pupil sits at the effective camera distance of the take.
   const eye=body?this.point(8,0,36.3,36.41):this.point(0,0,0,0)
   let plane=eye.reduce((z,x,j)=>z+(x-aim[j])*Z[j],0)+(o.pull||0)
   // Two brief changes in the sharpness of the same foreground and
   // distant leaves bracket the bow. Camera Z stays parallel to world Z.
   let shift=0
   if(natural&&o.lens?.mode==='source'&&o.lens.matchFocus&&!o.pull){
     const ease=x=>{x=Math.max(0,Math.min(1,x));return x*x*(3-2*x)}
     const blend=(.56*ease((o.frame-87.5)/2)+.44*ease((o.frame-90)/18))*ease((128-o.frame)/3)
     shift=(plane-15)*blend
     plane-=shift
   }
   f[7]=quick?shift:0
   const pair=Math.floor((iteration+1)*.5)
   let theta=pair*2.3999632297+(iteration%2?0:Math.PI)
   let area=iteration?(.123+pair*.41421356237)%1:0
   if(taps===3){
     // Moment-matched triangle. All three shutter times take distinct
     // samples of the circular pupil, including at the first exposure.
     theta=.617+iteration*Math.PI*2/3
     area=.5
   }else if(iteration&&taps===9){
     // Two equal-area annuli, four quadrants apiece and a central tap.
     theta=.35+(pair-1)*Math.PI/4+(iteration%2?0:Math.PI)
     area=pair%2?.28125:.84375
   }else if(iteration&&taps===25){
     const ring=(pair-1)%3
     theta=.25+ring*2.3999632297+Math.floor((pair-1)/3)*Math.PI/4+(iteration%2?0:Math.PI)
     area=(ring+.5)*25/72
   }
   const radius=!quick&&o.style!==2?pupil*Math.sqrt(area):0
   put(30,[Math.cos(theta)*radius,Math.sin(theta)*radius,plane,lens?.D||o.distance||454])
   // Use material-specific irradiance only on releases with matching paint.
   const legacy=body&&model.number<18
   put(31,[+(o.woodland&&lens?.D>0&&!o.clear||false),+(o.movingExposure||false),tap,legacy?0:1])
   return f
 }
 encode(o,quick,iteration){
   const d=this.device,queue=d.queue
   const write=(b,a)=>queue.writeBuffer(b,0,a)
   const edit=o.rigEdit
   const values=foxPose.sample(edit,o.frame)
   const behind=foxPose.sample(edit,Math.max(0,o.frame-1))
   const ahead=foxPose.sample(edit,Math.min(this.n-1,o.frame+1))
   const motion=[o.frame,values||'',behind||'',ahead||''].join(' ')
   const changes=motion+' '+o.sun
   const changed=changes!==this.currentKey
   if(changed){
     this.inertialPose(o.frame,values,behind,ahead)
     write(this.lag,this.impulse)
     write(this.palette,this.bones)
     this.currentKey=changes
   }
   write(this.scene,this.parameters(o,quick,iteration))
   const encoder=d.createCommandEncoder({label:'Fox'})
   const compute=(p,group,n)=>{
     const pass=encoder.beginComputePass({label:p.label})
     pass.setPipeline(p);pass.setBindGroup(0,group);pass.dispatchWorkgroups(Math.ceil(n/64));pass.end()
   }
   const depth=view=>({view,depthClearValue:1,depthLoadOp:'clear',depthStoreOp:'store'})
   const color=view=>({view,clearValue:[0,0,0,0],loadOp:'clear',storeOp:'store'})
   const mesh=(pass,p,group,instance)=>{
     pass.setPipeline(p);pass.setBindGroup(0,group);pass.setIndexBuffer(this.index,'uint32')
     pass.drawIndexed(this.tc*3,1,0,0,instance)
   }
   if(changed){
     compute(this.deform,this.bindSkin,this.vc)
     this.sunViews.forEach((view,layer)=>{
       const pass=encoder.beginRenderPass({label:'Light '+layer,colorAttachments:[],depthStencilAttachment:depth(view)})
       mesh(pass,this.shadow,this.bindShadow,layer)
       pass.end()
     })
   }
   const volumeKey=[motion,this.nLocks,quick].join('|')
   if(this.nLocks&&this.volumeKey!==volumeKey){
     encoder.clearBuffer(this.extinction)
     compute(this.deposit,this.bindDeposition,this.nLocks)
     const p=encoder.beginComputePass({label:this.integrate.label})
     p.setPipeline(this.integrate);p.setBindGroup(0,this.bindIntegration)
     p.dispatchWorkgroups(this.grid[0]/8,this.grid[1]/4,this.grid[2]/4)
     p.end()
     this.volumeKey=volumeKey
   }
   const floorKey=changes+' '+this.nLocks+' '+quick
   if(model.type==='body'&&o.bg<2&&!o.clear&&!this.uniform[124]&&this.floorKey!==floorKey){
     const under=encoder.beginRenderPass({label:'Ground proximity',colorAttachments:[],depthStencilAttachment:depth(this.underside)})
     mesh(under,this.below,this.bindBelow,0)
     under.end()
     const floorPass=(p,bind)=>{
       const pass=encoder.beginComputePass({label:p.label})
       pass.setPipeline(p);pass.setBindGroup(0,bind)
       pass.dispatchWorkgroups(this.floorSide/8,this.floorSide/8);pass.end()
     }
     floorPass(this.spill,this.bindSpill);floorPass(this.across,this.bindAcross);floorPass(this.along,this.bindAlong)
     this.floorKey=floorKey
   }
   const eye=this.uniform
   const hairKey=[changes,this.nLocks,quick,...this.view,o.volume,this.steps,
     ...eye.subarray(12,20),eye[79],eye[122],eye[123],eye[131]].join('|')
   if(this.nLocks&&this.hairKey!==hairKey){
     compute(this.groom,this.bindGroom,this.nLocks)
     compute(this.sumGroups,this.bindSum,64)
     compute(this.drawList,this.bindList,this.nLocks)
     this.hairKey=hairKey
   }
   const plate=encoder.beginRenderPass({label:'Pigment and fibres',
     colorAttachments:[{...color(this.multisample),resolveTarget:this.plate,storeOp:'discard'}],
     depthStencilAttachment:{...depth(this.depth),depthStoreOp:'discard'}})
   mesh(plate,this.light,this.bindLight,0)
   if(this.nLocks){
     plate.setPipeline(this.drawHair);plate.setBindGroup(0,this.bindCoat)
     plate.drawIndirect(this.groupCounts,0)
   }
   plate.end()
   const next=1-this.historyIndex
   const output=encoder.beginRenderPass({label:'Integrate and display',
       colorAttachments:[color(this.ctx.getCurrentTexture().createView()),color(this.hist[next])]})
   output.setPipeline(this.finish)
   output.setBindGroup(0,this.outputs[this.historyIndex])
   output.draw(3)
   output.end()
   this.historyIndex=next
   queue.submit([encoder.finish()])
   this.inFlight++
   if(quick)this.quickFrames=(this.quickFrames||0)+1
   queue.onSubmittedWorkDone().then(()=>this.inFlight--)
 }
}
