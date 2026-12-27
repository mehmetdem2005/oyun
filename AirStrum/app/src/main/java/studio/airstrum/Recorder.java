package studio.airstrum;

import android.media.*;
import android.opengl.*;
import android.view.Surface;
import android.os.SystemClock;
import java.io.File;
import java.nio.ByteBuffer;
import java.util.ArrayList;
import static android.opengl.EGL14.*;

// Owned by the GL thread. Audio never waits for the video encoder.
final class Recorder {
    final File file;
    final int rate,w,h;
    private MediaCodec video,audio;
    private Surface surface;
    private MediaMuxer mux;
    private EGLSurface target;
    private EGLDisplay display;
    private long start,samples,last=-100000000;
    private final int[] track={-1,-1};
    private final boolean[] eos={false,false};
    private boolean live,held;
    private final MediaCodec.BufferInfo info=new MediaCodec.BufferInfo();
    private final ArrayList<Packet> queue=new ArrayList<>();
    private static final class Packet {
        int id;ByteBuffer data;MediaCodec.BufferInfo meta;
        Packet(int id,ByteBuffer src,MediaCodec.BufferInfo b){
            this.id=id;meta=new MediaCodec.BufferInfo();
            meta.set(0,b.size,b.presentationTimeUs,b.flags);
            data=ByteBuffer.allocateDirect(b.size);data.put(src);data.flip();
        }
    }
    Recorder(File file,int rate,int width,int height){
        this.file=file;this.rate=rate;
        float k=Math.min(1,1280f/Math.max(width,height));
        w=Math.max(16,(int)(width*k/16)*16);h=Math.max(16,(int)(height*k/16)*16);
    }
    void open()throws Exception{
        mux=new MediaMuxer(file.getPath(),MediaMuxer.OutputFormat.MUXER_OUTPUT_MPEG_4);
        MediaFormat v=MediaFormat.createVideoFormat("video/avc",w,h);
        v.setInteger(MediaFormat.KEY_COLOR_FORMAT,MediaCodecInfo.CodecCapabilities.COLOR_FormatSurface);
        v.setInteger(MediaFormat.KEY_BIT_RATE,5500000);
        v.setInteger(MediaFormat.KEY_FRAME_RATE,30);v.setInteger(MediaFormat.KEY_I_FRAME_INTERVAL,1);
        video=MediaCodec.createEncoderByType("video/avc");
        video.configure(v,null,null,MediaCodec.CONFIGURE_FLAG_ENCODE);
        surface=video.createInputSurface();video.start();
        MediaFormat a=MediaFormat.createAudioFormat("audio/mp4a-latm",rate,1);
        a.setInteger(MediaFormat.KEY_AAC_PROFILE,MediaCodecInfo.CodecProfileLevel.AACObjectLC);
        a.setInteger(MediaFormat.KEY_BIT_RATE,128000);
        audio=MediaCodec.createEncoderByType("audio/mp4a-latm");
        audio.configure(a,null,null,MediaCodec.CONFIGURE_FLAG_ENCODE);audio.start();
        display=eglGetCurrentDisplay();
        int[] id=new int[1],count=new int[1];EGLConfig[] cfg=new EGLConfig[1];
        eglQueryContext(display,eglGetCurrentContext(),EGL_CONFIG_ID,id,0);
        eglChooseConfig(display,new int[]{EGL_CONFIG_ID,id[0],EGL_NONE},0,cfg,0,1,count,0);
        target=eglCreateWindowSurface(display,cfg[0],surface,new int[]{EGL_NONE},0);
        if(target==null||target.equals(EGL_NO_SURFACE))throw new IllegalStateException("EGL");
        start=System.nanoTime();Studio.capture(true);
    }
    private void drain(int id){
        MediaCodec c=id==0?video:audio;
        for(int j=0;j<32&&!eos[id];j++){
            int i=c.dequeueOutputBuffer(info,0);
            if(i==MediaCodec.INFO_OUTPUT_FORMAT_CHANGED){
                track[id]=mux.addTrack(c.getOutputFormat());
                if(track[0]>=0&&track[1]>=0){
                    mux.start();live=true;
                    for(Packet p:queue)mux.writeSampleData(track[p.id],p.data,p.meta);
                    queue.clear();
                }
            }else if(i>=0){
                if(info.size>0&&(info.flags&MediaCodec.BUFFER_FLAG_CODEC_CONFIG)==0){
                    ByteBuffer b=c.getOutputBuffer(i);b.position(info.offset);b.limit(info.offset+info.size);
                    if(live)mux.writeSampleData(track[id],b,info);
                    else if(queue.size()<160)queue.add(new Packet(id,b,info));
                    else throw new IllegalStateException("Kodlayıcı hazır değil");
                }
                eos[id]=(info.flags&MediaCodec.BUFFER_FLAG_END_OF_STREAM)!=0;
                c.releaseOutputBuffer(i,false);
            }else break;
        }
    }
    private int input=-1;
    private boolean feed(boolean end){
        if(input<0)input=audio.dequeueInputBuffer(0);
        if(input<0)return false;
        ByteBuffer b=audio.getInputBuffer(input);b.clear();
        int n=Studio.pcm(b,Math.min(1024,b.capacity()/2));
        if(n==0&&!end)return false;
        audio.queueInputBuffer(input,0,n*2,samples*1000000L/rate,n==0?MediaCodec.BUFFER_FLAG_END_OF_STREAM:0);
        input=-1;samples+=n;
        if(n==0)held=true;
        return n>0;
    }
    void write(){
        drain(0);drain(1);
        for(int i=0;i<8&&feed(false);i++)drain(1);
        long time=System.nanoTime()-start;
        if(time-last<30500000)return;
        last=time;
        EGLContext ctx=eglGetCurrentContext();EGLSurface old=eglGetCurrentSurface(EGL_DRAW);
        if(!eglMakeCurrent(display,target,target,ctx))throw new IllegalStateException("EGL");
        try{
            Studio.draw(w,h,true);
            EGLExt.eglPresentationTimeANDROID(display,target,time);
            if(!eglSwapBuffers(display,target))throw new IllegalStateException("Video");
        }finally{eglMakeCurrent(display,old,old,ctx);}
    }
    boolean close(boolean finish){
        Studio.capture(false);boolean ok=false;
        try{
            if(finish){
                video.signalEndOfInputStream();
                long limit=SystemClock.elapsedRealtime()+2300;
                while((!eos[0]||!eos[1])&&SystemClock.elapsedRealtime()<limit){
                    if(!held)feed(true);
                    drain(0);drain(1);SystemClock.sleep(1);
                }
                if(live){mux.stop();ok=eos[0]&&eos[1]&&samples>0;}
            }
        }catch(Exception e){android.util.Log.e("AirStrum","MP4",e);}
        if(target!=null)eglDestroySurface(display,target);
        if(surface!=null)surface.release();
        if(audio!=null)audio.release();
        if(video!=null)video.release();
        if(mux!=null)mux.release();
        if(!ok)file.delete();
        return ok;
    }
}
