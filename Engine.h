#pragma once
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <cmath>

namespace nacre {
constexpr int latency=2048;
enum Param {Depth,Threshold,Attack,Release,Harmonics,Transient,Ear,Mid,Side,Mix,Reference,Learn,Delta,Mode,Link,Count};
enum Routing {Stereo,Dual,MS,Mono};
using Settings=std::array<float,Count>;
using Meter=std::array<std::atomic<float>,128>;

template<int Order> struct Bank {
    static constexpr int N=1<<Order, H=N/4, K=N/2;
    juce::dsp::FFT fft{Order};
    float input[N]{},window[N]{},work[2*N]{},db[K+1]{},previous[K+1]{},cut[K+1]{};
    float weight[K+1]{},ear[K+1]{};
    std::array<std::atomic<float>,K+1> profile{};
    int pos=0;
    float rate=48000, pitch=0, applied[K+1]{}, persistence[K+1]{},prominence[K+1]{};
    Bank(){for(auto& x:profile)x.store(0);}
    void reset(float sr){
        rate=sr; pos=0; pitch=0; std::fill_n(persistence,K+1,0); std::fill_n(prominence,K+1,0);
        std::fill_n(input,N,0); std::fill_n(previous,K+1,0); std::fill_n(cut,K+1,0);
        for(int i=0;i<N;i++)window[i]=0.5f-0.5f*std::cos(6.28318530718f*i/N);
        for(int k=0;k<=K;k++){
            float f=k*sr/N;
            float high=std::clamp((f-900)/900,0.f,1.f);
            weight[k]=Order==11?1-high:high;
            float oct=std::log2(std::max(f,1.f)/3400);
            ear[k]=std::exp(-0.7f*oct*oct);
        }
    }
    void analyse(float sample,const Settings& p,float strength,float fundamental){
        input[pos]=sample;
        pos=(pos+1)%N;
        if(pos%H)return;
        for(int i=0;i<N;i++)work[i]=input[(pos+i)%N]*window[i];
        fft.performRealOnlyForwardTransform(work,true);
        float flux=0,total=1.e-8f;
        for(int k=0;k<=K;k++){
            float a=std::hypot(work[2*k],work[2*k+1])*4/N;
            flux+=std::max(0.f,a-previous[k]); total+=a;
            previous[k]=a;
            db[k]=20*std::log10(a+1.e-7f);
        }
        // Interpolate a dominant partial, require evidence at two overtones.
        if constexpr(Order==11){
            int root=0;
            for(int k=3;k<K/4 && k*rate/N<1100;k++)
                if(db[k]>-65 && db[k]>db[k-1] && db[k]>=db[k+1] && db[k]>db[root])root=k;
            pitch=0;
            if(root){
                float offset=.5f*(db[root-1]-db[root+1])/(db[root-1]+db[root+1]-2*db[root]);
                float f=root+std::clamp(offset,-.5f,.5f);
                int hits=0;
                for(int h=2;h<=4;h++){
                    int j=int(h*f+.5f);
                    if(db[j]>db[root]-32 && db[j]>.5f*(db[j-2]+db[j+2])+4)++hits;
                }
                if(hits>=2)pitch=f*rate/N;
            }
            fundamental=pitch;
        }
        float sustain=1-std::exp(-H/(rate*.018f));
        float rootBin=fundamental*N/rate;
        float onset=1-p[Transient]*std::clamp((flux/total-.12f)*2,0.f,1.f);
        float attack=1-std::exp(-1000*H/(rate*p[Attack]));
        float release=1-std::exp(-1000*H/(rate*p[Release]));
        float adapt=1-std::exp(-H/(rate*1.5f));
        for(int k=0;k<=K;k++){
            if(weight[k]==0 || k<2 || k==K){
                work[2*k]=work[2*k+1]=0;continue;
            }
            // A peak must emerge above both flanks, not just a sloping spectrum.
            int r=std::max(5,k/9);
            float left=0,right=0;
            int lo=std::max(0,k-r),hi=std::min(K,k+r);
            for(int j=lo;j<k-1;j++)left+=db[j];
            for(int j=k+2;j<=hi;j++)right+=db[j];
            left/=k-lo-1;
            right=hi>k+1?right/(hi-k-1):left;
            float floor=.5f*(left+right)+.25f*std::abs(left-right);
            float excess=std::clamp(db[k]-floor,0.f,24.f);
            float ref=profile[k].load(std::memory_order_relaxed);
            if(p[Learn]>.5f && db[k]>-78)
                profile[k].store(ref+adapt*(std::min(24.f,excess)-ref),std::memory_order_relaxed);
            // Average signed contrast so a steady line can emerge through changing accompaniment.
            prominence[k]+=sustain*.25f*(std::clamp(db[k]-floor,-18.f,24.f)-prominence[k]);
            float threshold=p[Threshold]+ref*p[Reference];
            float steady=std::clamp((prominence[k]-threshold)*.135f,0.f,1.f);
            float target=std::clamp((excess-threshold)*.085f,0.f,1.f);
            persistence[k]+=sustain*((target>0?1.f:0.f)-persistence[k]);
            target=std::max(steady,target*(.08f+.92f*persistence[k]*persistence[k]));
            target*=std::clamp((db[k]+85)/20,0.f,1.f)*onset*strength*p[Depth];
            target*=1+p[Ear]*(ear[k]-.45f);
            if(rootBin>0 && k>=rootBin*.7f && k<=rootBin*12.5f){
                float distance=std::abs(k-std::round(k/rootBin)*rootBin);
                target*=1-p[Harmonics]*std::max(0.f,1-distance/1.6f);
            }
            float hz=k*rate/N;
            target*=.09f+.91f*std::clamp((hz-110)/1100,0.f,1.f);
            cut[k]+=(target-cut[k])*(target>cut[k]?attack:release);
        }
    }
    void render(float* out,int cursor,Meter& meter,const Bank& other,float link){
        if(pos%H)return;
        for(int k=1;k<K;k++){
            auto smooth=[k](const Bank& b){return .7f*b.cut[k]+.15f*(b.cut[k-1]+b.cut[k+1]);};
            float local=smooth(*this),shared=std::max(local,smooth(other));
            applied[k]=local+link*(shared-local);
            float gain=weight[k]*(1-std::pow(10.f,-applied[k]/20));
            work[2*k]*=gain;work[2*k+1]*=gain;
        }
        for(int i=0;i<64;i++){
            float bin=30*std::pow(640.,i/63.)*N/rate;
            int k=std::clamp(int(bin+.5f),1,K-1);
            if constexpr(Order==11){
                if(weight[k]<.5f)continue;
            }else if(weight[k]<=.5f)continue;
            float peak=-140,red=0;
            for(int j=std::max(1,int(bin*.95f));j<=std::min(K-1,int(bin*1.053f+1));j++){
                peak=std::max(peak,db[j]);red=std::max(red,applied[j]);
            }
            meter[i].store(peak,std::memory_order_relaxed);
            meter[64+i].store(red,std::memory_order_relaxed);
        }
        fft.performRealOnlyInverseTransform(work);
        for(int i=0;i<N;i++)out[(cursor+1+latency-N+i)%latency]+=work[i]*window[i]*(2.f/3);
    }
};
struct Channel {
    Bank<11> low;
    Bank<9> high;
    Meter meter{};
    float removed[latency]{};
    Channel(){reset(48000);}
    void reset(float sr){
        for(int i=0;i<128;i++)meter[i].store(i<64?-140.f:0.f);
        low.reset(sr);high.reset(sr);
        std::fill_n(removed,latency,0);
    }
    void analyse(float x,const Settings& p,float amount){
        low.analyse(x,p,amount,0);
        high.analyse(x,p,amount,low.pitch);
    }
    float take(int cursor,Channel& other,float link){
        float d=removed[cursor];removed[cursor]=0;
        low.render(removed,cursor,meter,other.low,link);
        high.render(removed,cursor,meter,other.high,link);
        return d;
    }
};
}
