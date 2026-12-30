#pragma once
#include "geometry.hpp"

// Local corrections from profilefit.py in model cm. Apply before creating
// the chart normals, using coordinates relative to the eye midpoint.
namespace profilefit {
inline V skull(V p) {
    const float x=abs(p.x), y=p.y, z=p.z;
    const float centre=smooth(2.14f,1.23f,x);
    const float crown=bell((z+9.8f)/2.45f)*bell(sq(x/2.63f))*smooth(1.4f,3.1f,y);
    const float brow=bell((z+.59f)/1.97f)*bell(sq(x/1.95f))*smooth(-.62f,.83f,y)*centre;
    const float bridge=bell((z-3.15f)/2.34f)*bell(sq(x/1.63f))
                      *smooth(-2.33f,-.92f,y)*smooth(7.2f,5.4f,z)*centre;
    p.y+=-.30f*crown+.15f*brow+.33f*bridge;
    return p;
}

inline V chin(V p) {
    p.y+=.13f*bell((p.z-6.27f)/2.26f)*smooth(-4.37f,-5.12f,p.y);
    return p;
}
} // namespace profilefit
