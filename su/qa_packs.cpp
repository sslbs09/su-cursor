// Offscreen su-cursor library tests. Always pass an empty directory as argv[1].
#define FOX_QA_LAYOUT
#include "host.cpp"
#include <cassert>
#include <fstream>
#include <filesystem>
namespace fs=std::filesystem;
void saveBitmap(Surface& surface,const wstring& path){
    const CLSID png={0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
    GdiFlush();
    Gdiplus::Bitmap bmp(surface.n,surface.rows,surface.n*4,PixelFormat32bppRGB,(BYTE*)surface.pixels);
    assert(bmp.Save(path.c_str(),&png,nullptr)==Gdiplus::Ok);
}
void checkBatch(const PackPtr& pack){
    static pet3d::Batch::Point vertices[pet3d::Batch::maxPoints];
    static pet3d::Batch::Oval shapes[pet3d::Batch::maxShapes];
    static uint16_t indices[pet3d::Batch::maxIndices];
    static pet3d::Cub cub;
    unsigned maxv=0,maxi=0,maxo=0,frames=0;
    for(int k:{1,2,9,10,15,16,17,18,19,23,24,25,29,30,31,32,33})for(int s:{-1,1})for(int l:{0,1,2})for(int i=0;i<9;i++){
        int slot=i%8;
        Pose p;p.pack=pack;p.side=-s;p.time=i*.4;p.tail=.3*sin(p.time);p.yaw=s*(i*.49+.31);p.snowcap=i%2;
        if(l)for(int a=0;a<FoxStyle::Measures;a++)p.style.value[a]=l==1?FoxStyle::low[a]:FoxStyle::high[a];
        p.style=p.style.forOutfit(slot);
        Sequence::pose(p,k,slot,(i+.21)/9.,s,true);
        pet3d::Batch b;b.points=vertices;b.shapes=shapes;b.indices=indices;
        cub.batch=&b;cub.w=i%3==0?640:i%3==1?160:64;cub.scale=cub.w/3.18f;
        cub.build(p,slot);cub.batch=nullptr;
        assert(!b.overflow && b.used && b.indexCount%3==0);
        for(unsigned j=0;j<b.used;++j){
            auto v=vertices[j].r;
            assert(std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z)&&vertices[j].id()<=b.count);
        }
        for(unsigned j=0;j<b.indexCount;++j)assert(indices[j]<b.used);
        maxv=std::max(maxv,b.used);maxi=std::max(maxi,b.indexCount);maxo=std::max(maxo,b.count);++frames;
    }
    printf("PASS %u batch poses, peak %u vertices, %u indices, %u shapes\n",frames,maxv,maxi,maxo);
}
int wmain(int argc,wchar_t** argv){
    setvbuf(stdout,nullptr,_IONBF,0);
    if(argc!=4||!fs::is_empty(argv[1]))return 2;
    Gdiplus::GdiplusStartupInput gd;ULONG_PTR token=0;
    assert(Gdiplus::GdiplusStartup(&token,&gd,nullptr)==Gdiplus::Ok);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    using namespace packs;
    wstring dir=wstring(argv[1])+L"\\";
    ini=dir+L"su-cursor.ini";opt.language=0;opt.light=0;opt.day(2026,12,30);opt.selectOutfit(1);initLanguage();
    std::string head="SUPACK 1\nname blue\nmode outfit\npart body\n";
    std::string orb="oval #aaccff 0 0 0 .4 .3 .6 0 0 0\n";
    unsigned line=0;
    assert(FoxPack::parse(head+orb,line));
    // Keep files created by the previous build readable.
    auto previous="FOXPACK 1\n"+head.substr(9)+orb;
    assert(FoxPack::parse(previous,line));
    Coat coat,roundTrip;
    assert(ui::FurFiles::decode("FOXCOLOR 1\nfur=#91CBD4\near=#FFDDDC\n",coat));
    auto color=ui::FurFiles::encode(coat);
    assert(!color.compare(0,10,"SUCOLOR 1\n")&&ui::FurFiles::decode(color,roundTrip)&&roundTrip==coat);
    auto folderPath=dir+L"FoxColors";
    assert(fs::create_directory(folderPath));
    std::ofstream(fs::path(folderPath)/L"Old.foxcolor") << "FOXCOLOR 1\nfur=#91CBD4\near=#FFDDDC\n";
    ui::FurFiles swatches;swatches.load();assert(swatches.items.size()==1);
    assert(swatches.save(L"Blue",coat));swatches.load();assert(swatches.items.size()==2);
    StyleBook::Card card,decoded;card.title=L"Su";
    auto look=StyleBook::encode(card);
    assert(!look.compare(0,9,"SULOOK 1\n")&&StyleBook::decode(look,decoded));
    assert(StyleBook::decode("FOXLOOK 1\n"+look.substr(9),decoded)&&decoded.title==card.title);
    assert(fs::create_directory(dir+L"FoxPacks"));
    auto oldFile=digest(previous)+L".foxpack";
    std::ofstream(fs::path(folder())/oldFile,std::ios::binary)<<previous;
    assert(WritePrivateProfileStringW(L"FoxPacks",L"active",oldFile.c_str(),ini.c_str()));
    restore();assert(current.data&&current.file==oldFile&&list().size()==1);
    Entry old=current;
    assert(packs::select({}));restore();assert(!current.data&&forget(old));
    fs::rename(dir+L"FoxPacks",dir+L"SuPacks");
    puts("PASS previous pack library, active selection, look and palette import, current formats");
    for(std::string bad:{"","tri #123456 0 0 0 0 0 0 0 0 0","oval #ffffff nan 0 0 .4 .3 .6 0 0 0",
        "oval #ffff00 0 0 0 0 .3 .6 0 0 0","part wrong","oval #abc 0 0 0 .1 .2 .3 0 0 0","run script.exe",
        "oval #abcdef 0 0 0 .1 .2 .3 0 0 0 path","tri #ffeedd 999 0 0 0 1 0 0 0 1"})
        assert(!FoxPack::parse(head+bad,line));
    assert(!FoxPack::parse(head+orb+std::string(1,'\0'),line));
    auto many=head;for(unsigned i=0;i<=FoxPack::maxOvals;i++)many+=orb;
    assert(!FoxPack::parse(many,line));
    assert(!managed(L"../su-cursor.ini"));
    assert(!FoxPack::parse(std::string(FoxPack::maxBytes+1,'X'),line));
    printf("PASS malformed, oversized, degenerate, invalid part, color, path and numeric cases\n");
    Entry a,b,copy;
    assert(install(argv[2],a,line)==Added&&a.data->fox);
    assert(install(argv[3],b,line)==Added&&!b.data->fox);
    assert(install(argv[3],copy,line)==Duplicate&&list().size()==2);
    assert(!current.data);
    assert(packs::select(a));current={};restore();assert(current.file==a.file);
    assert(!forget(a));auto pinned=current.data;
    opt.sync(true);assert(!opt.failed);
    for(auto& e:{a,b}){
        checkBatch(e.data);
        for(int lang:{0,1,2,3,4,7})for(int dpi:{96,144,192}){
            opt.language=lang;opt.light=(lang%2);initLanguage();
            auto& l=library;l.dpi=dpi;l.refresh(e.file);l.paint();
            assert(l.hit(l.z(664),l.z(29))==Add);
            assert(l.hit(l.z(656),l.z(450))==Use);
            assert(l.data.size()==3&&l.data[l.chosen].file==e.file);
            if(dpi==144&&lang<2)saveBitmap(l.sheet,dir+(e.data->fox?L"fox-":L"outfit-")+std::to_wstring(lang)+L".png");
        }
        Surface sheet;assert(sheet.fit(4*376,2*362));
        for(int i=0;i<8;++i){
            Surface icon;assert(icon.fit(356));
            Pose p;p.pack=e.data;p.yaw=-.65;p.style=p.style.forOutfit(1);
            if(i<4)p.yaw=-1.57f*i-.1f;
            else Sequence::pose(p,i==4?16:i==5?32:i==6?33:19,1,.52,-1,true);
            renderFox(icon.pixels,356,p,1);
            RECT r{(i%4)*376,(i/4)*362,(i%4+1)*376,(i/4+1)*362};
            auto brush=CreateSolidBrush(RGB(28,41,61));FillRect(sheet.dc,&r,brush);DeleteObject(brush);
            AlphaBlend(sheet.dc,r.left+10,r.top,356,356,icon.dc,0,0,356,356,{AC_SRC_OVER,0,255,AC_SRC_ALPHA});
            GdiFlush();
        }
        saveBitmap(sheet,dir+(e.data->fox?L"fox.png":L"outfit.png"));
    }
    auto stress=std::make_shared<FoxPack>(*b.data);
    for(unsigned i=stress->tris;i<FoxPack::maxTriangles;i++)stress->joints[0].push_back(b.data->joints[0][0]);
    FoxPack::Part orbPart;orbPart.xyz[3]=orbPart.xyz[4]=orbPart.xyz[5]=.01f;
    for(unsigned i=stress->ovals;i<FoxPack::maxOvals;i++)stress->joints[0].push_back(orbPart);
    checkBatch(stress);
    assert(packs::select(b));current={};restore();assert(current.file==b.file);
    assert(forget(a)&&list().size()==1&&pinned->fox&&fs::exists(argv[2]));
    assert(packs::select({}));restore();assert(!current.data&&forget(b));
    WritePrivateProfileStringW(L"SuPacks",L"active",a.file.c_str(),ini.c_str());restore();assert(!current.data);
    puts("PASS import, duplicate, switch, re-open, remove, original kept, missing pack fallback, 36 DPI/language renders");
    library.sheet.clear();library.image.clear();Gdiplus::GdiplusShutdown(token);return 0;
}
