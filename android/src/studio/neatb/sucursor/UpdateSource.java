package studio.neatb.sucursor;

import android.content.Context;
import android.content.pm.PackageInfo;
import android.content.pm.PackageManager;
import android.content.pm.Signature;
import android.os.Build;
import android.os.SystemClock;
import java.io.*;
import java.net.*;
import java.nio.charset.StandardCharsets;
import java.security.MessageDigest;
import java.util.Arrays;
import java.util.function.IntConsumer;
import org.json.*;

/** A release can describe a build but cannot supply an alternate repository or a signing identity. */
final class UpdateSource {
    private static final String BASE="https://github.com/sslbs09/su-cursor/releases/latest/download/";
    private static final String APK="su-cursor-Android.apk";
    static final class Invalid extends IOException {}
    static final class Absent extends IOException {}
    final String version,sha;
    final long code,size;

    private UpdateSource(Context c,JSONObject data) throws JSONException,Invalid{
        version=data.getString("versionName");
        sha=data.getString("sha256");
        code=data.getLong("versionCode");size=data.getLong("size");
        if(!c.getPackageName().equals(data.getString("packageName"))||!APK.equals(data.getString("file"))||
           !version.matches("[0-9][a-zA-Z0-9.+-]{0,63}")||!sha.matches("[0-9a-f]{64}")||
           size<1||size>96L*1024*1024||code<1||code>2100000000L)throw new Invalid();
    }
    static long code(PackageInfo info){
        return Build.VERSION.SDK_INT>=28?info.getLongVersionCode():info.versionCode;
    }
    static PackageInfo installed(Context c){
        try{return c.getPackageManager().getPackageInfo(c.getPackageName(),0);}
        catch(PackageManager.NameNotFoundException missing){throw new IllegalStateException(missing);}
    }
    private static boolean allowed(URL u){
        if(!"https".equals(u.getProtocol())||u.getUserInfo()!=null||
                (u.getPort()!=-1&&u.getPort()!=443))return false;
        switch(u.getHost()){
            case "github.com":case "release-assets.githubusercontent.com":
            case "objects.githubusercontent.com":case "github-releases.githubusercontent.com":return true;
            default:return false;
        }
    }
    private static long fetch(String name,long limit,OutputStream sink,IntConsumer progress) throws IOException{
        URL u=new URL(BASE+name);
        long end=SystemClock.elapsedRealtime()+180000;
        for(int hop=0;hop<5;hop++){
            if(!allowed(u))throw new Invalid();
            HttpURLConnection http=(HttpURLConnection)u.openConnection();
            try{
                http.setUseCaches(false);http.setInstanceFollowRedirects(false);
                http.setConnectTimeout(12000);http.setReadTimeout(18000);
                http.setRequestProperty("User-Agent","su-cursor/Android");
                http.setRequestProperty("Accept-Encoding","identity");
                int status=http.getResponseCode();
                if(status==301||status==302||status==303||status==307||status==308){
                    String target=http.getHeaderField("Location");
                    if(target==null)throw new Invalid();
                    u=new URL(u,target);continue;
                }
                if(status==404)throw new Absent();
                if(status!=200)throw new IOException();
                if(http.getContentLengthLong()>limit)throw new Invalid();
                try(InputStream in=http.getInputStream()){
                    byte[] chunk=new byte[32768];
                    long count=0;int percent=-1;
                    for(int n;(n=in.read(chunk))!=-1;){
                        if(Thread.currentThread().isInterrupted()||SystemClock.elapsedRealtime()>end)
                            throw new InterruptedIOException();
                        count+=n;
                        if(n==0||count>limit)throw new Invalid();
                        sink.write(chunk,0,n);
                        int next=(int)(100*count/limit);
                        if(progress!=null&&next!=percent){progress.accept(next);percent=next;}
                    }
                    return count;
                }
            }finally{http.disconnect();}
        }
        throw new Invalid();
    }
    static UpdateSource latest(Context c) throws IOException{
        ByteArrayOutputStream out=new ByteArrayOutputStream();
        fetch("su-cursor-Android.json",16384,out,null);
        try{return new UpdateSource(c,new JSONObject(new String(out.toByteArray(),StandardCharsets.UTF_8)));}
        catch(JSONException invalid){throw new Invalid();}
    }
    void download(Context c,File destination,IntConsumer progress) throws Exception{
        try(FileOutputStream out=new FileOutputStream(destination)){
            if(fetch(APK,size,out,progress)!=size)throw new Invalid();
            out.getFD().sync();
        }
        verify(c,destination);
    }
    private static Signature[] signers(PackageInfo app){
        if(Build.VERSION.SDK_INT<28)return app.signatures;
        return app.signingInfo==null?null:app.signingInfo.getApkContentsSigners();
    }
    void verify(Context c,File apk) throws Exception{
        if(apk.length()!=size)throw new Invalid();
        MessageDigest digest=MessageDigest.getInstance("SHA-256");
        try(InputStream in=new FileInputStream(apk)){
            byte[] buf=new byte[32768];
            for(int n;(n=in.read(buf))!=-1;)digest.update(buf,0,n);
        }
        if(!sha.equals(Packs.hex(digest.digest())))throw new Invalid();
        PackageManager pm=c.getPackageManager();
        int flags=Build.VERSION.SDK_INT>=28?PackageManager.GET_SIGNING_CERTIFICATES:PackageManager.GET_SIGNATURES;
        PackageInfo self=pm.getPackageInfo(c.getPackageName(),flags);
        PackageInfo next=pm.getPackageArchiveInfo(apk.getAbsolutePath(),flags);
        if(next==null||!self.packageName.equals(next.packageName)||code(next)!=code||code<=code(self)||
                !version.equals(next.versionName)||next.applicationInfo==null||
                next.applicationInfo.minSdkVersion>Build.VERSION.SDK_INT)throw new Invalid();
        Signature[] local=signers(self);
        if(local==null||local.length==0||!Arrays.equals(local,signers(next)))throw new Invalid();
    }
}
