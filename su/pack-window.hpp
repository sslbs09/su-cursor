#pragma once
namespace packs {
HWND window=nullptr;
constexpr int W=740,H=494;
enum Action {Add=1,Use,Remove,Prev,Next,Turn,PoseNext,Rows=30};
struct Box {int x,y,w,h,action;};
struct Library {
    int dpi=96,chosen=0,page=0,hot=0,motion=0;
    double angle=-.68;
    Surface sheet,image;
    std::vector<Entry> data;
    std::vector<Box> boxes;
    wstring message;
    int z(int x)const{return MulDiv(x,dpi,96);}
    void refresh(const wstring& target){
        data=list();data.insert(data.begin(),Entry{L"",localText(L"内置狐狸",L"Built-in fox",L"標準のキツネ",L"Renard intégré",L"Zorro original",L"기본 여우"),{}});
        chosen=0;
        for(int i=0;i<int(data.size());++i)if(data[i].file==target)chosen=i;
        page=chosen/5;
    }
    int hit(int x,int y)const{
        for(auto b:boxes)if(x>=z(b.x)&&x<z(b.x+b.w)&&y>=z(b.y)&&y<z(b.y+b.h))return b.action;
        return 0;
    }
    void paint(){
        if(data.empty()||!sheet.fit(z(W),z(H)))return;
        HDC dc=sheet.dc;
        bool light=opt.light;
        const COLORREF bg=light?RGB(242,247,251):RGB(19,29,43),card=light?RGB(255,255,255):RGB(29,44,64),
            ink=light?RGB(25,47,65):RGB(242,248,255),quiet=light?RGB(68,97,120):RGB(172,195,220),
            mint=light?RGB(0,111,117):RGB(104,222,215),active=light?RGB(213,241,238):RGB(28,71,85),
            hover=light?RGB(224,239,245):RGB(45,66,90);
        boxes.clear();
        auto box=[&](Box b,COLORREF c,int radius=10){
            if(b.action){boxes.push_back(b);if(b.action==hot)c=hover;}
            auto br=CreateSolidBrush(c);
            auto old=SelectObject(dc,br),pen=SelectObject(dc,GetStockObject(NULL_PEN));
            RoundRect(dc,z(b.x),z(b.y),z(b.x+b.w),z(b.y+b.h),z(radius),z(radius));
            SelectObject(dc,pen);SelectObject(dc,old);DeleteObject(br);
        };
        auto label=[&](Box b,const wstring& s,int size,COLORREF color,bool center=true,bool bold=false){
            auto f=CreateFontW(-z(size),0,0,0,bold?600:400,FALSE,FALSE,FALSE,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,L"Microsoft YaHei UI");
            auto old=SelectObject(dc,f);
            RECT a{z(b.x+6),z(b.y),z(b.x+b.w-6),z(b.y+b.h)};
            SetTextColor(dc,color);SetBkMode(dc,TRANSPARENT);
            DrawTextW(dc,s.c_str(),-1,&a,DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS|DT_NOPREFIX|(center?DT_CENTER:DT_LEFT));
            SelectObject(dc,old);DeleteObject(f);
        };
        auto button=[&](Box b,const wstring& s,bool accent=false){
            box(b,accent?active:card,14);label(b,s,14,b.action?(accent?mint:ink):quiet,true,accent);
        };
        box({0,0,W,H,0},bg,0);
        label({21,15,370,41,0},title(),24,ink,false,true);
        label({409,17,183,38,0},std::to_wstring(data.size()-1)+L" / 32   ·   .supack",13,quiet);
        button({598,16,118,39,Add},tr(L"导入"),true);
        box({24,72,310,316,0},card,26);
        auto& item=data[chosen];
        label({35,82,286,30,0},item.name,17,ink,true,true);
        int n=z(250);
        if(image.fit(n)){
            Pose p;p.yaw=angle;p.side=angle>0?-1:1;p.style=opt.activeStyle();p.snowcap=opt.snowcap();p.pack=item.data;
            if(motion)Sequence::pose(p,motion==1?int(Sequence::Hug):int(Life::Sleep),opt.outfit,.54,p.side<0?1:-1,true);
            renderFox(image.pixels,n,p,opt.outfit);
            AlphaBlend(dc,z(54),z(111),n,n,image.dc,0,0,n,n,{AC_SRC_OVER,0,255,AC_SRC_ALPHA});
            boxes.push_back({24,72,310,316,Turn});
        }
        label({30,354,298,29,0},localText(L"点击预览旋转",L"Click to turn",L"クリックで回転",L"Cliquer pour tourner",L"Clic para girar",L"클릭하여 회전"),13,quiet);
        for(int i=0;i<5&&page*5+i<int(data.size());++i){
            int j=page*5+i,y=72+54*i;
            const auto& row=data[j];
            box({351,y,365,48,Rows+j},chosen==j?active:card,15);
            label({362,y,230,48,0},row.name,15,j==chosen?mint:ink,false,j==chosen);
            label({591,y,121,48,0},row.file==current.file?localText(L"使用中",L"In use",L"使用中",L"Actif",L"En uso",L"사용 중"):
                !row.data?L"su-cursor":row.data->fox?L"MODEL":L"OUTFIT",13,row.file==current.file?mint:quiet);
        }
        int last=(int(data.size())-1)/5;
        button({351,349,50,37,page?Prev:0},L"‹");
        label({402,349,76,37,0},std::to_wstring(page+1)+L" / "+std::to_wstring(last+1),14,quiet);
        button({479,349,50,37,page<last?Next:0},L"›");
        button({541,349,175,37,PoseNext},motion==0?localText(L"预览 · 站立",L"Pose · Stand",L"ポーズ・立つ",L"Pose · Debout",L"Pose · De pie",L"자세 · 서기"):
           motion==1?closeName(Sequence::Hug):tr(L"睡觉"));
        label({19,397,700,29,0},message.empty()?localText(L"导入后先预览，选好再点使用。",L"Import to preview, then choose Apply.",L"プレビュー後に適用します。",L"Prévisualisez puis appliquez.",L"Previsualiza y pulsa Aplicar.",L"미리 본 다음 적용하세요."):message,14,quiet,false);
        label({19,435,308,36,0},L"su-cursor    /    Neatb",14,quiet,false);
        button({351,432,167,40,item.data&&item.file!=current.file?Remove:0},localText(L"移出模型库",L"Remove",L"ライブラリから削除",L"Retirer",L"Quitar",L"목록에서 제거"));
        button({529,432,187,40,Use},localText(L"使用",L"Apply",L"適用",L"Appliquer",L"Aplicar",L"적용"),true);
    }
    const wchar_t* failure()const{return localText(L"保存失败，请检查文件夹权限。",L"Cannot save to this folder.",L"保存できません。",L"Écriture impossible.",L"No se pudo guardar.",L"저장할 수 없습니다.");}
    void invoke(int a){
        if(!a||data.empty())return;
        message.clear();
        if(a==Add){
            wchar_t buf[32768]{};
            OPENFILENAMEW f{sizeof(f)};f.hwndOwner=window;f.lpstrFile=buf;f.nMaxFile=32768;
            f.lpstrFilter=L"su-cursor   ·   *.supack\0*.supack;*.foxpack\0\0";f.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST;
            ModalTracking keep;
            if(!GetOpenFileNameW(&f))return;
            Entry item;unsigned line=0;
            auto result=install(buf,item,line);
            recent::put(result==Added?recent::PackImported:result==Duplicate?recent::PackDuplicate:
                        result==Invalid?recent::PackInvalid:result==Full?recent::PackFull:recent::PackWriteFailed);
            if(result==Invalid)message=wstring(localText(L"模型包格式错误，检查行号",L"Invalid pack near line",L"形式エラー 行",L"Format invalide, ligne",L"Formato incorrecto, línea",L"형식 오류, 줄"))+L" "+std::to_wstring(line);
            else if(result==IO)message=failure();
            else if(result==Full)message=localText(L"模型库已满，请先移出一项。",L"Library full. Remove an item first.",L"ライブラリがいっぱいです。",L"Bibliothèque pleine.",L"Biblioteca llena.",L"목록이 가득 찼어요.");
            else{
                refresh(item.file);motion=0;angle=-.68;
                if(result==Duplicate)message=localText(L"已在模型库中，已选中原有副本。",L"Already imported. Selected the existing copy.",L"登録済みです。",L"Déjà importé.",L"Ya importado.",L"이미 가져왔습니다.");
            }
        }else if(a==Use){
            if(!select(data[chosen])){message=failure();recent::put(recent::PackWriteFailed);}
            else{
                recent::put(recent::PackApplied);
                ui::runway.stop();reconfigure(false);cache.clear();updateIcon();refreshTray();refreshUI();
                message=wstring(localText(L"已使用",L"Applied",L"適用済み",L"Appliqué",L"Aplicado",L"적용됨"))+L"   ·   "+data[chosen].name;
            }
        }else if(a==Remove){
            auto item=data[chosen];ModalTracking keep;
            if(MessageBoxW(window,item.name.c_str(),localText(L"移出模型库？",L"Remove from library?",L"削除しますか？",L"Retirer ?",L"¿Quitar?",L"목록에서 삭제할까요?"),MB_OKCANCEL|MB_ICONQUESTION|MB_DEFBUTTON2)==IDOK){
                if(forget(item)){refresh(current.file);recent::put(recent::PackRemoved);}
                else{message=failure();recent::put(recent::PackRemoveFailed);}
            }
        }else if(a==Turn){angle+=1.57079632679;if(angle>3.14159)angle-=6.28318530718;}
        else if(a==PoseNext)motion=(motion+1)%3;
        else if(a==Next||a==Prev){
            page=std::clamp(page+(a==Prev?-1:1),0,(int(data.size())-1)/5);chosen=page*5;
        }else if(a>=Rows&&a<Rows+int(data.size())){chosen=a-Rows;page=chosen/5;}
        hot=0;if(window)InvalidateRect(window,nullptr,FALSE);
    }
} library;
LRESULT CALLBACK libraryProc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
    auto& l=library;
    switch(msg){
    case WM_PAINT:{
        PAINTSTRUCT ps;auto dc=BeginPaint(h,&ps);l.paint();
        if(l.sheet.dc)BitBlt(dc,0,0,l.z(W),l.z(H),l.sheet.dc,0,0,SRCCOPY);
        EndPaint(h,&ps);return 0;}
    case WM_ERASEBKGND:return 1;
    case WM_MOUSEMOVE:{
        int over=l.hit(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));
        if(over)SetCursor(LoadCursorW(nullptr,IDC_HAND));
        if(l.hot!=over){l.hot=over;InvalidateRect(h,nullptr,FALSE);}
        return 0;}
    case WM_LBUTTONUP:l.invoke(l.hit(GET_X_LPARAM(lp),GET_Y_LPARAM(lp)));return 0;
    case WM_KEYDOWN:
        if(wp==VK_ESCAPE)DestroyWindow(h);
        else if(wp==VK_RETURN)l.invoke(Use);
        else if(wp==VK_UP||wp==VK_DOWN)l.invoke(Rows+std::clamp(l.chosen+(wp==VK_UP?-1:1),0,(int)l.data.size()-1));
        else if(wp==VK_SPACE)l.invoke(PoseNext);
        else if(wp=='O'&&(GetKeyState(VK_CONTROL)<0))l.invoke(Add);
        return 0;
    case WM_DPICHANGED:{
        l.dpi=HIWORD(wp);auto b=(RECT*)lp;
        SetWindowPos(h,nullptr,b->left,b->top,b->right-b->left,b->bottom-b->top,SWP_NOZORDER|SWP_NOACTIVATE);return 0;}
    case WM_DESTROY:
        window=nullptr;l.sheet.clear();l.image.clear();l.data.clear();l.boxes.clear();return 0;
    }
    return DefWindowProcW(h,msg,wp,lp);
}
void show(){
    if(window){ShowWindow(window,SW_RESTORE);SetForegroundWindow(window);return;}
    auto& l=library;l.refresh(current.file);l.message.clear();l.angle=-.68;l.motion=l.hot=0;
    POINT pt;GetCursorPos(&pt);MONITORINFO m{sizeof(m)};
    auto monitor=MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST);
    GetMonitorInfoW(monitor,&m);auto a=m.rcWork;
    UINT dx=96,dy=96;GetDpiForMonitor(monitor,MDT_EFFECTIVE_DPI,&dx,&dy);
    l.dpi=std::max(48,std::min({int(dx),int((a.right-a.left-32)*96/W),int((a.bottom-a.top-62)*96/H)}));
    DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
    RECT b{0,0,l.z(W),l.z(H)};AdjustWindowRectExForDpi(&b,style,FALSE,0,dx);
    window=make(L"SuCursorLibrary",title(),libraryProc,0,style);
    if(!window)return;
    BOOL dark=!opt.light;DwmSetWindowAttribute(window,20,&dark,sizeof(dark));
    int w=b.right-b.left,h=b.bottom-b.top;
    SetWindowPos(window,HWND_TOP,(a.left+a.right-w)/2,(a.top+a.bottom-h)/2,w,h,SWP_SHOWWINDOW);
    SetForegroundWindow(window);
}
}
