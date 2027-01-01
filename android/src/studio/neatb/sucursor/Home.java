package studio.neatb.sucursor;

import android.Manifest;
import android.app.*;
import android.content.*;
import android.content.pm.PackageManager;
import android.graphics.*;
import android.graphics.drawable.*;
import android.net.Uri;
import android.os.*;
import android.provider.Settings;
import android.util.TypedValue;
import android.view.*;
import android.widget.*;
import java.util.List;
import java.util.Locale;

public final class Home extends Activity {
    private static final int BG=0xff1c1b30,PANEL=0xff242437,TILE=0xff303047,EDGE=0xff42435b,
        INK=0xfffff6f8,DIM=0xffb5b5cf,PINK=0xffffb5ce,BLUSH=0xff473446,MINT=0xff95e6cd;
    private static final String[] SUITS={"原皮","冬装","泳装","迷彩","救援","乐团","圣诞","旗袍"};
    private static final String[] SIG={"把脉","安心礼","抖雪","暖爪","拨水","踏浪","潜伏","警戒","搜救","报平安","指挥","谢幕","听铃","平安巡诊","拜年","逗玉坠"};
    private static final int[] THUMBS={R.drawable.look0,R.drawable.look1,R.drawable.look2,R.drawable.look3,R.drawable.look4,R.drawable.look5,R.drawable.look6,R.drawable.look7};
    private static final int FILL=-1,WRAP=-2;
    private LinearLayout base,panel,header,nav,body,split;
    private boolean wide;
    private ScrollView scroll;
    private FrameLayout stage;
    private Habitat room;
    private TextView title,hint;
    private ImageView expand,rotate;
    private SharedPreferences prefs;
    private Words l;
    private int page,suit,lastDate;
    private boolean full,resumed,waitStart,asked;
    private static final int LIBRARY=4,HELP=5,OPEN_PACK=18,SAVE_LOG=19;
    private List<Packs.Entry> library;
    private String trial;
    private boolean loading,importing;
    private final Runnable continuation=()->{if(resumed&&page==2)showPage(2);};
    private final Runnable clearHint=()->{if(hint!=null)hint.setText(t("touch"));};
    int dp(float n){return Math.round(n*getResources().getDisplayMetrics().density);}
    String t(String s){return l.t(s);}
    LinearLayout box(boolean row){
        LinearLayout v=new LinearLayout(this);v.setOrientation(row?LinearLayout.HORIZONTAL:LinearLayout.VERTICAL);
        v.setGravity(row?Gravity.CENTER_VERTICAL:Gravity.CENTER_HORIZONTAL);
        return v;
    }
    LinearLayout.LayoutParams lp(int w,int h,float f){return new LinearLayout.LayoutParams(w,h,f);}
    FrameLayout.LayoutParams at(int w,int h,int gravity,int x,int y){
        FrameLayout.LayoutParams p=new FrameLayout.LayoutParams(w,h,gravity);
        if((gravity&Gravity.RIGHT)==Gravity.RIGHT)p.rightMargin=dp(x);else p.leftMargin=dp(x);
        if((gravity&Gravity.BOTTOM)==Gravity.BOTTOM)p.bottomMargin=dp(y);else p.topMargin=dp(y);
        return p;
    }
    void space(LinearLayout p,int w,int h){p.addView(new View(this),dp(w),dp(h));}
    GradientDrawable bg(int color,int stroke,int rad){
        GradientDrawable g=new GradientDrawable();g.setCornerRadius(dp(rad));g.setColor(color);
        if(stroke!=0)g.setStroke(Math.max(1,dp(.8f)),stroke);return g;
    }
    void clickable(View v,Runnable task){
        v.setClickable(true);v.setFocusable(true);
        v.setOnClickListener(x->task.run());
        v.setForeground(new RippleDrawable(android.content.res.ColorStateList.valueOf(0x40ffd0e1),null,bg(Color.WHITE,0,14)));
    }
    TextView text(String value,float sp,int color,boolean bold){
        TextView v=new TextView(this);v.setText(value);v.setTextSize(sp);v.setTextColor(color);
        v.setIncludeFontPadding(false);v.setGravity(Gravity.CENTER_VERTICAL);
        if(bold)v.setTypeface(Typeface.create("sans-serif-medium",Typeface.BOLD));
        return v;
    }
    TextView label(String s,int sp,int color){
        TextView v=text(s,sp,color,true);v.setGravity(Gravity.CENTER);
        v.setMaxLines(1);v.setAutoSizeTextTypeUniformWithConfiguration(9,sp,1,TypedValue.COMPLEX_UNIT_SP);
        return v;
    }
    ImageView icon(int id,int color){
        ImageView v=new ImageView(this);v.setImageResource(id);
        if(color!=0)v.setColorFilter(color);v.setScaleType(ImageView.ScaleType.FIT_CENTER);
        return v;
    }
    TextView pill(String s,boolean selected,Runnable task){
        TextView v=label(s,13,selected?BG:INK);v.setPadding(dp(6),dp(3),dp(6),dp(3));
        v.setBackground(bg(selected?PINK:TILE,selected?0:EDGE,14));clickable(v,task);return v;
    }
    void showLanguages(){
        String[] a=new String[7];a[0]=t("跟随系统");System.arraycopy(Words.names,0,a,1,6);
        new AlertDialog.Builder(this).setTitle("Language").setSingleChoiceItems(a,prefs.getInt("language",-1)+1,(dialog,i)->{
            prefs.edit().putInt("language",i-1).apply();dialog.dismiss();recreate();
        }).show();
    }
    @Override public void onCreate(Bundle saved){
        super.onCreate(saved);
        if(saved==null)Recent.log(this,Recent.Event.OPEN);
        prefs=Scene.store(this);l=new Words(this);
        if(saved!=null){page=saved.getInt("page");asked=saved.getBoolean("asked");full=saved.getBoolean("full");}
        if(saved!=null&&page==LIBRARY)trial=saved.getString("trial");
        if(Build.VERSION.SDK_INT>=30)getWindow().setDecorFitsSystemWindows(false);
        base=box(false);base.setBackgroundColor(BG);setContentView(base);
        wide=getResources().getConfiguration().orientation==android.content.res.Configuration.ORIENTATION_LANDSCAPE;
        if(Build.VERSION.SDK_INT>=30)base.setOnApplyWindowInsetsListener((v,ins)->{
            Insets pad=ins.getInsets(WindowInsets.Type.systemBars()|WindowInsets.Type.displayCutout());
            base.setPadding(pad.left,pad.top,pad.right,pad.bottom);return ins;
        });
        header=box(true);header.setPadding(dp(18),0,dp(15),0);base.addView(header,FILL,dp(56));
        header.addView(icon(R.drawable.mark,0),dp(35),dp(35));space(header,9,1);
        LinearLayout logo=box(false);logo.setGravity(Gravity.START|Gravity.CENTER_VERTICAL);
        logo.addView(text("SU-PET",16,INK,true));logo.addView(text("su-cursor   /   Neatb",11,DIM,false));
        header.addView(logo,lp(0,FILL,1));
        LinearLayout lang=box(true);lang.setPadding(dp(12),0,dp(12),0);lang.setBackground(bg(0xff292940,EDGE,18));
        lang.addView(icon(R.drawable.globe,MINT),dp(16),dp(16));space(lang,6,0);lang.addView(text("Language",12,INK,false));
        space(lang,7,0);lang.addView(text(Words.codes[l.lang].toUpperCase(Locale.ROOT),11,PINK,true));
        lang.setContentDescription("Language");clickable(lang,this::showLanguages);header.addView(lang,WRAP,dp(36));
        split=box(wide);base.addView(split,lp(FILL,0,1));
        stage=new FrameLayout(this);split.addView(stage,wide?lp(0,FILL,1):lp(FILL,0,1));
        room=new Habitat(this,false);room.setContentDescription(t("badge"));stage.addView(room,FILL,FILL);
        title=text("",15,INK,true);title.setShadowLayer(dp(3),0,dp(1),BG);stage.addView(title,at(WRAP,dp(36),Gravity.LEFT|Gravity.TOP,21,4));
        title.setSingleLine();title.setEllipsize(android.text.TextUtils.TruncateAt.END);
        stage.addOnLayoutChangeListener((v,a,b,c,d,oa,ob,oc,od)->title.setMaxWidth(Math.max(1,c-a-dp(87))));
        expand=icon(R.drawable.expand,INK);expand.setBackground(bg(0x7523203b,0x445e607f,21));
        expand.setPadding(dp(10),dp(10),dp(10),dp(10));clickable(expand,()->{full=!full;layoutMode();});
        stage.addView(expand,at(dp(39),dp(39),Gravity.RIGHT|Gravity.TOP,14,4));
        rotate=icon(R.drawable.turn,MINT);rotate.setBackground(bg(0x9523203b,0x448cdeb9,21));
        rotate.setPadding(dp(8),dp(8),dp(8),dp(8));rotate.setContentDescription(t("点击预览旋转"));
        clickable(rotate,()->room.scene.action(110));
        stage.addView(rotate,at(dp(39),dp(39),Gravity.RIGHT|Gravity.TOP,14,51));
        hint=text(t("touch"),12,0xffeeddeb,false);hint.setGravity(Gravity.CENTER);hint.setPadding(dp(14),dp(6),dp(14),dp(6));hint.setBackground(bg(0x951c1b30,0x406b6688,16));
        stage.addView(hint,at(WRAP,WRAP,Gravity.CENTER_HORIZONTAL|Gravity.BOTTOM,0,11));
        panel=box(false);GradientDrawable sheet=bg(PANEL,0,0);
        float r=dp(25);sheet.setCornerRadii(new float[]{r,r,r,r,0,0,0,0});panel.setBackground(sheet);
        split.addView(panel,wide?lp(0,FILL,1.07f):lp(FILL,dp(306),0));
        scroll=new ScrollView(this);scroll.setClipToPadding(false);scroll.setFillViewport(true);
        body=box(false);body.setPadding(dp(16),dp(14),dp(16),dp(10));
        scroll.addView(body,FILL,WRAP);panel.addView(scroll,FILL,FILL);
        nav=box(true);base.addView(nav,FILL,dp(65));
        base.addOnLayoutChangeListener((v,a,b,c,d,oa,ob,oc,od)->{
            int usable=d-b-base.getPaddingBottom()-base.getPaddingTop();
            if(wide)return;
            int ph=Math.min(dp(344),Math.max(dp(122),Math.round((usable-dp(121))*.522f)));
            if(panel.getLayoutParams().height!=ph){panel.getLayoutParams().height=ph;panel.post(panel::requestLayout);}
        });
        layoutMode();showPage(page);
    }
    private Object backListener;
    private void backHandler(){
        if(Build.VERSION.SDK_INT<33)return;
        boolean intercept=full||page==LIBRARY||page==HELP;
        if(intercept&&backListener==null){
            android.window.OnBackInvokedCallback cb=this::back;
            backListener=cb;
            getOnBackInvokedDispatcher().registerOnBackInvokedCallback(android.window.OnBackInvokedDispatcher.PRIORITY_DEFAULT,cb);
        }else if(!intercept&&backListener!=null){
            getOnBackInvokedDispatcher().unregisterOnBackInvokedCallback((android.window.OnBackInvokedCallback)backListener);
            backListener=null;
        }
    }
    void layoutMode(){
        backHandler();
        for(View v:new View[]{header,panel,nav})v.setVisibility(full?View.GONE:View.VISIBLE);
        expand.setImageResource(full?R.drawable.collapse:R.drawable.expand);
        expand.setContentDescription(t(full?"small":"full"));
    }
    private void back(){
        if(full){full=false;layoutMode();}
        else if(page==LIBRARY)showPage(0);
        else if(page==HELP)showPage(3);
        else super.onBackPressed();
    }
    @Override public void onBackPressed(){back();}
    @Override public void onSaveInstanceState(Bundle out){
        super.onSaveInstanceState(out);out.putInt("page",page);out.putBoolean("asked",asked);out.putBoolean("full",full);
        out.putString("trial",trial);
    }
    @Override protected void onResume(){
        super.onResume();resumed=true;
        Floating.room(true);Floating.watch(continuation,true);
        room.scene.start();room.scene.sync();showPage(page);
        if(waitStart){waitStart=false;openPet();}
        Reminders.resume(this);
    }
    @Override protected void onPause(){
        Reminders.pause(this);
        resumed=false;Floating.watch(continuation,false);room.scene.stop();
        Floating.room(false);super.onPause();
    }
    @Override protected void onDestroy(){hint.removeCallbacks(clearHint);super.onDestroy();}
    void showPage(int n){
        if(page==LIBRARY&&n!=LIBRARY)room.scene.action(111);
        rotate.setVisibility(n==LIBRARY?View.VISIBLE:View.GONE);
        page=n;lastDate=Scene.date();suit=Scene.slot(prefs,lastDate);
        backHandler();
        if(n!=LIBRARY){trial=null;room.scene.preview(null);}
        title.setText(prefs.getString(Packs.NAME,t("苏苏洛")+"   ·   "+t(SUITS[suit])));
        String[] pages={"衣橱","play","home","设置"};
        int[] icons={R.drawable.closet,R.drawable.paw,R.drawable.phone,R.drawable.tune};
        nav.removeAllViews();
        for(int i=0;i<4;i++){
            final int id=i;boolean selected=id==(n==LIBRARY?0:n==HELP?3:n);int col=selected?PINK:DIM;
            LinearLayout item=box(false);item.setGravity(Gravity.CENTER);
            item.addView(icon(icons[i],col),dp(23),dp(23));space(item,1,4);item.addView(label(t(pages[i]),12,col),FILL,dp(17));
            item.setContentDescription(t(pages[i]));item.setSelected(selected);clickable(item,()->showPage(id));nav.addView(item,lp(0,FILL,1));
        }
        body.removeAllViews();
        if(n==0)wardrobe();else if(n==1)play();else if(n==2)desktop();else if(n==LIBRARY)shelf();
        else if(n==HELP)help();else settings();
        scroll.scrollTo(0,0);
    }
    LinearLayout heading(String key){
        LinearLayout v=box(true);v.addView(text(t(key),17,INK,true),lp(0,FILL,1));body.addView(v,FILL,dp(36));return v;
    }
    void action(int code,String note){
        room.scene.action(code);hint.removeCallbacks(clearHint);
        hint.setText(t(note));hint.postDelayed(clearHint,code==33||code==101?5200:2600);
    }
    void wardrobe(){
        LinearLayout row=heading("looks");
        boolean custom=prefs.contains(Packs.ACTIVE);
        if(custom)row.addView(pill(t("内置狐狸"),false,()->applyPack(null)),dp(100),dp(34));
        else for(int j=0;j<2;j++){
            final int key=24+j;String s=SIG[suit*2+j];
            space(row,5,1);row.addView(pill(t(s),false,()->action(key,s)),dp(66),dp(34));
        }
        space(row,5,1);row.addView(pill(t("shelf"),custom,()->showPage(LIBRARY)),dp(76),dp(34));
        space(body,1,12);
        for(int r=0;r<2;++r){
            LinearLayout line=box(true);body.addView(line,lp(FILL,dp(100),1));
            for(int k=0;k<4;k++){
                final int id=r*4+k;boolean sel=!custom&&suit==id,lock=id==6&&lastDate%10000!=1225;
                if(k>0)space(line,8,1);
                FrameLayout card=new FrameLayout(this);card.setSelected(sel);
                card.setBackground(bg(sel?BLUSH:TILE,sel?PINK:0,16));
                LinearLayout wrap=box(false);wrap.setPadding(dp(3),dp(6),dp(3),dp(7));
                wrap.addView(icon(THUMBS[id],0),lp(FILL,0,1));
                wrap.addView(label(lock?"12/25":t(SUITS[id]),13,sel?PINK:INK),FILL,dp(19));
                card.addView(wrap,FILL,FILL);
                if(sel){
                    ImageView check=icon(R.drawable.check,BG);check.setBackground(bg(PINK,0,10));
                    int v=dp(2);check.setPadding(v,v,v,v);card.addView(check,at(dp(17),dp(17),Gravity.RIGHT|Gravity.TOP,5,5));
                }
                if(lock)card.setAlpha(.46f);
                card.setContentDescription(t(SUITS[id]));
                clickable(card,()->{
                    int day=Scene.date();
                    if(id==6&&day%10000!=1225){message("cal");return;}
                    SharedPreferences.Editor change=prefs.edit().remove(Packs.ACTIVE).remove(Packs.NAME);
                    if(Scene.festival(day)!=0)change.putInt("overrideDay",day).putInt("holidaySuit",id);
                    else change.putInt("coat",id);
                    change.apply();
                    room.scene.action(0);room.scene.sync();showPage(0);
                });
                line.addView(card,lp(0,FILL,1));
            }
            if(r==0)space(body,1,9);
        }
        space(body,1,5);
    }
    private void applyPack(Packs.Entry e){
        Recent.log(this,e==null?Recent.Event.MODEL_RESET:Recent.Event.MODEL_APPLIED);
        SharedPreferences.Editor change=prefs.edit();
        if(e==null)change.remove(Packs.ACTIVE).remove(Packs.NAME);
        else change.putString(Packs.ACTIVE,e.id).putString(Packs.NAME,e.name);
        change.apply();room.scene.sync();showPage(page);
    }
    private boolean alive(){return !isFinishing()&&!isDestroyed();}
    private void addPack(Uri uri,int sample){
        if(importing)return;
        importing=true;
        Packs.add(getApplicationContext(),uri,sample,(item,note)->{
            if(!alive())return;
            importing=false;
            if(!note.isEmpty())message(note);
            if(item==null)return;
            library=null;
            if(page==LIBRARY){trial=item.id;showPage(LIBRARY);}
        });
    }
    private void choosePack(){
        new AlertDialog.Builder(this).setTitle(t("导入")).setItems(new String[]{
                t("openPack"),t("sample")+"  ·  Luna",t("sample")+"  ·  Lily",t("makeModel")},(d,i)->{
            if(i==3){Guide.open(this);return;}
            if(i>0){addPack(null,i==1?R.raw.luna:R.raw.lily);return;}
            Intent open=new Intent(Intent.ACTION_OPEN_DOCUMENT).setType("*/*").addCategory(Intent.CATEGORY_OPENABLE);
            try{startActivityForResult(open,OPEN_PACK);}catch(ActivityNotFoundException e){message("noPicker");}
        }).show();
    }
    @Override protected void onActivityResult(int request,int result,Intent data){
        super.onActivityResult(request,result,data);
        if(request==SAVE_LOG){
            if(result==RESULT_OK)writeLog(data==null?null:data.getData());
            return;
        }
        if(request!=OPEN_PACK||result!=RESULT_OK)return;
        Uri uri=data==null?null:data.getData();
        if(uri==null||!"content".equals(uri.getScheme())){Recent.log(this,Recent.Event.MODEL_INVALID);message("badPack");return;}
        addPack(uri,0);
    }
    private void removePack(Packs.Entry e){
        new AlertDialog.Builder(this).setTitle(t("移出模型库？")).setMessage(e.name+"\n"+t("copyOnly"))
                .setNegativeButton(t("取消"),null).setPositiveButton(t("移出模型库"),(d,i)->{
            Packs.remove(getApplicationContext(),e.id,ok->{
                if(!alive())return;
                if(!ok){message("removeError");return;}
                library=null;trial=null;
                if(page==LIBRARY)showPage(LIBRARY);
            });
        }).show();
    }
    private void shelf(){
        LinearLayout head=heading("狐狸与服装");
        head.addView(pill(t("衣橱"),false,()->showPage(0)),dp(70),dp(34));
        space(head,6,1);head.addView(pill(t("导入"),true,this::choosePack),dp(74),dp(34));
        space(body,1,9);
        if(library==null){
            if(!loading){
                loading=true;
                Packs.list(getApplicationContext(),items->{
                    if(!alive())return;
                    loading=false;
                    if(items==null){message("badPack");return;}
                    library=items;if(page==LIBRARY)showPage(LIBRARY);
                });
            }
            return;
        }
        String current=prefs.getString(Packs.ACTIVE,"");
        if(trial==null)trial=current;
        Packs.Entry found=null;
        for(Packs.Entry e:library)if(e.id.equals(trial))found=e;
        final Packs.Entry selected=found;
        if(selected==null)trial="";
        room.scene.preview(trial);
        boolean worn=trial.equals(current);
        String name=selected!=null?selected.name:t("内置狐狸");
        title.setText((worn?t("使用中"):t("packPreview"))+"   ·   "+name);
        LinearLayout controls=box(true);body.addView(controls,FILL,dp(42));
        controls.addView(pill(t("抱住不放"),false,()->action(32,"抱住不放")),lp(0,FILL,1));
        space(controls,6,1);controls.addView(pill(t("睡觉"),false,()->action(19,"睡觉")),lp(0,FILL,1));
        if(selected!=null&&!worn){
            space(controls,6,1);controls.addView(pill(t("移出模型库"),false,()->removePack(selected)),lp(0,FILL,1));
        }
        space(controls,6,1);
        TextView apply=pill(t(worn?"使用中":"使用"),!worn,()->applyPack(selected));
        if(worn){apply.setEnabled(false);apply.setTextColor(MINT);}
        controls.addView(apply,lp(0,FILL,1));
        space(body,1,9);
        body.addView(text(t("导入后先预览，选好再点使用。"),12,DIM,false),FILL,WRAP);
        for(int i=-1;i<library.size();i++){
            Packs.Entry item=i<0?null:library.get(i);
            String id=item==null?"":item.id;
            boolean sel=id.equals(trial);
            LinearLayout line=box(true);line.setBackground(bg(sel?BLUSH:TILE,sel?PINK:0,14));
            line.setPadding(dp(12),0,dp(12),0);
            line.addView(icon(item==null?R.drawable.paw:item.fox?R.drawable.floatpet:R.drawable.closet,sel?PINK:DIM),dp(20),dp(20));
            space(line,9,1);TextView label=text(item==null?t("内置狐狸"):item.name,14,INK,true);
            label.setSingleLine();label.setEllipsize(android.text.TextUtils.TruncateAt.END);
            line.addView(label,lp(0,FILL,1));space(line,4,1);
            line.addView(text(id.equals(current)?t("使用中"):sel?t("packPreview"):id.substring(0,Math.min(id.length(),6)),
                    11,id.equals(current)?MINT:DIM,false));
            line.setSelected(sel);clickable(line,()->{trial=id;room.scene.action(0);showPage(LIBRARY);});
            space(body,1,7);body.addView(line,FILL,dp(46));
        }
        if(library.isEmpty()){
            space(body,1,14);body.addView(text(t("sample"),13,MINT,true),FILL,WRAP);
            LinearLayout samples=box(true);space(body,1,7);body.addView(samples,FILL,dp(44));
            samples.addView(pill("Luna",false,()->addPack(null,R.raw.luna)),lp(0,FILL,1));
            space(samples,8,1);samples.addView(pill("Lily",false,()->addPack(null,R.raw.lily)),lp(0,FILL,1));
        }
    }
    void play(){
        LinearLayout head=heading("toys");
        head.addView(pill(t("reset"),false,()->action(0,"touch")),dp(92),dp(34));
        space(body,1,6);
        String[] toys={"毛线球","小老鼠","羽毛","小鱼","随机","收起"};
        int[] pic={R.drawable.ball,R.drawable.mouse,R.drawable.feather,R.drawable.fish,R.drawable.star,R.drawable.off};
        LinearLayout bar=box(true);body.addView(bar,FILL,dp(59));
        for(int i=0;i<6;i++){
            String name=toys[i];final int a=(i+1)%6;
            if(i>0)space(bar,5,1);
            LinearLayout b=box(false);b.setBackground(bg(TILE,0,13));b.setGravity(Gravity.CENTER);
            b.addView(icon(pic[i],i%2==0?PINK:MINT),dp(24),dp(24));space(b,0,5);
            b.addView(label(t(name),11,INK),FILL,dp(16));b.setContentDescription(t(name));
            clickable(b,()->action(100+a,a==1?"hintBall":a==0?"touch":name));bar.addView(b,lp(0,FILL,1));
        }
        space(body,1,4);heading("gestures");space(body,1,2);
        String[] gestures={"蹭蹭脸","鼻尖轻拱","抱住不放","摸肚子","误咬后舔舔","追尾巴","凶凶哈气","睡觉","伸懒腰"};
        int[] codes={30,31,32,33,29,12,23,19,18};
        for(int r=0;r<3;r++){
            LinearLayout line=box(true);body.addView(line,lp(FILL,dp(37),1));
            for(int j=0;j<3;j++){
                final int i=r*3+j;
                if(j>0)space(line,7,1);
                line.addView(pill(t(gestures[i]),false,()->action(codes[i],codes[i]==33?"hintRub":gestures[i])),lp(0,FILL,1));
            }
            if(r<2)space(body,0,6);
        }
    }
    void message(String key){Toast.makeText(this,t(key),Toast.LENGTH_LONG).show();}
    void desktop(){
        boolean live=Floating.running();
        feature("float",null,live?"stop":Settings.canDrawOverlays(this)?"go":"allow",R.drawable.floatpet,this::togglePet);
        space(body,1,10);
        feature("wall","wallBody","preview",R.drawable.paper,this::paper);
    }
    void feature(String name,String desc,String cta,int drawable,Runnable run){
        boolean isPet=desc==null;
        LinearLayout block=box(false);block.setPadding(dp(14),dp(9),dp(14),dp(9));block.setBackground(bg(TILE,0,19));
        LinearLayout row=box(true);row.addView(icon(drawable,PINK),dp(22),dp(22));space(row,9,1);
        row.addView(text(t(name),16,INK,true),lp(0,FILL,1));block.addView(row,FILL,dp(24));
        if(isPet){
            int mode=prefs.getInt(Floating.MODE,Floating.PASS);
            String[] labels={"pass","chase","drag"};
            LinearLayout modes=box(true);space(block,1,6);block.addView(modes,FILL,dp(38));
            for(int m=0;m<labels.length;m++){
                final int id=m;
                if(m!=0)space(modes,6,1);
                TextView pick=pill(t(labels[m]),mode==m,()->{
                    prefs.edit().putInt(Floating.MODE,id).apply();showPage(2);
                });
                pick.setSelected(mode==m);
                modes.addView(pick,lp(0,FILL,1));
            }
            desc=mode==Floating.PASS?getSystemService(NotificationManager.class).areNotificationsEnabled()?
                    "passInfo":"quietInfo":mode==Floating.CHASE?"chaseInfo":"here";
        }
        TextView info=text(t(desc),13,DIM,false);info.setLineSpacing(dp(2),1);
        space(block,1,4);block.addView(info,FILL,WRAP);space(block,1,6);
        if(isPet){
            Switch hide=new Switch(this);
            hide.setText(t("autoFull"));hide.setTextSize(14);hide.setTextColor(INK);
            hide.setChecked(prefs.getBoolean(Floating.HIDE_FULL,true));
            hide.setOnCheckedChangeListener((v,on)->prefs.edit().putBoolean(Floating.HIDE_FULL,on).apply());
            block.addView(hide,FILL,dp(42));space(block,1,5);
        }
        if(isPet&&Floating.running()){
            LinearLayout actions=box(true);block.addView(actions,FILL,dp(40));
            actions.addView(pill(t(Floating.paused()?"resumePet":"hidePet"),true,Floating::togglePause),lp(0,FILL,1));
            space(actions,8,1);
            actions.addView(pill(t(cta),false,run),lp(0,FILL,1));
        }else block.addView(pill(t(cta),true,run),FILL,dp(40));
        body.addView(block,lp(FILL,WRAP,1));
    }
    void paper(){
        Intent i=new Intent(WallpaperManager.ACTION_CHANGE_LIVE_WALLPAPER);
        i.putExtra(WallpaperManager.EXTRA_LIVE_WALLPAPER_COMPONENT,new ComponentName(this,SkyPaper.class));
        try{startActivity(i);}catch(RuntimeException ex){
            try{startActivity(new Intent(WallpaperManager.ACTION_LIVE_WALLPAPER_CHOOSER));}
            catch(RuntimeException e){message("noPaper");}
        }
    }
    void togglePet(){
        if(Floating.running()){stopService(new Intent(this,Floating.class));return;}
        if(!Settings.canDrawOverlays(this)){
            Recent.log(this,Recent.Event.OVERLAY_DENIED);
            try{startActivity(new Intent(Settings.ACTION_MANAGE_OVERLAY_PERMISSION,Uri.parse("package:"+getPackageName())));}
            catch(RuntimeException e){message("blocked");}return;
        }
        if(Build.VERSION.SDK_INT>=33&&!asked&&checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS)!=PackageManager.PERMISSION_GRANTED){
            asked=true;requestPermissions(new String[]{Manifest.permission.POST_NOTIFICATIONS},7);return;
        }
        openPet();
    }
    @Override public void onRequestPermissionsResult(int code,String[] names,int[] result){
        super.onRequestPermissionsResult(code,names,result);
        if(code==7){if(resumed)openPet();else waitStart=true;}
    }
    void openPet(){
        if(!Settings.canDrawOverlays(this))return;
        try{startForegroundService(new Intent(this,Floating.class));}
        catch(RuntimeException ex){Recent.log(this,Recent.Event.OVERLAY_FAILURE);message("blocked");}
    }
    void showRelease(String version){
        if(page==3)showPage(3);
        new AlertDialog.Builder(this).setTitle(t("availableBuild")+"  "+version).setMessage(t("reviewNotice"))
            .setNegativeButton(t("cancelUpdate"),null)
            .setPositiveButton(t("viewUpdate"),(d,i)->checkUpdates()).show();
    }
    private void checkUpdates(){startActivity(new Intent(this,Updates.class));}
    private void exportLog(){
        Intent create=new Intent(Intent.ACTION_CREATE_DOCUMENT).setType("text/plain")
            .addCategory(Intent.CATEGORY_OPENABLE).putExtra(Intent.EXTRA_LOCAL_ONLY,true)
            .putExtra(Intent.EXTRA_TITLE,"su-cursor-Android-log.txt");
        try{startActivityForResult(create,SAVE_LOG);}catch(RuntimeException ex){message("noPicker");}
    }
    private void writeLog(Uri uri){
        Context app=getApplicationContext();
        new Thread(()->{
            boolean ok;
            try{Recent.save(app,uri);ok=true;}
            catch(Exception error){Recent.log(app,Recent.Event.EXPORT_ERROR);ok=false;}
            String note=t(ok?"logSaved":"logError");
            runOnUiThread(()->Toast.makeText(app,note,Toast.LENGTH_LONG).show());
        },"su-export").start();
    }
    private void copy(String value){
        getSystemService(ClipboardManager.class).setPrimaryClip(ClipData.newPlainText("su-cursor",value));
        message("copied");
    }
    private void contact(String name,String value,String url){
        LinearLayout line=box(true);
        TextView who=label(name,12,DIM);who.setGravity(Gravity.LEFT|Gravity.CENTER_VERTICAL);
        line.addView(who,dp(56),FILL);space(line,4,1);
        TextView item=label(value,13,INK);item.setGravity(Gravity.LEFT|Gravity.CENTER_VERTICAL);
        line.addView(item,lp(0,FILL,1));space(line,8,1);
        line.addView(pill(t("copy"),false,()->copy(value)),dp(56),dp(36));
        if(url!=null){
            clickable(item,()->{
                try{startActivity(new Intent(url.startsWith("mailto:")?Intent.ACTION_SENDTO:Intent.ACTION_VIEW,Uri.parse(url)));}
                catch(RuntimeException unavailable){copy(value);}
            });
            item.setTextColor(MINT);
        }
        body.addView(line,FILL,dp(45));
    }
    private void help(){
        LinearLayout top=heading("help");
        top.addView(pill(t("small"),false,()->showPage(3)),dp(74),dp(34));
        space(body,1,8);
        LinearLayout options=box(true);body.addView(options,FILL,dp(43));
        options.addView(pill(t("exportLog"),true,this::exportLog),lp(0,FILL,1));space(options,8,1);
        options.addView(pill(t("makeModel"),false,()->Guide.open(this)),lp(0,FILL,1));
        space(body,1,8);
        body.addView(text(t("exportInfo"),13,DIM,false),FILL,WRAP);space(body,1,9);
        body.addView(text("Neatb    ·    su-cursor",14,PINK,true),FILL,dp(28));
        contact(t("mail"),"1598184627@qq.com","mailto:1598184627@qq.com");
        contact("X","@xsxsslbs","https://x.com/xsxsslbs");
        contact("Bilibili","新手星",null);
        contact("GitHub","sslbs09/su-cursor","https://github.com/sslbs09/su-cursor/issues");
        space(body,1,10);heading("localData");
        body.addView(text(t("storageNote"),13,DIM,false),FILL,WRAP);
    }
    void settings(){
        LinearLayout version=box(true);
        version.addView(text("su-cursor   "+Updates.version(this),13,MINT,true),lp(0,FILL,1));
        version.addView(pill(t("help"),false,()->showPage(HELP)),dp(122),dp(39));
        body.addView(version,FILL,dp(46));space(body,1,3);
        LinearLayout options=box(true);
        Switch alerts=new Switch(this);alerts.setText(t("updateAlerts"));alerts.setTextSize(14);alerts.setTextColor(INK);
        alerts.setChecked(Reminders.enabled(this));
        alerts.setOnCheckedChangeListener((v,on)->Reminders.enable(this,on));
        options.addView(alerts,lp(0,FILL,1));space(options,12,1);
        options.addView(pill(t("检查更新"),Reminders.available(this),this::checkUpdates),dp(122),dp(39));
        body.addView(options,FILL,dp(46));
        body.addView(text(t("alertsInfo"),12,DIM,false),FILL,WRAP);space(body,1,9);
        heading("毛色方案");
        LinearLayout row=box(true);body.addView(row,FILL,dp(44));
        int[] values={-1,0,1,2,5},colors={0,0xffffb2c3,0xffffcada,0xffd7b6e3,0xfff5a0ac};
        String[] names={"auto","樱粉","浅樱粉","淡粉紫","暮金粉"};
        for(int i=0;i<5;i++){
            final int v=values[i];boolean sel=v==prefs.getInt("fur",-1);
            if(i>0)space(row,6,1);
            TextView pick=label(t(names[i]),11,i==0?INK:colors[i]);
            pick.setBackground(bg(sel?BLUSH:TILE,sel?PINK:0,12));pick.setSelected(sel);
            clickable(pick,()->{prefs.edit().putInt("fur",v).apply();room.scene.sync();showPage(3);});row.addView(pick,lp(0,FILL,1));
        }
        space(body,0,8);
        range("狐狸大小","scale",65,130,100,"%");range("玩具大小","toy",35,100,55,"%");range("入睡时间","nap",10,180,60," s");
        switcher("闲置玩具",1);switcher("奔跑缩小",2);switcher("连点哈气",4);switcher("光效",8);switcher("follow",16);
        space(body,1,16);
        body.addView(label("su-cursor   /   Neatb",12,DIM),FILL,dp(22));
        body.addView(label("X  @xsxsslbs     ·     Bilibili  新手星",12,DIM),FILL,dp(22));
        body.addView(label("1598184627@qq.com",12,DIM),FILL,dp(22));
    }
    void range(String name,String key,int min,int max,int def,String suffix){
        int n=prefs.getInt(key,def);
        LinearLayout row=box(true);body.addView(row,FILL,dp(48));
        row.addView(text(t(name),13,INK,false),dp(94),WRAP);
        TextView number=label(n+suffix,12,PINK);
        SeekBar bar=new SeekBar(this);bar.setMax(max-min);bar.setProgress(n-min);bar.setContentDescription(t(name));
        row.addView(bar,lp(0,FILL,1));row.addView(number,dp(53),FILL);
        bar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener(){
            public void onProgressChanged(SeekBar v,int n,boolean user){
                number.setText((min+n)+suffix);
                if(user&&!v.isPressed())commit(n);
            }
            private void commit(int value){prefs.edit().putInt(key,min+value).apply();room.scene.sync();}
            public void onStartTrackingTouch(SeekBar v){}
            public void onStopTrackingTouch(SeekBar v){commit(v.getProgress());}
        });
    }
    void switcher(String name,int mask){
        Switch s=new Switch(this);s.setText(t(name));s.setTextSize(14);s.setTextColor(INK);
        s.setChecked((prefs.getInt("flags",Scene.FLAGS)&mask)!=0);
        s.setOnCheckedChangeListener((v,on)->{
            int bits=prefs.getInt("flags",Scene.FLAGS);
            prefs.edit().putInt("flags",on?bits|mask:bits&~mask).apply();room.scene.sync();
        });
        body.addView(s,FILL,dp(48));
    }
}
