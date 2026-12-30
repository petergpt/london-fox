// Single-threaded small forest for local patch classification and error estimates.
// Input is row-major, with one unsigned byte per feature. Targets are floats.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <numeric>
#include <random>
#include <vector>

namespace {
struct Node { int feature, pivot; float value, count; };
static_assert(sizeof(Node)==16);
struct Tree {
    const uint8_t* x;
    const float* y;
    int features, minSize, tested;
    std::mt19937 rng;
    Node* nodes;
    std::vector<int> columns;
    std::vector<int> order;
    Tree(const uint8_t* x_,const float* y_,int f,int size,int test,uint32_t seed)
      :x(x_),y(y_),features(f),minSize(size),tested(std::min(f,test)),
       rng(seed),columns(f) { std::iota(columns.begin(),columns.end(),0); }
    float sum(int lo,int hi) {
        double total=0;
        for(int k=lo;k<hi;k++) total+=y[order[k]];
        return float(total);
    }
    void split(int lo,int hi,float total,int depth,int node){
        int n=hi-lo;
        float mean=total/n;
        Node& m=nodes[node];
        m=Node{-1,0,mean,float(n)};
        if(!depth || n<2*minSize || total<=.00001f) return;
        int best=-1, cut=0;
        float score=0.f;
        for(int c=0;c<tested;c++){
            std::swap(columns[c],columns[c+rng()%(features-c)]);
            int feature=columns[c];
            std::array<int,256> size{};
            std::array<float,256> bin{};
            for(int k=lo;k<hi;k++){
                int i=order[k], t=x[size_t(i)*features+feature];
                size[t]++; bin[t]+=y[i];
            }
            int count=0;
            float part=0;
            for(int k=0;k<255;k++){
                if(!size[k]) continue;
                part+=bin[k];count+=size[k];
                if(count<minSize) continue;
                if(n-count<minSize) break;
                float d=part-mean*count;
                float gain=d*d/(float(count)*(n-count));
                if(gain>score){
                    int right=k+1;
                    while(right<255 && !size[right]) ++right;
                    best=feature;cut=(k+right)/2;score=gain;
                }
            }
        }
        if(best<0 || score<1.e-7f) return;
        int mid=std::partition(order.begin()+lo,order.begin()+hi,
            [=](int i){return x[size_t(i)*features+best]<=cut;})-order.begin();
        if(mid==lo||mid==hi) return;
        float part=sum(lo,mid);
        m.feature=best;m.pivot=cut;
        split(lo,mid,part,depth-1,2*node);
        split(mid,hi,total-part,depth-1,2*node+1);
    }
};
}
extern "C" void forest_fit(const uint8_t* x,const float* y,int rows,int features,
                            int trees,int depth,int minSize,int n,int tested,
                            int seed,Node* model){
    Tree t(x,y,features,minSize,tested,seed);
    t.order.resize(n);
    for(int j=0;j<trees;j++){
        t.nodes=model+(size_t(j)<<(depth+1));
        for(int i=0;i<n;i++) t.order[i]=t.rng()%rows;
        t.split(0,n,t.sum(0,n),depth,1);
    }
}
extern "C" void forest_apply(const uint8_t* x,int rows,int features,int trees,int stride,
                              const Node* model,float* out,int32_t* leaves){
    for(int i=0;i<rows;i++){
        float sum=0,second=0;
        const uint8_t* p=x+size_t(i)*features;
        for(int j=0;j<trees;j++){
            const Node* m=model+j*size_t(stride);
            int k=1;
            while(m[k].feature>=0){
                k=2*k+(p[m[k].feature]>m[k].pivot);
            }
            if(leaves) leaves[i*trees+j]=k;
            const float v=m[k].value;
            sum+=v; second+=v*v;
        }
        out[2*i]=sum/trees;
        out[2*i+1]=std::sqrt(std::max(0.f,second/trees-out[2*i]*out[2*i]));
    }
}

// Gather 8 radial samples at each of four scales around selected pixels.
// Coordinates are clamped at the proxy image boundaries.
extern "C" void patch_gather(const int32_t* ids,int n, int w, int h, int base_ch,
                             const uint8_t* base, int nr, int nch,
                             const uint8_t* const* rings,
                             const int32_t* shifts, uint8_t* out) {
    int width=nr*8*nch+base_ch;
    for(int j=0;j<n;++j) {
        int u=ids[j]%w,v=ids[j]/w;
        uint8_t* dest=out+size_t(j)*width;
        for(int k=0;k<nr;++k) for(int d=0;d<8;++d) {
            const int32_t* s=shifts+2*(8*k+d);
            int x=std::max(0,std::min(w-1,u+s[0]));
            int y=std::max(0,std::min(h-1,v+s[1]));
            const uint8_t* p=rings[k]+size_t(y*w+x)*nch;
            std::copy_n(p,nch,dest);
            dest+=nch;
        }
        std::copy_n(base+size_t(ids[j])*base_ch,base_ch,dest);
    }
}

