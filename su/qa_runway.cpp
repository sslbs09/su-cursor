// Native memory-DC proof. No desktop window, hooks or profile IO.
#define FOX_QA_LAYOUT
#include "host.cpp"
#include <cassert>
int wmain(int argc,wchar_t** argv){
    if(argc!=2)return 1;
    using namespace ui;
    Gdiplus::GdiplusStartupInput gd;ULONG_PTR token=0;
    assert(Gdiplus::GdiplusStartup(&token,&gd,nullptr)==Gdiplus::Ok);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    login=0;opt=Options{};opt.language=0;opt.light=0;
    styles=StyleBook{};initLanguage();
    for(int day:{24,25})for(int first=0;first<8;++first){
        opt.day(2026,12,day);
        if(!opt.selectOutfit(first))continue;
        auto before=opt;
        proc(nullptr,WM_KEYDOWN,VK_F5,0);
        assert(runway.active()&&runway.outfit()==first);
        proc(nullptr,WM_KEYDOWN,VK_F5,1L<<30);
        int mask[2]={};
        for(int j=0;j<(day==24?14:16);j++){
            auto& v=runway;
            assert(v.active()&&opt.allowed(v.outfit()));
            assert(v.phase(v.started)==0&&!v.update(v.started+.17));
            mask[v.variant]|=1<<v.look;
            assert(v.update(v.started+4));
        }
        assert(mask[0]==(day==24?191:255)&&mask[0]==mask[1]);
        proc(nullptr,WM_KEYDOWN,VK_ESCAPE,0);
        assert(!runway.active()&&opt.outfit==before.outfit&&opt.everyday==before.everyday);
        assert(opt.overrideDate==before.overrideDate&&opt.overrideLook==before.overrideLook);
    }
    opt=Options{};opt.language=0;opt.light=0;opt.day(2026,12,31);
    opt.selectOutfit(1);scale=192;page=0;angle=-1.08;
    const CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
    assert(sheet.fit(z(width),z(height)));
    auto snap=[&](const wchar_t* name){
        turntable.stop(); Canvas(sheet.dc).draw();GdiFlush();
        Gdiplus::Bitmap bmp(z(width),z(height),sheet.n*4,PixelFormat32bppRGB,(BYTE*)sheet.pixels);
        assert(bmp.Save((wstring(argv[1])+L"\\"+name+L".png").c_str(),&png,nullptr)==Gdiplus::Ok);
    };
    snap(L"home");assert(appHit(107,469)==Runway::command);
    change(localePicker::button,0);snap(L"lang");localePicker::close();
    opt.selectOutfit(7);angle=-.48;snap(L"pick");
    studio(801,0,0);demo=Sequence::One;demoStart=now()-.85;snap(L"play");
    studio(Runway::command,0,0);runway.update(runway.started+4);runway.started=now()-.96;
    snap(L"runway");assert(opt.outfit==7&&runway.look==0);
    assert(appHit(669,193)==Runway::base&&hit(669,193)<0);
    studio(Runway::base+11,0,0);assert(runway.look==5&&runway.variant==1&&opt.outfit==7);
    change(3,0);assert(runway.look==1&&runway.active()&&opt.outfit==7);
    studio(Runway::base+12,0,0);assert(runway.look==1);
    studio(Runway::command,0,0);assert(!runway.active());
    toyDemo=4;demo=0;demoStart=now()-2.57;snap(L"toy");toyDemo=0;
    studio(802,0,0);snap(L"style");studio(609,0,0);snap(L"fur");
    studio(803,0,0);snap(L"prefs");opt.language=1;initLanguage();studio(800,0,0);
    opt.selectOutfit(1);angle=-1.15;snap(L"english");
    change(localePicker::button,0);proc(nullptr,WM_KEYDOWN,VK_F5,0);
    assert(!localePicker::open()&&runway.active());
    for(int dpi:{96,144,192})for(int lang:{0,1,2,3,4,7})for(int day:{24,25}){
        opt.language=lang;opt.day(2026,12,day);initLanguage();
        scale=dpi;assert(sheet.fit(z(width),z(height)));
        Canvas(sheet.dc).draw();
        assert(hit(585,211)<0);
        assert((appHit(669,529)==Runway::base+12)==(day==25));
        for(auto target:slots){
            Box b=target.b;
            assert(appHit(b.x+b.w/2,b.y+b.h/2)==target.id);
        }
    }
    puts("PASS 36 additional date, language and DPI combinations on the live playbill");
    turntable.stop();sheet.clear();preview.clear();landscape.clear();typography.clear();
    Gdiplus::GdiplusShutdown(token);
    puts("PASS F5, key repeat, Esc, 15 start/date combinations, two rounds, wardrobe isolated, 10 native views");
    return 0;
}
