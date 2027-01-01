#pragma once
#include "fur-files.hpp"

// Fur Palette sub-view inside Style Atelier (x: 400..956).
// The left Hero Stage & 8 outfit switchers stay live so users can compare per-outfit coats instantly.
namespace furUI {
using P = FurPalette;
using S = FoxStyle;
FurFiles files;
bool open = false;
int sheetNo = 0;

inline int pages() { return 3 + int((files.items.size() + 5) / 6); }
inline int mode() { return opt.match ? opt.fur.mode : P::Gallery; }
inline Coat current() { return Coat::current(opt.activeStyle(), opt.outfit); }

inline const wchar_t* modeName(int n) {
    static const wchar_t* names[] = {L"默认配色", L"全部统一", L"逐套设置", L"跟随造型"};
    return tr(names[n]);
}

inline wstring label() {
    bool byLook = mode() == P::Defaults || (mode() == P::Separate && !opt.fur.slots[opt.outfit].set());
    if (mode() == P::Gallery || (byLook && opt.outfit == 0))
        return tailor::label(styles.current);
    auto value = current();
    for (const auto& c : candidates) if (c.value == value) return tr(c.name);
    for (const auto& c : files.items) if (c.coat == value) return c.name;
    return Coat::hex(value.fur);
}

inline void selectMode(int n) {
    if (n == P::Uniform && !opt.fur.slots[P::all].set()) opt.fur.slots[P::all] = current();
    opt.match = n != P::Gallery;
    if (opt.match) opt.fur.mode = n;
}

inline void apply(Coat c) {
    if (mode() != P::Uniform) selectMode(P::Separate);
    opt.fur.slots[mode() == P::Uniform ? P::all : opt.outfit] = c;
}

inline void reset() {
    if (mode() == P::Separate) opt.fur.slots[opt.outfit] = {};
    else {
        if (mode() == P::Uniform) opt.fur.slots[P::all] = {};
        selectMode(P::Defaults);
    }
}

inline int sheetFor(Coat c) {
    for (int i = 0; i < int(sizeof(candidates) / sizeof(*candidates)); i++)
        if (candidates[i].value == c) return i < 6 ? 0 : i < 11 ? 1 : 2;
    for (size_t i = 0; i < files.items.size(); i++)
        if (files.items[i].coat == c) return 3 + int(i / 6);
    return 0;
}

inline void enter() {
    files.load(); sheetNo = sheetFor(current()); open = true; page = 2; signatureAt = -10;
}

inline bool item(int n, Coat& coat, wstring& name) {
    if (n < 0 || n >= 6) return false;
    if (sheetNo < 3) {
        if (sheetNo && n == 5) return false;
        const auto& a = candidates[(sheetNo == 0 ? 0 : sheetNo == 1 ? 6 : 11) + n];
        name = tr(a.name); coat = a.value; return true;
    }
    size_t i = (sheetNo - 3) * 6 + n;
    if (i >= files.items.size()) return false;
    name = files.items[i].name; coat = files.items[i].coat; return true;
}

inline void draw(Canvas& c) {
    auto btn = [&](Box b, int id, const wstring& text, bool active = false, int ic = -1, uid2d::FontRole role = uid2d::FontSmall) {
        slots.push_back({b, id});
        c.button(b, text, active, over == id, dragging == id, true, ic, role);
    };

    // Mode 4-segment pill bar + Reset button (y: 166..200)
    int segW = (mode() != P::Defaults) ? 105 : 134;
    int segGap = 6;
    for (int i = 0; i < 4; ++i) {
        Box b{400 + i * (segW + segGap), 166, segW, 34};
        btn(b, 612 + i, modeName(i), i == mode(), -1, uid2d::FontCaption);
    }
    if (mode() != P::Defaults) {
        btn({846, 166, 110, 34}, 611, tr(mode() == P::Separate ? L"重置这套" : L"恢复默认"), false, uiicons::Reset, uid2d::FontCaption);
    }

    const wchar_t* hints[] = {
        L"选择下方颜色将启用逐套设置。要共用一种颜色，请选全部统一。",
        L"所有服装共用同一毛色和内耳。",
        L"在左侧切换服装，逐套选色，其他服装不变。",
        L"使用造型卡原色。选择候选色会切换到逐套设置。"
    };
    c.text(tr(hints[mode()]), {402, 204, 552, 24}, uid2d::FontCaption, th.textMuted, DT_LEFT);

    // Card 1: Swatch Book (y: 234..420)
    c.card({400, 234, 556, 186});
    const wchar_t* ranges[] = {L"经典候选", L"旧版发色", L"早期配色", L"我的色板"};
    c.text(tr(ranges[std::min(sheetNo, 3)]), {418, 244, 280, 28}, uid2d::FontSubhead, th.textPrimary, DT_LEFT);

    // Page stepper
    {
        Box prev{804, 244, 30, 28}, next{908, 244, 30, 28};
        slots.push_back({prev, 616});
        slots.push_back({next, 617});
        c.roundRect(float(prev.x), float(prev.y), float(prev.w), float(prev.h), 8.f,
                    dragging == 616 ? th.ctrlDown : over == 616 ? th.ctrlHover : th.ctrl, 1.f,
                    over == 616 ? th.borderStrong : th.border, 1.f);
        c.icon(float(prev.x) + 8.f, float(prev.y) + 7.f, uiicons::ChevronLeft, th.textSecondary, 14.f);

        c.text(std::to_wstring(sheetNo + 1) + L" / " + std::to_wstring(pages()),
               {836, 244, 70, 28}, uid2d::FontMono, th.textMuted, DT_CENTER);

        c.roundRect(float(next.x), float(next.y), float(next.w), float(next.h), 8.f,
                    dragging == 617 ? th.ctrlDown : over == 617 ? th.ctrlHover : th.ctrl, 1.f,
                    over == 617 ? th.borderStrong : th.border, 1.f);
        c.icon(float(next.x) + 8.f, float(next.y) + 7.f, uiicons::ChevronRight, th.textSecondary, 14.f);
    }

    Coat active = current();
    for (int i = 0; i < 6; ++i) {
        Coat tone; wstring name;
        if (!item(i, tone, name)) break;
        Box b{416 + (i % 3) * 178, 282 + (i / 3) * 64, 170, 56};
        int id = 620 + i;
        bool chosen = (tone == active);
        bool hot = (over == id), down = (dragging == id);
        slots.push_back({b, id});

        c.roundRect(float(b.x), float(b.y), float(b.w), float(b.h), 11.f,
                    chosen ? th.accentSoft : down ? th.ctrlDown : hot ? th.ctrlHover : th.cardInset,
                    1.f, chosen ? th.accent : hot ? th.borderStrong : th.borderSubtle, chosen ? 1.4f : 1.f);

        // Dual circular coat + inner-ear gem
        float cy = float(b.y) + float(b.h) * 0.5f;
        c.circle(float(b.x) + 25.f, cy - 2.f, 13.f, tone.fur, th.borderStrong, 1.f);
        c.circle(float(b.x) + 36.f, cy + 9.f, 6.5f, tone.ear, chosen ? th.accentSoft : th.cardInset, 1.2f);
        c.text(name, {b.x + 50, b.y + 8, b.w - 64, 21}, chosen ? uid2d::FontSmallBold : uid2d::FontSmall,
               chosen ? th.accentInk : th.textPrimary, DT_LEFT);
        c.text(Coat::hex(tone.fur), {b.x + 50, b.y + 29, b.w - 64, 19}, uid2d::FontMono, th.textMuted, DT_LEFT);
        if (chosen) {
            c.icon(float(b.x + b.w) - 18.f, float(b.y) + 8.f, uiicons::Check, th.accent, 12.f);
        }
    }

    // Card 2: Custom Color Pickers + Save .sucolor (y: 430..514)
    c.card({400, 430, 556, 84});
    c.text(tr(L"手动调色"), {418, 439, 260, 22}, uid2d::FontSmallBold, th.textSecondary, DT_LEFT);
    for (int i = 0; i < 2; ++i) {
        Box b{416 + 184 * i, 466, 176, 36};
        int id = 626 + i;
        uint32_t rgb = i ? active.ear : active.fur;
        bool hot = (over == id), down = (dragging == id);
        slots.push_back({b, id});
        c.roundRect(float(b.x), float(b.y), float(b.w), float(b.h), 9.f,
                    down ? th.ctrlDown : hot ? th.ctrlHover : th.cardInset, 1.f,
                    hot ? th.accent : th.border, 1.f);
        c.circle(float(b.x) + 19.f, float(b.y) + 18.f, 9.5f, rgb, th.borderStrong, 1.f);
        c.text(tr(i ? L"内耳" : L"毛色"), {b.x + 36, b.y, 62, b.h}, uid2d::FontSmall, th.textPrimary, DT_LEFT);
        c.text(Coat::hex(rgb), {b.x + 98, b.y, 68, b.h}, uid2d::FontMono, th.textMuted, DT_RIGHT);
    }
    btn({784, 466, 156, 36}, 628, tr(L"存为新色"), false, uiicons::Plus, uid2d::FontSmall);

    // Card 3: Extension Color Files (.sucolor) (y: 524..630)
    c.card({400, 524, 556, 106});
    c.text(wstring(tr(L"扩展色板")) + L"  ·  " + std::to_wstring(files.items.size()),
           {418, 536, 224, 34}, uid2d::FontSubhead, th.textPrimary, DT_LEFT);
    btn({648, 536, 154, 34}, 629, tr(L"打开色板文件夹"), false, uiicons::Folder, uid2d::FontCaption);
    btn({810, 536, 130, 34}, 630, tr(L"重新载入"), false, uiicons::Reset, uid2d::FontCaption);
    c.hline(418.f, 581.f, 520.f);
    c.text(tr(files.unavailable ? L"色板文件夹不可用"
              : files.skipped ? L"已跳过无效或超出数量上限的色板。"
              : L"将 .sucolor 文件放入文件夹，重新载入即可添加。"),
           {418, 588, 520, 32}, uid2d::FontCaption,
           (files.skipped || files.unavailable) ? th.danger : th.textMuted, DT_LEFT);
}

inline bool edit(bool ear) {
    auto c = current(); auto& v = ear ? c.ear : c.fur;
    static COLORREF custom[16] = {};
    CHOOSECOLORW pick{sizeof(pick)}; pick.hwndOwner = panel; pick.rgbResult = tailor::bgr(v);
    pick.Flags = CC_FULLOPEN | CC_RGBINIT; pick.lpCustColors = custom;
    if (!ChooseColorW(&pick) || tailor::bgr(pick.rgbResult) == v) return false;
    v = tailor::bgr(pick.rgbResult);
    if (mode() == P::Gallery) {
        if (!tailor::editable()) return false;
        styles.cards[styles.current].look.rgb[ear ? S::Ear : S::Fur] = v;
    } else {
        if (!ear) c.shadow = c.light = S::Automatic;
        apply(c);
    }
    return true;
}

inline void save() {
    struct alignas(4) Setup { DLGTEMPLATE dlg; WORD menu, cls, caption; } setup{};
    setup.dlg.style = WS_CAPTION | WS_POPUP | WS_SYSMENU | DS_MODALFRAME;
    wstring title = Coat::hex(current().fur);
    tailor::namingColor = true;
    auto result = DialogBoxIndirectParamW(GetModuleHandleW(nullptr), &setup.dlg, panel, tailor::nameProc, LPARAM(&title));
    tailor::namingColor = false;
    if (result != IDOK) return;
    if (!files.save(title, current())) {
        MessageBoxW(panel, tr(L"请换个新名字，并检查文件夹权限和色板数量。"), windowTitle.c_str(), MB_ICONWARNING);
        return;
    }
    files.load();
    for (size_t i = 0; i < files.items.size(); i++)
        if (files.items[i].name == title) sheetNo = 3 + int(i / 6);
}

inline bool command(int id) {
    if (id == 610) { open = false; return false; }
    if (id == 611) { reset(); sheetNo = sheetFor(current()); return true; }
    if (id >= 612 && id <= 615) { selectMode(id - 612); sheetNo = sheetFor(current()); return true; }
    if (id == 616 || id == 617) { sheetNo = (sheetNo + pages() + (id == 616 ? -1 : 1)) % pages(); return false; }
    if (id >= 620 && id < 626) {
        Coat c; wstring name;
        if (!item(id - 620, c, name)) return false;
        apply(c); return true;
    }
    if (id == 626 || id == 627) return edit(id == 627);
    if (id == 628) save();
    if (id == 629) {
        if (!FurFiles::directory(true) ||
            INT_PTR(ShellExecuteW(panel, L"open", FurFiles::folder().c_str(), nullptr, nullptr, SW_SHOWNORMAL)) <= 32)
            MessageBoxW(panel, tr(L"色板文件夹不可用"), windowTitle.c_str(), MB_ICONWARNING);
    }
    if (id == 630) { files.load(); sheetNo = files.items.empty() ? 0 : 3; }
    return false;
}
} // namespace furUI
