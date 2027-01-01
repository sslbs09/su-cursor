package studio.neatb.sucursor;

import android.content.Context;
import android.content.SharedPreferences;
import android.graphics.*;
import android.os.SystemClock;
import android.view.Choreographer;
import android.view.MotionEvent;
import java.util.Calendar;

/** One owner on the main looper. The C++ renderer keeps only the newest pending pose. */
final class Scene implements Choreographer.FrameCallback {
    static { System.loadLibrary("su"); }
    static native int festival(int day);
    static native long create(boolean fixed);
    static native void dispose(long world);
    static native long parsePack(byte[] content,byte[] metadata);
    static native void releasePack(long pack);
    static native void setPack(long world,long pack);
    static native int configure(long world,int date,int slot,int color,int toy,int flags,int sleep);
    static native void command(long world,int key);
    static native void step(long world,float delta,float x,float y,int buttons,int width,int height,int side,int pixels,
                            Bitmap body,Bitmap toy,float[] data);
    static final int ROOM=0,PAPER=1,FLOAT=2;
    static final int FLAGS=2|8|16;
    final int mode;
    final Runnable repaint;
    final SharedPreferences prefs;
    private final Context app;
    private String preview,requested="";
    private int requestId;
    final float density;
    final Paint paint=new Paint(Paint.ANTI_ALIAS_FLAG|Paint.FILTER_BITMAP_FLAG);
    final Rect src=new Rect();
    final RectF dst=new RectF();
    final float[] data=new float[16];
    Bitmap body,toy;
    int width,height,side,pixels,button,latched;
    float x,y,anchorX,anchorY;
    // Only the floating pet uses a screen-sized motion space and a pet-sized bitmap.
    private int fieldW,fieldH,startX,startY;
    private float aimX,aimY;
    private boolean primed;
    private Runnable moveWindow;
    boolean ready,scheduled,down;
    long handle,previous,nextDayCheck;
    int today;
    static SharedPreferences store(Context c){return c.getSharedPreferences("companion",Context.MODE_PRIVATE);}
    static int date(){
        Calendar c=Calendar.getInstance();
        return c.get(Calendar.YEAR)*10000+(c.get(Calendar.MONTH)+1)*100+c.get(Calendar.DAY_OF_MONTH);
    }
    static int slot(SharedPreferences p,int day){
        int holiday=festival(day);
        if(holiday!=0&&p.getInt("overrideDay",0)==day)return p.getInt("holidaySuit",1);
        if(holiday==2)return 7;
        return p.getInt("coat",1);
    }
    Scene(Context c,int mode,Runnable repaint){
        this.mode=mode;this.repaint=repaint;app=c.getApplicationContext();prefs=store(c);density=c.getResources().getDisplayMetrics().density;
    }
    void bounds(int w,int h){
        if(w==width&&h==height)return;
        width=w;height=h;
        resize();home();
        if(handle!=0){command(handle,0);wake();}
    }
    void resize(){
        if(width<16||height<16)return;
        int percent=prefs.getInt("scale",100);
        int size;
        if(mode==FLOAT)size=Math.min(width,height);
        else if(mode==PAPER)size=(int)Math.min(140*density,.36f*Math.min(width,height));
        else size=Math.round(Math.min(Math.min(width*.65f,height*.82f),294*density));
        if(mode!=FLOAT)size=Math.min((int)(Math.min(width,height)*.96f),size*percent/100);
        size=Math.max(24,size);
        if(side!=size||body==null){
            side=size;
            pixels=Math.min(640,side);
            body=Bitmap.createBitmap(pixels,pixels,Bitmap.Config.ARGB_8888);
            ready=false;
        }
        if(toy==null)toy=Bitmap.createBitmap(256,256,Bitmap.Config.ARGB_8888);
    }
    void home(){
        x=aimX=startX+width*.50f+side*.408f;
        y=aimY=startY+height*(mode==PAPER?.66f:.50f)+side*.306f;
        primed=false;
        button=latched=0;down=false;
    }
    void floatArea(int w,int h,int left,int top,Runnable move){
        fieldW=w;fieldH=h;startX=left;startY=top;moveWindow=move;
        home();
        if(handle!=0){command(handle,0);wake();}
    }
    void lead(float px,float py){
        if(handle==0||moveWindow==null)return;
        aimX=Math.max(0,Math.min(fieldW,px));
        aimY=Math.max(0,Math.min(fieldH,py));
        wake();
    }
    void start(){
        if(handle!=0)return;
        handle=create(mode==FLOAT);
        sync();home();previous=0;wake();
    }
    void sync(){
        if(handle==0)return;
        int before=side;
        resize();if(before!=side)home();
        today=date();nextDayCheck=SystemClock.elapsedRealtime()+30000;
        configure(handle,today,slot(prefs,today),prefs.getInt("fur",-1),prefs.getInt("toy",55),
                  prefs.getInt("flags",FLAGS),prefs.getInt("nap",60));
        syncPack();
        wake();
    }
    void preview(String id){
        preview=id;
        if(handle!=0)syncPack();
    }
    private void syncPack(){
        String id=preview!=null?preview:prefs.getString(Packs.ACTIVE,"");
        if(id.equals(requested))return;
        requested=id;
        int token=++requestId;
        if(id.isEmpty()){setPack(handle,0);wake();return;}
        Packs.bind(app,id,ptr->{
            if(token!=requestId||handle==0)return;
            setPack(handle,ptr);
            if(ptr==0&&id.equals(prefs.getString(Packs.ACTIVE,"")))
                prefs.edit().remove(Packs.ACTIVE).remove(Packs.NAME).apply();
            wake();
        });
    }
    void stop(){
        if(scheduled)Choreographer.getInstance().removeFrameCallback(this);
        scheduled=false;
        if(handle!=0)dispose(handle);
        ++requestId;requested="";
        handle=0;body=null;toy=null;ready=false;
        previous=0;button=latched=0;down=false;
    }
    void action(int key){
        if(handle==0)return;
        if(key==0)home();
        if(key>=29&&key<=33&&mode==ROOM){x=width*.5f;y=height*.64f;}
        button=latched=0;down=false;
        command(handle,key);wake();
    }
    void wake(){
        if(handle==0||width<16||height<16)return;
        Choreographer clock=Choreographer.getInstance();
        if(scheduled)clock.removeFrameCallback(this);
        scheduled=true;clock.postFrameCallback(this);
    }
    boolean input(MotionEvent event){
        if(handle==0)return false;
        int a=event.getActionMasked();
        if(a==MotionEvent.ACTION_CANCEL||a==MotionEvent.ACTION_POINTER_DOWN){
            down=false;button=latched=0;wake();return true;
        }
        if(a==MotionEvent.ACTION_DOWN)down=true;
        if(!down)return true;
        x=Math.max(0,Math.min(width,event.getX()));
        y=Math.max(0,Math.min(height,event.getY()));
        boolean petting=(int)data[10]==33;
        if(a==MotionEvent.ACTION_DOWN){
            anchorX=x;anchorY=y;
            if(!petting)button=latched=1;
        }
        if(a==MotionEvent.ACTION_MOVE&&data[9]!=1&&Math.hypot(x-anchorX,y-anchorY)>density*6)button=0;
        if(a==MotionEvent.ACTION_UP){button=0;down=false;}
        wake();return true;
    }
    @Override public void doFrame(long now){
        scheduled=false;
        if(handle==0||body==null||width<16||height<16)return;
        if(SystemClock.elapsedRealtime()>=nextDayCheck){
            nextDayCheck=SystemClock.elapsedRealtime()+30000;
            if(today!=date())sync();
        }
        float dt=previous==0?1f/60f:Math.min(.1f,Math.max(.001f,(now-previous)*1e-9f));previous=now;
        float oldX=data[0],oldY=data[1],oldToy=data[7];
        boolean moving=moveWindow!=null;
        if(moving&&primed){
            // Bound distant taps in body lengths per second. Continuous swipes stay
            // unfiltered until they exceed this speed. The shared player owns gait and turns.
            float dx=aimX-x,dy=aimY-y;
            float limit=side*8f*Math.min(dt,.033f);
            float dist=(float)Math.hypot(dx,dy);
            if(dist>limit){x+=dx*limit/dist;y+=dy*limit/dist;}
            else{x=aimX;y=aimY;}
        }
        step(handle,dt,x,y,button|latched,moving?fieldW:width,moving?fieldH:height,side,pixels,body,toy,data);
        primed=true;
        if(moving)moveWindow.run();
        latched=0;
        if(data[2]>0)ready=true;
        if(ready&&(data[2]>0||oldToy>0||data[7]>0||Math.abs(data[0]-oldX)+Math.abs(data[1]-oldY)>.04f))repaint.run();
        if(handle==0||scheduled)return;
        long delay=(data[3]>0||!ready||down||(moving&&(x!=aimX||y!=aimY)))?0:data[11]>.96f?80:36;
        scheduled=true;
        Choreographer.getInstance().postFrameCallbackDelayed(this,delay);
    }
    void draw(Canvas c){
        if(!ready||body==null)return;
        float cx=mode==FLOAT?width*.5f:data[0],cy=mode==FLOAT?height*.5f:data[1];
        if(mode!=FLOAT){
            // Fit the actual silhouette after a pose change, keeping the tail and paws intact.
            float l=data[12]*side,r=data[14]*side,t=data[13]*side,b=data[15]*side;
            float margin=mode==ROOM?Math.min(42*density,Math.max(0,(height-t-b)*.46f)):0;
            cx=Math.max(l,Math.min(width-r,cx));
            cy=Math.max(t+margin,Math.min(height-b-margin,cy));
            paint.setColor(0x36201034);
            c.drawOval(cx-.26f*side,cy+.235f*side,cx+.26f*side,cy+.308f*side,paint);
        }
        paint.setColor(Color.WHITE);float r=side*.5f;
        dst.set(cx-r,cy-r,cx+r,cy+r);
        c.drawBitmap(body,null,dst,paint);
        int n=(int)data[7];
        if(n>0){
            r=data[6]*.5f;
            src.set(0,0,n,n);dst.set(data[4]-r,data[5]-r,data[4]+r,data[5]+r);
            paint.setAlpha(Math.round(255*data[8]));c.drawBitmap(toy,src,dst,paint);
            paint.setAlpha(255);
        }
    }
}
