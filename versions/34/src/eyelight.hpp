// n is a unit camera-space corneal normal. c is the lit iris without other
// specular terms, in the renderer's 0..255 range. px is pixels per cm.
V eyeGloss(V c,V n,float px,Mat view){
 V skyRay=view.transpose()*refl({0,0,1},n);
 V halfSky=norm(skyRay+V(0,0,1));
 float x=halfSky.x,y=halfSky.y;
 float sigma=.22f/max(1.f,px);
 auto reflection=[&](float u,float v,float w,float h){
   float a=sqrtf(w*w+sigma*sigma),b=sqrtf(h*h+sigma*sigma);
   return w*h/(a*b)*expf(-.5f*(sq(u/a)+sq(v/b)));
 };
 float gap=reflection(x+.828f-.17f*(y-.205f),y-.205f,.046f,.082f);
 float leaf=reflection(x-.758f+.19f*(y-.265f),y-.265f,.042f,.062f);
 float ribbon=y-.208f+.029f*cosf(9*x+.42f)-.071f*x;
 float sky=reflection(x-.388f,ribbon,.113f,.038f)
          +reflection(x+.411f,ribbon,.084f,.031f);
 float haze=reflection(x+.691f,y-.270f,.155f,.111f)
           +reflection(x-.454f,y-.246f,.178f,.096f);
 return c+V(.91f,.975f,1)*(213*gap+148*leaf+127*sky)
        +V(.65f,.88f,1)*(39*haze+6*smooth(.045f,.177f,y)+17*sq(1-n.z));
}
