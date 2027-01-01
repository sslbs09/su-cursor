package studio.neatb.sucursor;

import android.app.ActivityManager;
import android.app.ApplicationExitInfo;
import android.content.Context;
import android.content.SharedPreferences;
import android.net.Uri;
import android.os.Build;
import android.provider.Settings;
import java.io.IOException;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.time.Instant;

/** The only accepted log input is an event code. Never store exception messages, URIs or input data. */
final class Recent {
    enum Event {
        OPEN, OVERLAY_START, OVERLAY_STOP, OVERLAY_DENIED, OVERLAY_FAILURE, WALLPAPER_START,
        MODEL_ADDED, MODEL_EXISTS, MODEL_INVALID, MODEL_LIMIT, MODEL_MISSING, MODEL_READ_ERROR,
        MODEL_REMOVED, MODEL_REMOVE_ERROR, MODEL_APPLIED, MODEL_RESET,
        CHECK_MANUAL, CHECK_REMINDER, UPDATE_AVAILABLE, UP_TO_DATE, NO_RELEASE,
        NETWORK_ERROR, VERIFY_ERROR, DOWNLOAD_START, DOWNLOAD_VERIFIED, DOWNLOAD_ERROR,
        INSTALL_PERMISSION, INSTALL_REQUEST, INSTALL_CANCELLED, INSTALL_ERROR, EXPORT_ERROR
    }
    private static final int LIMIT=80;

    // Fixed-size records keep only UTC, numeric build and enum. Reads also reject
    // malformed records so a restored preference file cannot inject text into exports.
    static String append(String old,long ms,long build,Event event){
        StringBuilder out=new StringBuilder();
        String[] lines=old.split("\n");
        for(int i=Math.max(0,lines.length-LIMIT+(event==null?0:1));i<lines.length;i++){
            String[] parts=lines[i].split(" ",-1);
            if(parts.length!=3)continue;
            try{
                long time=Long.parseLong(parts[0]),code=Long.parseLong(parts[1]);
                Event value=Event.valueOf(parts[2]);
                out.append(time).append(' ').append(code).append(' ').append(value).append('\n');
            }catch(IllegalArgumentException ignored){}
        }
        if(event!=null)out.append(ms).append(' ').append(build).append(' ').append(event).append('\n');
        return out.toString();
    }
    private static SharedPreferences store(Context c){
        return c.getSharedPreferences("diagnostics",Context.MODE_PRIVATE);
    }
    static synchronized void log(Context c,Event event){
        SharedPreferences p=store(c);
        long build=UpdateSource.code(UpdateSource.installed(c));
        String lines=append(p.getString("events",""),System.currentTimeMillis(),build,event);
        p.edit().putString("events",lines).apply();
    }
    static void save(Context c,Uri uri) throws IOException{
        if(uri==null||!"content".equals(uri.getScheme()))throw new IOException();
        StringBuilder out=new StringBuilder("su-cursor Android ");
        out.append(Updates.version(c)).append("   API ").append(Build.VERSION.SDK_INT).append('\n');
        SharedPreferences prefs=Scene.store(c);
        out.append("overlay permission=").append(Settings.canDrawOverlays(c))
            .append(" mode=").append(prefs.getInt(Floating.MODE,Floating.PASS))
            .append(" (0=pass, 1=chase, 2=drag) hideFullscreen=").append(prefs.getBoolean(Floating.HIDE_FULL,true))
            .append(" customPack=").append(prefs.contains(Packs.ACTIVE))
            .append(" reminders=").append(Reminders.enabled(c)).append("\n\nUTC / build / event\n");
        String records=append(store(c).getString("events",""),0,0,null);
        for(String line:records.split("\n")){
            int split=line.indexOf(' ');
            if(split>0)out.append(Instant.ofEpochMilli(Long.parseLong(line.substring(0,split))))
                          .append(line.substring(split)).append('\n');
        }
        if(Build.VERSION.SDK_INT>=30)appendExits(c,out);
        try(OutputStream stream=c.getContentResolver().openOutputStream(uri,"wt")){
            if(stream==null)throw new IOException();
            stream.write(out.toString().getBytes(StandardCharsets.UTF_8));
        }
    }
    private static void appendExits(Context c,StringBuilder out){
        try{
            ActivityManager manager=c.getSystemService(ActivityManager.class);
            for(ApplicationExitInfo exit:manager.getHistoricalProcessExitReasons(c.getPackageName(),0,8)){
                String reason;
                switch(exit.getReason()){
                    case ApplicationExitInfo.REASON_ANR:reason="ANR";break;
                    case ApplicationExitInfo.REASON_CRASH:reason="CRASH";break;
                    case ApplicationExitInfo.REASON_CRASH_NATIVE:reason="NATIVE_CRASH";break;
                    case ApplicationExitInfo.REASON_LOW_MEMORY:reason="LOW_MEMORY";break;
                    default:continue;
                }
                out.append(Instant.ofEpochMilli(exit.getTimestamp())).append("   OS_EXIT ").append(reason).append('\n');
            }
        }catch(RuntimeException ignored){ /* Exit history is optional. */ }
    }
}
