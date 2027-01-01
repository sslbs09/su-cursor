package studio.neatb.sucursor;

import android.content.Context;
import android.graphics.*;
import android.os.Build;
import android.view.*;

final class Habitat extends View {
    final Scene scene;
    private final Sky sky=new Sky();
    private final boolean floating;
    private final Paint ring=new Paint(Paint.ANTI_ALIAS_FLAG);
    private boolean invited,interactive;
    void interactive(boolean enabled){
        if(interactive==enabled)return;
        interactive=enabled;
        touchArea();
    }
    void invite(boolean active){
        invited=active;
        invalidate();
    }
    Habitat(Context c,boolean floatMode){
        super(c);floating=floatMode;
        scene=new Scene(c,floatMode?Scene.FLOAT:Scene.ROOM,this::invalidate);
        setFocusable(false);
    }
    @Override protected void onSizeChanged(int w,int h,int oldW,int oldH){
        scene.bounds(w,h);
        touchArea();
    }
    @Override protected void onAttachedToWindow(){
        super.onAttachedToWindow();
        touchArea();
    }
    private void touchArea(){
        if(!floating||Build.VERSION.SDK_INT<33||getWidth()==0||getRootSurfaceControl()==null)return;
        // The default mode has no touch target, including after a resize or a one-off game.
        if(!interactive){getRootSurfaceControl().setTouchableRegion(new Region());return;}
        int w=getWidth(),h=getHeight();
        Path disk=new Path();
        disk.addCircle(.5f*w,.5f*h,.40f*Math.min(w,h),Path.Direction.CW);
        Region active=new Region();
        active.setPath(disk,new Region(0,0,w,h));
        getRootSurfaceControl().setTouchableRegion(active);
    }
    @Override protected void onDraw(Canvas c){
        if(!floating)sky.paint(c,getWidth(),getHeight(),false);
        if(invited){
            float d=getResources().getDisplayMetrics().density;
            float cx=getWidth()*.5f,cy=getHeight()*.5f,r=Math.min(cx,cy)*.8f;
            ring.setStyle(Paint.Style.FILL);ring.setColor(0x44241b32);
            c.drawCircle(cx,cy,r,ring);
            ring.setStyle(Paint.Style.STROKE);ring.setStrokeWidth(2*d);ring.setColor(0xffffb5ce);
            c.drawCircle(cx,cy,r,ring);
        }
        scene.draw(c);
    }
    @Override public boolean onTouchEvent(MotionEvent e){
        if(floating)return false;
        if(e.getActionMasked()==MotionEvent.ACTION_UP)performClick();
        return scene.input(e);
    }
    @Override public boolean performClick(){super.performClick();return true;}
    @Override protected void onDetachedFromWindow(){scene.stop();super.onDetachedFromWindow();}
}
