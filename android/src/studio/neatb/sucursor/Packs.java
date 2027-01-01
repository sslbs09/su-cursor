package studio.neatb.sucursor;

import android.content.Context;
import android.net.Uri;
import android.os.Handler;
import android.os.Looper;
import java.io.*;
import java.nio.ByteBuffer;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;
import java.security.MessageDigest;
import java.util.*;
import java.util.concurrent.Executors;
import java.util.concurrent.ExecutorService;
import java.util.function.Consumer;
import java.util.function.LongConsumer;

/** Content-addressed, app-private copies. File access and SUPACK parsing stay off the frame thread. */
final class Packs {
    static final String ACTIVE="pack",NAME="packName";
    private static final ExecutorService io=Executors.newSingleThreadExecutor();
    private static final Handler main=new Handler(Looper.getMainLooper());
    private static final int LIMIT=1024*1024,COUNT=32;
    static final class Entry {
        final String id,name;
        final boolean fox;
        Entry(String id,byte[] info) throws IOException{
            this.id=id;fox=info[0]!=0;
            name=StandardCharsets.UTF_8.newDecoder().decode(ByteBuffer.wrap(info,2,info[1])).toString();
            if(name.length()>48||name.trim().isEmpty()||name.matches(".*[\\p{Cc}\\p{Cf}\\p{Zl}\\p{Zp}].*"))
                throw new IOException();
        }
    }
    static String hex(byte[] bytes){
        char[] alphabet="0123456789abcdef".toCharArray(),out=new char[bytes.length*2];
        for(int i=0;i<bytes.length;i++){
            out[i*2]=alphabet[(bytes[i]&255)>>>4];out[i*2+1]=alphabet[bytes[i]&15];
        }
        return new String(out);
    }
    private static File folder(Context c){return new File(c.getFilesDir(),"SuPacks");}
    private static File file(Context c,String id) throws IOException{
        if(!id.matches("[0-9a-f]{64}"))throw new IOException();
        return new File(folder(c),id+".supack");
    }
    private static File[] files(Context c) throws IOException{
        File root=folder(c);
        if(!root.isDirectory()&&!root.mkdirs())throw new IOException();
        File[] list=root.listFiles((dir,name)->name.matches("[0-9a-f]{64}\\.supack"));
        if(list==null)throw new IOException();
        Arrays.sort(list,(a,b)->Long.compare(b.lastModified(),a.lastModified()));
        return list;
    }
    private static byte[] read(InputStream input) throws IOException{
        try(InputStream in=input;ByteArrayOutputStream out=new ByteArrayOutputStream()){
            if(in==null)throw new IOException();
            byte[] buf=new byte[8192];
            for(int n;(n=in.read(buf))!=-1;){
                if(n==0||out.size()+n>LIMIT)throw new IOException();
                out.write(buf,0,n);
            }
            return out.toByteArray();
        }
    }
    // A non-null callback takes a short lease on a parsed rig on the main thread.
    private static Entry parse(byte[] data,String expected,LongConsumer callback) throws Exception{
        String id=hex(MessageDigest.getInstance("SHA-256").digest(data));
        if(expected!=null&&!expected.equals(id))throw new IOException();
        byte[] info=new byte[98];
        long rig=Scene.parsePack(data,info);
        if(rig==0)throw new IOException();
        boolean queued=false;
        try{
            Entry e=new Entry(id,info);
            if(callback!=null)queued=main.post(()->{
                try{callback.accept(rig);}finally{Scene.releasePack(rig);}
            });
            return e;
        }finally{if(!queued)Scene.releasePack(rig);}
    }
    static void bind(Context app,String id,LongConsumer callback){
        io.execute(()->{
            try{parse(read(new FileInputStream(file(app,id))),id,callback);}
            catch(Exception e){Recent.log(app,Recent.Event.MODEL_MISSING);main.post(()->callback.accept(0));}
        });
    }
    static void list(Context app,Consumer<List<Entry>> callback){
        io.execute(()->{
            List<Entry> result=new ArrayList<>();
            try{
                for(File f:files(app)){
                    if(result.size()>=COUNT)break;
                    try{result.add(parse(read(new FileInputStream(f)),f.getName().substring(0,64),null));}
                    catch(Exception invalid){ /* Skip damaged copies. */ }
                }
            }catch(IOException e){Recent.log(app,Recent.Event.MODEL_READ_ERROR);main.post(()->callback.accept(null));return;}
            main.post(()->callback.accept(result));
        });
    }
    interface Imported {void done(Entry entry,String message);}
    static void add(Context app,Uri uri,int sample,Imported callback){
        io.execute(()->{
            Entry item;
            try{
                byte[] bytes=read(uri!=null?app.getContentResolver().openInputStream(uri):
                        app.getResources().openRawResource(sample));
                item=parse(bytes,null,null);
                File target=file(app,item.id);
                if(target.isFile()&&Arrays.equals(bytes,read(new FileInputStream(target)))){
                    Recent.log(app,Recent.Event.MODEL_EXISTS);
                    main.post(()->callback.done(item,"已在模型库中，已选中原有副本。"));return;
                }
                if(files(app).length>=COUNT&&!target.exists()){
                    Recent.log(app,Recent.Event.MODEL_LIMIT);
                    main.post(()->callback.done(null,"packFull"));return;
                }
                File tmp=File.createTempFile("incoming-", ".tmp",folder(app));
                try{
                    try(FileOutputStream out=new FileOutputStream(tmp)){out.write(bytes);out.getFD().sync();}
                    Files.move(tmp.toPath(),target.toPath(),StandardCopyOption.ATOMIC_MOVE,StandardCopyOption.REPLACE_EXISTING);
                }finally{tmp.delete();}
            }catch(Exception invalid){Recent.log(app,Recent.Event.MODEL_INVALID);main.post(()->callback.done(null,"badPack"));return;}
            Recent.log(app,Recent.Event.MODEL_ADDED);
            main.post(()->callback.done(item,""));
        });
    }
    static void remove(Context app,String id,Consumer<Boolean> callback){
        io.execute(()->{
            boolean deleted=false;
            try{if(!id.equals(Scene.store(app).getString(ACTIVE,"")))deleted=file(app,id).delete();}
            catch(IOException ignored){}
            boolean ok=deleted;
            Recent.log(app,ok?Recent.Event.MODEL_REMOVED:Recent.Event.MODEL_REMOVE_ERROR);
            main.post(()->callback.accept(ok));
        });
    }
}
