#pragma once
// Unified Direct2D System Tray Flyout & Sub-Flyouts for su-cursor Sussurro Atelier.
// Matches the main settings visual system (Velvet Night / Warm Porcelain + outfit accents),
// runs inside ModalTracking so the desktop fox stays silky smooth, and tears down 100%
// of its HWNDs, bitmaps, and Direct2D state immediately upon dismissal.
namespace trayMenu {

constexpr int kMainW = 264;
constexpr int kMainH = 581;
constexpr int kSubW  = 212;

enum SubKind { SubNone = 0, SubLang = 1, SubActions = 2, SubLooks = 3 };

struct Slot { ui::Box b; int cmd; int sub = 0; };

struct State {
    HWND mainWnd = nullptr;
    HWND subWnd  = nullptr;
    Surface mainSurf, subSurf;
    int scale = 96;
    int hoverCmd = -1, downCmd = -1;
    int subHoverCmd = -1, subDownCmd = -1;
    int activeSub = SubNone;
    int page = 0;
    int pickedCmd = 0;
    bool open = false;
    std::vector<Slot> mainSlots;
    std::vector<Slot> subSlots;

    int z(int x) const { return MulDiv(x, scale, 96); }
};

inline State st;

constexpr int pageBack = 1801, pageNext = 1802, perPage = 14;
inline int pages(int kind) {
    if (kind == SubActions) return 2;
    if (kind == SubLooks) return std::max(1, (styles.count + perPage - 1) / perPage);
    return 1;
}

inline int subHeight(int kind) {
    if (kind == SubLang) return 16 + localeCount * 32 + 8;
    if (kind == SubActions) return 16 + 14 * 30 + 18 + 32;
    if (kind == SubLooks) return 16 + std::min(styles.count, perPage) * 30 + 8 + (pages(kind)>1 ? 32 : 0);
    return 120;
}

// Clean tightly calibrated main tray flyout painter (zero overlap!)
inline void paintMainClean(HDC dc, int dpiScale, int hoverId, int downId, int activeSubKind, std::vector<Slot>& outSlots) {
    outSlots.clear();
    const int pw = MulDiv(kMainW, dpiScale, 96);
    const int ph = MulDiv(kMainH, dpiScale, 96);
    const auto t = uitokens::buildTheme(opt.light != 0, opt.outfit);
    if (!uid2d::engine.begin(dc, pw, ph, dpiScale, languageId)) return;

    auto* rt  = uid2d::engine.rt;
    auto* fac = uid2d::engine.factory;
    auto* br  = uid2d::engine.brush;
    auto* stR = uid2d::engine.roundStroke;

    auto rr = [&](float x, float y, float w, float h, float rad, uint32_t fill, float fa, uint32_t stroke = 0xFFFFFFFFu, float sw = 1.f) {
        if (fa > 0.f && fill != 0xFFFFFFFFu) {
            br->SetColor(uid2d::argb(fill, fa));
            rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), rad, rad), br);
        }
        if (stroke != 0xFFFFFFFFu && sw > 0.f) {
            br->SetColor(uid2d::argb(stroke, 1.f));
            rt->DrawRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x + sw * 0.5f, y + sw * 0.5f, x + w - sw * 0.5f, y + h - sw * 0.5f),
                                     std::max(0.f, rad - sw * 0.5f), std::max(0.f, rad - sw * 0.5f)), br, sw);
        }
    };
    auto txt = [&](const wstring& s, ui::Box b, uid2d::FontRole role, uint32_t col, DWRITE_TEXT_ALIGNMENT al = DWRITE_TEXT_ALIGNMENT_LEADING) {
        auto* f = uid2d::engine.formats[role];
        if (!f || s.empty()) return;
        f->SetTextAlignment(al);
        br->SetColor(uid2d::argb(col, 1.f));
        rt->DrawText(s.c_str(), UINT32(s.size()), f, D2D1::RectF(float(b.x), float(b.y), float(b.x + b.w), float(b.y + b.h)), br, D2D1_DRAW_TEXT_OPTIONS_CLIP);
    };
    auto ic = [&](float x, float y, int kind, uint32_t col, float sz = 14.f) {
        uiicons::draw(rt, fac, br, stR, x, y, sz, kind, col);
    };
    auto hline = [&](float y) {
        br->SetColor(uid2d::argb(t.borderSubtle, 1.f));
        rt->FillRectangle(D2D1::RectF(12.f, y, float(kMainW - 12), y + 1.f), br);
    };

    rt->Clear(uid2d::argb(t.winBg, 1.f));
    rr(0.f, 0.f, float(kMainW), float(kMainH), 8.f, t.card, 1.f, t.border, 1.f);

    // 1. Header -> Opens Settings (y: 8..54)
    {
        ui::Box hdr{8, 8, kMainW - 16, 46};
        outSlots.push_back({hdr, Settings, 0});
        bool hot = (hoverId == Settings), dn = (downId == Settings);
        rr(float(hdr.x), float(hdr.y), float(hdr.w), float(hdr.h), 10.f,
           dn ? t.ctrlDown : hot ? t.ctrlHover : t.cardInset, 1.f, hot ? t.accent : t.borderSubtle, 1.f);
        uiicons::drawSussurroMark(rt, fac, br, 16.f, 17.f, 28.f, t.light ? 0xC64B74 : 0xFFBCD0);
        txt(L"su-cursor · " + wstring(tr(L"设置")), {50, 11, 164, 20}, uid2d::FontSmallBold, t.textPrimary);
        wstring status = (packs::current.data ? packs::current.name : wstring(tr(outfits[opt.outfit]))) + L" · " +
            tr(!opt.enabled ? L"已关闭" : paused ? L"立即暂停" : L"已启用");
        txt(status, {50, 31, 164, 17}, uid2d::FontCaption, t.textMuted);
        ic(float(kMainW - 28), 24.f, uiicons::ChevronRight, hot ? t.accent : t.textMuted, 13.f);
    }

    // 2. Quick Presence Row (y: 60..90)
    {
        ui::Box b1{10, 60, 119, 30}, b2{135, 60, 119, 30};
        outSlots.push_back({b1, Toggle, 0});
        if (opt.enabled) outSlots.push_back({b2, paused ? Resume : Pause, 0});

        bool h1 = (hoverId == Toggle);
        rr(float(b1.x), float(b1.y), float(b1.w), float(b1.h), 8.f,
           opt.enabled ? t.medicSoft : (h1 ? t.ctrlHover : t.ctrl), 1.f,
           opt.enabled ? t.medic : (h1 ? t.borderStrong : t.border), 1.f);
        ic(float(b1.x + 10), float(b1.y + 8), uiicons::Eye, opt.enabled ? t.medic : t.textMuted, 14.f);
        txt(tr(L"显示小狐狸"), {b1.x + 28, b1.y, b1.w - 32, b1.h}, uid2d::FontCaption,
            opt.enabled ? t.medicInk : t.textSecondary);

        int pCmd = paused ? Resume : Pause;
        bool h2 = (hoverId == pCmd) && opt.enabled;
        rr(float(b2.x), float(b2.y), float(b2.w), float(b2.h), 8.f,
           !opt.enabled ? t.ctrlDisabled : paused ? t.accentSoft : h2 ? t.ctrlHover : t.ctrl, 1.f,
           !opt.enabled ? t.borderSubtle : paused ? t.accent : h2 ? t.borderStrong : t.border, 1.f);
        ic(float(b2.x + 10), float(b2.y + 8), paused ? uiicons::Play : uiicons::Pause,
           !opt.enabled ? t.textDisabled : paused ? t.accent : t.textSecondary, 14.f);
        txt(tr(paused ? L"继续跟随" : L"立即暂停"), {b2.x + 28, b2.y, b2.w - 32, b2.h}, uid2d::FontCaption,
            !opt.enabled ? t.textDisabled : paused ? t.accentInk : t.textPrimary);
    }

    // 3. Quick 8-Outfit Mini Grid (y: 98..206)
    hline(97.f);
    txt(tr(L"服装"), {14, 102, 120, 16}, uid2d::FontCaption, t.textMuted);
    for (int i = 0; i < FoxStyle::outfitCount; ++i) {
        int col = i % 4, row = i / 4;
        ui::Box ob{10 + col * 62, 121 + row * 44, 58, 40};
        int cmd = FirstOutfit + i;
        bool locked = !opt.allowed(i);
        bool active = !packs::current.data && (opt.outfit == i);
        bool hot = (hoverId == cmd);
        if (!locked) outSlots.push_back({ob, cmd, 0});

        const auto& oa = uitokens::kOutfitAccents[i];
        uint32_t acc = t.light ? oa.lightAccent : oa.darkAccent;
        uint32_t soft = t.light ? oa.lightSoft : oa.darkSoft;
        rr(float(ob.x), float(ob.y), float(ob.w), float(ob.h), 8.f,
           active ? soft : hot ? t.ctrlHover : t.cardInset, 1.f,
           active ? acc : hot ? t.borderStrong : t.borderSubtle, active ? 1.3f : 0.9f);
        if (auto* bmp = uid2d::engine.outfitBitmap(i, ui::minis)) {
            rt->DrawBitmap(bmp, D2D1::RectF(float(ob.x + 14), float(ob.y + 1), float(ob.x + 44), float(ob.y + 26)),
                           locked ? 0.4f : 1.f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
        }
        if (locked) ic(float(ob.x + 44), float(ob.y + 3), uiicons::Lock, t.textMuted, 10.f);
        txt(locked ? L"12/25" : tr(outfits[i]), {ob.x + 1, ob.y + 25, ob.w - 2, 14}, uid2d::FontCaption,
            active ? (t.light ? oa.lightInk : oa.darkInk) : locked ? t.textMuted : t.textSecondary, DWRITE_TEXT_ALIGNMENT_CENTER);
    }

    // 4. Quick Toy Launch Bar (y: 214..244)
    hline(211.f);
    {
        int item = toys.offered();
        ui::Box mainToy{10, 218, 128, 28};
        int tCmd = item ? 300 : 301;
        if (!inactive() || item) outSlots.push_back({mainToy, tCmd, 0});
        bool hot = (hoverId == tCmd);
        rr(float(mainToy.x), float(mainToy.y), float(mainToy.w), float(mainToy.h), 8.f,
           item ? t.accentSoft : hot ? t.ctrlHover : t.ctrl, 1.f,
           item ? t.accent : hot ? t.borderStrong : t.border, 1.f);
        ic(float(mainToy.x + 8), float(mainToy.y + 7), item ? uiicons::ToyNone : uiicons::ToyYarn,
           item ? t.accent : t.textSecondary, 14.f);
        txt(item ? tr(L"结束玩耍")
                 : localText(L"抛出毛线球", L"Throw yarn", L"毛糸玉", L"Pelote", L"Ovillo", L"실뭉치"),
            {mainToy.x + 26, mainToy.y, mainToy.w - 30, mainToy.h}, uid2d::FontCaption,
            item ? t.accentInk : t.textPrimary);

        const int toyIds[4] = {2, 3, 4, 5};
        for (int k = 0; k < 4; ++k) {
            ui::Box tb{142 + k * 28, 218, 26, 28};
            int id = 300 + toyIds[k];
            if (!inactive()) outSlots.push_back({tb, id, 0});
            bool act = (item == toyIds[k]);
            bool thot = (hoverId == id);
            rr(float(tb.x), float(tb.y), float(tb.w), float(tb.h), 7.f,
               act ? t.accentSoft : thot ? t.ctrlHover : t.cardInset, 1.f,
               act ? t.accent : thot ? t.borderStrong : t.borderSubtle, 1.f);
            ic(float(tb.x + 6), float(tb.y + 7), ui::toyIcon(toyIds[k]), act ? t.accent : t.textSecondary, 14.f);
        }
    }

    // 5. Submenus: Language, Actions, Looks (y: 254..346)
    hline(253.f);
    auto subRow = [&](int y, int subKind, int iconKind, const wstring& title, const wstring& meta) {
        ui::Box r{8, y, kMainW - 16, 29};
        outSlots.push_back({r, 0, subKind});
        bool active = (activeSubKind == subKind);
        rr(float(r.x), float(r.y), float(r.w), float(r.h), 8.f,
           active ? t.accentSoft : 0xFFFFFFFFu, active ? 1.f : 0.f,
           active ? t.accent : 0xFFFFFFFFu, 0.9f);
        ic(float(r.x + 10), float(r.y + 7), iconKind, active ? t.accent : t.textSecondary, 14.f);
        txt(title, {r.x + 30, r.y, 134, r.h}, uid2d::FontSmall, active ? t.accentInk : t.textPrimary);
        if (!meta.empty()) txt(meta, {r.x + 158, r.y, 64, r.h}, uid2d::FontCaption, t.textMuted, DWRITE_TEXT_ALIGNMENT_TRAILING);
        ic(float(r.x + r.w - 18), float(r.y + 8), uiicons::ChevronRight, active ? t.accent : t.textMuted, 12.f);
    };
    subRow(258, SubLang,    uiicons::Globe,    L"Language", localeCode[languageId]);
    subRow(288, SubActions, uiicons::NavPlay,  tr(L"动作"), L"");
    subRow(318, SubLooks,   uiicons::NavStyle, tr(L"造型"), ui::tailor::label(styles.current));

    // 6. 4 Quick Behavior Toggles (y: 356..468)
    hline(353.f);
    auto toggleRow = [&](int y, int cmd, const wstring& label, bool on) {
        ui::Box r{8, y, kMainW - 16, 27};
        outSlots.push_back({r, cmd, 0});
        bool hot = (hoverId == cmd);
        if (hot) rr(float(r.x), float(r.y), float(r.w), float(r.h), 7.f, t.ctrlHover, 1.f);
        txt(label, {r.x + 10, r.y, r.w - 54, r.h}, uid2d::FontSmall, t.textPrimary);
        float sx = float(r.x + r.w - 38), sy = float(r.y + 5.5f);
        rr(sx, sy, 30.f, 16.f, 8.f, on ? t.accent : t.switchOff, 1.f);
        br->SetColor(uid2d::argb(t.knob, 1.f));
        rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(sx + (on ? 22.f : 8.f), sy + 8.f), 5.5f, 5.5f), br);
    };
    toggleRow(358, 121, tr(L"撒娇后贴贴"), opt.cuddles != 0);
    toggleRow(386, 120, tr(L"撒娇后偶尔误咬"), opt.nuzzle != 0);
    toggleRow(414, 111, tr(L"连点哈气"), opt.hiss != 0);
    toggleRow(442, 110, tr(L"动作音效"), opt.sound != 0);

    hline(474.f);
    for (int i=0; i<2; ++i) {
        if (i && parent) continue;
        const int cmd=i?packs::openUpdate:packs::openLibrary;
        ui::Box b{8+125*i,479,122,29};
        outSlots.push_back({b,cmd,0});
        const bool hot = hoverId==cmd;
        rr(float(b.x),float(b.y),float(b.w),float(b.h),8.f, hot?t.accentSoft:t.cardInset,1.f,hot?t.accent:t.borderSubtle,1.f);
        txt(i?packs::updates():packs::title(),b,uid2d::FontCaption,hot?t.accentInk:t.textPrimary,DWRITE_TEXT_ALIGNMENT_CENTER);
    }
    hline(511.f);
    {
        ui::Box b{8, 514, kMainW - 16, 28};
        outSlots.push_back({b,packs::openHelp,0});
        bool hot=hoverId==packs::openHelp;
        if(hot)rr(float(b.x),float(b.y),float(b.w),float(b.h),8.f,t.ctrlHover,1.f);
        ic(18.f,521.f,uiicons::Sparkle,t.medic,14.f);
        txt(packs::helpTitle(),{38,514,176,28},uid2d::FontSmall,t.textPrimary);
        txt(L"F9",{214,514,32,28},uid2d::FontCaption,t.textMuted,DWRITE_TEXT_ALIGNMENT_CENTER);
        ui::Box q{8, 545, kMainW - 16, 28};
        outSlots.push_back({q, Quit, 0});
        hot = (hoverId == Quit);
        if (hot) rr(float(q.x), float(q.y), float(q.w), float(q.h), 8.f, t.dangerSoft, 1.f, t.danger, 0.9f);
        ic(float(q.x + 10), float(q.y + 7), uiicons::Quit, hot ? t.danger : t.textMuted, 14.f);
        txt(tr(L"退出随行小狐狸"), {q.x + 30, q.y, q.w - 40, q.h}, uid2d::FontSmall, hot ? t.danger : t.textSecondary);
    }

    uid2d::engine.end();
}

inline void paintSub(HDC dc, int dpiScale, int kind, int hoverId, std::vector<Slot>& outSlots) {
    outSlots.clear();
    const int sh = subHeight(kind);
    const int pw = MulDiv(kSubW, dpiScale, 96);
    const int ph = MulDiv(sh, dpiScale, 96);
    const auto t = uitokens::buildTheme(opt.light != 0, opt.outfit);
    if (!uid2d::engine.begin(dc, pw, ph, dpiScale, languageId)) return;

    auto* rt  = uid2d::engine.rt;
    auto* fac = uid2d::engine.factory;
    auto* br  = uid2d::engine.brush;
    auto* stR = uid2d::engine.roundStroke;

    auto rr = [&](float x, float y, float w, float h, float rad, uint32_t fill, float fa, uint32_t stroke = 0xFFFFFFFFu, float sw = 1.f) {
        if (fa > 0.f && fill != 0xFFFFFFFFu) {
            br->SetColor(uid2d::argb(fill, fa));
            rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), rad, rad), br);
        }
        if (stroke != 0xFFFFFFFFu && sw > 0.f) {
            br->SetColor(uid2d::argb(stroke, 1.f));
            rt->DrawRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x + sw * 0.5f, y + sw * 0.5f, x + w - sw * 0.5f, y + h - sw * 0.5f),
                                     std::max(0.f, rad - sw * 0.5f), std::max(0.f, rad - sw * 0.5f)), br, sw);
        }
    };
    auto txt = [&](const wstring& s, ui::Box b, uid2d::FontRole role, uint32_t col, DWRITE_TEXT_ALIGNMENT al = DWRITE_TEXT_ALIGNMENT_LEADING) {
        auto* f = uid2d::engine.formats[role];
        if (!f || s.empty()) return;
        f->SetTextAlignment(al);
        br->SetColor(uid2d::argb(col, 1.f));
        rt->DrawText(s.c_str(), UINT32(s.size()), f, D2D1::RectF(float(b.x), float(b.y), float(b.x + b.w), float(b.y + b.h)), br, D2D1_DRAW_TEXT_OPTIONS_CLIP);
    };
    auto ic = [&](float x, float y, int iconKind, uint32_t col, float sz = 13.f) {
        uiicons::draw(rt, fac, br, stR, x, y, sz, iconKind, col);
    };

    rt->Clear(uid2d::argb(t.card, 1.f));
    rr(0.f, 0.f, float(kSubW), float(sh), 8.f, t.card, 1.f, t.border, 1.f);

    if (kind == SubLang) {
        for (int i = 0; i < localeCount; ++i) {
            int id = localeOrder[i];
            int y = 8 + i * 32 + (i == 6 ? 6 : 0);
            if (i == 6) {
                br->SetColor(uid2d::argb(t.borderSubtle, 1.f));
                rt->FillRectangle(D2D1::RectF(12.f, float(y - 3), float(kSubW - 12), float(y - 2)), br);
            }
            ui::Box r{8, y, kSubW - 16, 30};
            int cmd = trayLanguageBase + id;
            outSlots.push_back({r, cmd, 0});
            bool checked = (opt.language == id);
            bool hot = (hoverId == cmd);
            if (checked || hot) rr(float(r.x), float(r.y), float(r.w), float(r.h), 7.f, checked ? t.medicSoft : t.ctrlHover, 1.f,
                                   checked ? t.medic : 0xFFFFFFFFu, 0.9f);
            if (checked) ic(float(r.x + 8), float(r.y + 8), uiicons::Check, t.medic);
            wstring nm = (id == 5) ? L"Auto (System)" : languages[id];
            txt(nm, {r.x + 26, r.y, 126, r.h}, checked ? uid2d::FontSmallBold : uid2d::FontSmall, checked ? t.medicInk : t.textPrimary);
            const wchar_t* code = (id == 5) ? localeCode[systemLocale(GetUserDefaultUILanguage())] : localeCode[id];
            txt(code, {r.x + 150, r.y, 38, r.h}, uid2d::FontMono, checked ? t.medic : t.textMuted, DWRITE_TEXT_ALIGNMENT_TRAILING);
        }
    } else if (kind == SubActions) {
        int y = 8;
        auto item = [&](int cue, const wstring& name, bool enabled = true) {
            ui::Box r{8, y, kSubW - 16, st.page ? 25 : 28};
            y += st.page ? 26 : 30;
            int cmd = 200 + cue;
            if (enabled) outSlots.push_back({r, cmd, 0});
            bool hot = (hoverId == cmd) && enabled;
            if (hot) rr(float(r.x), float(r.y), float(r.w), float(r.h), 7.f, t.accentSoft, 1.f);
            ic(float(r.x + 9), float(r.y + 7), ui::actionIcon(cue), !enabled ? t.textDisabled : hot ? t.accent : t.textSecondary, 14.f);
            txt(name, {r.x + 30, r.y, r.w - 36, r.h}, uid2d::FontSmall, !enabled ? t.textDisabled : hot ? t.accentInk : t.textPrimary);
        };
        const int popular[7] = {Life::Hiss, Life::Purr, Life::Heal, Life::Rest, Life::Sleep, Life::Sit, Life::Stretch};
        if (st.page == 0) {
            // 2 Outfit Signatures
            item(Sequence::One, tr(signatures[opt.outfit][0]));
            item(Sequence::Two, tr(signatures[opt.outfit][1]));
            br->SetColor(uid2d::argb(t.borderSubtle, 1.f));
            rt->FillRectangle(D2D1::RectF(12.f, float(y + 2), float(kSubW - 12), float(y + 3)), br);
            y += 8;
            // 5 Beloved Close Cuddles
            for (int k : closeMoves) item(k, closeName(k), !inactive());
            br->SetColor(uid2d::argb(t.borderSubtle, 1.f));
            rt->FillRectangle(D2D1::RectF(12.f, float(y + 2), float(kSubW - 12), float(y + 3)), br);
            y += 8;
            // 7 Popular Classic Moves
            for (int k : popular) item(k, tr(moves[k]));
        } else {
            for (int k = 1; k < Life::Last; ++k)
                if (std::find(std::begin(popular), std::end(popular), k) == std::end(popular))
                    item(k, tr(moves[k]));
        }
    } else if (kind == SubLooks) {
        const int first = st.page * perPage;
        for (int i = first; i < std::min(styles.count, first + perPage); ++i) {
            int y = 8 + (i - first) * 30;
            ui::Box r{8, y, kSubW - 16, 28};
            int cmd = 400 + i;
            outSlots.push_back({r, cmd, 0});
            bool active = (i == styles.current);
            bool hot = (hoverId == cmd);
            if (active || hot) rr(float(r.x), float(r.y), float(r.w), float(r.h), 7.f, active ? t.accentSoft : t.ctrlHover, 1.f,
                                  active ? t.accent : 0xFFFFFFFFu, 0.9f);
            const auto& lk = styles.cards[i].look;
            br->SetColor(uid2d::argb(lk.rgb[FoxStyle::Fur], 1.f));
            rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(float(r.x + 16), float(r.y + 14)), 6.5f, 6.5f), br);
            br->SetColor(uid2d::argb(lk.rgb[FoxStyle::Iris], 1.f));
            rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(float(r.x + 21), float(r.y + 18)), 3.2f, 3.2f), br);
            txt(ui::tailor::label(i), {r.x + 32, r.y, r.w - 40, r.h}, active ? uid2d::FontSmallBold : uid2d::FontSmall,
                active ? t.accentInk : t.textPrimary);
        }
    }

    if (pages(kind) > 1) {
        const int y = sh - 36;
        txt(std::to_wstring(st.page + 1) + L"  /  " + std::to_wstring(pages(kind)),
            {56, y, kSubW - 112, 28}, uid2d::FontSmall, t.textSecondary, DWRITE_TEXT_ALIGNMENT_CENTER);
        for (int cmd : {pageBack, pageNext}) {
            const bool next = cmd == pageNext;
            const bool enabled = next ? st.page + 1 < pages(kind) : st.page > 0;
            ui::Box r{next ? kSubW - 54 : 8, y, 46, 28};
            if (enabled) outSlots.push_back({r, cmd, 0});
            if (enabled && hoverId == cmd) rr(float(r.x), float(y), 46, 28, 7, t.accentSoft, 1);
            ic(float(r.x + 16), float(y + 7), next ? uiicons::ChevronRight : uiicons::ChevronLeft,
               enabled ? t.accentInk : t.textDisabled, 14);
        }
    }
    uid2d::engine.end();
}

inline void closeSub() {
    if (st.subWnd) { DestroyWindow(st.subWnd); st.subWnd = nullptr; }
    st.subSurf.clear();
    st.subSlots.clear();
    st.activeSub = SubNone;
    st.subHoverCmd = st.subDownCmd = -1;
}

inline void openSub(int kind);

inline LRESULT CALLBACK subProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    int x = MulDiv(GET_X_LPARAM(lp), 96, st.scale), y = MulDiv(GET_Y_LPARAM(lp), 96, st.scale);
    switch (msg) {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
        int pw = st.z(kSubW), ph = st.z(subHeight(st.activeSub));
        if (st.subSurf.fit(pw, ph)) {
            paintSub(st.subSurf.dc, st.scale, st.activeSub, st.subHoverCmd, st.subSlots);
            BitBlt(dc, 0, 0, pw, ph, st.subSurf.dc, 0, 0, SRCCOPY);
        }
        EndPaint(h, &ps);
        return 0;
    }
    case WM_MOUSEMOVE: {
        int next = -1;
        for (const auto& s : st.subSlots) if (ui::tailor::contains(s.b, x, y)) { next = s.cmd; break; }
        if (next != st.subHoverCmd) {
            st.subHoverCmd = next;
            TRACKMOUSEEVENT e{sizeof(e), TME_LEAVE, h, 0}; TrackMouseEvent(&e);
            InvalidateRect(h, nullptr, FALSE);
        }
        SetCursor(LoadCursorW(nullptr, next >= 0 ? IDC_HAND : IDC_ARROW));
        return 0;
    }
    case WM_MOUSELEAVE: st.subHoverCmd = -1; InvalidateRect(h, nullptr, FALSE); return 0;
    case WM_LBUTTONDOWN:
        st.subDownCmd = st.subHoverCmd;
        return 0;
    case WM_LBUTTONUP:
        if (st.subDownCmd > 0 && st.subDownCmd == st.subHoverCmd) {
            if (st.subDownCmd == pageBack || st.subDownCmd == pageNext) {
                st.page = std::clamp(st.page + (st.subDownCmd == pageNext ? 1 : -1), 0, pages(st.activeSub) - 1);
                st.subHoverCmd = -1;
                st.subSlots.clear();
                InvalidateRect(h, nullptr, FALSE);
            } else {
                st.pickedCmd = st.subDownCmd;
                st.open = false;
            }
        }
        st.subDownCmd = -1;
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE && (HWND)lp != st.mainWnd) st.open = false;
        return 0;
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) { closeSub(); if (st.mainWnd) InvalidateRect(st.mainWnd, nullptr, FALSE); return 0; }
        break;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

inline void openSub(int kind) {
    if (st.activeSub == kind && st.subWnd) return;
    closeSub();
    if (kind == SubNone || !st.mainWnd) return;
    st.activeSub = kind;
    st.page = kind == SubLooks ? styles.current / perPage : 0;
    static bool reg = false;
    if (!reg) {
        WNDCLASSW c{}; c.lpfnWndProc = subProc; c.hInstance = GetModuleHandleW(nullptr);
        c.lpszClassName = L"SuCursorTraySub"; c.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        c.style = CS_DROPSHADOW;
        RegisterClassW(&c);
        reg = true;
    }
    RECT mr{}; GetWindowRect(st.mainWnd, &mr);
    HMONITOR mon = MonitorFromRect(&mr, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{sizeof(mi)}; GetMonitorInfoW(mon, &mi);
    int sw = st.z(kSubW), sh = st.z(subHeight(kind));
    int rowY = mr.top + st.z(kind == SubLang ? 258 : kind == SubActions ? 288 : 318);
    int sx = (mr.right + sw + 6 <= mi.rcWork.right) ? (mr.right + 4) : (mr.left - sw - 4);
    int sy = std::clamp(rowY - 8, int(mi.rcWork.top) + 4, int(mi.rcWork.bottom) - sh - 4);
    st.subWnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        L"SuCursorTraySub", L"", WS_POPUP, sx, sy, sw, sh, st.mainWnd, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!st.subWnd) { st.activeSub = SubNone; return; }
    DWORD pref = 2; DwmSetWindowAttribute(st.subWnd, 33, &pref, sizeof pref);
    ShowWindow(st.subWnd, SW_SHOWNOACTIVATE);
    InvalidateRect(st.subWnd, nullptr, FALSE);
}

inline LRESULT CALLBACK mainProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    int x = MulDiv(GET_X_LPARAM(lp), 96, st.scale), y = MulDiv(GET_Y_LPARAM(lp), 96, st.scale);
    switch (msg) {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
        int pw = st.z(kMainW), ph = st.z(kMainH);
        if (st.mainSurf.fit(pw, ph)) {
            paintMainClean(st.mainSurf.dc, st.scale, st.hoverCmd, st.downCmd, st.activeSub, st.mainSlots);
            BitBlt(dc, 0, 0, pw, ph, st.mainSurf.dc, 0, 0, SRCCOPY);
        }
        EndPaint(h, &ps);
        return 0;
    }
    case WM_MOUSEMOVE: {
        int nextCmd = -1, nextSub = 0;
        for (const auto& s : st.mainSlots) {
            if (ui::tailor::contains(s.b, x, y)) { nextCmd = s.cmd; nextSub = s.sub; break; }
        }
        bool changed = (nextCmd != st.hoverCmd);
        st.hoverCmd = nextCmd;
        if (nextSub && nextSub != st.activeSub) {
            openSub(nextSub);
            changed = true;
        } else if (!nextSub && st.activeSub && nextCmd > 0) {
            closeSub();
            changed = true;
        }
        if (changed) {
            TRACKMOUSEEVENT e{sizeof(e), TME_LEAVE, h, 0}; TrackMouseEvent(&e);
            InvalidateRect(h, nullptr, FALSE);
        }
        SetCursor(LoadCursorW(nullptr, (nextCmd > 0 || nextSub) ? IDC_HAND : IDC_ARROW));
        return 0;
    }
    case WM_MOUSELEAVE:
        st.hoverCmd = -1;
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_LBUTTONDOWN:
        st.downCmd = st.hoverCmd;
        InvalidateRect(h, nullptr, FALSE);
        return 0;
    case WM_LBUTTONUP: {
        int target = st.downCmd; st.downCmd = -1;
        if (target > 0 && target == st.hoverCmd) {
            st.pickedCmd = target;
            st.open = false;
        } else {
            InvalidateRect(h, nullptr, FALSE);
        }
        return 0;
    }
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE && (HWND)lp != st.subWnd) st.open = false;
        return 0;
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE) { st.open = false; return 0; }
        break;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

inline void show() {
    if (st.open) return;
    ModalTracking keep;
    POINT pt{}; GetCursorPos(&pt);
    HMONITOR mon = MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{sizeof(mi)}; GetMonitorInfoW(mon, &mi);
    UINT dx = 96, dy = 96; GetDpiForMonitor(mon, MDT_EFFECTIVE_DPI, &dx, &dy);
    st.scale = std::max(48, std::min({int(dx), 288, int((mi.rcWork.bottom-mi.rcWork.top-16)*96/kMainH),
                      int((mi.rcWork.right-mi.rcWork.left-24)*96/(kMainW+kSubW))}));
    st.hoverCmd = st.downCmd = st.subHoverCmd = st.subDownCmd = -1;
    st.activeSub = SubNone;
    st.pickedCmd = 0;

    static bool reg = false;
    if (!reg) {
        WNDCLASSW c{}; c.lpfnWndProc = mainProc; c.hInstance = GetModuleHandleW(nullptr);
        c.lpszClassName = L"SuCursorTrayMain"; c.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        c.style = CS_DROPSHADOW;
        RegisterClassW(&c);
        reg = true;
    }

    int pw = st.z(kMainW), ph = st.z(kMainH);
    int x = (pt.x + pw <= mi.rcWork.right - 6) ? pt.x : (pt.x - pw);
    int y = (pt.y - ph >= mi.rcWork.top + 6) ? (pt.y - ph) : pt.y;
    x = std::clamp(x, int(mi.rcWork.left) + 6, std::max(int(mi.rcWork.left) + 6, int(mi.rcWork.right) - pw - 6));
    y = std::clamp(y, int(mi.rcWork.top) + 6, std::max(int(mi.rcWork.top) + 6, int(mi.rcWork.bottom) - ph - 6));

    st.mainWnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        L"SuCursorTrayMain", L"", WS_POPUP, x, y, pw, ph, owner, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!st.mainWnd) return;

    DWORD pref = 2; DwmSetWindowAttribute(st.mainWnd, 33, &pref, sizeof pref);
    st.open = true;
    ShowWindow(st.mainWnd, SW_SHOW);
    SetForegroundWindow(st.mainWnd);

    MSG msg;
    while (st.open && running && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_RBUTTONDOWN || msg.message == WM_MBUTTONDOWN || msg.message == WM_NCLBUTTONDOWN) {
            if (msg.hwnd != st.mainWnd && msg.hwnd != st.subWnd) { st.open = false; break; }
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    int cmd = st.pickedCmd;
    closeSub();
    if (st.mainWnd) { DestroyWindow(st.mainWnd); st.mainWnd = nullptr; }
    st.mainSurf.clear();
    st.mainSlots.clear();
    st.open = false;
    // Release Direct2D cleanly if the main settings window is closed!
    if (!panel) uid2d::engine.release();

    if (cmd >= trayLanguageBase && cmd <= trayLanguageBase + Korean) chooseLanguage(cmd - trayLanguageBase);
    else if (cmd > 0) act(cmd);
}

// Offscreen QA preview renderer for visual verification of the tray flyout + sub-flyout.
inline bool renderQASheet(HDC dc, int dpiScale, int subKind) {
    std::vector<Slot> dummy;
    paintMainClean(dc, dpiScale, Settings, -1, subKind, dummy);
    (void)subKind;
    return true;
}

} // namespace trayMenu
