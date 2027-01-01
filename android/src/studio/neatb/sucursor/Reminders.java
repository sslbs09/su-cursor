package studio.neatb.sucursor;

import android.content.Context;
import android.content.SharedPreferences;
import android.os.Handler;
import android.os.Looper;
import java.lang.ref.WeakReference;

/** Foreground-only release notices. No APK, background job or notification permission. */
final class Reminders {
    private static final long DAY=24L*60*60*1000;
    private static final String ENABLED="enabled",TIME="last",BUILD="build",NEW="new",SEEN="seen";
    private static WeakReference<Home> owner=new WeakReference<>(null);
    private static int generation;

    private static SharedPreferences store(Context c){
        return c.getSharedPreferences("update_notices",Context.MODE_PRIVATE);
    }
    static boolean enabled(Context c){return store(c).getBoolean(ENABLED,false);}
    static boolean due(long now,long last){
        return last<=0||now<last||now-last>=DAY;
    }
    static boolean available(Context c){
        return enabled(c)&&store(c).getLong(NEW,0)>UpdateSource.code(UpdateSource.installed(c));
    }
    static void enable(Home h,boolean on){
        generation++;
        store(h).edit().putBoolean(ENABLED,on).apply();
        if(on)resume(h);
    }
    static void pause(Home h){
        if(owner.get()==h)owner.clear();
    }
    static void resume(Home h){
        owner=new WeakReference<>(h);
        if(!enabled(h))return;
        SharedPreferences p=store(h);
        long installed=UpdateSource.code(UpdateSource.installed(h));
        long now=System.currentTimeMillis();
        if(p.getLong(BUILD,0)==installed&&!due(now,p.getLong(TIME,0))){
            showOnce(h);
            return;
        }
        p.edit().putLong(BUILD,installed).putLong(TIME,now).remove(NEW).apply();
        final int request=++generation;
        Context c=h.getApplicationContext();
        Handler main=new Handler(Looper.getMainLooper());
        Recent.log(c,Recent.Event.CHECK_REMINDER);
        new Thread(()->{
            try{
                UpdateSource next=UpdateSource.latest(c);
                main.post(()->{
                    if(request!=generation||!enabled(c))return;
                    boolean newer=next.code>installed;
                    Recent.log(c,newer?Recent.Event.UPDATE_AVAILABLE:Recent.Event.UP_TO_DATE);
                    if(!newer)return;
                    p.edit().putLong(NEW,next.code).putString("version",next.version).apply();
                    Home ui=owner.get();
                    if(ui!=null)showOnce(ui);
                });
            }catch(UpdateSource.Absent absent){Recent.log(c,Recent.Event.NO_RELEASE);}
            catch(UpdateSource.Invalid invalid){Recent.log(c,Recent.Event.VERIFY_ERROR);}
            catch(Exception error){Recent.log(c,Recent.Event.NETWORK_ERROR);}
        },"su-release-notice").start();
    }
    private static void showOnce(Home h){
        SharedPreferences p=store(h);
        long code=p.getLong(NEW,0);
        if(h.isFinishing()||h.isDestroyed()||!available(h)||code<=p.getLong(SEEN,0))return;
        String version=p.getString("version","");
        if(!version.matches("[0-9][a-zA-Z0-9.+-]{0,63}"))return;
        p.edit().putLong(SEEN,code).apply();
        h.showRelease(version);
    }
    // An explicit user check supersedes any late background result.
    static void manual(Context c){
        generation++;
        if(enabled(c))store(c).edit().remove(NEW).apply();
    }
    static void viewed(Context c,long code){
        if(enabled(c))store(c).edit().putLong(NEW,code).putLong(SEEN,code).apply();
    }
}
