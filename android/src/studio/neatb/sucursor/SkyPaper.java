package studio.neatb.sucursor;

import android.content.SharedPreferences;
import android.graphics.Canvas;
import android.service.wallpaper.WallpaperService;
import android.view.MotionEvent;
import android.view.SurfaceHolder;

public final class SkyPaper extends WallpaperService {
    @Override public Engine onCreateEngine(){return new Paper();}
    final class Paper extends Engine implements SharedPreferences.OnSharedPreferenceChangeListener {
        Scene scene;
        final Sky sky=new Sky();
        boolean available,visible;
        final Runnable overlayListener=this::refresh;
        @Override public void onCreate(SurfaceHolder holder){
            super.onCreate(holder);
            Recent.log(SkyPaper.this,Recent.Event.WALLPAPER_START);
            setTouchEventsEnabled(true);
            setOffsetNotificationsEnabled(false);
            scene=new Scene(SkyPaper.this,Scene.PAPER,this::draw);
            scene.prefs.registerOnSharedPreferenceChangeListener(this);
            Floating.watch(overlayListener,true);
        }
        @Override public void onSharedPreferenceChanged(SharedPreferences prefs,String key){scene.sync();}
        @Override public void onVisibilityChanged(boolean value){
            if(visible!=value&&isPreview())Floating.preview(value);
            visible=value;refresh();
        }
        @Override public void onSurfaceChanged(SurfaceHolder holder,int format,int w,int h){
            super.onSurfaceChanged(holder,format,w,h);
            available=true;scene.bounds(w,h);refresh();
        }
        void refresh(){
            if(scene==null)return;
            if(available&&visible){
                if(isPreview()||!Floating.shown())scene.start();else scene.stop();
                draw();
            }else{scene.stop();sky.sky=null;}
        }
        @Override public void onTouchEvent(MotionEvent e){
            if(!visible||!available||scene==null)return;
            if(!isPreview()&&Floating.shown()){
                Floating.onPaperTouch(e);
            }else scene.input(e);
        }
        void draw(){
            if(!available||!visible||scene.width<=0||scene.height<=0)return;
            SurfaceHolder h=getSurfaceHolder();
            if(!h.getSurface().isValid())return;
            Canvas c;
            try{c=h.lockHardwareCanvas();}catch(RuntimeException ignored){return;}
            if(c==null)return;
            try{
                sky.paint(c,scene.width,scene.height,true);
                scene.draw(c);
            }finally{h.unlockCanvasAndPost(c);}
        }
        @Override public void onSurfaceDestroyed(SurfaceHolder h){
            available=false;refresh();super.onSurfaceDestroyed(h);
        }
        @Override public void onDestroy(){
            Floating.watch(overlayListener,false);
            if(visible&&isPreview())Floating.preview(false);
            if(scene!=null){scene.prefs.unregisterOnSharedPreferenceChangeListener(this);scene.stop();}
            super.onDestroy();
        }
    }
}
