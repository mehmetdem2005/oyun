package studio.airstrum;

import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.util.Size;
import android.os.SystemClock;
import androidx.camera.core.CameraSelector;
import androidx.camera.core.ImageAnalysis;
import androidx.camera.core.ImageProxy;
import androidx.camera.lifecycle.ProcessCameraProvider;
import com.google.mediapipe.framework.image.BitmapImageBuilder;
import com.google.mediapipe.tasks.core.BaseOptions;
import com.google.mediapipe.tasks.core.Delegate;
import com.google.mediapipe.tasks.vision.core.RunningMode;
import com.google.mediapipe.tasks.vision.handlandmarker.HandLandmarker;
import java.nio.ByteBuffer;
import java.util.concurrent.Executors;
import java.util.concurrent.ExecutorService;

final class Tracker {
    final Studio ui;
    private final ExecutorService thread=Executors.newSingleThreadExecutor();
    private HandLandmarker model;
    private ImageAnalysis analyzer;
    private Bitmap src,mirror;
    private com.google.mediapipe.framework.image.MPImage image;
    private Canvas canvas;
    private ByteBuffer packed;
    private final float[] points=new float[84];
    private long prev,window;
    private int frames;
    private boolean cpu,failed;
    volatile boolean swap;
    volatile int fps,ms;
    volatile String status="Kamera bekleniyor";
    Tracker(Studio ui){this.ui=ui;}
    void bind(){
        var provider=ProcessCameraProvider.getInstance(ui);
        provider.addListener(()->{
            if(ui.isDestroyed()||ui.isFinishing())return;
            try{
                var cam=provider.get();
                analyzer=new ImageAnalysis.Builder().setTargetResolution(new Size(640,480))
                    .setOutputImageFormat(ImageAnalysis.OUTPUT_IMAGE_FORMAT_RGBA_8888)
                    .setTargetRotation(ui.view.getDisplay().getRotation())
                    .setOutputImageRotationEnabled(true)
                    .setBackpressureStrategy(ImageAnalysis.STRATEGY_KEEP_ONLY_LATEST).build();
                analyzer.setAnalyzer(thread,this::analyze);
                cam.bindToLifecycle(ui,CameraSelector.DEFAULT_FRONT_CAMERA,analyzer);
            }catch(Exception ex){status="Ön kamera açılamadı · Dokunarak çal";}
        },ui.getMainExecutor());
    }
    void rotate(){
        if(analyzer!=null&&ui.view.getDisplay()!=null)analyzer.setTargetRotation(ui.view.getDisplay().getRotation());
    }
    private HandLandmarker create(){
        var base=BaseOptions.builder().setModelAssetPath("hand.task").setDelegate(cpu?Delegate.CPU:Delegate.GPU).build();
        var opts=HandLandmarker.HandLandmarkerOptions.builder().setBaseOptions(base)
            .setRunningMode(RunningMode.VIDEO).setNumHands(2)
            .setMinHandDetectionConfidence(.6f).setMinHandPresenceConfidence(.6f)
            .setMinTrackingConfidence(.55f).build();
        return HandLandmarker.createFromOptions(ui,opts);
    }
    private void analyze(ImageProxy im){
        long start=SystemClock.elapsedRealtimeNanos();
        try{
            int w=im.getWidth(),h=im.getHeight();
            if(src==null||src.getWidth()!=w||src.getHeight()!=h){
                src=Bitmap.createBitmap(w,h,Bitmap.Config.ARGB_8888);
                mirror=Bitmap.createBitmap(w,h,Bitmap.Config.ARGB_8888);
                if(image!=null)image.close();
                image=new BitmapImageBuilder(src).build();
                canvas=new Canvas(mirror);canvas.scale(-1,1,w*.5f,h*.5f);
                packed=ByteBuffer.allocateDirect(w*h*4);
            }
            var plane=im.getPlanes()[0];
            ByteBuffer buf=plane.getBuffer();buf.rewind();
            if(plane.getRowStride()==w*4)src.copyPixelsFromBuffer(buf);
            else{
                packed.clear();
                for(int y=0;y<h;y++){
                    int pos=y*plane.getRowStride();
                    buf.limit(pos+4*w);buf.position(pos);packed.put(buf);
                }
                packed.flip();src.copyPixelsFromBuffer(packed);
            }
            canvas.drawBitmap(src,0,0,null);
            Studio.frame(mirror);
            if(failed)return;
            if(model==null){status="El modeli yükleniyor";model=create();}
            long t=Math.max(prev+1,im.getImageInfo().getTimestamp()/1000000);prev=t;
            {
                var result=model.detectForVideo(image,t);
                int mask=0;
                for(int j=0;j<result.landmarks().size();j++){
                    var label=result.handedness().get(j).get(0);
                    if(label.score()<.68f)continue;
                    int id="Left".equals(label.categoryName())?0:1;
                    if(swap)id=1-id;
                    if((mask&(1<<id))!=0){mask=0;break;}
                    mask|=1<<id;
                    var hand=result.landmarks().get(j);
                    for(int i=0;i<21;i++){
                        points[id*42+i*2]=1-hand.get(i).x();
                        points[id*42+i*2+1]=hand.get(i).y();
                    }
                }
                Studio.track(points,mask,w,h,t);
            }
            ms=(int)((SystemClock.elapsedRealtimeNanos()-start)/1000000);
            frames++;
            long now=SystemClock.elapsedRealtime();
            if(now-window>=1000){fps=(int)(frames*1000L/(now-window));frames=0;window=now;}
            status=cpu?"CPU":"GPU";
        }catch(RuntimeException e){
            android.util.Log.e("AirStrum","Tracking",e);
            if(model!=null){model.close();model=null;}
            if(cpu){failed=true;status="Takip hatası · Dokunarak çal";}
            else cpu=true;
        }finally{im.close();}
    }
    void close(){
        if(analyzer!=null)analyzer.clearAnalyzer();
        thread.execute(()->{if(model!=null)model.close();if(image!=null)image.close();});thread.shutdown();
    }
}
