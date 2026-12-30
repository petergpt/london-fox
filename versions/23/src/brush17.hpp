#pragma once
#include "coat.hpp"
namespace brush17 {
// Coordinates follow the neutral animal. On either side the bright ridge
// lifts toward the spine while the hair over the femur falls around it.
void groom(V p,V n,V& delta,V& bow,V c,float ao,float& width){
 float x=fabsf(p.x),y=p.y,z=p.z;
 if(y<=19.f||x<=1.65f||z<=-22.f||z>=13.7f)return;
 float hip=smooth(-4,-11,z),blade=smooth(-3,8,z);
 float coverage=smooth(1.65f,4.47f,x)*smooth(-22,-17.1f,z)*smooth(13.7f,5.44f,z);
 coverage*=smooth(24.57f-4.93f*hip,27.94f-4.64f*hip,y)*smooth(.16f,.68f,sgn(p.x)*n.x);
 if(coverage<.001f)return;
 V old=proj(delta,n);
 float length=len(old),height=dot(n,delta);
 if(length<.05f)return;
 V rear=norm(proj(V(0,0,-1),n)),down=cross(n,rear)*(-sgn(p.x));
 float curl=noise(.86f*p),grain=noise(1.92f*p),left=float(p.x>0.f);
 float ridge=bell((z+13.26f)/3.02f)*bell((y-34.06f)/4.71f);
 ridge=max(ridge,.72f*bell((z+10.65f)/2.78f)*bell((y-31.75f)/2.4f));
 ridge*=smooth(4.04f,5.24f,x);
 float split=smooth(-10.26f,-13.68f,z+.73f*curl)*smooth(5.68f,6.63f,x+.22f*grain+.26f*curl);
 float turn=bell((z+11.61f)/2.53f)*bell((y-27.2f)/1.97f);
 float fall=max(split,smooth(29.22f,26.95f,y+.44f*curl)*hip);
 float incline=35.f+23.f*blade-11.5f*bell((z+5.5f)/3.62f)-(57.f-55.f*left)*ridge;
 incline-=49.f*bell((z+9.63f)/2.21f)*bell((y-29.66f)/2.21f);
 float leg=63.f+29.f*smooth(28.f,31.1f,y)-13.f*smooth(-16,-19,z)-left*25.f*smooth(-16,-12,z);
 incline=mix(incline,leg,fall)+turn*(87.f-63.f*left)*smooth(5.75f,6.49f,x);
 float alpha=rad*(incline+(11.f+12.f*hip)*curl+(8.f+7.f*hip)*grain);
 V flow=cosf(alpha)*rear+sinf(alpha)*down;
 V guide=norm(mix(old/length,flow,.78f+.19f*max(fall,ridge)));
 V crossFlow=norm(cross(n,guide));
 float guard=smooth(.90f,1.032f,ao),tip=smooth(93,202-18*fall,c.z),jet=smooth(148,70,c.x);
 V q=p+guide*(.646f*(.98f-.28f*hip)*length);
 Guide lock=cell(q,.321f,guide),bud=cell(q,.176f,guide);
 float kink=noise(p*12.41f),grain2=noise(4.71f*p);
 float rare=smooth(.66f,.97f,kink+.19f*grain2)*guard;
 float scatter=.519f+.756f*hip;
 float tilt=(.22f*lock.pm(21)+.24f*bud.pm(29)+.23f*grain2+.19f*kink)*scatter+.09f*rare;
 float extent=length*(.858f-.281f*hip-.051f*blade+.146f*guard+.064f*max(tip,jet)+.128f*lock.pm(37)+.081f*grain2+.28f*rare);
 float pull=.86f*dot(lock.offset,crossFlow)+.36f*dot(bud.offset,crossFlow);
 V dir=norm(guide+crossFlow*(tilt+pull/max(extent,.54f)));
 // Neighbouring pale and dark guards alternate above the down.
 // Sample at the outer lock, so the pattern turns around the thigh.
 V outer=p+dir*(extent*.713f)+cross(n,dir)*(.037f*lock.pm(78)-.092f*tilt)*min(1.f,extent);
 Guide cover=cell(outer,.269f,guide);
 float cloud=noise(outer*2.14f);
 float tuft=clamp(2.18f*cover.pm(114)+.86f*cloud,-1.f,1.f);
 float high=smooth(28.4f,32.9f,y+.57f*curl);
 float step=.026f+.037f*blade+fall*(.134f-.202f*high);
 step+=.024f*left*(1.f-hip)-.102f*high*smooth(5.55f,3.97f,x);
 float stack=(.331f*tuft+step)*(tip-jet)+.128f*max(tip,jet);
 float rise=mix(height,.12f+.113f*guard,.66f)+stack+.23f*rare+.049f*lock.pm(46)+.049f*grain2;
 rise=clamp(rise,.093f,.882f);
 V strand=dir*extent+n*rise;
 V side=cross(n,dir);
 float crown=max(.051f,.42f*dot(bow,n)+.075f*extent+.058f*guard+.042f*bud.pm(54)+.51f*stack);
 V arc=n*crown+side*(.105f*lock.pm(78)+.062f*bud.pm(79)-.24f*tilt)*min(1.f,extent)+dir*(extent*.04f);
 // Adjacent fine down and scattered thicker guard bundles preserve
 // the bright tips at a distance. Taper off before the leg and shoulder.
 float mask=coverage*smooth(24.8f,29.3f,y)*smooth(9.7f,3.7f,z);
 float outerGuard=smooth(.24f,.51f,rise)*max(tip,.944f*jet);
 float rareGuard=smooth(.039f,.686f,noise(25.1f*p));
 float fine=.734f+.105f*fall+.044f*blade;
 float diameter=fine+outerGuard*(.246f+2.09f*rareGuard);
 width=mix(width,min(.067f,width*diameter),mask);
 delta=mix(delta,strand,coverage);
 bow=mix(bow,arc,coverage);
}
}
