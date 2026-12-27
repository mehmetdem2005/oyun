#include "audio.hpp"
#include <oboe/Oboe.h>
#include <jni.h>
using namespace air;
static Engine engine;
struct Output:oboe::AudioStreamDataCallback{
    oboe::DataCallbackResult onAudioReady(oboe::AudioStream*,void* data,int32_t count) override{
        engine.render(static_cast<float*>(data),count);
        return oboe::DataCallbackResult::Continue;
    }
} output;
static std::shared_ptr<oboe::AudioStream> stream;
#define JNI(name) extern "C" JNIEXPORT void JNICALL Java_studio_airstrum_Studio_##name
JNI(sound)(JNIEnv*,jclass,jboolean on){
    if(stream){stream->stop();stream->close();stream.reset();}
    if(!on)return;
    using namespace oboe;
    AudioStreamBuilder b;
    b.setPerformanceMode(PerformanceMode::LowLatency)->setSharingMode(SharingMode::Exclusive)
     ->setAudioApi(AudioApi::AAudio)->setChannelCount(1)->setFormat(AudioFormat::Float)
     ->setUsage(Usage::Game)->setDataCallback(&output);
    if(b.openStream(stream)!=Result::OK){
        b.setSharingMode(SharingMode::Shared);
        if(b.openStream(stream)!=Result::OK)return;
    }
    engine.prepare(stream->getSampleRate());
    stream->setBufferSizeInFrames(2*stream->getFramesPerBurst());
    if(stream->requestStart()!=Result::OK){stream->close();stream.reset();}
}
 
#include "scene.hpp"
#include <android/bitmap.h>
#include <mutex>
#include <cstring>
#include <ctime>
static std::mutex state,video;
static Scene scene;
static Play play;
static Pose rendered;
static std::vector<uint32_t> pixels;
static int width,height;
static bool fresh=false;
static long long nowMs(){
    timespec t;clock_gettime(CLOCK_MONOTONIC,&t);
    return t.tv_sec*1000LL+t.tv_nsec/1000000;
}
JNI(init)(JNIEnv*,jclass){scene.init();}
JNI(resize)(JNIEnv*,jclass,jint w,jint h){
    std::lock_guard l(state);play.pose.w=w;play.pose.h=h;play.reset();
}
JNI(frame)(JNIEnv* env,jclass,jobject bitmap){
    AndroidBitmapInfo info{};void* ptr;
    if(AndroidBitmap_getInfo(env,bitmap,&info)||AndroidBitmap_lockPixels(env,bitmap,&ptr))return;
    {
        std::lock_guard l(video);
        width=info.width;height=info.height;pixels.resize(width*height);
        for(int i=0;i<height;i++)memcpy(&pixels[i*width],(uint8_t*)ptr+i*info.stride,width*4);
        fresh=true;
    }
    AndroidBitmap_unlockPixels(env,bitmap);
}
JNI(draw)(JNIEnv*,jclass,jint w,jint h,jboolean repeat){
    if(!repeat){
        Play copy;
        {
            std::lock_guard l(state);
            if(play.game && play.target(nowMs())>play.done+1)play.combo=0;
            copy=play;
        }
        rendered=copy.pose;
        {
            std::unique_lock l(video,std::try_to_lock);
            if(l&&fresh){scene.frame(width,height,pixels.data());fresh=false;}
        }
        if(scene.tw){rendered.camW=scene.tw;rendered.camH=scene.th;}
        scene.build(copy,nowMs(),engine.fx[6]>.5f);
    }
    scene.draw(rendered,w,h);
}
JNI(track)(JNIEnv* env,jclass,jfloatArray values,jint mask,jint w,jint h,jlong ms){
    float data[84];env->GetFloatArrayRegion(values,0,84,data);
    std::lock_guard l(state);play.pose.camW=w;play.pose.camH=h;
    Hand hands[2];
    for(int i=0;i<42;i++)hands[i/21].p[i%21]=play.pose.screen({data[2*i],data[2*i+1]});
    play.hands(engine,mask&1?hands:nullptr,mask&2?hands+1:nullptr,ms,nowMs());
}
JNI(touch)(JNIEnv*,jclass,jfloat x,jfloat y,jint action){
    std::lock_guard l(state);play.finger(engine,{x,y},action,nowMs());
}
JNI(config)(JNIEnv* env,jclass,jfloatArray params,jint mode){
    float v[32];env->GetFloatArrayRegion(params,0,32,v);
    std::lock_guard l(state);
    for(int i=0;i<8;i++)engine.fx[i]=v[i];
    for(int i=0;i<6;i++){play.notes[i]=v[8+i];play.gauge[i]=v[14+i];}
    if(play.n!=int(v[20])){play.sweep.clear();play.touch.clear();}
    play.n=int(v[20]);play.color=int(v[21]);play.body=int(v[22]);play.tolerance=v[23];
    play.mute=v[24]>0;play.bpm=int(v[29]);
    if(mode==1){
        play.pose.roll=v[25];play.pose.yaw=v[26];play.pose.pitch=v[27];play.pose.zoom=v[28];
        play.pose.refresh();play.sweep.clear();play.touch.clear();
    }
    if(mode==2)play.reset();
    if(mode==4){play.hits=0;play.lastString=-1;}
    if(mode==3){
        play.game=!play.game;play.beat=nowMs();play.combo=play.score=0;play.done=-1;
    }
}
JNI(stats)(JNIEnv* env,jclass,jintArray arr){
    std::lock_guard l(state);
    int xr=-1;
    if(stream){auto v=stream->getXRunCount();if(v)xr=v.value();}
    int a[]={nowMs()-play.seen<440?play.phase:0,play.stable,play.locked,stream?stream->getSampleRate():0,
        stream?stream->getBufferSizeInFrames():0,xr,stream&&stream->getSharingMode()==oboe::SharingMode::Exclusive,
        play.game,play.score,play.combo,play.target(nowMs())%play.n+1,int(engine.skips.load()),int(engine.lost.load()),
        int(play.pose.roll*1000),int(play.pose.yaw*1000),int(play.pose.pitch*1000),int(play.pose.zoom*1000),play.hits,play.lastString+1};
    env->SetIntArrayRegion(arr,0,19,a);
}
JNI(capture)(JNIEnv*,jclass,jboolean start){
    if(start){
        int16_t y;while(engine.pcm.get(y)){}
        engine.lost=0;
    }
    engine.capture=start;
}
extern "C" JNIEXPORT jint JNICALL Java_studio_airstrum_Studio_pcm(JNIEnv* env,jclass,jobject buf,jint max){
    auto* dest=(int16_t*)env->GetDirectBufferAddress(buf);
    int n=0;while(n<max && engine.pcm.get(dest[n]))n++;
    return n;
}
