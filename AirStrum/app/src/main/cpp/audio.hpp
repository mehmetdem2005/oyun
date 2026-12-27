#pragma once
#include <array>
#include <atomic>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <cassert>
namespace air {
using std::clamp;
constexpr int strings=6;
inline float hz(float midi){return 440.f*std::exp2((midi-69.f)/12.f);}
inline float fretX(int n){return 1.f-std::exp2(-n/12.f);}
inline float sy(int i,int n){return (i-(n-1)*.5f)*.024f;}
template<class T,unsigned N> struct Ring {
    static_assert((N&(N-1))==0 && std::atomic<unsigned>::is_always_lock_free);
    std::array<T,N> a{};
    alignas(64) std::atomic<unsigned> w{},r{};
    bool put(T x){
        unsigned i=w.load(std::memory_order_relaxed);
        if(i-r.load(std::memory_order_acquire)>=N)return false;
        a[i&(N-1)]=x;w.store(i+1,std::memory_order_release);return true;
    }
    bool get(T& x){
        unsigned i=r.load(std::memory_order_relaxed);
        if(i==w.load(std::memory_order_acquire))return false;
        x=a[i&(N-1)];r.store(i+1,std::memory_order_release);return true;
    }
};
struct Hit {int s;float midi,strength,point,gauge,offset;bool mute;};
struct String {
    float d[4096]{},period=100,last=0,low=0,vol=0,bend=0;
    int p=0;unsigned seed=937;
    bool mute=false;
    float tap(float n)const{
        int i=int(n);float x=d[(p-i)&4095];
        return x+(n-i)*(d[(p-i-1)&4095]-x);
    }
    void start(Hit h,int rate){
        period=clamp(rate/hz(h.midi),8.f,3800.f);
        p=0;last=low=bend=0;mute=h.mute;vol=h.strength;
        int L=int(period)+3;
        float k=clamp(h.point,.06f,.94f),noise=0;
        for(int j=0;j<L;j++){
            seed=seed*1664525u+1013904223u;
            noise+=clamp(.8f/h.gauge,.22f,.95f)*(int(seed>>16)/32768.f-1-noise);
            float t=float(j)/L;
            d[(4096-L+j)&4095]=.4f*(std::min(t/k,(1-t)/(1-k))-.5f)+.72f*noise;
        }
    }
    float tick(float cents,bool hum){
        if(vol<.0001f)return 0;
        bend+=.008f*(cents-bend);
        float len=period*std::exp2(-bend/1200.f);
        float x=tap(len-.5f);
        d[p]=(x+last)*(mute?.435f:.4996f);
        last=x;
        float y=x-tap(len*(hum?.225f:.117f));
        p=(p+1)&4095;
        low+=.38f*(y-low);
        vol*=mute?.99934f:.999982f;
        return vol*(hum?1.25f*low:y);
    }
};
struct Engine {
    int rate=48000;
    Ring<Hit,128> notes;
    Ring<int16_t,262144> pcm;
    static_assert(std::atomic<float>::is_always_lock_free);
    std::atomic<float> fx[8]{}; // drive, bass, mid, treble, room, delay, pickup, distortion
    std::atomic<float> bend[6]{};
    std::atomic<bool> capture{};
    std::atomic<unsigned> lost{},skips{};
    String voice[6];
    struct Pending{ Hit h{};int due=-1; } pending[32];
    float ir[64]{},history[64]{},echo[65536]{},comb[3][8192]{};
    int head=0,ep=0,cp[3]{},length[3]{};
    float bass=0,mid=0,dc=0;
    void prepare(int sr){
        rate=sr;
        // Analytic, damped speaker impulse, normalized at DC
        float sum=0;
        for(int i=0;i<64;i++){
            float t=i*48000.f/sr;
            ir[i]=std::exp(-.24f*t)*std::sin(.43f*(t+1))+.09f*std::exp(-.08f*t)*std::sin(.71f*t);
            sum+=ir[i];
        }
        for(float &x:ir)x/=sum;
        for(int i=0;i<3;i++)length[i]=std::min(8191, int(sr*(.0297f+i*.0061f))+i*7);
    }
    void render(float* out,int count){
        Hit h;
        for(int i=0;i<32&&notes.get(h);i++){
            bool found=false;
            for(auto &p:pending)if(p.due<0){p={h,int(rate*h.offset)};found=true;break;}
            if(!found)skips++;
        }
        float a[8];for(int i=0;i<8;i++)a[i]=fx[i].load(std::memory_order_relaxed);
        bool rec=capture.load();
        for(int n=0;n<count;n++){
            for(auto &p:pending)if(p.due>=0 && p.due--==0)voice[p.h.s].start(p.h,rate);
            float v=0;
            for(int i=0;i<6;i++)v+=voice[i].tick(bend[i].load(std::memory_order_relaxed),a[6]>.5f);
            v*=.45f+8*a[0]*a[0];
            v=a[7]>.5f?clamp(v,-.72f,.72f):v/(1+std::abs(v));
            bass+=.024f*(v-bass);mid+=.25f*(v-mid);
            v+=1.6f*((a[1]-.5f)*bass+(a[2]-.5f)*(mid-bass)+(a[3]-.5f)*(v-mid));
            history[head]=v;float y=0;
            for(int i=0;i<64;i++)y+=ir[i]*history[(head-i)&63];
            head=(head+1)&63;
            dc+=.008f*(y-dc);y-=dc;
            float e=echo[ep];echo[ep]=y+.37f*e;
            if(++ep>=std::min(rate/3,65536))ep=0;
            y+=e*a[5]*.65f;
            float room=0;
            for(int i=0;i<3;i++){
                float &b=comb[i][cp[i]];room+=b;b=y+.69f*b;
                if(++cp[i]==length[i])cp[i]=0;
            }
            y=(y+room*a[4]*.22f)*.63f;
            out[n]=y/(1+std::abs(y));
            if(rec&&!pcm.put(int16_t(out[n]*32767)))lost++;
        }
    }
};
}
