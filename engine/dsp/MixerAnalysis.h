// Bounded single-writer history and a display-only Hann FFT. No FFT or locks on the audio callback.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
namespace mixer {
constexpr int N=8192, Ring=2*N, Bins=256, Channels=10;
constexpr float Pi=3.14159265358979323846f;
constexpr uint32_t face[8]={0xff164bc9,0xff007d58,0xff8522ba,0xffad416b,0xff925900,0xff197b8e,0xffa64c36,0xff515ea6};
constexpr uint32_t hue[8]={0xff6ba8f0,0xff71cba6,0xffc092ed,0xffe58eb4,0xffe6b66b,0xff63c6d2,0xffe58970,0xff929de2};
inline float clamp(float x){return std::max(0.f,std::min(1.f,x));}
inline float height(float power){return clamp((10.f*std::log10(std::max(1e-12f,power))+80.f)/80.f);}
struct History {
    std::array<std::atomic<float>,2*Ring> samples{};
    std::atomic<uint32_t> head{0};
    uint32_t written=0;
    void reset(){written=0;head.store(0,std::memory_order_release);}
    void push(const float* p,int frames){
        for(int j=0;j<frames;++j){unsigned i=(written+unsigned(j))&(Ring-1);samples[2*i].store(p?p[2*j]:0.f,std::memory_order_relaxed);samples[2*i+1].store(p?p[2*j+1]:0.f,std::memory_order_relaxed);}
        written+=unsigned(frames);head.store(written,std::memory_order_release);
    }
    // Last N contiguous frames; spare ring capacity prevents a normal producer
    // block from overwriting the snapshot while it is copied. Retry next frame
    // if the reader was descheduled long enough to be lapped.
    bool read(float* dst) const {
        const auto end=head.load(std::memory_order_acquire);
        if(end<N){std::fill(dst,dst+2*N,0.f);return true;}
        for(unsigned j=0;j<N;++j){unsigned i=(end-N+j)&(Ring-1);dst[2*j]=samples[2*i].load(std::memory_order_relaxed);dst[2*j+1]=samples[2*i+1].load(std::memory_order_relaxed);}
        return head.load(std::memory_order_acquire)-end<=Ring-N-256; // reserve one in-flight audio block
    }
};
struct FFT {
    std::array<float,N> win{},re{},im{};
    std::array<float,N/2> cs{},sn{};
    std::array<unsigned,N> rev{};
    float sum=0;
    FFT(){for(unsigned i=0;i<N;++i){win[i]=.5f-.5f*std::cos(2*Pi*i/(N-1));sum+=win[i];unsigned x=i,y=0;for(int j=0;j<13;++j){y=(y<<1)|(x&1);x>>=1;}rev[i]=y;}for(int i=0;i<N/2;++i){cs[i]=std::cos(-2*Pi*i/N);sn[i]=std::sin(-2*Pi*i/N);}}
    void analyze(const float* stereo,int ch,int sr,float* out){
        for(int i=0;i<N;++i){re[rev[i]]=stereo[2*i+ch]*win[i];im[rev[i]]=0;}
        for(int len=2;len<=N;len*=2)for(int i=0;i<N;i+=len)for(int j=0;j<len/2;++j){int k=j*N/len,a=i+j,b=a+len/2;float x=re[b]*cs[k]-im[b]*sn[k],y=re[b]*sn[k]+im[b]*cs[k];re[b]=re[a]-x;im[b]=im[a]-y;re[a]+=x;im[a]+=y;}
        auto p=[&](int k){return (re[k]*re[k]+im[k]*im[k])*4/(sum*sum);};
        for(int j=0;j<Bins;++j){float hz=20*std::pow(1000.f,float(j)/(Bins-1)),k=hz*N/sr;if(k>=N/2){out[j]=0;continue;}int lo=int(k),hi=std::min(N/2-1,lo+1);float z=k-lo;out[j]=p(lo)*(1-z)+p(hi)*z;
            // Peak-preserve narrow harmonics within each logarithmic display bin.
            int a=std::max(1,int(std::ceil(k*std::pow(1000.f,-.5f/(Bins-1))))),b=std::min(N/2-1,int(std::floor(k*std::pow(1000.f,.5f/(Bins-1)))));
            for(int n=a;n<=b;++n)out[j]=std::max(out[j],p(n));}
    }
};
// Revision II/III virtual backing, exact display-RGB formula, independent of order.
inline uint32_t optical(unsigned mask,const float* level){
    float m=0;for(int i=0;i<8;++i)if(mask&(1u<<i))m=std::max(m,level[i]);if(m<=0)return 0;
    float c[3]={1,1,1},density=0;
    for(int i=0;i<8;++i)if(mask&(1u<<i)){float q=clamp(level[i]/m);density+=q;for(int k=0;k<3;++k)c[k]*=1-q*(1-float((hue[i]>>(16-8*k))&255)/255);}
    float e=std::min(1.f,3.f/density);uint32_t result=uint32_t(std::lround(255*.88f*clamp(m)))<<24;
    for(int k=0;k<3;++k)result|=uint32_t(std::lround(255*std::pow(c[k],e)))<<(16-8*k);
    return result;
}
// Retain the original virtual backing at sparse overlap. At high effective
// density, blend in a local dominant-spectrum tint. The dominant channel is
// selected by spectral height, not drawing order. Opacity remains gain-only.
inline uint32_t adaptiveOptical(unsigned mask,const float* level,int dominant){
    const uint32_t base=optical(mask,level);
    if(!base||dominant<0||dominant>=8||!(mask&(1u<<dominant)))return base;
    float m=0,density=0;
    for(int i=0;i<8;++i)if(mask&(1u<<i))m=std::max(m,level[i]);
    if(m<=0)return base;
    for(int i=0;i<8;++i)if(mask&(1u<<i))density+=clamp(level[i]/m);
    float t=clamp((density-3.f)/2.f);t=t*t*(3-2*t);
    if(t<=0)return base;
    // A chromatic anchor (dominant measured spectrum) plus a mild screen
    // lift. No channel is made opaque by a large local spectral amplitude.
    uint32_t result=base&0xff000000u;
    for(int k=0;k<3;++k){
        int shift=16-8*k;float b=float((base>>shift)&255)/255.f,h=float((hue[dominant]>>shift)&255)/255.f;
        float screen=1-(1-b)*(1-.30f*h);
        float tint=.78f*h+.22f*screen;
        result|=uint32_t(std::lround(255*clamp(b+.68f*t*(tint-b))))<<shift;
    }
    return result;
}
}
