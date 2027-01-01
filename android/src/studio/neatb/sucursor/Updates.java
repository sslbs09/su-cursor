package studio.neatb.sucursor;

import android.app.*;
import android.content.*;
import android.content.pm.PackageInfo;
import android.content.pm.PackageInstaller;
import android.graphics.drawable.GradientDrawable;
import android.net.Uri;
import android.os.*;
import android.provider.Settings;
import android.view.*;
import android.widget.*;
import java.io.*;
import java.lang.ref.WeakReference;
import java.util.concurrent.*;
import static android.content.pm.PackageInstaller.*;

/** Interactive checks never download until the user opts in. The OS owns installation confirmation. */
public final class Updates extends Activity {
    private static final int SOURCE_SETTINGS=44;
    private static WeakReference<Updates> current=new WeakReference<>(null);
    private final ExecutorService worker=Executors.newSingleThreadExecutor();
    private Words words;
    private TextView message,action;
    private ProgressBar progress;
    private UpdateSource next;
    private File download;
    private Intent confirmation;
    private volatile boolean closed;
    private boolean foreground;
    private volatile int sessionId=-1;

    static String version(Context c){return UpdateSource.installed(c).versionName;}
    private int dp(int n){return Math.round(n*getResources().getDisplayMetrics().density);}
    private TextView text(String s,int size,int color){
        TextView v=new TextView(this);v.setText(s);v.setTextSize(size);v.setTextColor(color);
        v.setGravity(Gravity.CENTER_VERTICAL);v.setPadding(0,dp(4),0,dp(4));return v;
    }
    private GradientDrawable shape(int color,int radius){
        GradientDrawable bg=new GradientDrawable();bg.setColor(color);bg.setCornerRadius(dp(radius));return bg;
    }
    private TextView button(String title,int fill,int ink){
        TextView b=text(title,14,ink);b.setGravity(Gravity.CENTER);b.setBackground(shape(fill,14));
        b.setClickable(true);b.setFocusable(true);b.setPadding(dp(8),0,dp(8),0);return b;
    }
    @Override protected void onCreate(Bundle state){
        super.onCreate(state);
        current=new WeakReference<>(this);
        Floating.preview(true);
        words=new Words(this);
        LinearLayout card=new LinearLayout(this);card.setOrientation(LinearLayout.VERTICAL);
        card.setBackground(shape(0xff242437,22));card.setPadding(dp(21),dp(16),dp(21),dp(20));
        card.addView(text(words.t("检查更新"),20,0xfffff6f8));
        card.addView(text("su-cursor   /   "+version(this),13,0xff95e6cd));
        message=text("",15,0xffe0e0ef);message.setMinHeight(dp(72));card.addView(message);
        progress=new ProgressBar(this,null,android.R.attr.progressBarStyleHorizontal);
        progress.setProgressTintList(android.content.res.ColorStateList.valueOf(0xffffb5ce));
        card.addView(progress,-1,dp(12));
        LinearLayout actions=new LinearLayout(this);actions.setPadding(0,dp(10),0,0);
        TextView cancel=button(words.t("cancelUpdate"),0xff373850,0xfffff6f8);
        cancel.setOnClickListener(v->finish());actions.addView(cancel,new LinearLayout.LayoutParams(0,dp(46),.8f));
        actions.addView(new View(this),dp(9),1);action=button("",0xffffb5ce,0xff1c1b30);
        actions.addView(action,new LinearLayout.LayoutParams(0,dp(46),1.45f));card.addView(actions,-1,-2);
        ScrollView wrapper=new ScrollView(this);wrapper.addView(card,-1,-2);setContentView(wrapper);
        getWindow().setBackgroundDrawableResource(android.R.color.transparent);
        getWindow().setLayout(Math.min(getResources().getDisplayMetrics().widthPixels-dp(28),dp(378)),-2);
        check();
    }
    private void state(String title,String label,Runnable click){
        message.setText(title);progress.setVisibility(click==null?View.VISIBLE:View.INVISIBLE);
        progress.setIndeterminate(click==null);action.setEnabled(click!=null);action.setAlpha(click==null?.5f:1);
        action.setText(words.t(label));action.setOnClickListener(click==null?null:v->click.run());
    }
    private void post(Runnable task){
        runOnUiThread(()->{if(!closed&&!isFinishing())task.run();});
    }
    private void fail(String key){
        Recent.Event event;
        switch(key){
            case "noRelease":event=Recent.Event.NO_RELEASE;break;
            case "notVerified":event=Recent.Event.VERIFY_ERROR;break;
            case "downloadError":event=Recent.Event.DOWNLOAD_ERROR;break;
            case "installError":event=Recent.Event.INSTALL_ERROR;break;
            case "cancelledBuild":event=Recent.Event.INSTALL_CANCELLED;break;
            default:event=Recent.Event.NETWORK_ERROR;
        }
        Recent.log(this,event);
        state(words.t(key),"retryCheck",this::check);
    }
    private void check(){
        Reminders.manual(this);
        Recent.log(this,Recent.Event.CHECK_MANUAL);
        state(words.t("checking"),"检查更新",null);
        worker.execute(()->{
            try{
                UpdateSource found=UpdateSource.latest(this);
                PackageInfo self=UpdateSource.installed(this);
                post(()->{
                    if(found.code<=UpdateSource.code(self)){
                        Recent.log(this,Recent.Event.UP_TO_DATE);
                        state(words.t("currentBuild"),"retryCheck",this::check);return;
                    }
                    Recent.log(this,Recent.Event.UPDATE_AVAILABLE);
                    Reminders.viewed(this,found.code);
                    next=found;
                    state(words.t("availableBuild")+"  "+next.version+"\nGitHub  ·  "+
                          String.format(java.util.Locale.ROOT,"%.1f MiB",next.size/1048576.0),"downloadBuild",this::download);
                });
            }catch(UpdateSource.Absent e){post(()->fail("noRelease"));}
            catch(UpdateSource.Invalid e){post(()->fail("notVerified"));}
            catch(Exception e){post(()->fail("checkError"));}
        });
    }
    private void download(){
        Recent.log(this,Recent.Event.DOWNLOAD_START);
        state(words.t("downloading"),"downloadBuild",null);
        progress.setIndeterminate(false);progress.setProgress(0);
        worker.execute(()->{
            File tmp=null;
            try{
                tmp=File.createTempFile("su-update-", ".apk",getCacheDir());
                next.download(this,tmp,n->post(()->{
                    progress.setProgress(n);message.setText(words.t("downloading")+"  "+n+"%");
                }));
                final File ready=tmp;
                runOnUiThread(()->{
                    if(closed||isFinishing()){ready.delete();return;}
                    download=ready;
                    Recent.log(this,Recent.Event.DOWNLOAD_VERIFIED);
                    String verified=words.t("verifiedBuild")+"  "+next.version;
                    if(!getPackageManager().canRequestPackageInstalls())verified+="\n"+words.t("needSource");
                    state(verified,"installBuild",this::install);
                });
            }catch(Exception e){
                if(tmp!=null)tmp.delete();
                post(()->fail(e instanceof UpdateSource.Invalid?"notVerified":"downloadError"));
            }
        });
    }
    private void install(){
        if(!getPackageManager().canRequestPackageInstalls()){
            Recent.log(this,Recent.Event.INSTALL_PERMISSION);
            try{
                startActivityForResult(new Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,
                        Uri.fromParts("package",getPackageName(),null)),SOURCE_SETTINGS);
            }catch(RuntimeException error){state(words.t("needSource"),"installBuild",this::install);}
            return;
        }
        Recent.log(this,Recent.Event.INSTALL_REQUEST);
        state(words.t("confirmBuild"),"installBuild",null);
        worker.execute(this::stage);
    }
    @Override protected void onActivityResult(int request,int result,Intent data){
        super.onActivityResult(request,result,data);
        if(request!=SOURCE_SETTINGS)return;
        if(getPackageManager().canRequestPackageInstalls())install();
        else state(words.t("needSource"),"installBuild",this::install);
    }
    private void stage(){
        PackageInstaller installer=getPackageManager().getPackageInstaller();
        boolean committed=false;
        try{
            next.verify(this,download);
            SessionParams params=new SessionParams(SessionParams.MODE_FULL_INSTALL);
            params.setAppPackageName(getPackageName());params.setSize(next.size);
            if(Build.VERSION.SDK_INT>=31)params.setRequireUserAction(SessionParams.USER_ACTION_REQUIRED);
            sessionId=installer.createSession(params);
            try(Session session=installer.openSession(sessionId)){
                try(InputStream in=new FileInputStream(download);OutputStream out=session.openWrite("base.apk",0,next.size)){
                    byte[] buf=new byte[32768];
                    for(int n;(n=in.read(buf))!=-1;){
                        if(closed)return;
                        out.write(buf,0,n);
                    }
                    session.fsync(out);
                }
                if(closed)return;
                int flags=PendingIntent.FLAG_UPDATE_CURRENT;
                if(Build.VERSION.SDK_INT>=31)flags|=PendingIntent.FLAG_MUTABLE;
                Intent status=new Intent(this,Result.class).setAction(getPackageName()+".INSTALL."+sessionId);
                PendingIntent callback=PendingIntent.getBroadcast(this,sessionId,status,flags);
                session.commit(callback.getIntentSender());committed=true;
            }
        }catch(Exception e){
            post(()->fail(e instanceof UpdateSource.Invalid?"notVerified":"installError"));
        }finally{
            download.delete();
            if(!committed&&sessionId>=0)abandon(this,sessionId);
        }
    }
    private static void abandon(Context c,int id){
        try{c.getPackageManager().getPackageInstaller().abandonSession(id);}catch(RuntimeException ignored){}
    }
    public static final class Result extends BroadcastReceiver {
        @Override public void onReceive(Context c,Intent i){
            int id=i.getIntExtra(EXTRA_SESSION_ID,-1);
            int code=i.getIntExtra(EXTRA_STATUS,STATUS_FAILURE);
            Updates ui=current.get();
            if(id<0||!(c.getPackageName()+".INSTALL."+id).equals(i.getAction()))return;
            if(ui==null||ui.closed||ui.isFinishing()||id!=ui.sessionId){
                if(code==STATUS_PENDING_USER_ACTION)abandon(c,id);
                return;
            }
            if(code==STATUS_PENDING_USER_ACTION){
                ui.confirmation=i.getParcelableExtra(Intent.EXTRA_INTENT);
                if(ui.confirmation!=null){ui.confirmWhenVisible();return;}
                abandon(c,id);
            }
            ui.sessionId=-1;
            if(code==STATUS_SUCCESS)ui.finish();
            else ui.fail(code==STATUS_FAILURE_ABORTED?"cancelledBuild":"installError");
        }
    }
    private void confirmWhenVisible(){
        if(!foreground||confirmation==null||closed)return;
        Intent i=confirmation;confirmation=null;
        try{startActivity(i);}catch(RuntimeException e){abandon(this,sessionId);fail("installError");}
    }
    @Override protected void onResume(){super.onResume();foreground=true;confirmWhenVisible();}
    @Override protected void onPause(){foreground=false;super.onPause();}
    @Override protected void onDestroy(){
        closed=true;
        if(current.get()==this)current.clear();
        worker.shutdownNow();
        if(confirmation!=null)abandon(this,sessionId);
        if(download!=null)download.delete();
        Floating.preview(false);super.onDestroy();
    }
}
