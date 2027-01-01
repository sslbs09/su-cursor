#pragma once
// Included after Canvas in namespace ui. All positions are logical DIPs inside right workspace (x: 400..956).
namespace tailor {
using S = FoxStyle;

inline const wchar_t* label(int i) {
    switch (i) {
    case 0: return localText(L"原装 · 樱粉", L"Original · Blossom", L"オリジナル・桜", L"Original · Sakura", L"Original · Sakura", L"기본 · 벚꽃빛");
    case 1: return localText(L"枫糖", L"Maple", L"メープル", L"Érable", L"Arce", L"단풍 시럽");
    case 2: return localText(L"初雪", L"First snow", L"初雪", L"Première neige", L"Primera nieve", L"첫눈");
    case 3: return localText(L"暮星", L"Vesper", L"宵の明星", L"Étoile du soir", L"Estrella vespertina", L"저녁별");
    case 4: return localText(L"紫藤", L"Wisteria", L"藤", L"Glycine", L"Glicinia", L"등꽃");
    case 5: return localText(L"杏仁酥", L"Almond", L"アーモンド", L"Amande", L"Almendra", L"아몬드 쿠키");
    default: return styles.cards[i].title.c_str();
    }
}

inline const wchar_t* pattern(int i) {
    switch (i) {
    case 0: return localText(L"素面", L"Plain", L"無地", L"Uni", L"Liso", L"단색");
    case 1: return localText(L"额心", L"Blaze", L"額の線", L"Flamme", L"Lucero", L"이마 무늬");
    case 2: return localText(L"细纹", L"Stripes", L"縞", L"Rayures", L"Rayas", L"줄무늬");
    case 3: return localText(L"斑块", L"Patch", L"ぶち", L"Tache", L"Mancha", L"얼룩");
    case 4: return localText(L"眼罩", L"Mask", L"マスク", L"Masque", L"Antifaz", L"눈가 무늬");
    default: return localText(L"雀斑", L"Freckles", L"そばかす", L"Rousseur", L"Pecas", L"주근깨");
    }
}

inline const wchar_t* accessory(int i) {
    switch (i) {
    case 0: return localText(L"无", L"None", L"なし", L"Aucun", L"Ninguno", L"없음");
    case 1: return localText(L"蝴蝶结", L"Bow", L"リボン", L"Nœud", L"Lazo", L"리본");
    case 2: return localText(L"小花", L"Flower", L"花", L"Fleur", L"Flor", L"꽃");
    default: return localText(L"雪花", L"Snowflake", L"雪の結晶", L"Flocon", L"Copo", L"눈꽃");
    }
}

// 0: prev, 1: selector dropdown, 2: next, 3: duplicate, 4: surprise, 5: rename, 6: delete, 7: pattern, 8: clip
constexpr Box buttons[] = {
    {400, 166, 32, 34}, {436, 166, 184, 34}, {624, 166, 32, 34},
    {664, 166, 66, 34}, {734, 166, 68, 34}, {806, 166, 78, 34}, {888, 166, 68, 34},
    {416, 224, 258, 32}, {682, 224, 258, 32}
};

inline Box colorBox(int i) {
    return {416 + (i % 4) * 132, 266 + (i / 4) * 44, 126, 36};
}

inline Box ruler(int i) {
    return {416 + (i % 2) * 268, 392 + (i / 2) * 40, 256, 34};
}

inline bool contains(Box b, int x, int y) {
    return x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h;
}

inline COLORREF bgr(uint32_t c) { return RGB(c >> 16, (c >> 8) & 255, c & 255); }

inline bool available() {
    if (styles.count < StyleBook::capacity) return true;
    MessageBoxW(panel, localText(
        L"画廊已满。请先删除一个自定义造型。",
        L"Gallery full. Delete a custom look first.",
        L"ギャラリーに空きがありません。",
        L"Galerie pleine. Supprimez un style.",
        L"Galería llena. Elimina un estilo.",
        L"슬롯이 가득 찼어요. 사용자 스타일 하나를 먼저 삭제하세요."), L"su-cursor", MB_ICONINFORMATION);
    return false;
}

inline bool editable() { return (styles.current >= StyleBook::presets || available()) && styles.edit(); }

inline int choose(int count, int selected, const wchar_t* (*title)(int)) {
    MenuSwatches chips;
    HMENU menu = CreatePopupMenu();
    if (!menu) return -1;
    for (int i = 0; i < count; i++) {
        if (title == label && i == StyleBook::presets) AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        wstring text = title(i);
        for (size_t k = 0; (k = text.find(L'&', k)) != wstring::npos; k += 2) text.insert(k, L"&");
        AppendMenuW(menu, i == selected ? MF_CHECKED : 0, i + 1, text.c_str());
        if (title == label) chips.add(menu, i + 1, i);
    }
    POINT pt; GetCursorPos(&pt);
    int picked = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, 0, panel, nullptr);
    DestroyMenu(menu);
    return picked - 1;
}

inline const wchar_t* renameTitle() {
    return localText(L"命名", L"Rename", L"名前変更", L"Renommer", L"Renombrar", L"이름");
}

bool phraseMode = false, namingColor = false;

inline INT_PTR CALLBACK nameProc(HWND dialog, UINT msg, WPARAM wp, LPARAM lp) {
    constexpr int input = 31;
    if (msg == WM_INITDIALOG) {
        auto title = reinterpret_cast<wstring*>(lp);
        SetWindowLongPtrW(dialog, DWLP_USER, lp);
        SetWindowTextW(dialog, namingColor ? tr(L"存为新色")
            : phraseMode ? localText(L"点击短句", L"Click phrase", L"ひとこと", L"Message", L"Mensaje", L"클릭 문구")
            : renameTitle());
        auto child = [&](const wchar_t* type, const wchar_t* text, DWORD style, int id, Box b) {
            HWND h = CreateWindowExW(id == input ? WS_EX_CLIENTEDGE : 0, type, text,
                style | WS_VISIBLE | WS_TABSTOP | WS_CHILD,
                z(b.x), z(b.y), z(b.w), z(b.h), dialog,
                reinterpret_cast<HMENU>(INT_PTR(id)), GetModuleHandleW(nullptr), nullptr);
            SendMessageW(h, WM_SETFONT, WPARAM(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
            return h;
        };
        RECT p{}; GetWindowRect(panel, &p);
        RECT frame{0, 0, z(282), z(96)};
        AdjustWindowRectExForDpi(&frame, GetWindowLongW(dialog, GWL_STYLE), FALSE,
            GetWindowLongW(dialog, GWL_EXSTYLE), GetDpiForWindow(panel));
        int w = frame.right - frame.left, h = frame.bottom - frame.top;
        SetWindowPos(dialog, nullptr, (p.left + p.right - w) / 2, (p.top + p.bottom - h) / 2, w, h, SWP_NOZORDER);
        HWND edit = child(L"EDIT", title->c_str(), ES_AUTOHSCROLL, input, {12, 12, 258, 30});
        child(L"BUTTON", localText(L"确定", L"OK", L"決定", L"OK", L"Aceptar", L"확인"), BS_DEFPUSHBUTTON, IDOK, {90, 54, 84, 30});
        child(L"BUTTON", localText(L"取消", L"Cancel", L"キャンセル", L"Annuler", L"Cancelar", L"취소"), BS_PUSHBUTTON, IDCANCEL, {186, 54, 84, 30});
        SendMessageW(edit, EM_LIMITTEXT, 24, 0);
        SendMessageW(edit, EM_SETSEL, 0, -1);
        SetFocus(edit);
        return FALSE;
    }
    if (msg == WM_COMMAND) {
        if (LOWORD(wp) == IDOK) {
            wchar_t buf[25]{}; GetDlgItemTextW(dialog, input, buf, 25);
            wstring s = buf;
            if (s.find_first_not_of(L" \t") == wstring::npos) { if (!phraseMode) return TRUE; s.clear(); }
            for (auto c : s) if (c < 32) return TRUE;
            if (!StyleBook::printable(s)) return TRUE;
            *reinterpret_cast<wstring*>(GetWindowLongPtrW(dialog, DWLP_USER)) = s;
            EndDialog(dialog, IDOK);
            return TRUE;
        }
        if (LOWORD(wp) == IDCANCEL) { EndDialog(dialog, IDCANCEL); return TRUE; }
    }
    return FALSE;
}

inline bool renameCard() {
    if (styles.current < StyleBook::presets) return false;
    struct alignas(4) Setup { DLGTEMPLATE dlg; WORD menu, cls, caption; } setup{};
    setup.dlg.style = WS_CAPTION | WS_POPUP | WS_SYSMENU | DS_MODALFRAME;
    auto title = styles.cards[styles.current].title;
    if (DialogBoxIndirectParamW(GetModuleHandleW(nullptr), &setup.dlg, panel, nameProc, LPARAM(&title)) != IDOK)
        return false;
    styles.cards[styles.current].title = title;
    styles.changed = true;
    return true;
}

inline void surprise() {
    unsigned seed = GetTickCount() + 113u * styles.current;
    auto next = [&](unsigned n) { seed = 1664525u * seed + 1013904223u; return (seed >> 10) % n; };
    auto& look = styles.cards[styles.current].look;
    look = styles.cards[next(StyleBook::presets)].look;
    auto jitter = [&](int c) { return uint32_t(std::clamp(c + int(next(61)) - 30, 0, 255)); };
    for (int i : {S::Fur, S::Ear, S::Mark, S::Iris, S::Trim}) {
        auto c = look.rgb[i];
        uint32_t r = jitter(c >> 16), g = jitter((c >> 8) & 255), b = jitter(c & 255);
        look.rgb[i] = (r << 16) | (g << 8) | b;
    }
    for (int i = 0; i < S::Stroke; i++) look.value[i] = S::low[i] + next(S::high[i] - S::low[i] + 1);
    look.pattern = next(6);
    look.decoration = next(4);
}
} // namespace tailor

inline void styleDraw(Canvas& c) {
    using namespace tailor;
    auto look = opt.activeStyle();
    bool fixed = styles.current < StyleBook::presets;
    auto isHot = [&](Box b) { return hoverX >= 0 && contains(b, hoverX, hoverY); };

    // Top look gallery controls (y: 166..200)
    auto drawBtn = [&](int idx, const wstring& title, bool activeState = false, bool enabled = true, int ic = -1, bool dangerBtn = false) {
        Box b = buttons[idx];
        bool hot = enabled && isHot(b);
        bool down = hot && dragging == 600;
        c.button(b, title, activeState, hot, down, enabled, ic, uid2d::FontCaption, dangerBtn, 9.f);
    };

    // Prev / Current Look / Next
    {
        bool hot0 = isHot(buttons[0]), down0 = hot0 && dragging == 600;
        c.roundRect(float(buttons[0].x), float(buttons[0].y), float(buttons[0].w), float(buttons[0].h), 9.f,
                    down0 ? th.ctrlDown : hot0 ? th.ctrlHover : th.ctrl, 1.f, hot0 ? th.borderStrong : th.border, 1.f);
        c.icon(float(buttons[0].x) + 10.f, float(buttons[0].y) + 10.f, uiicons::ChevronLeft, hot0 ? th.textPrimary : th.textSecondary, 14.f);

        Box mid = buttons[1];
        bool hot1 = isHot(mid), down1 = hot1 && dragging == 600;
        c.roundRect(float(mid.x), float(mid.y), float(mid.w), float(mid.h), 9.f,
                    down1 ? th.ctrlDown : hot1 ? th.accentSoft : th.accentSoft, 1.f, th.accent, 1.2f);
        c.text(std::to_wstring(styles.current + 1) + L"/" + std::to_wstring(styles.count) + L"  " + label(styles.current),
               {mid.x + 10, mid.y, mid.w - 28, mid.h}, uid2d::FontSmallBold, th.accentInk, DT_LEFT);
        c.icon(float(mid.x + mid.w) - 18.f, float(mid.y) + 11.f, uiicons::ChevronDown, th.accent, 12.f);

        bool hot2 = isHot(buttons[2]), down2 = hot2 && dragging == 600;
        c.roundRect(float(buttons[2].x), float(buttons[2].y), float(buttons[2].w), float(buttons[2].h), 9.f,
                    down2 ? th.ctrlDown : hot2 ? th.ctrlHover : th.ctrl, 1.f, hot2 ? th.borderStrong : th.border, 1.f);
        c.icon(float(buttons[2].x) + 10.f, float(buttons[2].y) + 10.f, uiicons::ChevronRight, hot2 ? th.textPrimary : th.textSecondary, 14.f);
    }

    drawBtn(3, localText(L"复制", L"Copy", L"複製", L"Copier", L"Copiar", L"복사"), false, true);
    drawBtn(4, localText(L"随机", L"Random", L"ランダム", L"Aléat.", L"Azar", L"무작위"), false, true);
    drawBtn(5, renameTitle(), false, !fixed);
    drawBtn(6, localText(L"删除", L"Delete", L"削除", L"Suppr.", L"Borrar", L"삭제"), false, !fixed, -1, !fixed);

    // Card 1: Pattern, Clip & 8 Color Swatches (y: 210..360)
    c.card({400, 210, 556, 150});

    // Pattern & Ear clip selectors
    auto drawPicker = [&](int idx, const wchar_t* head, const wchar_t* val) {
        Box b = buttons[idx];
        bool hot = isHot(b), down = hot && dragging == 600;
        c.roundRect(float(b.x), float(b.y), float(b.w), float(b.h), 8.f,
                    down ? th.ctrlDown : hot ? th.ctrlHover : th.cardInset, 1.f, hot ? th.borderStrong : th.border, 1.f);
        c.text(head, {b.x + 12, b.y, 76, b.h}, uid2d::FontSmall, th.textSecondary, DT_LEFT);
        c.text(val, {b.x + 88, b.y, b.w - 112, b.h}, uid2d::FontSmallBold, th.textPrimary, DT_RIGHT);
        c.icon(float(b.x + b.w) - 20.f, float(b.y) + 10.f, uiicons::ChevronDown, th.textMuted, 12.f);
    };
    drawPicker(7, localText(L"花纹", L"Pattern", L"模様", L"Motif", L"Patrón", L"무늬"), pattern(look.pattern));
    drawPicker(8, localText(L"耳饰", L"Clip", L"耳飾り", L"Barrette", L"Adorno", L"귀 장식"), accessory(look.decoration));

    const wchar_t* colors[] = {
        localText(L"毛色", L"Fur", L"毛色", L"Poil", L"Pelo", L"털색"),
        localText(L"花纹", L"Marks", L"模様", L"Motif", L"Marca", L"무늬"),
        localText(L"内耳", L"Ears", L"耳", L"Oreille", L"Oreja", L"귀 안쪽"),
        localText(L"虹膜", L"Iris", L"虹彩", L"Iris", L"Iris", L"홍채"),
        localText(L"瞳孔", L"Pupil", L"瞳孔", L"Pupille", L"Pupila", L"동공"),
        localText(L"鼻尖", L"Nose", L"鼻", L"Truffe", L"Nariz", L"코끝"),
        localText(L"耳饰", L"Clip", L"飾り", L"Pince", L"Adorno", L"귀 장식"),
        localText(L"描边", L"Edge", L"輪郭", L"Contour", L"Borde", L"윤곽선")
    };
    for (int i = 0; i < S::Colors; ++i) {
        Box b = colorBox(i);
        bool hot = isHot(b);
        c.roundRect(float(b.x), float(b.y), float(b.w), float(b.h), 9.f,
                    hot ? th.ctrlHover : th.cardInset, 1.f, hot ? th.accent : th.borderSubtle, 1.f);
        // Circular color gem with subtle contrast rim
        float cy = float(b.y) + float(b.h) * 0.5f;
        c.circle(float(b.x) + 18.f, cy, 9.5f, look.rgb[i], th.borderStrong, 1.1f);
        c.text(colors[i], {b.x + 34, b.y, b.w - (i == S::Fur ? 50 : 40), b.h}, uid2d::FontSmall, th.textPrimary, DT_LEFT);
        if (i == S::Fur) {
            c.icon(float(b.x + b.w) - 16.f, cy - 6.f, uiicons::ChevronRight, th.accent, 12.f);
        }
    }

    // Card 2: Proportions & Fluff Sliders (y: 370..558)
    c.card({400, 370, 556, 188});
    const wchar_t* measure[] = {
        localText(L"身形", L"Body", L"体形", L"Corps", L"Cuerpo", L"체형"),
        localText(L"头部", L"Head", L"頭", L"Tête", L"Cabeza", L"머리"),
        localText(L"耳长", L"Ears", L"耳", L"Oreilles", L"Orejas", L"귀 길이"),
        localText(L"尾粗", L"Tail", L"尻尾", L"Queue", L"Cola", L"꼬리 굵기"),
        localText(L"毛长", L"Fluff", L"毛の長さ", L"Duvet", L"Pelaje", L"털 길이"),
        localText(L"眼睛", L"Eyes", L"目", L"Yeux", L"Ojos", L"눈 크기"),
        localText(L"瞳孔", L"Pupils", L"瞳孔", L"Pupilles", L"Pupilas", L"동공"),
        localText(L"描边", L"Stroke", L"縁取り", L"Contour", L"Borde", L"윤곽선")
    };
    for (int i = 0; i < S::Measures; ++i) {
        Box b = ruler(i);
        bool hot = isHot(b) || (dragging == 600 && adjust == i);
        c.text(measure[i], {b.x, b.y, 70, b.h}, uid2d::FontSmall, hot ? th.textPrimary : th.textSecondary, DT_LEFT);
        float frac = float(look.value[i] - S::low[i]) / float(S::high[i] - S::low[i]);
        c.slider(float(b.x + 74), float(b.y) + float(b.h) * 0.5f, 130.f, frac, hot, dragging == 600 && adjust == i);
        c.text(std::to_wstring(look.value[i]) + (i == S::Stroke ? L"" : L"%"),
               {b.x + 210, b.y, 46, b.h}, uid2d::FontMono, hot ? th.accentInk : th.textMuted, DT_RIGHT);
    }
}

inline int styleSlideAt(int x, int y) {
    for (int i = 0; i < FoxStyle::Measures; i++) {
        auto b = tailor::ruler(i);
        if (tailor::contains({b.x + 64, b.y, 150, b.h}, x, y)) return i;
    }
    return -1;
}

inline bool styleSlide(int i, int x) {
    using namespace tailor;
    if (i < 0 || i >= S::Measures) return false;
    int step = std::clamp(x - (ruler(i).x + 74), 0, 130);
    int n = S::low[i] + MulDiv(step, S::high[i] - S::low[i], 130);
    if (n == styles.cards[styles.current].look.value[i] || !editable()) return false;
    styles.cards[styles.current].look.value[i] = n;
    return true;
}

inline bool styleClick(int x, int y) {
    using namespace tailor;
    int selected = styles.current;
    auto look = opt.activeStyle();
    for (int i = 0; i < 9; i++) if (contains(buttons[i], x, y)) {
        if (i <= 2) {
            int index = i == 1 ? choose(styles.count, selected, label)
                               : (selected + styles.count + (i == 0 ? -1 : 1)) % styles.count;
            if (index < 0 || index == selected) return false;
            opt.match = 0; styles.current = index; styles.changed = true;
            return true;
        }
        if (i == 3 || i == 4) {
            if (!available() || !styles.duplicate()) return false;
            look.shadeRGB = look.lightRGB = S::ByOutfit;
            styles.cards[styles.current].look = look; opt.match = 0;
            if (i == 4) surprise();
            return true;
        }
        if (i == 5) return renameCard();
        if (i == 6) {
            if (selected < StyleBook::presets) return false;
            wstring q = localText(L"永久删除这个造型？", L"Delete this look permanently?",
                L"このスタイルを削除しますか？", L"Supprimer ce style ?",
                L"¿Eliminar este estilo?", L"이 스타일을 영구 삭제할까요?");
            q += L"\n\n" + styles.cards[selected].title;
            if (MessageBoxW(panel, q.c_str(), L"su-cursor", MB_ICONQUESTION | MB_YESNO | MB_DEFBUTTON2) != IDYES)
                return false;
            styles.erase();
            return true;
        }
        if (i == 7) {
            int index = choose(6, look.pattern, pattern);
            if (index < 0 || index == look.pattern || !editable()) return false;
            styles.cards[styles.current].look.pattern = index;
            return true;
        }
        int index = choose(4, look.decoration, accessory);
        if (index < 0 || index == look.decoration || !editable()) return false;
        styles.cards[styles.current].look.decoration = index;
        return true;
    }
    for (int i = 0; i < S::Colors; i++) if (contains(colorBox(i), x, y)) {
        if (i == S::Fur || i == S::Ear) return false;
        static COLORREF custom[16] = {};
        CHOOSECOLORW pick{}; pick.lStructSize = sizeof pick; pick.hwndOwner = panel;
        pick.rgbResult = bgr(look.rgb[i]); pick.Flags = CC_FULLOPEN | CC_RGBINIT; pick.lpCustColors = custom;
        if (!ChooseColorW(&pick) || bgr(pick.rgbResult) == look.rgb[i] || !editable()) return false;
        styles.cards[styles.current].look.rgb[i] = bgr(pick.rgbResult);
        return true;
    }
    return styleSlide(styleSlideAt(x, y), x);
}
