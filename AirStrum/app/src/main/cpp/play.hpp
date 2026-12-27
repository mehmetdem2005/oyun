#pragma once
#include "audio.hpp"
namespace air {
struct P {
    float x=0,y=0;
    P operator+(P b)const{return {x+b.x,y+b.y};}
    P operator-(P b)const{return {x-b.x,y-b.y};}
    P operator*(float k)const{return {x*k,y*k};}
    float len()const{return std::hypot(x,y);}
};
struct Pose {
    float w=1280,h=720,camW=640,camH=480,scale=780,yaw=0,pitch=0,roll=.12f,zoom=1;
    P center{640,360};
    // Plane basis in camera coordinates. Positive depth points away from camera.
    float a=1,b=0,c=0,d=1,u=0,v=0,zx=0,zy=0,zz=1,f=1000;
    void refresh(){
        float C=cosf(roll),S=sinf(roll),Y=cosf(yaw),T=sinf(yaw),X=cosf(pitch),B=sinf(pitch);
        a=C*Y;b=C*T*B-S*X;c=S*Y;d=S*T*B+C*X;
        u=-T;v=Y*B;zx=C*T*X+S*B;zy=S*T*X-C*B;zz=Y*X;
        f=std::max(w,h)*1.12f;
    }
    P project(float x,float y,float z=0)const{
        x-=.5f;
        return center+P{a*x+b*y+zx*z,c*x+d*y+zy*z}*(scale*zoom/(1+(u*x+v*y+zz*z)*scale*zoom/f));
    }
    P local(P p)const{
        p=p-center;
        float A=a-p.x*u/f,B=b-p.x*v/f,C=c-p.y*u/f,D=d-p.y*v/f;
        float k=(A*D-C*B)*scale*zoom;
        if(fabsf(k)<.01f)return {-10,-10};
        return {.5f+(p.x*D-p.y*B)/k,(p.y*A-p.x*C)/k};
    }
    P screen(P p)const{
        float k=std::max(w/camW,h/camH);
        return {w*.5f+(p.x-.5f)*camW*k,h*.5f+(p.y-.5f)*camH*k};
    }
};
struct Sweep {
    P old{};long long stamp=0;
    float speed=0;
    int side[6]{};
    void clear(){stamp=0;speed=0;for(int &s:side)s=0;}
    template<class Fire> void feed(P p,long long ms,int n,Fire fire){
        if(p.x<.69f||p.x>1.06f||fabsf(p.y)>.45f){clear();return;}
        if(ms-stamp>105||ms<=stamp||(p-old).len()>.39f)clear();
        float dy=p.y-old.y;
        if(stamp)speed=.25f*speed+.75f*std::abs(dy)*1000.f/(ms-stamp);
        float first=-1;
        for(int j=0;j<n;j++){
            int i=dy>=0?j:n-1-j;
            float y=sy(i,n);
            int s=p.y>y+.0028f?1:p.y<y-.0028f?-1:0;
            if(!s)continue;
            if(stamp&&side[i]&&s!=side[i]&&speed>.022f&&fabsf(dy)>.00001f){
                float t=clamp((y-old.y)/dy,0.f,1.f);
                float x=old.x+t*(p.x-old.x);
                if(x>=.714f&&x<=1){
                    if(first<0)first=t;
                    fire(i,clamp(.23f+.27f*speed,.22f,1.f),x,std::min(.014f,(t-first)*(ms-stamp)*.001f));
                }
            }
            side[i]=s;
        }
        old=p;stamp=ms;
    }
};
struct Hand {
    P p[21];
    P palm()const{return (p[0]+p[5]+p[9]+p[17])*.25f;}
    float size()const{return ((p[0]-p[9]).len()+(p[5]-p[17]).len())*.5f;}
    P pick()const{return (p[4]+p[8])*.5f;}
};
struct Play {
    Pose pose;
    Sweep sweep,touch;
    int n=6,body=0,color=0,frets[6]{},score=0,combo=0,stable=0,phase=0,hits=0,lastString=-1;
    float notes[6]={40,45,50,55,59,64},gauge[6]={1.5,1.3,1.15,1,.85,.7};
    float sizes[2]{},baseY[6]{},intensity[6]{},tolerance=.28f;
    P left,right,cursor,anchor,previous;
    long long previousMs=0;
    long long lockedAt=0,last[6]{},beat=0,done=-1,seen=0;
    bool locked=false,game=false,mute=false,drawPick=false;
    int bpm=90;
    void reset(){
        pose.center={pose.w*.5f,pose.h*.5f};
        pose.scale=std::min(pose.w*.62f,pose.h*1.36f);
        pose.refresh();locked=false;stable=phase=0;drawPick=false;
        sweep.clear();touch.clear();
        for(auto &i:frets)i=0;
    }
    int target(long long ms)const{return int(((ms-beat)*bpm+30000)/60000);}
    void strike(Engine& e,int i,float strength,float x,float delay,long long ms){
        if(!e.notes.put({i,notes[i]+frets[i],strength,x,gauge[i],delay,mute||x>.96f})){e.skips++;return;}
        hits++;lastString=i;last[i]=ms;intensity[i]=strength;
        if(game){
            int k=target(ms);
            if(k!=done && i==k%n && std::abs(ms-beat-k*60000LL/bpm)<145){
                score+=100+10*std::min(combo,20);combo++;done=k;
            }else if(k!=done)combo=0;
        }
    }
    void finger(Engine& e,P p,int action,long long ms){
        P q=pose.local(p);
        if(action==1||action==3){touch.clear();return;}
        if(action==0){
            touch.clear();
            int i=clamp(int(std::round(q.y/.024f+(n-1)*.5f)),0,n-1);
            if(q.x>=0&&q.x<=1&&fabsf(q.y-sy(i,n))<.018f){
                if(q.x<.72f)frets[i]=clamp(int(ceilf(-12*log2f(1-q.x))),1,22);
                strike(e,i,.85f,clamp(q.x,.1f,.93f),0,ms);
            }
        }
        touch.feed(q,ms,n,[&](int i,float a,float x,float t){strike(e,i,a,x,t,ms);});
    }
    void hands(Engine& e,Hand* l,Hand* r,long long ms,long long now){
        seen=now;drawPick=false;
        if(!l||!r||l->palm().x>=r->palm().x){
            phase=0;stable=0;sweep.clear();
            for(auto& i:frets)i=0;
            for(auto& b:e.bend)b=0;
            return;
        }
        P A=l->palm(),B=r->pick();
        if(!locked){
            float dist=(B-A).len();
            bool still=(left-A).len()+(right-B).len()<pose.w*.038f;
            left=A;right=B;phase=1;
            if(stable==0)anchor=(A+B)*.5f;
            if((anchor-(A+B)*.5f).len()>.035f*pose.w || (r->p[4]-r->p[8]).len()>.58f*r->size()){stable=0;return;}
            if(dist<pose.w*.22f||dist>pose.w*.54f||fabsf(B.y-A.y)>.6f*dist||!still){stable=0;return;}
            if(++stable<11)return;
            sizes[0]=l->size();sizes[1]=r->size();
            if(std::min(sizes[0],sizes[1])<18){stable=0;return;}
            pose.scale=dist/.62f;pose.roll=atan2f(B.y-A.y,B.x-A.x);
            pose.center=A+(B-A)*(.25f/.62f);
            pose.zoom=1;pose.pitch=pose.yaw=0;pose.refresh();
            locked=true;lockedAt=now;sweep.clear();
        }
        if(fabsf(l->size()/sizes[0]-1)>tolerance||fabsf(r->size()/sizes[1]-1)>tolerance){
            phase=2;sweep.clear();return;
        }
        int next[6]{};float fy[6]{};
        for(int j:{8,12,16,20}){
            P p=pose.local(l->p[j]);
            if(p.x<0||p.x>fretX(22))continue;
            int i=clamp(int(roundf(p.y/.024f+(n-1)*.5f)),0,n-1);
            if(fabsf(p.y-sy(i,n))>.014f)continue;
            int fret=clamp(int(ceilf(-12*log2f(1-p.x))),1,22);
            if(fret>next[i]){next[i]=fret;fy[i]=p.y;}
        }
        for(int i=0;i<n;i++){
            if(frets[i]!=next[i])baseY[i]=fy[i];
            frets[i]=next[i];
            e.bend[i]=next[i]?clamp((baseY[i]-fy[i])*8000.f,-120.f,180.f):0;
        }
        cursor=B;drawPick=true;
        if((r->p[4]-r->p[8]).len()>.58f*r->size()){
            phase=3;sweep.clear();return;
        }
        phase=4;
        // Predict only the visual cursor. Sound needs a confirmed crossing.
        if(sweep.stamp&&ms>previousMs&&ms-previousMs<85){
            P delta=B-previous;
            if(delta.len()<.15f*pose.w)cursor=B+delta*std::min(.32f,6.f/(ms-previousMs));
        }
        previous=B;previousMs=ms;
        sweep.feed(pose.local(B),ms,n,[&](int i,float a,float x,float t){strike(e,i,a,x,t,now);});
    }
};
}
