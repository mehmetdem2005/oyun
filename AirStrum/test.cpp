#include "app/src/main/cpp/audio.hpp"
#include <cstdio>
using namespace air;
static Engine engine;
int main(){
    assert(std::abs(hz(40)-82.407)<.01 && hz(69)==440);
    assert(fretX(12)==.5f && fretX(22)>.71f);
    Ring<int,4> q;
    for(int i=0;i<4;i++)assert(q.put(i));
    assert(!q.put(9));
    int t;
    for(int i=0;i<4;i++)assert(q.get(t)&&t==i);
    assert(!q.get(t));
    engine.prepare(48000);
    for(auto& v:engine.fx)v=.5f;
    engine.capture=true;
    for(int i=0;i<6;i++)engine.notes.put({i,40.f+5*i,.9f,.8f,1.f,.001f*i,false});
    float samples[192],peak=0;
    for(int i=0;i<500;i++){
        engine.render(samples,192);
        for(float y:samples){assert(std::isfinite(y)&&std::abs(y)<=1);peak=std::max(peak,std::abs(y));}
    }
    assert(peak>.02f && !engine.lost);
    printf("DSP peak %.3f, 96000 samples OK\n",peak);
}
