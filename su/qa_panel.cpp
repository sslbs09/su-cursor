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
    static_assert(systemLocale(0x0404)==0&&systemLocale(0x0804)==0);
    static_assert(systemLocale(0x0411)==2&&systemLocale(0x0412)==7);
    static_assert(systemLocale(0x0c0a)==4&&systemLocale(0x040c)==3);
    static_assert(systemLocale(0x0409)==1&&systemLocale(0x0410)==1);
    assert(opt.language==5);
    ini=wstring(argv[1])+L"\\locale-check.ini";
    opt.language=5;opt.sync(true);initLanguage();
    assert(languageId==systemLocale(GetUserDefaultUILanguage()));
    for(int id:localeOrder){
        chooseLanguage(id);
        assert(opt.language==id);
        assert(languageId==(id==5?systemLocale(GetUserDefaultUILanguage()):id));
        opt.sync(true);assert(!opt.failed);
        Options loaded;loaded.sync(false);assert(loaded.language==id);
        HMENU m=localeMenu();assert(m&&GetMenuItemCount(m)==localeCount+1);
        for(int j:localeOrder){
            wchar_t text[80]{};
            assert(GetMenuStringW(m,trayLanguageBase+j,text,80,MF_BYCOMMAND));
            if(j!=5)assert(wstring(text)==languages[j]);
            assert(((GetMenuState(m,trayLanguageBase+j,MF_BYCOMMAND)&MF_CHECKED)!=0)==(j==id));
        }
        DestroyMenu(m);
    }
    puts("PASS locale routing, fallback, persistence, tray endonyms and checked language");

    using namespace festival;
    static_assert(occasion(2026,2,17)==NewYear&&occasion(2027,2,6)==NewYear&&occasion(2028,1,26)==NewYear);
    static_assert(occasion(2027,2,5)==Normal&&occasion(2027,2,7)==Normal);
    static_assert(occasion(1999,1,22)==Normal&&occasion(2101,2,1)==Normal);
    for(int y=2000;y<=2100;y++){
        int count=0;
        for(int m=1;m<=2;m++)for(int d=1;d<=(m==1?31:28);d++)count+=occasion(y,m,d)==NewYear;
        assert(count==1);
    }
    Options sample;
    sample.day(2026,12,24);assert(sample.outfit==0&&!sample.snowcap());
    assert(!sample.selectOutfit(6));
    sample.day(2026,12,25);assert(sample.outfit==6&&sample.snowcap());
    sample.day(2026,12,26);assert(sample.outfit==0&&!sample.snowcap());
    for(int i=0;i<8;i++){
        if(i==6)continue;
        sample.day(2026,12,24);assert(sample.selectOutfit(i));
        sample.overrideDate=0;
        sample.day(2026,12,25);assert(sample.outfit==i&&sample.snowcap());
        assert(sample.selectOutfit(6));sample.sync(true);
        Options reload;reload.sync(false);
        reload.day(2026,12,25);assert(reload.snowcap()&&reload.outfit==6);
        reload.day(2026,12,26);assert(!reload.snowcap()&&reload.outfit==i);
        reload.day(2027,2,6);assert(reload.outfit==7&&!reload.snowcap());
        assert(reload.selectOutfit(4));reload.sync(true);
        Options persisted;persisted.sync(false);persisted.day(2027,2,6);
        assert(persisted.outfit==4&&!persisted.selectOutfit(6));
        persisted.day(2027,2,7);assert(persisted.outfit==i);
        for(int j=0;j<21;j++)assert(persisted.selectOutfit(persisted.nextOutfit())&&persisted.outfit!=6);
    }
    // Test the old profile section using a dedicated file, as after migration.
    const auto current=ini;
    ini=wstring(argv[1])+L"\\legacy-profile.ini";
    assert(WritePrivateProfileStringW(L"Fox",L"winter",L"4",ini.c_str()));
    chooseProfileSection();
    Options legacy;legacy.sync(false);legacy.day(2027,3,18);assert(legacy.outfit==4);
    assert(WritePrivateProfileStringW(L"Fox",L"winter",L"6",ini.c_str()));
    Options old;old.sync(false);old.day(2027,3,18);assert(old.outfit==0&&!old.snowcap());
    for(auto rec:{L"1 1 - - - - - - #123456#234567",L"2 1 - - - - - - #345678#456789 #123456#234567"}){
        assert(WritePrivateProfileStringW(L"Fox",L"furPalette",rec,ini.c_str()));
        FurPalette palette;assert(palette.sync(false)&&palette.mode==1);
        assert(palette.slots[8].fur==0x123456&&!palette.slots[7].set());
        if(*rec==L'2')assert(palette.slots[6].fur==0x345678);
        for(auto& sw:palette.slots){sw={0xfefefe,0x111111,0x123456,0x654321};}
        assert(palette.sync(true));FurPalette big;assert(big.sync(false));
        for(auto& sw:big.slots)assert(sw.light==0x654321);
    }
    ini=current;
    chooseProfileSection();assert(!wcscmp(profileSection,L"su"));
    puts("PASS Christmas and Spring Festival transitions, selection, restarts, legacy and full palettes");
    Gdiplus::GdiplusShutdown(token);
    return 0;
}
