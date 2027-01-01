package studio.neatb.sucursor;

import android.graphics.*;
import java.util.Random;

/** Painted once per surface size. All geometry remains in the model renderer. */
final class Sky {
    Bitmap sky;
    void paint(Canvas canvas,int w,int h,boolean paper){
        if(w<=0||h<=0)return;
        if(sky==null||sky.getWidth()!=w||sky.getHeight()!=h){
            sky=Bitmap.createBitmap(w,h,Bitmap.Config.ARGB_8888);
            Canvas c=new Canvas(sky);
            Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
            p.setShader(new LinearGradient(0,0,0,h,new int[]{0xff1c1b30,0xff373355,0xff80547a,0xffe39a9f},
                        new float[]{0,.47f,.83f,1},Shader.TileMode.CLAMP));
            c.drawRect(0,0,w,h,p);p.setShader(null);
            float unit=Math.min(w,h);
            float mx=w*(paper?.72f:.80f),my=h*(paper?.23f:.215f),r=unit*(paper?.09f:.072f);
            p.setShader(new RadialGradient(mx,my,r*4,0x60ffd4b3,0x00ffd4b3,Shader.TileMode.CLAMP));
            c.drawCircle(mx,my,r*4,p);p.setShader(null);
            p.setStyle(Paint.Style.STROKE);p.setStrokeWidth(unit*.0016f);
            p.setColor(0x36f9d3c4);c.drawCircle(mx,my,r*1.48f,p);
            p.setColor(0x1cfbdfcf);c.drawCircle(mx,my,r*1.97f,p);p.setStyle(Paint.Style.FILL);
            p.setColor(Color.WHITE);p.setShader(new LinearGradient(mx,my-r,mx,my+r,0xfffff5cd,0xffffc7b5,Shader.TileMode.CLAMP));
            c.drawCircle(mx,my,r,p);p.setShader(null);
            Random rng=new Random(326);
            for(int i=0;i<(paper?144:62);i++){
                float xx=rng.nextFloat()*w,yy=rng.nextFloat()*h*.85f;
                if(Math.hypot(xx-mx,yy-my)<r*1.12f)continue;
                p.setColor((rng.nextInt(140)+67)<<24|0xffe7cf);
                c.drawCircle(xx,yy,unit*(.0009f+rng.nextFloat()*.0019f),p);
            }
            spark(c,p,w*.125f,h*.36f,unit*.017f,0xfffce9c7);
            spark(c,p,w*.225f,h*.235f,unit*.011f,0xffdfaabd);
            spark(c,p,w*.888f,h*.36f,unit*.012f,0xfffce9c7);
            spark(c,p,w*.692f,h*.19f,unit*.009f,0xfffff7da);
            float y=paper?.59f:.68f;
            Path far=new Path();
            far.moveTo(0,h*(y+.02f));far.lineTo(.138f*w,h*(y-.081f));far.lineTo(.205f*w,h*(y+.009f));
            far.lineTo(.245f*w,h*(y-.024f));far.lineTo(.51f*w,h*(y+.149f));far.lineTo(.89f*w,h*(y-.068f));far.lineTo(w,h*(y-.016f));
            finish(c,far,p,w,h,0x8d554776);
            Path ridge=new Path();
            ridge.moveTo(0,h*y);ridge.cubicTo(.36f*w,h*(y+.09f),.46f*w,h*(y+.303f),w,h*(y-.075f));
            finish(c,ridge,p,w,h,0xff47416b);
            for(int i=0;i<26;i++){
                float xx=w*rng.nextFloat();
                if(xx>w*.27f&&xx<w*.77f)continue;
                // Evaluate the hill directly below this tree, including its nonlinear x.
                float u=((float)Math.sqrt(.58f*.58f+1.68f*xx/w)-.58f)/.84f;
                float base=h*(y+.034f+.364f*u-.367f*u*u);
                float len=(.068f+.131f*rng.nextFloat())*unit;
                tree(c,p,xx,base,len,0xff383959);
            }
            Path hill=new Path();hill.moveTo(0,h*(y+.02f));hill.quadTo(w*.29f,h*(y+.202f),w,h*(y+.017f));finish(c,hill,p,w,h,0xff393758);
            Path near=new Path();near.moveTo(0,h*(y+.10f));near.cubicTo(.19f*w,h*(y+.025f),w*.52f,h*(y+.252f),w,h*(y+.103f));finish(c,near,p,w,h,0xff2b2b49);
            for(int i=0;i<25;i++){
                float xx=rng.nextFloat()*w;
                float yy=(rng.nextFloat()*.17f+y+.06f)*h;
                p.setColor(0x35ffb69e);c.drawCircle(xx,yy,.006f*unit,p);
                p.setColor(0xffffd0a1);c.drawCircle(xx,yy,.0022f*unit,p);
            }
            p.setColor(Color.WHITE);p.setShader(new LinearGradient(0,h*(y+.10f),0,h,0x001c1b30,0xff1c1b30,Shader.TileMode.CLAMP));
            c.drawRect(0,(y+.10f)*h,w,h,p);
        }
        canvas.drawBitmap(sky,0,0,null);
    }
    private static void finish(Canvas c,Path shape,Paint p,int w,int h,int color){
        shape.lineTo(w,h);shape.lineTo(0,h);shape.close();p.setColor(color);c.drawPath(shape,p);
    }
    private static void tree(Canvas c,Paint p,float x,float y,float l,int color){
        p.setColor(color);
        for(int i=0;i<3;i++){
            float r=l*(.12f+i*.045f),top=y-l+i*.234f*l;
            Path a=new Path();a.moveTo(x,top);a.lineTo(x-r,top+l*.54f);a.lineTo(x+r,top+l*.54f);a.close();c.drawPath(a,p);
        }
    }
    private static void spark(Canvas c,Paint p,float x,float y,float r,int color){
        p.setColor(color);Path path=new Path();path.moveTo(x,y-r);
        path.quadTo(x,y,x+.68f*r,y);path.quadTo(x,y,x,y+r);
        path.quadTo(x,y,x-.68f*r,y);path.quadTo(x,y,x,y-r);c.drawPath(path,p);
    }
}
