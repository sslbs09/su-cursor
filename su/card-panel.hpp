#pragma once
// Called from the gallery in the existing modal tracking loop. Import is
// additive. Data is bounded before parsing and never used as a resource path.
namespace tailor {
bool exchange(bool save){
    if(!save&&!available())return false;
    wchar_t path[520]{};
    OPENFILENAMEW dialog{sizeof(dialog)};
    dialog.hwndOwner=panel;dialog.lpstrFile=path;dialog.nMaxFile=520;
    dialog.lpstrFilter=save?L"su-cursor   ·   *.sulook\0*.sulook\0\0":
        L"su-cursor   ·   *.sulook\0*.sulook;*.foxlook\0\0";
    dialog.lpstrDefExt=L"sulook";
    dialog.Flags=OFN_NOCHANGEDIR|OFN_DONTADDTORECENT|OFN_PATHMUSTEXIST|
                 (save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if(!(save?GetSaveFileNameW(&dialog):GetOpenFileNameW(&dialog)))return false;
    bool ok=false;
    const auto ext=wcsrchr(path,L'.');
    if(ext&&(!_wcsicmp(ext,L".sulook")||(!save&&!_wcsicmp(ext,L".foxlook")))){
        if(save){
            auto card=styles.cards[styles.current];
            card.look=opt.activeStyle();
            if(card.title.empty())card.title=label(styles.current);
            auto data=StyleBook::encode(card);
            if(!data.empty())if(FILE* f=_wfopen(path,L"wb")){
                ok=fwrite(data.data(),1,data.size(),f)==data.size();
                if(fclose(f))ok=false;
            }
        }else if(FILE* f=_wfopen(path,L"rb")){
            char data[513];
            size_t n=fread(data,1,sizeof data,f);
            ok=n<sizeof data&&!ferror(f)&&styles.append(std::string(data,n));
            fclose(f);
            if(ok)opt.match=0;
        }
    }
    if(!ok)MessageBoxW(panel,tr(L"文件不可用"),windowTitle.c_str(),MB_ICONWARNING);
    return !save&&ok;
}
bool sign(int id){
    if(id==553||id==554)return exchange(id==554);
    auto& card=styles.cards[styles.current];
    if(id==550){
        std::wstring phrase=card.phrase;
        struct alignas(4) Setup {DLGTEMPLATE dlg;WORD menu,cls,caption;} setup{};
        setup.dlg.style=WS_CAPTION|WS_POPUP|WS_SYSMENU|DS_MODALFRAME;
        phraseMode=true;
        auto rc=DialogBoxIndirectParamW(GetModuleHandleW(nullptr),&setup.dlg,panel,nameProc,LPARAM(&phrase));
        phraseMode=false;
        if(rc!=IDOK||phrase==card.phrase||!StyleBook::printable(phrase)||!editable())return false;
        styles.cards[styles.current].phrase=phrase;
    }else if(id==551){
        static COLORREF custom[16]{};
        CHOOSECOLORW pick{};pick.lStructSize=sizeof pick;pick.hwndOwner=panel;
        pick.lpCustColors=custom;pick.Flags=CC_FULLOPEN|CC_RGBINIT;
        pick.rgbResult=bgr(card.accent<=0xffffff?card.accent:0xff85ae);
        if(!ChooseColorW(&pick)||bgr(pick.rgbResult)==card.accent||!editable())return false;
        styles.cards[styles.current].accent=bgr(pick.rgbResult);
    }else if(id==552&&card.personal()){
        card.phrase.clear();card.accent=0x1000000;styles.changed=true;
    }else return false;
    return true;
}
}
