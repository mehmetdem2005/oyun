package studio.airstrum;

import android.Manifest;
import android.app.AlertDialog;
import android.content.*;
import android.content.pm.PackageManager;
import android.content.res.Configuration;
import android.graphics.*;
import android.graphics.drawable.GradientDrawable;
import android.opengl.GLSurfaceView;
import android.view.*;
import android.widget.*;
import androidx.activity.ComponentActivity;
import androidx.core.content.FileProvider;
import java.io.File;
import java.util.Arrays;
import javax.microedition.khronos.egl.EGLConfig;
import javax.microedition.khronos.opengles.GL10;

public final class Studio extends ComponentActivity implements GLSurfaceView.Renderer {
    static {System.loadLibrary("airstrum");}
    static native void init();
    static native void sound(boolean on);
    static native void resize(int w,int h);
    static native void frame(Bitmap b);
    static native void track(float[] points,int mask,int w,int h,long timestamp);
    static native void draw(int w,int h,boolean again);
    static native void touch(float x,float y,int action);
    static native void config(float[] params,int mode);
    static native void stats(int[] result);
    static native void capture(boolean start);
    static native int pcm(java.nio.ByteBuffer buffer,int count);

    GLSurfaceView view;
    private int w,h;
    private Tracker tracker;
    private TextView guide,metrics,pack,record,game;
    private final float[] p={.43f,.55f,.58f,.58f,.21f,.0f,1,0,
        40,45,50,55,59,64,1.5f,1.3f,1.15f,1,.85f,.7f,
        6,0x5733be,0,.30f,0,.12f,0,0,1,90,0,0};
    private final int[] state=new int[19];
    private final String[] names={"Rock","Metal","Blues","Özel"};
    private final String[] prompts={"Sol avuç solda, sağ pena sağda · İki eli göster","Penayı kapat ve sabit tut","İlk uzaklığa dön","Sağ başparmakla işaret parmağını birleştir","Yeşil noktayı manyetiklerin üzerinde gezdir"};
    private final String[] notes={"Do","Do♯","Re","Re♯","Mi","Fa","Fa♯","Sol","Sol♯","La","La♯","Si"};
    private Recorder recorder;
    private volatile boolean recording;
    private boolean details=false;
    private SharedPreferences prefs;
    private int dp(int i){return Math.round(getResources().getDisplayMetrics().density*i);}
    private TextView text(String s,int size,int color,int back){
        TextView b=new TextView(this);b.setText(s);b.setTextColor(color);b.setTextSize(size);
        b.setGravity(Gravity.CENTER);b.setTypeface(Typeface.create("sans-serif-medium",Typeface.NORMAL));
        b.setPadding(dp(12),dp(9),dp(12),dp(9));
        GradientDrawable shape=new GradientDrawable();shape.setCornerRadius(dp(18));shape.setColor(back);
        b.setBackground(shape);return b;
    }
    private TextView button(LinearLayout bar,String title,int bg,Runnable action){
        TextView b=text(title,14,Color.WHITE,bg);b.setMinHeight(dp(44));
        b.setOnClickListener(v->action.run());
        LinearLayout.LayoutParams lp=new LinearLayout.LayoutParams(-2,-2);lp.setMargins(dp(3),0,dp(3),0);
        bar.addView(b,lp);return b;
    }
    private void put(FrameLayout root,View child,int gravity,int y){
        FrameLayout.LayoutParams lp=new FrameLayout.LayoutParams(-2,-2,gravity|Gravity.CENTER_HORIZONTAL);
        lp.topMargin=lp.bottomMargin=dp(y);root.addView(child,lp);
    }
    private void apply(int mode){
        config(p,mode);
        SharedPreferences.Editor ed=prefs.edit();
        for(int i=0;i<32;i++)ed.putFloat("v"+i,p[i]);
        ed.apply();pack.setText(names[(int)p[30]]+"  ▾");
    }
    @Override public void onCreate(android.os.Bundle saved){
        super.onCreate(saved);
        getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        prefs=getSharedPreferences("guitar",MODE_PRIVATE);
        for(int i=0;i<32;i++)p[i]=prefs.getFloat("v"+i,p[i]);
        tracker=new Tracker(this);tracker.swap=p[31]>0;
        FrameLayout root=new FrameLayout(this);
        view=new GLSurfaceView(this);
        view.setEGLContextClientVersion(3);
        view.setEGLConfigChooser((egl,d)->{
            int[] attrs={0x3024,8,0x3023,8,0x3022,8,0x3025,16,0x3040,4,0x3142,1,0x3038};
            EGLConfig[] arr=new EGLConfig[1];int[] cnt=new int[1];
            if(!egl.eglChooseConfig(d,attrs,arr,1,cnt)||cnt[0]==0){
                attrs[10]=0x3038;egl.eglChooseConfig(d,attrs,arr,1,cnt);
            }
            return arr[0];
        });
        view.setRenderer(this);
        view.setOnTouchListener((v,e)->{touch(e.getX(),e.getY(),e.getActionMasked());return true;});
        root.addView(view);
        LinearLayout top=new LinearLayout(this);top.setGravity(Gravity.CENTER_VERTICAL);
        int glass=0xd91b192c;
        button(top,"AIRSTRUM",glass,()->{details=!details;metrics.setVisibility(details?View.VISIBLE:View.GONE);});
        pack=button(top,"Rock  ▾",0xee6242c8,this::presets);
        record=button(top,"●  Kaydet",0xdd982d52,this::toggleRecord);
        put(root,top,Gravity.TOP,8);
        guide=text("",13,0xffa2ffec,0xbd101122);
        guide.setOnClickListener(v->help());put(root,guide,Gravity.TOP,57);
        metrics=text("",11,Color.WHITE,0xce101122);metrics.setVisibility(View.GONE);metrics.setOnClickListener(v->apply(4));
        put(root,metrics,Gravity.BOTTOM,61);
        LinearLayout bar=new LinearLayout(this);bar.setGravity(Gravity.CENTER_VERTICAL);
        button(bar,"Hizala",glass,this::align);
        button(bar,"Kur",glass,this::setup);
        game=button(bar,"Ritim",glass,()->apply(3));
        button(bar,"Klip",glass,this::clips);
        button(bar,"?",glass,this::help);
        HorizontalScrollView strip=new HorizontalScrollView(this);strip.addView(bar);
        put(root,strip,Gravity.BOTTOM,10);
        setContentView(root);apply(0);
        if(checkSelfPermission(Manifest.permission.CAMERA)==PackageManager.PERMISSION_GRANTED)view.post(tracker::bind);
        else requestPermissions(new String[]{Manifest.permission.CAMERA},10);
    }
    @Override public void onRequestPermissionsResult(int code,String[] names,int[] status){
        super.onRequestPermissionsResult(code,names,status);
        if(code==10&&status.length>0&&status[0]==PackageManager.PERMISSION_GRANTED)tracker.bind();
        else tracker.status="Kamera kapalı · Tellere dokun";
    }
    private final Runnable update=new Runnable(){
        public void run(){
            stats(state);
            String tip=tracker.status.length()>3?tracker.status:prompts[state[0]];
            if(state[1]>0&&state[2]==0)tip+="  "+state[1]+"/11";
            if(state[7]!=0)tip="Tel "+state[10]+"   •   "+state[8]+" puan   ×"+state[9];
            guide.setText(state[3]==0?"Ses açılamadı · Ses çıkışını kontrol et":tip);
            game.setText(state[7]==0?"Ritim":"Bitir");
            if(details)metrics.setText("Vuruş "+state[17]+" · Son tel "+state[18]+" · Sıfırlamak için dokun\n"+tracker.fps+" analiz/sn   "+tracker.ms+" ms işlem   "+tracker.status+
                "\n"+state[3]+" Hz · "+state[4]+" kare · "+(state[6]==1?"Exclusive":"Shared")+
                " · xRun "+state[5]+" · kayıp "+state[11]+"/"+state[12]);
            guide.postDelayed(this,100);
        }
    };
    private void help(){
        new AlertDialog.Builder(this).setTitle("İlk vuruş").setMessage(
            "Telefonu yatay olarak sabitle. Sol avucunu ekranın solunda aç. Sağ başparmak ve işaret parmağını birleştir. Ellerini ekran genişliğinin yaklaşık üçte biri kadar ayır. Gitar kilitlenene kadar bekle.\n\n"+
            "Sağdaki yeşil noktayı iki manyetiğin üzerinde aşağı ve yukarı gezdir. Penayı açarak vuruşu durdur. Sol parmak uçlarını sapta gezdir. Perdede küçük hareketler vibrato yapar. Köprüye yakın vuruş sesi susturur.\n\n"+
            "El yönleri tersse Hizala menüsünü kullan. Konum değişirse tekrar kilitle. Kamera olmadan da tele veya perdeye dokunabilirsin.\n\n"+
            "Ritimde beyaz teli vuruş anında çal. 1 en üst tel. AIRSTRUM düğmesi ölçümleri açar. Kayıt kamera ve gitarı içerir. Mikrofon kullanılmaz.")
            .setPositiveButton("Çalmaya başla",null).show();
    }
    private void presets(){
        new AlertDialog.Builder(this).setTitle("Gitar paketi").setItems(new String[]{"Rock • Mor","Metal • Kızıl","Blues • Petrol","Kendin kur"},(d,i)->{
            if(i==3){setup();return;}
            float[][] fx={{.43f,.55f,.58f,.58f,.21f,0,1,0},{.91f,.8f,.29f,.73f,.11f,.06f,1,1},
                {.2f,.46f,.62f,.37f,.36f,.16f,0,0}};
            System.arraycopy(fx[i],0,p,0,8);p[30]=i;p[22]=i==1?1:0;
            p[21]=new int[]{0x5733be,0x9f143d,0x086e79}[i];apply(0);
        }).show();
    }
    private LinearLayout panel(){
        LinearLayout l=new LinearLayout(this);l.setOrientation(LinearLayout.VERTICAL);l.setPadding(dp(18),0,dp(18),dp(18));
        return l;
    }
    private void show(LinearLayout l,String title){
        ScrollView sv=new ScrollView(this);sv.addView(l);
        new AlertDialog.Builder(this).setTitle(title).setView(sv).setPositiveButton("Tamam",null).show();
    }
    private String value(int idx){
        int i=Math.round(p[idx]);
        if(idx>=8&&idx<14)return notes[i%12]+(i/12-1);
        if(idx==20||idx==29)return ""+i;
        if(idx>=25&&idx<=27)return Math.round(Math.toDegrees(p[idx]))+"°";
        return Math.round(p[idx]*100)+"%";
    }
    private void slider(LinearLayout l,String title,int idx,int min,int max,float unit){
        TextView t=text(title+"   "+value(idx),14,0xffd6cfff,0);l.addView(t);
        SeekBar s=new SeekBar(this);s.setMax(max-min);s.setProgress(Math.round(p[idx]/unit)-min);
        s.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener(){
            public void onProgressChanged(SeekBar bar,int pos,boolean user){
                if(!user)return;
                p[idx]=(pos+min)*unit;t.setText(title+"   "+value(idx));
                if(idx<20)p[30]=3;
                apply(idx>=25&&idx<=28?1:0);
            }
            public void onStartTrackingTouch(SeekBar s){}
            public void onStopTrackingTouch(SeekBar s){}
        });l.addView(s);
    }
    private void check(LinearLayout l,String msg,int index){
        CheckBox b=new CheckBox(this);b.setText(msg);b.setChecked(p[index]!=0);l.addView(b);
        b.setOnCheckedChangeListener((v,on)->{
            p[index]=on?1:0;tracker.swap=p[31]>0;apply(index==31?2:0);
        });
    }
    private void align(){
        LinearLayout l=panel();stats(state);
        for(int j=0;j<4;j++)p[25+j]=state[13+j]*.001f;
        button(l,"Yeniden kalibre et",0xff6742c2,()->{apply(2);note("İki elini tekrar göster");});
        check(l,"El etiketlerini ters çevir",31);
        slider(l,"Uzaklık toleransı",23,12,65,.01f);
        slider(l,"Dönüş",25,-65,65,.01f);slider(l,"Sağa / sola",26,-60,60,.01f);
        slider(l,"Eğim",27,-55,55,.01f);slider(l,"Yakınlık",28,55,150,.01f);
        show(l,"Hizala • Kilitli açı");
    }
    private void setup(){
        LinearLayout l=panel();
        slider(l,"Tel sayısı",20,1,6,1);
        slider(l,"Tempo · BPM",29,45,170,1);
        check(l,"Köprüde sustur • Palm mute",24);check(l,"Çift bobin • Humbucker",6);
        check(l,"Sert kırpma • Distortion",7);check(l,"Uzun boynuzlu gövde",22);
        button(l,"Gövde rengi",0xff5433a8,()->new AlertDialog.Builder(this).setItems(
            new String[]{"Mor","Kızıl","Petrol","Kehribar","Buz","Gece"},(d,i)->{
                p[21]=new int[]{0x5733be,0x9f143d,0x086e79,0xce631b,0x719ccf,0x171124}[i];p[30]=3;apply(0);
            }).show());
        String[] fx={"Sürüş","Bas","Orta","Tiz","Oda yankısı","Tekrar"};
        for(int j=0;j<6;j++)slider(l,fx[j],j,0,100,.01f);
        button(l,"Standart akorda dön",0xff453588,()->{
            System.arraycopy(new float[]{40,45,50,55,59,64},0,p,8,6);apply(0);note("Mi La Re Sol Si Mi · Kur menüsünü yeniden aç");
        });
        for(int i=0;i<6;i++){
            slider(l,"Tel "+(i+1)+" · Akort",8+i,33,76,1);
            slider(l,"Kalınlık",14+i,55,180,.01f);
        }
        show(l,"Kendin kur • Otomatik kayıt");
    }
    private void note(String s){Toast.makeText(this,s,Toast.LENGTH_SHORT).show();}
    private File folder(){File d=new File(getFilesDir(),"clips");d.mkdirs();return d;}
    private void clips(){
        File[] files=folder().listFiles((d,n)->n.endsWith(".mp4"));
        if(files==null||files.length==0){note("Henüz klip yok");return;}
        Arrays.sort(files,(a,b)->Long.compare(b.lastModified(),a.lastModified()));
        String[] list=new String[files.length];
        for(int j=0;j<files.length;j++)list[j]=files[j].getName();
        new AlertDialog.Builder(this).setTitle("Klipler · Aç veya paylaş").setItems(list,(d,i)->{
            if(recording){note("Önce kaydı durdur");return;}
            var uri=FileProvider.getUriForFile(this,"studio.airstrum.files",files[i]);
            new AlertDialog.Builder(this).setItems(new String[]{"İzle","Paylaş"},(v,j)->{
                Intent it=j==0?new Intent(Intent.ACTION_VIEW).setDataAndType(uri,"video/mp4"):
                    new Intent(Intent.ACTION_SEND).setType("video/mp4").putExtra(Intent.EXTRA_STREAM,uri);
                it.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
                try{startActivity(Intent.createChooser(it,"AirStrum"));}catch(ActivityNotFoundException ex){note("Uygun uygulama yok");}
            }).show();
        }).show();
    }
    private void toggleRecord(){
        if(recording){view.queueEvent(()->finishClip(true));return;}
        stats(state);int sr=state[3];if(sr==0)return;
        recording=true;record.setText("■  Durdur");
        view.queueEvent(()->{
            recorder=new Recorder(new File(folder(),"AirStrum-"+System.currentTimeMillis()+".mp4"),sr,w,h);
            try{recorder.open();}catch(Exception e){android.util.Log.e("AirStrum","Recorder",e);finishClip(false);}
        });
    }
    private void finishClip(boolean save){
        if(recorder==null)return;
        boolean ok=recorder.close(save);recorder=null;recording=false;
        runOnUiThread(()->{record.setText("●  Kaydet");note(ok?"MP4 Klipler’e kaydedildi":"Kayıt tamamlanamadı");});
    }
    @Override public void onSurfaceCreated(GL10 gl,EGLConfig cfg){init();}
    @Override public void onSurfaceChanged(GL10 gl,int width,int height){
        if(recording)finishClip(true);w=width;h=height;resize(w,h);runOnUiThread(tracker::rotate);
    }
    @Override public void onDrawFrame(GL10 gl){
        draw(w,h,false);
        if(recorder!=null)try{recorder.write();}catch(Exception ex){finishClip(false);}
    }
    @Override public void onResume(){
        super.onResume();sound(true);view.onResume();guide.post(update);
    }
    @Override public void onPause(){
        guide.removeCallbacks(update);
        if(recording)view.queueEvent(()->finishClip(true));
        view.onPause();sound(false);super.onPause();
    }
    @Override public void onDestroy(){tracker.close();super.onDestroy();}
}
