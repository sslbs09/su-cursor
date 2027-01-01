// Draw the real settings UI into a memory DC. No live window, hook or tray.
#define FOX_QA_LAYOUT
#include "host.cpp"
#include <cassert>
int wmain(int argc, wchar_t** argv){
    if(argc!=2)return 1;
    Gdiplus::GdiplusStartupInput gd;ULONG_PTR token=0;
    assert(Gdiplus::GdiplusStartup(&token,&gd,nullptr)==Gdiplus::Ok);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    using namespace ui;
    login=0;
    ini=wstring(argv[1])+L"\\qa_cuddle.ini";
    const CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};

    int images=0,controlsChecked=0;
    assert(!opt.nuzzle&&!opt.cuddles);
    for(int dpi:{96,144,192}){
        scale=dpi;assert(sheet.fit(z(width),z(height)));
        for(int lang:{0,1,2,3,4,7}){
            opt=Options{};opt.language=lang;opt.light=(lang%2);
            opt.day(2026,12,30);opt.selectOutfit(1);initLanguage();
            styles=StyleBook{};page=1;angle=-.9;demo=0;
            Canvas(sheet.dc).draw();
            for(int j=0;j<5;++j){
            int x=414+(j%3)*178+86,y=305+(j/3)*52+22;
            int id=appHit(x,y);
            int k=closeMoves[j];
            assert(id==200+k);
            studio(id,x,y);assert(demo==k&&requestedCue==k&&nuzzleRequest>0);
            demoStart=now()-Sequence::span(k,1)*(j==1?.35:.42);
            Canvas(sheet.dc).draw();
            for(int k=0;k<3;++k){Sleep(18);livePreview(sheet.dc);}
            Canvas(sheet.dc).draw();
            for(auto& slot:slots){
                Box b=slot.b;
                assert(appHit(b.x+b.w/2,b.y+b.h/2)==slot.id);++controlsChecked;
            }
            wstring dest=wstring(argv[1])+L"\\view-"+std::to_wstring(dpi)+L"-"+std::to_wstring(lang)+L"-"+std::to_wstring(k)+L".png";
            GdiFlush();
            Gdiplus::Bitmap bmp(z(width),z(height),sheet.n*4,PixelFormat32bppRGB,(BYTE*)sheet.pixels);
            assert(bmp.Save(dest.c_str(),&png,nullptr)==Gdiplus::Ok);
            ++images;
            }
        }
    }
    assert(!opt.nuzzle);
    act(120);assert(opt.nuzzle);opt.sync(true);
    Options saved;saved.sync(false);assert(saved.nuzzle);
    act(120);assert(!opt.nuzzle);
    act(121);assert(opt.cuddles);opt.sync(true);
    saved.sync(false);assert(saved.cuddles&&!saved.nuzzle);
    act(121);assert(!opt.cuddles);
    turntable.stop();
    // Exercise the lifetime of the per-thread mesh and pouch caches.
    for (int i=0;i<24;++i) {
        opt.selectOutfit(3+(i&1));
        Canvas(sheet.dc).draw();
        livePreview(sheet.dc);
        turntable.stop();
    }
    puts("PASS 24 preview worker restarts with field and rescue gear");
    sheet.clear();preview.clear();landscape.clear();typography.clear();
    uid2d::engine.release();
#ifdef FOX_GPU
    warm.stop();
#endif
    Gdiplus::GdiplusShutdown(token);
    printf("PASS %d native renders, %d hit locations, three DPIs, six languages\n",images,controlsChecked);
    return 0;
}
