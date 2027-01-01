// Display the original premultiplied frame at its exact screen coordinates.
// Moving a layered HWND for every cursor sample is expensive. Keep a bounded,
// click-through DIB inside the work area, updating just the union of the old
// and new footprints. A jump recentres the DIB with a little travel headroom.
struct MovingLayer {
    Surface plane;
    int x0=0,y0=0,px=0,py=0,lastSize=0,lastAlpha=0;
    RECT oldInk{};
    bool simple=false;
    void clear(){plane.clear();lastSize=0;}
    bool show(HWND win,Surface& source,int cx,int cy,int opacity,const RECT& work,RECT clip={}){
        int n=source.n;
        const int width=work.right-work.left,height=work.bottom-work.top;
        int target=std::min({width,height,n+std::min(224,128+n/2)});
        if(simple||target<=n){
            clear();
            return source.show(win,cx,cy,opacity);
        }
        int x=cx-n/2,y=cy-n/2;
        bool shift=plane.n!=target || lastSize!=n ||
             x0<work.left || y0<work.top || x0+target>work.right || y0+target>work.bottom ||
             x<x0 || y<y0 || x+n>x0+target || y+n>y0+target;
        const bool refresh=shift||lastAlpha!=opacity||!IsWindowVisible(win);
        if(shift){
            const int pad=(target-n)/2;
            auto origin=[&](int pos,int last,int start,int end){
                int lead=lastSize==n?std::clamp(6*(pos-last),-pad*2/3,pad*2/3):0;
                return std::clamp(pos-pad+lead,start,end-target);
            };
            x0=origin(x,x0+px,work.left,work.right);
            y0=origin(y,y0+py,work.top,work.bottom);
            if(!plane.fit(target))return fallback(win,source,cx,cy,opacity);
            std::fill_n(plane.pixels,target*target,0u);
            px=x-x0;py=y-y0;
        }
        int dx=x-x0,dy=y-y0;
        if(clip.right<=clip.left || clip.bottom<=clip.top)clip={0,0,n,n};
        RECT ink{dx+clip.left,dy+clip.top,dx+clip.right,dy+clip.bottom};
        if(shift)oldInk=ink;
        RECT dirty{std::min(oldInk.left,ink.left),std::min(oldInk.top,ink.top),
                   std::max(oldInk.right,ink.right),std::max(oldInk.bottom,ink.bottom)};
        // Copy only rows inside the current conservative silhouette. Clear
        // the parts of the previous region left uncovered, including holes
        // caused by a costume change or a jump inside the same DIB.
        for(int j=oldInk.top;j<oldInk.bottom;++j){
            auto row=plane.pixels+j*target;
            if(j<ink.top||j>=ink.bottom)std::fill(row+oldInk.left,row+oldInk.right,0u);
            else{
                if(ink.left>oldInk.left)std::fill(row+oldInk.left,row+std::min(ink.left,oldInk.right),0u);
                if(ink.right<oldInk.right)std::fill(row+std::max(ink.right,oldInk.left),row+oldInk.right,0u);
            }
        }
        for(int j=clip.top;j<clip.bottom;++j)
            std::copy_n(source.pixels+j*n+clip.left,clip.right-clip.left,plane.pixels+(dy+j)*target+ink.left);
        POINT dest{x0,y0},src{};
        SIZE size{target,target};
        BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        blend.SourceConstantAlpha=BYTE(opacity*255/100);
        // Supply both fields even for a stationary plane. On the 165 Hz lab desktop,
        // omitting them returned success but left the previous image until a shift.
        UPDATELAYEREDWINDOWINFO info{sizeof info,nullptr,&dest,&size,plane.dc,&src,
                                     0,&blend,ULW_ALPHA,refresh?nullptr:&dirty};
        if(!UpdateLayeredWindowIndirect(win,&info))return fallback(win,source,cx,cy,opacity);
        oldInk=ink;px=dx;py=dy;lastSize=n;lastAlpha=opacity;
        if(!IsWindowVisible(win))SetWindowPos(win,HWND_TOPMOST,0,0,0,0,SWP_SHOWWINDOW|SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
        return true;
    }
    bool fallback(HWND win,Surface& source,int cx,int cy,int opacity){
        clear();simple=true;
        return source.show(win,cx,cy,opacity);
    }
} movingLayer;
