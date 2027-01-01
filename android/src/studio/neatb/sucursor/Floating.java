package studio.neatb.sucursor;

import android.app.*;
import android.content.*;
import android.content.res.Configuration;
import android.graphics.Insets;
import android.graphics.PixelFormat;
import android.hardware.input.InputManager;
import android.os.*;
import android.provider.Settings;
import android.util.DisplayMetrics;
import android.view.*;
import android.widget.Toast;
import java.util.ArrayList;
import java.util.LinkedHashSet;

/** A single pet-sized window. Accepts leads from our own wallpaper or a gesture
 * starting on the pet, without a full-screen touch layer or forwarding gestures. */
public final class Floating extends Service implements SharedPreferences.OnSharedPreferenceChangeListener {
    private static final String CHANNEL="desktop_pet",END="studio.neatb.sucursor.STOP";
    private static final String PLAY="studio.neatb.sucursor.PLAY",QUIET="studio.neatb.sucursor.QUIET";
    private static final String HIDE="studio.neatb.sucursor.HIDE",SHOW="studio.neatb.sucursor.SHOW";
    static final String MODE="floatMode",HIDE_FULL="hideFullscreen";
    static final int PASS=0,CHASE=1,DRAG=2;
    private static final int ID=41;
    private static final LinkedHashSet<Runnable> listeners=new LinkedHashSet<>();
    private static Floating active;
    private static boolean roomOpen;
    private static int previewCount;
    static void preview(boolean visible){
        previewCount=Math.max(0,previewCount+(visible?1:-1));
        if(active!=null)active.refresh();
    }
    static boolean running(){return active!=null;}
    static boolean shown(){return active!=null&&active.attached&&!active.hiddenByBars;}
    static boolean paused(){return active!=null&&active.paused;}
    static void togglePause(){if(active!=null)active.pause(!active.paused);}
    static void onPaperTouch(MotionEvent e){
        if(shown()&&active.mode!=DRAG&&!active.touching)active.paper(e);
    }
    static void watch(Runnable r,boolean add){if(add)listeners.add(r);else listeners.remove(r);}
    static void announce(){for(Runnable r:new ArrayList<>(listeners))r.run();}
    static void room(boolean visible){
        roomOpen=visible;
        if(active!=null)active.refresh();
    }
    private WindowManager manager;
    private WindowManager.LayoutParams lp;
    private Habitat pet;
    private SharedPreferences prefs;
    private boolean attached,dragging,registered,touching,invited,onPaper;
    private boolean paused,hiddenByBars,fullscreen;
    private int dx,dy,slop,mode,fieldW,fieldH,originX,originY;
    private final int[] location=new int[2];
    private float anchorX,anchorY,initialX,initialY,progress;
    private final BroadcastReceiver screen=new BroadcastReceiver(){
        public void onReceive(Context c,Intent i){refresh();}
    };
    private final Runnable dismiss=()->{
        if(attached&&touching&&!dragging){pet.performHapticFeedback(HapticFeedbackConstants.LONG_PRESS);stopSelf();}
    };
    private final Runnable expire=()->invite(false);
    private final Runnable park=()->{
        if(!attached||hiddenByBars||mode!=PASS||invited||touching||onPaper)return;
        // Leave the centre of the app clear without consulting the app or its keyboard.
        float x=lp.x+lp.width*.5f,y=lp.y+lp.height*.5f;
        if(Math.min(x,fieldW-x)<lp.width*.68f&&y<fieldH*.58f)return;
        pet.scene.lead(x<fieldW*.5f?0:fieldW,Math.min(y,fieldH*.44f));
    };
    private void parkLater(){
        pet.removeCallbacks(park);
        if(attached&&!hiddenByBars&&mode==PASS&&!invited)pet.postDelayed(park,3500);
    }
    private int dip(int n){return Math.round(n*getResources().getDisplayMetrics().density);}
    @Override public IBinder onBind(Intent intent){return null;}
    @Override public void onCreate(){
        super.onCreate();
        manager=getSystemService(WindowManager.class);
        prefs=Scene.store(this);
        pet=new Habitat(this,true);
        lp=new WindowManager.LayoutParams(WindowManager.LayoutParams.TYPE_APPLICATION_OVERLAY,
                WindowManager.LayoutParams.FLAG_NOT_FOCUSABLE|WindowManager.LayoutParams.FLAG_NOT_TOUCH_MODAL,
                PixelFormat.TRANSLUCENT);
        lp.gravity=Gravity.TOP|Gravity.LEFT;
        lp.setTitle("su-cursor");
        slop=ViewConfiguration.get(this).getScaledTouchSlop();
        mode=prefs.getInt(MODE,PASS);
        applyInput();
        pet.setOnTouchListener((v,e)->touch(e));
        if(Build.VERSION.SDK_INT>=30)pet.setOnApplyWindowInsetsListener((v,insets)->{
            bars(!insets.isVisible(WindowInsets.Type.statusBars()));
            return insets;
        });
        IntentFilter events=new IntentFilter(Intent.ACTION_SCREEN_OFF);
        events.addAction(Intent.ACTION_SCREEN_ON);
        events.addAction(Intent.ACTION_USER_PRESENT);
        if(Build.VERSION.SDK_INT>=33)registerReceiver(screen,events,Context.RECEIVER_NOT_EXPORTED);
        else registerReceiver(screen,events);
        registered=true;
        prefs.registerOnSharedPreferenceChangeListener(this);
    }
    @Override public int onStartCommand(Intent intent,int flags,int startId){
        if(intent==null||END.equals(intent.getAction())||!Settings.canDrawOverlays(this)){
            stopSelf();return START_NOT_STICKY;
        }
        String action=intent.getAction();
        if(HIDE.equals(action)||SHOW.equals(action)){
            if(active!=this)stopSelf();
            else pause(HIDE.equals(action));
            return START_NOT_STICKY;
        }
        if(PLAY.equals(action)||QUIET.equals(action)){
            if(active!=this){stopSelf();return START_NOT_STICKY;}
            if(QUIET.equals(intent.getAction())){
                if(mode!=PASS)prefs.edit().putInt(MODE,PASS).apply();
                else invite(false);
            }else if(shown()&&mode==PASS&&!touching)invite(true);
            return START_NOT_STICKY;
        }
        try{
            NotificationManager nm=getSystemService(NotificationManager.class);
            nm.createNotificationChannel(new NotificationChannel(CHANNEL,"su-cursor",NotificationManager.IMPORTANCE_LOW));
            Notification notice=notification();
            if(Build.VERSION.SDK_INT>=34)
                startForeground(ID,notice,android.content.pm.ServiceInfo.FOREGROUND_SERVICE_TYPE_SPECIAL_USE);
            else startForeground(ID,notice);
        }catch(RuntimeException e){fail();return START_NOT_STICKY;}
        Recent.log(this,Recent.Event.OVERLAY_START);
        active=this;refresh();announce();
        return START_NOT_STICKY;
    }
    private Notification.Action control(int id,int icon,String title,String action){
        PendingIntent pi=PendingIntent.getService(this,id,new Intent(this,Floating.class).setAction(action),
                PendingIntent.FLAG_UPDATE_CURRENT|PendingIntent.FLAG_IMMUTABLE);
        return new Notification.Action.Builder(android.graphics.drawable.Icon.createWithResource(this,icon),title,pi).build();
    }
    private Notification notification(){
        Words l=new Words(this);
        boolean offer=mode==PASS&&!invited;
        String status=paused?"pausedNotice":fullscreen?"fullNotice":offer?"passNotice":
                mode==DRAG?"notice":invited?"inviteNotice":"chaseNotice";
        PendingIntent open=PendingIntent.getActivity(this,1,new Intent(this,Home.class),
                PendingIntent.FLAG_UPDATE_CURRENT|PendingIntent.FLAG_IMMUTABLE);
        Notification.Builder b=new Notification.Builder(this,CHANNEL)
                .setSmallIcon(R.drawable.paw).setShowWhen(false).setContentTitle("su-cursor  ·  "+l.t("pet"))
                .setContentText(l.t(status))
                .setOngoing(true).setContentIntent(open).setOnlyAlertOnce(true);
        b.addAction(control(4,R.drawable.floatpet,l.t(paused?"resumePet":"hidePet"),paused?SHOW:HIDE));
        if(!paused&&!fullscreen)b.addAction(control(3,R.drawable.paw,l.t(offer?"invite":"pass"),offer?PLAY:QUIET));
        b.addAction(control(2,R.drawable.off,l.t("stop"),END));
        if(Build.VERSION.SDK_INT>=31)b.setForegroundServiceBehavior(Notification.FOREGROUND_SERVICE_IMMEDIATE);
        return b.build();
    }
    private void notifyMode(){
        if(active==this)getSystemService(NotificationManager.class).notify(ID,notification());
    }
    private void applyInput(){
        boolean pass=hiddenByBars||(mode==PASS&&!invited);
        pet.interactive(!pass);
        if(pass)lp.flags|=WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE;
        else lp.flags&=~WindowManager.LayoutParams.FLAG_NOT_TOUCHABLE;
        // Android checks opacity across the entire window, including the clear
        // corners outside our circular input region. Stay just below its limit.
        if(hiddenByBars)lp.alpha=0;
        else if(Build.VERSION.SDK_INT>=31&&(pass||Build.VERSION.SDK_INT>=33)){
            float limit=getSystemService(InputManager.class).getMaximumObscuringOpacityForTouch();
            lp.alpha=Math.max(0,Math.min(.8f,limit-.01f));
        }else lp.alpha=1;
    }
    // A manual pause removes the window completely, even on hosts that reject
    // obscured touches. Only the notification and Home can resume this session.
    private void pause(boolean value){
        if(paused==value)return;
        paused=value;refresh();notifyMode();announce();
    }
    private final Runnable restore=()->setHidden(false);
    private final Runnable conceal=()->setHidden(true);
    // Earlier Android releases expose the usable display frame on each layout.
    private final android.graphics.Rect visibleFrame=new android.graphics.Rect();
    private final ViewTreeObserver.OnGlobalLayoutListener legacyBars=()->{
        pet.getWindowVisibleDisplayFrame(visibleFrame);
        if(!visibleFrame.isEmpty())bars(visibleFrame.top==0);
    };
    // A freshly attached window also starts transparent. Only report fullscreen
    // once the system has actually reported hidden bars.
    private void fullscreenNotice(boolean value){
        if(fullscreen==value)return;
        fullscreen=value;
        if(!paused)notifyMode();
    }
    private void bars(boolean statusHidden){
        if(!attached)return;
        boolean hide=statusHidden&&prefs.getBoolean(HIDE_FULL,true);
        pet.removeCallbacks(hide?restore:conceal);
        if(hide==hiddenByBars){fullscreenNotice(hide);return;}
        pet.removeCallbacks(hide?conceal:restore);
        pet.postDelayed(hide?conceal:restore,hide?0:250);
    }
    private void setHidden(boolean value){
        if(!attached||hiddenByBars==value)return;
        hiddenByBars=value;
        if(value){
            cancelGesture();invite(false);pet.scene.stop();
        }else pet.scene.start();
        applyInput();reposition();parkLater();announce();
        fullscreenNotice(value);
    }
    private void invite(boolean enable){
        if(invited==enable)return;
        pet.removeCallbacks(expire);
        invited=enable;
        pet.invite(enable);
        if(enable)pet.postDelayed(expire,15000);
        else cancelGesture();
        parkLater();
        applyInput();reposition();notifyMode();
    }
    void fail(){
        Recent.log(this,Recent.Event.OVERLAY_FAILURE);
        Toast.makeText(this,new Words(this).t("blocked"),Toast.LENGTH_LONG).show();stopSelf();
    }
    private void refresh(){
        boolean allowed=Settings.canDrawOverlays(this);
        boolean show=active==this&&allowed&&!paused&&!roomOpen&&previewCount==0&&getSystemService(PowerManager.class).isInteractive()
                     &&!getSystemService(KeyguardManager.class).isKeyguardLocked();
        if(!allowed)stopSelf();
        if(show==attached)return;
        if(show){
            try{
                // Wait for actual bar visibility before accepting input over another app.
                hiddenByBars=prefs.getBoolean(HIDE_FULL,true);
                resize();applyInput();manager.addView(pet,lp);attached=true;
                if(!hiddenByBars){pet.scene.start();parkLater();}
                if(Build.VERSION.SDK_INT<30)pet.getViewTreeObserver().addOnGlobalLayoutListener(legacyBars);
                pet.requestApplyInsets();
            }
            catch(RuntimeException e){fail();}
        }else detach();
        announce();
    }
    void detach(){
        pet.removeCallbacks(restore);pet.removeCallbacks(conceal);
        pet.removeCallbacks(park);
        cancelGesture();
        if(!attached)return;
        attached=false;pet.scene.stop();
        invite(false);
        if(Build.VERSION.SDK_INT<30)pet.getViewTreeObserver().removeOnGlobalLayoutListener(legacyBars);
        try{manager.removeViewImmediate(pet);}catch(IllegalArgumentException ignored){}
        fullscreenNotice(false);
    }
    void resize(){
        cancelGesture();
        DisplayMetrics m=getResources().getDisplayMetrics();
        fieldW=m.widthPixels;fieldH=m.heightPixels-dip(44);
        if(Build.VERSION.SDK_INT>=30){
            WindowMetrics metrics=manager.getCurrentWindowMetrics();
            int types=WindowInsets.Type.systemBars()|WindowInsets.Type.displayCutout();
            Insets in=metrics.getWindowInsets().getInsetsIgnoringVisibility(types);
            fieldW=metrics.getBounds().width()-in.left-in.right;
            fieldH=metrics.getBounds().height()-in.top-in.bottom;
            lp.setFitInsetsTypes(types);lp.setFitInsetsIgnoringVisibility(true);
        }
        lp.width=lp.height=Math.min(Math.min(fieldW,fieldH),Math.round(dip(106)*prefs.getInt("scale",100)/100f));
        lp.x=Math.round(prefs.getFloat("px",.94f)*Math.max(0,fieldW-lp.width));
        lp.y=Math.round(prefs.getFloat("py",.57f)*Math.max(0,fieldH-lp.height));
        pet.scene.floatArea(fieldW,fieldH,mode==DRAG?0:lp.x,mode==DRAG?0:lp.y,mode==DRAG?null:this::place);
    }
    private void place(){
        if(!attached)return;
        int x=Math.max(0,Math.min(fieldW-lp.width,Math.round(pet.scene.data[0]-.5f*lp.width)));
        int y=Math.max(0,Math.min(fieldH-lp.height,Math.round(pet.scene.data[1]-.5f*lp.height)));
        if(x==lp.x&&y==lp.y)return;
        lp.x=x;lp.y=y;reposition();
    }
    private void origin(){
        pet.getLocationOnScreen(location);
        originX=location[0]-lp.x;originY=location[1]-lp.y;
    }
    private void paper(MotionEvent e){
        int a=e.getActionMasked();
        if(a==MotionEvent.ACTION_DOWN){origin();onPaper=true;pet.removeCallbacks(park);}
        if(a==MotionEvent.ACTION_CANCEL||e.getPointerCount()!=1){onPaper=false;parkLater();return;}
        if(!onPaper)return;
        pet.scene.lead(e.getRawX()-originX,e.getRawY()-originY);
        if(a==MotionEvent.ACTION_UP){onPaper=false;parkLater();}
    }
    private void cancelGesture(){
        touching=dragging=onPaper=false;
        pet.removeCallbacks(dismiss);
    }
    private void chase(float x,float y){
        // Ease out the initial finger-to-target offset, so grabbing a resting
        // fox never sends it a body length backwards on the first frame.
        progress=Math.max(progress,Math.min(1,(float)Math.hypot(x-anchorX,y-anchorY)/lp.width));
        pet.scene.lead(initialX+(x-originX-initialX)*progress,initialY+(y-originY-initialY)*progress);
    }
    boolean touch(MotionEvent e){
        if(hiddenByBars||mode==PASS&&!invited)return false;
        float x=e.getRawX(),y=e.getRawY();
        if(e.getPointerCount()!=1||e.getActionMasked()==MotionEvent.ACTION_CANCEL){
            cancelGesture();invite(false);return true;
        }
        switch(e.getActionMasked()){
            case MotionEvent.ACTION_DOWN:
                touching=true;onPaper=false;origin();
                initialX=pet.scene.x;initialY=pet.scene.y;progress=0;
                anchorX=x;anchorY=y;dx=lp.x;dy=lp.y;dragging=false;
                if(invited){pet.removeCallbacks(expire);pet.invite(false);}
                if(mode==DRAG)pet.postDelayed(dismiss,800);
                return true;
            case MotionEvent.ACTION_MOVE:
                if(!touching)return true;
                if(!dragging&&Math.hypot(x-anchorX,y-anchorY)<slop)return true;
                pet.removeCallbacks(dismiss);dragging=true;
                if(mode!=DRAG){chase(x,y);return true;}
                lp.x=dx+Math.round(x-anchorX);lp.y=dy+Math.round(y-anchorY);reposition();return true;
            case MotionEvent.ACTION_UP:
                if(!touching)return true;
                if(!dragging)pet.scene.action(30);
                else if(mode!=DRAG)chase(x,y);
                else{
                    prefs.edit().putFloat("px",(float)lp.x/Math.max(1,fieldW-lp.width))
                        .putFloat("py",(float)lp.y/Math.max(1,fieldH-lp.height)).apply();
                }
                cancelGesture();invite(false);
                return true;
            default:pet.removeCallbacks(dismiss);return true;
        }
    }
    void reposition(){
        lp.x=Math.max(0,Math.min(fieldW-lp.width,lp.x));
        lp.y=Math.max(0,Math.min(fieldH-lp.height,lp.y));
        if(attached)try{manager.updateViewLayout(pet,lp);}catch(RuntimeException e){fail();}
    }
    @Override public void onConfigurationChanged(Configuration config){
        super.onConfigurationChanged(config);invite(false);resize();reposition();parkLater();
    }
    @Override public void onSharedPreferenceChanged(SharedPreferences p,String k){
        if("px".equals(k)||"py".equals(k))return;
        if(MODE.equals(k)){
            mode=p.getInt(MODE,PASS);invite(false);applyInput();resize();reposition();notifyMode();parkLater();
        }else if(HIDE_FULL.equals(k)){
            if(attached)pet.requestApplyInsets();
        }else if("scale".equals(k)){resize();reposition();parkLater();}
        else if("language".equals(k))notifyMode();
        pet.scene.sync();
    }
    @Override public void onDestroy(){
        Recent.log(this,Recent.Event.OVERLAY_STOP);
        if(registered)unregisterReceiver(screen);
        prefs.unregisterOnSharedPreferenceChangeListener(this);
        if(active==this)active=null;
        detach();stopForeground(STOP_FOREGROUND_REMOVE);announce();
        super.onDestroy();
    }
}
