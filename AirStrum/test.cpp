#include "app/src/main/cpp/play.hpp"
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
    Pose p;p.yaw=.31f;p.pitch=-.34f;p.roll=.28f;p.refresh();
    for(int i=0;i<=22;i++)for(int s=0;s<6;s++){
        P q{fretX(i),sy(s,6)};
        assert((p.local(p.project(q.x,q.y))-q).len()<1e-5);
    }
    Sweep sw;int hits=0;
    auto fire=[&](int i,float,float,float){assert(i==(hits<6?hits:11-hits));hits++;};
    sw.feed({.87f,-.09f},100,6,fire);sw.feed({.87f,.09f},117,6,fire);
    sw.feed({.87f,-.09f},141,6,fire);assert(hits==12);
    sw.feed({.87f,.09f},300,6,fire);assert(hits==12);
    sw.clear();int falseHits=0;
    for(int i=0;i<80;i++)sw.feed({.82f,i%2?.001f:-.001f},400+i*16,1,
        [&](int,float,float,float){falseHits++;});
    assert(!falseHits);
    Play game;game.reset();
    Hand left{},right{};
    for(int i=0;i<21;i++){left.p[i]={405,340};right.p[i]={860,340};}
    left.p[0].y=right.p[0].y=440;
    left.p[5].x-=50;left.p[17].x+=50;right.p[5].x-=50;right.p[17].x+=50;
    for(int i=0;i<15;i++)game.hands(engine,&left,&right,100+i*20,100+i*20);
    assert(game.locked&&game.phase==4);
    P center=game.pose.center;
    right.p[8].y-=140;
    game.hands(engine,&left,&right,440,440);assert(game.phase==3);
    right.p[0].y+=150;
    game.hands(engine,&left,&right,460,460);assert(game.phase==2);
    game.hands(engine,nullptr,&right,480,480);assert(game.phase==0&&!game.hits);
    assert((game.pose.center-center).len()==0);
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
