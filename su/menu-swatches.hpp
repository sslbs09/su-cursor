#pragma once
// Show the actual coat, markings and eye colours in both native pickers.
// No model renders, disk I/O or persistent GDI handles on the follow path.
struct MenuSwatches {
    HBITMAP maps[StyleBook::capacity]{};
    int side=0;
    MenuSwatches()=default;
    MenuSwatches(const MenuSwatches&)=delete;
    ~MenuSwatches(){for(auto m:maps)if(m)DeleteObject(m);}
    void add(HMENU menu,UINT command,int i){
        if(!side){
            POINT p{};UINT x=96,y=96;
            if(GetCursorPos(&p))GetDpiForMonitor(MonitorFromPoint(p,MONITOR_DEFAULTTONEAREST),MDT_EFFECTIVE_DPI,&x,&y);
            side=std::clamp(MulDiv(16,x,96),16,64);
        }
        BITMAPINFO b{};b.bmiHeader={sizeof(BITMAPINFOHEADER),side,-side,1,32,BI_RGB};
        void* data=nullptr;
        maps[i]=CreateDIBSection(nullptr,&b,DIB_RGB_COLORS,&data,nullptr,0);
        if(!maps[i])return;
        auto pix=static_cast<uint32_t*>(data);
        const auto& s=styles.cards[i].look;
        for(int y=0;y<side;++y)for(int x=0;x<side;++x){
            // Rounded swatch on a transparent menu. Premultiplied BGRA.
            float dx=std::abs(x+.5f-side*.5f),dy=std::abs(y+.5f-side*.5f);
            const float size=side*.47f;
            const float alpha=std::clamp(size+.5f-std::sqrt(dx*dx+dy*dy),0.f,1.f);
            uint32_t color=dx*dx+dy*dy>(size-1)*(size-1)?0x716b68:
                s.rgb[(x+y)<side?FoxStyle::Fur:(x+y)<side*1.35f?FoxStyle::Mark:FoxStyle::Iris];
            auto channel=[&](int bits){return uint32_t(((color>>bits)&255)*alpha+.5f)<<bits;};
            *pix++=(uint32_t(alpha*255+.5f)<<24)|channel(16)|channel(8)|channel(0);
        }
        MENUITEMINFOW info{sizeof(MENUITEMINFOW)};
        info.fMask=MIIM_BITMAP;info.hbmpItem=maps[i];
        SetMenuItemInfoW(menu,command,FALSE,&info);
    }
};
