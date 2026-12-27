#pragma once
#include "play.hpp"
#include <GLES3/gl3.h>
#include <android/log.h>
#include <vector>
namespace air {
struct V {
    float x,y,z;
    V operator-(V v)const{return {x-v.x,y-v.y,z-v.z};}
    V cross(V v)const{return {y*v.z-z*v.y,z*v.x-x*v.z,x*v.y-y*v.x};}
    V unit()const{float k=1/std::sqrt(std::max(.00000000000001f,x*x+y*y+z*z));return {x*k,y*k,z*k};}
};
struct Vertex {V p,n;float r,g,b,glow;};
struct Scene {
    unsigned bg=0,prog=0,tex=0,buf=0;
    std::vector<Vertex> mesh;
    int tw=0,th=0;
    static unsigned shader(unsigned type,const char* src){
        GLuint s=glCreateShader(type);glShaderSource(s,1,&src,nullptr);glCompileShader(s);
        GLint ok;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
        if(!ok){char log[1024];glGetShaderInfoLog(s,1024,nullptr,log);__android_log_print(6,"AirStrum","%s",log);}
        return s;
    }
    static unsigned program(const char* vs,const char* fs){
        unsigned p=glCreateProgram(),a=shader(GL_VERTEX_SHADER,vs),b=shader(GL_FRAGMENT_SHADER,fs);
        glAttachShader(p,a);glAttachShader(p,b);glLinkProgram(p);glDeleteShader(a);glDeleteShader(b);return p;
    }
    void init(){
        mesh.reserve(80000);tw=th=0;
        bg=program(R"(#version 300 es
        out vec2 uv;
        void main(){vec2 p=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
        gl_Position=vec4(p*2.-1.,0.,1.);uv=vec2(p.x,1.-p.y);})",
        R"(#version 300 es
        precision highp float;
        in vec2 uv;uniform sampler2D cam;uniform vec2 crop;uniform int live;out vec4 frag;
        void main(){
            vec2 q=uv-.5;
            vec3 c=mix(vec3(.035,.045,.11),vec3(.22,.09,.4),exp(-dot(q,q)*8.));
            if(live==1)c=texture(cam,.5+q*crop).rgb*.84;
            frag=vec4(c*(1.-.62*dot(q,q)),1.);
        })");
        prog=program(R"(#version 300 es
        layout(location=0) in vec3 p;layout(location=1) in vec3 normal;layout(location=2) in vec4 ink;
        uniform mat3 rot;uniform vec2 screen,center;uniform float scale,focal;
        out vec3 N;out vec4 col;out vec3 pos;
        void main(){
            vec3 q=rot*(p-vec3(.5,0.,0.))*scale;
            float w=1.+q.z/focal;
            vec2 xy=((center*2./screen-1.)*w+q.xy*2./screen)*vec2(1.,-1.);
            gl_Position=vec4(xy,q.z/focal,w);
            N=rot*normal;col=ink;pos=p;
            if(ink.a>4.){gl_Position.z=-.8*w;col.a-=5.;}
        })",
        R"(#version 300 es
        precision highp float;in vec3 N,pos;in vec4 col;out vec4 frag;
        void main(){
            vec3 n=normalize(N);
            if(n.z>0.)n=-n;
            vec3 l=normalize(vec3(-.32,-.68,-.85));
            float rim=pow(1.-abs(n.z),2.);
            float spec=pow(max(0.,dot(n,normalize(l+vec3(.45,.55,-1.)))),32.);
            float shade=.45+.55*max(0.,dot(n,l));
            float shadow=0.;
            if(pos.z>.022){
                for(int i=0;i<2;i++){
                    vec2 q=abs(pos.xy-vec2(.785+.133*float(i),.012))-vec2(.04,.085);
                    shadow+=.42*(1.-smoothstep(0.,.025,length(max(q,vec2(0.)))));
                }
            }
            vec3 c=col.rgb*(1.-shadow)*(shade+.15*sin(pos.x*7.+pos.y*3.))+vec3(.26,.62,.92)*rim*.65+spec*.23;
            if(col.a>0.)c=col.rgb*col.a;
            frag=vec4(c,1.);
        })");
        glGenBuffers(1,&buf);glGenTextures(1,&tex);glBindTexture(GL_TEXTURE_2D,tex);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    }
    void frame(int w,int h,const void* data){
        glBindTexture(GL_TEXTURE_2D,tex);
        if(w!=tw||h!=th){
            glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,data);
            tw=w;th=h;
        }else glTexSubImage2D(GL_TEXTURE_2D,0,0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,data);
    }
    void tri(V a,V b,V c,int rgb,float glow=0){
        V n=(b-a).cross(c-a).unit();
        for(V p:{a,b,c})mesh.push_back({p,n,((rgb>>16)&255)/255.f,((rgb>>8)&255)/255.f,(rgb&255)/255.f,glow});
    }
    void quad(V a,V b,V c,V d,int m,float g=0){tri(a,b,c,m,g);tri(a,c,d,m,g);}
    void box(float x,float y,float z,float w,float h,float t,int m){
        float l=x-w/2,r=x+w/2,a=y-h/2,b=y+h/2;
        V A{l,a,z},B{r,a,z},C{r,b,z},D{l,b,z},E{l,a,z+t},F{r,a,z+t},G{r,b,z+t},H{l,b,z+t};
        quad(A,B,C,D,m);quad(A,E,F,B,m);quad(B,F,G,C,m);quad(C,G,H,D,m);quad(D,H,E,A,m);quad(H,G,F,E,m);
    }
    void disc(float x,float y,float z,float r,float depth,int m,float g=0){
        for(int i=0;i<16;i++){
            float a=i*.39269908f,b=a+.39269908f;
            V A{x+r*cosf(a),y+r*sinf(a),z},B{x+r*cosf(b),y+r*sinf(b),z};
            tri({x,y,z},A,B,m,g);quad(A,B,{B.x,B.y,z+depth},{A.x,A.y,z+depth},m,g);
        }
    }
    // Sculpted radial outline, bevel and illuminated binding
    void body(int m,int style){
        auto edge=[&](int i,float k,float z){
            float a=i*.049087385f,s=sinf(a),c=cosf(a);
            float waist=1-.34f*expf(-42*(c+.3f)*(c+.3f));
            float horn=expf(-40*(fabsf(s)-.56f)*(fabsf(s)-.56f));
            float longHorn=c<0?(.1f+style*.065f)*(s<0?1.f:.64f)*horn:0;
            return V{.945f+k*(.265f*c-longHorn),k*(.244f+.024f*c)*s*waist,z};
        };
        for(int i=0;i<128;i++){
            V a=edge(i,.94f,.044f),b=edge(i+1,.94f,.044f);
            V c=edge(i,1,.062f),d=edge(i+1,1,.062f);
            tri({.945f,0,.027f},a,b,m);
            quad(a,b,edge(i+1,.952f,.046f),edge(i,.952f,.046f),0x70edff,1.3f);
            quad(edge(i,.952f,.046f),edge(i+1,.952f,.046f),d,c,m);
            quad(c,d,edge(i+1,1,.115f),edge(i,1,.115f),m);
            tri({.945f,0,.115f},edge(i,1,.115f),edge(i+1,1,.115f),m);
        }
    }
    void build(Play& g,long long ms,bool hum){
        mesh.clear();
        constexpr int steel=0xb6c4db,dark=0x151624,ivory=0xf5e8da;
        body(g.color,g.body);
        box(.36f,0,.014f,.728f,.157f,.065f,0x3f2441);
        box(.36f,0,.009f,.724f,.149f,.006f,0x211725);
        box(-.123f,0,.017f,.244f,.153f,.042f,g.color);
        box(0,0,.002f,.009f,.155f,.025f,ivory);
        for(int i=1;i<=22;i++){
            float x=fretX(i);
            box(x,0,.005f,.0028f,.15f,.005f,steel);
            if(i==3||i==5||i==7||i==9||i==12||i==15||i==17||i==19||i==21){
                float f=(x+fretX(i-1))*.5f;
                disc(f,i==12?.03f:0,.007f,.006f,.002f,ivory);
                if(i==12)disc(f,-.03f,.007f,.006f,.002f,ivory);
            }
        }
        for(float x:{.777f,.91f}){
            box(x,0,.016f,.083f,.175f,.033f,dark);
            for(int row=0;row<(hum?2:1);row++){
                float u=x+(hum?(row?.018f:-.018f):0);
                box(u,0,.011f,.032f,.157f,.009f,row?ivory:0x373644);
                for(int i=0;i<6;i++)disc(u,sy(i,6),.008f,.006f,.004f,steel);
            }
        }
        box(1.01f,0,.009f,.05f,.17f,.031f,steel);
        for(int i=0;i<6;i++){
            float x=-.034f-i*.036f;
            box(x,-.078f,.03f,.008f,.034f,.01f,steel);
            box(x,-.105f,.019f,.025f,.025f,.028f,steel);
            disc(x,-.044f,-.003f,.011f,.024f,steel);
            box(1.007f,sy(i,6),.002f,.024f,.018f,.009f,dark);
        }
        for(float x:{.997f,1.077f}){
            disc(x,.141f,.009f,.029f,.035f,dark);disc(x,.141f,.006f,.022f,.003f,steel);
            box(x,.128f,.003f,.004f,.014f,.003f,dark);
        }
        int colors[]={0xff789f,0xf199ff,0xb6a3ff,0x72d4ff,0x65ffe3,0xf8f4a0};
        for(int i=0;i<g.n;i++){
            float y=sy(i,g.n),age=(ms-g.last[i])*.001f;
            float amp=age<1?g.intensity[i]*expf(-age*6)*sinf(age*104)*.010f:0;
            float w=std::max(.00085f,.82f/(g.pose.scale*g.pose.zoom))*g.gauge[i];
            int color=colors[i];
            if(g.game&&g.target(ms)%g.n==i){w*=1.85f;color=0xffffff;}
            float peg=-.034f-i*.036f;
            quad({peg,-.044f-w,0},{0,y-w,0},{0,y+w,0},{peg,-.044f+w,0},steel);
            for(int j=0;j<32;j++){
                float a=j/32.f,b=(j+1)/32.f,l=y+amp*sinf(a*3.14159f),r=y+amp*sinf(b*3.14159f);
                quad({a,l-w,-.002f},{b,r-w,-.002f},{b,r+w,-.002f},{a,l+w,-.002f},color,age<.16f?1.65f:1);
            }
            if(int k=g.frets[i])disc((fretX(k)+fretX(k-1))*.5f,y,-.005f,.009f,.004f,color,1.3f);
        }
        if(g.drawPick&&ms-g.seen<140){
            P q=g.pose.local(g.cursor);
            // Constant screen-space center, biased depth so the pick stays visible.
            size_t first=mesh.size();
            disc(q.x,q.y,0,.014f,.001f,g.phase==4?0x37ffbd:0xffbf49,1.2f);
            disc(q.x,q.y,0,.007f,.001f,0xffffff,1);
            for(size_t i=first;i<mesh.size();i++)mesh[i].glow+=5;
        }
    }
    void draw(const Pose& p,int w,int h){
        glViewport(0,0,w,h);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glDisable(GL_DEPTH_TEST);glUseProgram(bg);
        glBindTexture(GL_TEXTURE_2D,tex);
        float k=std::max(p.w/p.camW,p.h/p.camH);
        glUniform2f(glGetUniformLocation(bg,"crop"),p.w/(p.camW*k),p.h/(p.camH*k));
        glUniform1i(glGetUniformLocation(bg,"live"),tw>0);
        glDrawArrays(GL_TRIANGLES,0,3);
        glEnable(GL_DEPTH_TEST);glDepthFunc(GL_LEQUAL);glUseProgram(prog);
        float m[]={p.a,p.c,p.u,p.b,p.d,p.v,p.zx,p.zy,p.zz};
        glUniformMatrix3fv(glGetUniformLocation(prog,"rot"),1,GL_FALSE,m);
        glUniform2f(glGetUniformLocation(prog,"screen"),p.w,p.h);
        glUniform2f(glGetUniformLocation(prog,"center"),p.center.x,p.center.y);
        glUniform1f(glGetUniformLocation(prog,"scale"),p.scale*p.zoom);
        glUniform1f(glGetUniformLocation(prog,"focal"),p.f);
        glBindBuffer(GL_ARRAY_BUFFER,buf);
        glBufferData(GL_ARRAY_BUFFER,mesh.size()*sizeof(Vertex),mesh.data(),GL_STREAM_DRAW);
        for(int i=0;i<3;i++){
            glEnableVertexAttribArray(i);
            glVertexAttribPointer(i,i==2?4:3,GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)(i*sizeof(V)));
        }
        glDrawArrays(GL_TRIANGLES,0,mesh.size());
    }
};
}
