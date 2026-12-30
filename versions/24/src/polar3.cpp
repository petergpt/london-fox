// Single-thread 3x3 proper polar factor. No BLAS or external libraries.
// Failure means "use the existing SVD for this row", never a best-effort fit.
#include <cmath>
#include <cstddef>

namespace {
struct Vec {
    double x,y,z;
    Vec operator+(Vec b) const {return {x+b.x,y+b.y,z+b.z};}
    Vec operator*(double k) const {return {x*k,y*k,z*k};}
};
inline double dot(Vec a, Vec b){return a.x*b.x + a.y*b.y + a.z*b.z;}
inline Vec cross(Vec a, Vec b){
    return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x};
}
template<class F> inline void store(F* d, Vec v) {
    d[0]=F(v.x); d[1]=F(v.y); d[2]=F(v.z);
}

template<class F> inline bool proper(const F* m, F* out) {
    const Vec a{m[0],m[1],m[2]}, b{m[3],m[4],m[5]}, c{m[6],m[7],m[8]};
    const double t = dot(a,a)+dot(b,b)+dot(c,c);
    // The bounds also keep squared fourth-order terms in range for double
    // inputs. Finite float32 matrices need no rescaling.
    if (!(t>1e-95 && t<1e95)) return false;
    const Vec x=cross(b,c), y=cross(c,a), z=cross(a,b);
    const double d=dot(a,x);
    const double bound=std::sqrt(3*t);
    if (!(d>1e-9*t*bound)) return false; // rank loss, reflections, non-finites
    const double s=dot(x,x)+dot(y,y)+dot(z,z);
    // Let p=sum(sigma_i) and q=sum_{i<j}(sigma_i sigma_j). Then
    // p^2=t+2q, q^2=s+2dp, where t=|A|^2, s=|cof(A)|^2, d=det(A).
    // Start from the upper bound p<=sqrt(3t) and solve the coupled system.
    // Updating q directly avoids cancellation in (p^2-t)/2 at low rank.
    double q=std::sqrt(s+2*bound*d), p=std::sqrt(t+2*q);
    constexpr double tol = sizeof(F)==4 ? 3e-11 : 2e-15;
    for (int k=0;;++k) {
        const double f=.5*(p*p-t)-q;
        const double g=.5*(q*q-s)-d*p;
        if (std::abs(f)<=tol*t && std::abs(g)<=tol*s) break;
        if (k>=5) return false;
        const double inv=1./(p*q-d);
        const double dp=(q*f+g)*inv, dq=(d*f+p*g)*inv;
        p-=dp;
        q-=dq;
    }
    // The gradient of the sum of singular values is the polar factor:
    //   R = [ qA + p cof(A) + tA - AA^T A ] / (pq-d).
    // Cross products evaluate the last difference without subtracting
    // two nearly equal large matrices when A is close to rank one.
    const double inv=1./(p*q-d);
    const Vec r=(a*q+x*p+cross(b,z)+cross(y,c))*inv;
    const Vec u=(b*q+y*p+cross(c,x)+cross(z,a))*inv;
    const Vec v=(c*q+z*p+cross(a,y)+cross(x,b))*inv;
    // A finite proper orthogonal output is required even when data are
    // outside the range normally produced by the tissue solve.
    const double e=sizeof(F)==4 ? 2e-9 : 5e-13;
    if (!(std::abs(dot(r,r)-1)<=e && std::abs(dot(u,u)-1)<=e &&
          std::abs(dot(v,v)-1)<=e && std::abs(dot(r,u))<=e &&
          std::abs(dot(r,v))<=e && std::abs(dot(u,v))<=e &&
          dot(r,cross(u,v))>0.)) return false;
    store(out,r);store(out+3,u);store(out+6,v);
    return true;
}

template<class F> size_t batch(const F* in,F* out,size_t n,size_t* fallback) {
    size_t count=0;
    for(size_t i=0;i<n;++i) {
        if (!proper(in+9*i,out+9*i)) fallback[count++]=i;
    }
    return count;
}
}

extern "C" size_t polar3f(const float* in,float* out,size_t n,size_t* fallback) {
    return batch(in,out,n,fallback);
}
extern "C" size_t polar3d(const double* in,double* out,size_t n,size_t* fallback) {
    return batch(in,out,n,fallback);
}
