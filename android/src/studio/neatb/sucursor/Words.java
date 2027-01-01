package studio.neatb.sucursor;

import android.content.Context;
import java.io.*;
import java.util.Locale;
import org.json.*;

final class Words {
    static final String[] names={"简体中文","English","日本語","Français","Español","한국어"};
    static final String[] codes={"zh","en","ja","fr","es","ko"};
    static JSONObject words;
    final int lang;
    Words(Context c){
        int choice=Scene.store(c).getInt("language",-1);
        if(choice<0||choice>=names.length){
            choice=1;
            for(int i=0;i<codes.length;i++)if(codes[i].equals(Locale.getDefault().getLanguage()))choice=i;
        }
        lang=choice;
        if(words==null){
            try(InputStream in=c.getResources().openRawResource(R.raw.words)){
                ByteArrayOutputStream bytes=new ByteArrayOutputStream();
                byte[] b=new byte[4096];int n;
                while((n=in.read(b))!=-1)bytes.write(b,0,n);
                words=new JSONObject(bytes.toString("UTF-8"));
            }catch(IOException|JSONException ex){throw new IllegalStateException(ex);}
        }
    }
    String t(String key){
        JSONArray a=words.optJSONArray(key);
        return a==null?key:a.optString(lang,key);
    }
}
