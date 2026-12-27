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
