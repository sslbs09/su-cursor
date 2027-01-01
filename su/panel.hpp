// su-cursor Sussurro Atelier Settings UI.
// Logical coordinates (980 x 656 DIPs) are shared by Direct2D painting and hit testing.
namespace ui {
constexpr int width = uitokens::kWinW, height = uitokens::kWinH;
constexpr int viewX = uitokens::kViewX, viewY = uitokens::kViewY, viewSide = uitokens::kViewSide;
constexpr int railX = 576, railW = 240;

int page = 0, demo = 7, toyDemo = 0;
double signatureAt = -10;
bool bones = false, guide = false;
double demoStart = 0;

struct Slider { const wchar_t *title, *unit; int Options::*field; int lo, hi, step; };
const Slider sliders[] = {
    {L"狐狸大小", L" px", &Options::size,        32, 160, 4},
    {L"跟随距离", L"%",   &Options::distance,    32, 150, 5},
    {L"灵敏度",   L"%",   &Options::sensitivity, 50, 200, 5},
    {L"不透明度", L"%",   &Options::alpha,       20, 100, 5},
    {L"入睡时间", L" 秒", &Options::nap,          5, 600, 10}
};

int scale = 96, focus = -1, dragging = -1, over = -1, prevX = 0;
int hoverX = -1, hoverY = -1;
double angle = -.81;
bool turning = false;
Surface preview;

int z(int x) { return MulDiv(x, scale, 96); }
struct Box { int x, y, w, h; };

// Core controls array (IDs 0..27; preserves exact indices 0..26 for compatibility!)
// 0: Enable switch (header)         1: Pause/Resume button (header)
// 2,3,17,18,19,20,23,26: 8 Quick Outfit tiles (2x4 beneath 3D stage)
// 4..8: Follow page 5 sliders (Size, Distance, Sensitivity, Opacity, Nap)
// 9,10: Pointer mode segments (Follow, Focus ring)
// 11: Hide on typing  12: Fullscreen hide  13: Eco idle  14: Reset defaults
// 15: 3D Hero Stage viewport (click spin / drag orbit)
// 16: Quit button (bottom-left stage footer)
// 21: Quick Fur Palette link banner on Follow page
// 22: Shrink on run switch (Follow page)
// 24: Stage Coat Color pill (right of Runway button)
// 25: Global Language Picker pill (header)
// 27: Header Light/Dark Quick Theme Toggle pill
const Box controls[] = {
    {714,  12, 122, 32}, // 0  Enable switch
    {844,  12, 118, 32}, // 1  Pause/Resume
    { 18, 496,  80, 51}, // 2  Outfit 0: Cape
    {104, 496,  80, 51}, // 3  Outfit 1: Winter
    {418, 172, 520, 42}, // 4  Slider 0: Size
    {418, 216, 520, 42}, // 5  Slider 1: Distance
    {418, 260, 520, 42}, // 6  Slider 2: Sensitivity
    {418, 304, 520, 42}, // 7  Slider 3: Opacity
    {418, 348, 520, 42}, // 8  Slider 4: Nap
    {576, 418, 176, 32}, // 9  Pointer: Normal follow
    {758, 418, 180, 32}, // 10 Pointer: Focus ring
    {692, 466, 246, 36}, // 11 Hide on typing
    {418, 508, 246, 36}, // 12 Fullscreen hide
    {692, 508, 246, 36}, // 13 Eco idle
    {838, 122, 118, 32}, // 14 Reset defaults
    { 18, 104, 340,340}, // 15 3D Hero Portrait Stage
    {202, 616, 156, 28}, // 16 Quit Fox
    {190, 496,  80, 51}, // 17 Outfit 2: Swim
    {276, 496,  80, 51}, // 18 Outfit 3: Camo
    { 18, 553,  80, 51}, // 19 Outfit 4: Rescue
    {104, 553,  80, 51}, // 20 Outfit 5: Concert
    {418, 562, 520, 54}, // 21 Coat Color quick link banner
    {418, 466, 246, 36}, // 22 Shrink on run
    {190, 553,  80, 51}, // 23 Outfit 6: Noel (12/25)
    {204, 452, 154, 34}, // 24 Stage Fur Color pill
    {242,  12, 146, 32}, // 25 Global Language pill
    {276, 553,  80, 51}, // 26 Outfit 7: Qipao
    {614,  12,  92, 32}, // 27 Header Light/Dark toggle
};
constexpr int count = sizeof(controls) / sizeof(Box);

inline bool usable(int i) {
    return (i != 23 || opt.snowcap()) && !(parent && (i == 0 || i == 16)) && (opt.enabled || i != 1);
}

#include "runway.hpp"

inline int hit(int x, int y) {
    for (int i = 0; i < count; i++) {
        if ((page != 0 || runway.active()) && ((i >= 4 && i <= 14) || i == 21 || i == 22)) continue;
        Box b = controls[i];
        if (usable(i) && x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h) return i;
    }
    return -1;
}

inline RECT rect(Box b) { return {z(b.x), z(b.y), z(b.x + b.w), z(b.y + b.h)}; }

#include "preview.hpp"
#include "panel-paint.hpp"
Surface sheet;

inline void titleTheme() {
    if (!panel) return;
    static int lastLight = -1, lastOutfit = -1;
    int curOutfit = runway.active() ? runway.outfit() : opt.outfit;
    if (lastLight == opt.light && lastOutfit == curOutfit) return;
    lastLight = opt.light;
    lastOutfit = curOutfit;
    BOOL dark = !opt.light;
    DwmSetWindowAttribute(panel, 20, &dark, sizeof dark);
    palette(curOutfit);
    DwmSetWindowAttribute(panel, 35, &bg, sizeof bg);
    DwmSetWindowAttribute(panel, 36, &fg, sizeof fg);
}

#include "studio.hpp"
#include "noel-studio.hpp"
#include "language-picker.hpp"

// Floating HUD overlays drawn cleanly on top of the 3D live preview
inline void Canvas::drawOverlay() {
    if (!active) return;

    // 1. Dynamic-width floating orbit / action pill tucked cleanly at bottom-center of 3D stage
    {
        wstring caption = runway.active()
            ? tr(signatures[runway.outfit()][runway.variant])
            : turning ? tr(L"停止旋转") : tr(L"点击旋转 · 拖动查看");
        float iconSz = 12.f, gap = 6.f;
        float tw = uid2d::engine.measureWidth(caption, uid2d::FontCaption, languageId);
        int pillW = std::clamp(int(std::ceil(tw + iconSz + gap + 26.f)), 112, viewSide - 36);
        Box pill{viewX + (viewSide - pillW) / 2, viewY + viewSide - 34, pillW, 26};
        bool hot = (over == 15);
        roundRect(float(pill.x), float(pill.y), float(pill.w), float(pill.h), 13.f,
                  th.card, th.light ? 0.88f : 0.80f,
                  (turning || hot) ? th.accent : th.border, 1.f);
        float avail = float(pill.w) - 18.f;
        float textW = std::min(tw + 2.f, std::max(10.f, avail - iconSz - gap));
        float sx = float(pill.x) + (float(pill.w) - (iconSz + gap + textW)) * 0.5f;
        icon(sx, float(pill.y) + 7.f, uiicons::Spin, (turning || hot) ? th.accent : th.textMuted, iconSz);
        text(caption, {int(std::floor(sx + iconSz + gap)), pill.y, int(std::ceil(textW)) + 1, pill.h},
             uid2d::FontCaption, (turning || hot) ? th.accentInk : th.textSecondary, DT_LEFT);
    }

    // 2. Keyboard Focus Ring (smooth Direct2D rounded ring — works for both controls[] and slots!)
    if (focus >= 0) {
        if (focus < count) {
            focusRing(controls[focus], focus == 15 ? uitokens::kRadStage : uitokens::kRadCtrl);
        } else {
            for (const auto& s : slots) {
                if (s.id == focus) { focusRing(s.b, uitokens::kRadCtrl); break; }
            }
        }
    }

    // 3. Global Language Dropdown Popup (always rendered topmost over 3D preview & content!)
    localePicker::draw(*this);
}

inline void livePreview(HDC dc) {
    landscape.paint(dc, true);
    turntable.draw(dc);
    // Only bind D2D onto the compact 3D stage rect (never the entire 980x656 sheet!)
    // when drawing the floating stage orbit pill or open dropdown.
    if (localePicker::open() || focus >= 0) {
        Canvas c(dc);
        c.drawOverlay();
    } else if (uid2d::engine.ensure()) {
        uid2d::engine.ensureFormats(languageId);
        RECT vr = rect({viewX, viewY, viewSide, viewSide});
        if (SUCCEEDED(uid2d::engine.rt->BindDC(dc, &vr))) {
            auto* rt = uid2d::engine.rt;
            auto* fac = uid2d::engine.factory;
            auto* br = uid2d::engine.brush;
            auto* st = uid2d::engine.roundStroke;
            rt->BeginDraw();
            float s = scale / 96.f;
            rt->SetTransform(D2D1::Matrix3x2F::Translation(float(-viewX), float(-viewY)) * D2D1::Matrix3x2F::Scale(s, s));

            wstring caption = runway.active()
                ? tr(signatures[runway.outfit()][runway.variant])
                : turning ? tr(L"停止旋转") : tr(L"点击旋转 · 拖动查看");
            float iconSz = 12.f, gap = 6.f;
            float tw = uid2d::engine.measureWidth(caption, uid2d::FontCaption, languageId);
            int pillW = std::clamp(int(std::ceil(tw + iconSz + gap + 26.f)), 112, viewSide - 36);
            Box pill{viewX + (viewSide - pillW) / 2, viewY + viewSide - 34, pillW, 26};
            bool hot = (over == 15);
            br->SetColor(uid2d::argb(th.card, th.light ? 0.88f : 0.80f));
            rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(float(pill.x), float(pill.y), float(pill.x + pill.w), float(pill.y + pill.h)), 13.f, 13.f), br);
            br->SetColor(uid2d::argb((turning || hot) ? th.accent : th.border, 1.f));
            rt->DrawRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(float(pill.x) + 0.5f, float(pill.y) + 0.5f, float(pill.x + pill.w) - 0.5f, float(pill.y + pill.h) - 0.5f), 12.5f, 12.5f), br, 1.f);
            float avail = float(pill.w) - 18.f;
            float textW = std::min(tw + 2.f, std::max(10.f, avail - iconSz - gap));
            float sx = float(pill.x) + (float(pill.w) - (iconSz + gap + textW)) * 0.5f;
            uiicons::draw(rt, fac, br, st, sx, float(pill.y) + 7.f, iconSz, uiicons::Spin, (turning || hot) ? th.accent : th.textMuted);
            if (auto* fmt = uid2d::engine.formats[uid2d::FontCaption]) {
                fmt->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
                br->SetColor(uid2d::argb((turning || hot) ? th.accentInk : th.textSecondary, 1.f));
                rt->DrawText(caption.c_str(), UINT32(caption.size()), fmt,
                    D2D1::RectF(std::floor(sx + iconSz + gap), float(pill.y), std::floor(sx + iconSz + gap) + std::ceil(textW) + 1.f, float(pill.y + pill.h)),
                    br, D2D1_DRAW_TEXT_OPTIONS_CLIP);
            }
            uid2d::engine.end();
        }
    }
}

inline void Canvas::draw() {
    palette(runway.active() ? runway.outfit() : opt.outfit);
    if (!begin()) return;

    // 1. Window base canvas & structural columns
    fillRect(0.f, 0.f, float(width), float(height), th.winBg);
    fillRect(0.f, float(uitokens::kHeaderH), float(uitokens::kStageColW), float(height - uitokens::kHeaderH), th.stageWell);
    fillRect(0.f, 0.f, float(width), float(uitokens::kHeaderH), th.headerBg);
    hline(0.f, float(uitokens::kHeaderH - 1), float(width), th.borderSubtle);
    fillRect(float(uitokens::kStageColW), float(uitokens::kHeaderH), 1.f, float(height - uitokens::kHeaderH), th.borderSubtle);

    // 2. Global Top Header Bar: Brand, Global Language Pill, Theme Toggle, Enable, Pause
    brandHeader();
    localePicker::badge(*this);

    // Theme Quick-Switch Pill (controls[27])
    button(controls[27],
           opt.light ? localText(L"浅色", L"Light", L"ライト", L"Clair", L"Claro", L"라이트")
                     : localText(L"深色", L"Dark", L"ダーク", L"Sombre", L"Oscuro", L"다크"),
           false, over == 27, dragging == 27, true,
           opt.light ? uiicons::Sun : uiicons::Moon, uid2d::FontCaption, false, 10.f);

    // Master Enable Switch (controls[0])
    if (parent) {
        roundRect(float(controls[0].x), float(controls[0].y), float(controls[0].w), float(controls[0].h), 10.f,
                  th.medicSoft, 1.f, th.medic, 0.9f);
        text(tr(L"由桌宠管理"), controls[0], uid2d::FontCaption, th.medicInk, DT_CENTER);
    } else {
        roundRect(float(controls[0].x), float(controls[0].y), float(controls[0].w), float(controls[0].h), 10.f,
                  over == 0 ? th.ctrlHover : th.ctrl, 1.f, over == 0 ? th.borderStrong : th.border, 1.f);
        pillSwitch({controls[0].x + 10, controls[0].y, controls[0].w - 18, controls[0].h},
                   opt.enabled ? tr(L"已启用") : tr(L"已关闭"), opt.enabled != 0,
                   over == 0, dragging == 0, 0, true, uid2d::FontCaption, true);
    }

    // Pause / Resume Button (controls[1])
    button(controls[1], tr(paused ? L"继续跟随" : L"立即暂停"),
           paused, over == 1, dragging == 1, usable(1),
           paused ? uiicons::Play : uiicons::Pause, uid2d::FontCaption, false, 10.f);

    // 3. Left Hero Showcase Column: Nameplate, Stage, Quick Outfits, Footer
    {
        const int activeCoat = runway.outfit();
        wstring charName = localText(L"苏苏洛", L"Sussurro", L"ススーロ", L"Sussurro", L"Sussurro", L"수수로");
        float nameW = std::min(160.f, uid2d::engine.measureWidth(charName, uid2d::FontSubhead, languageId));
        text(charName, {18, 66, int(std::ceil(nameW)) + 4, 28}, uid2d::FontSubhead, th.textPrimary, DT_LEFT);
        // Live status indicator dot hugging the character name cleanly
        uint32_t statusDot = !opt.enabled ? th.textDisabled : paused ? th.gold : th.success;
        float dotX = 28.f + nameW;
        circle(dotX, 80.f, 5.5f, statusDot, 0xFFFFFFFFu, 0.f, 0.22f);
        circle(dotX, 80.f, 3.2f, statusDot);

        // Right Outfit Pill Badge
        wstring outfitLabel = (activeCoat == festival::christmas)
            ? localText(L"圣诞夜诊", L"Night rounds", L"聖夜の往診", L"Nuit de Noël", L"Nochebuena", L"성탄 왕진")
            : tr(outfits[activeCoat]);
        if (!runway.active() && packs::current.data) outfitLabel = packs::current.name;
        if (runway.active()) outfitLabel = L"✦ " + outfitLabel;
        roundRect(222.f, 68.f, 136.f, 24.f, 12.f, th.accentSoft, 1.f, th.accent, 0.9f);
        text(outfitLabel, {226, 68, 128, 24}, uid2d::FontCaption, th.accentInk, DT_CENTER);
    }

    // Stage quick outfit tiles & coat button
    wardrobeCards(*this);

    // Stage Footer: subtle divider + Neatb credit + Quit button (controls[16])
    hline(18.f, 610.f, 340.f, th.borderSubtle);
    text(localText(L"su-cursor · 作者 Neatb", L"su-cursor · by Neatb", L"su-cursor · 作者 Neatb",
                   L"su-cursor · par Neatb", L"su-cursor · por Neatb", L"su-cursor · 제작 Neatb"),
         {18, 616, 176, 28}, uid2d::FontCaption, th.textMuted, DT_LEFT);
    if (!parent) {
        button(controls[16], tr(L"退出随行小狐狸"), false, over == 16, dragging == 16,
               true, uiicons::Quit, uid2d::FontCaption, true, 8.f);
    } else {
        text(tr(L"由桌宠管理"), controls[16], uid2d::FontCaption, th.textMuted, DT_RIGHT);
    }

    // 4. Right Workspace Navigation & Pages
    pages(*this);

    // 5. Page 0: Follow & Display (Default Landing Tab)
    if (page == 0 && !runway.active()) {
        text(localText(L"跟随与显示", L"Follow & display", L"追従と表示", L"Suivi & affichage", L"Seguimiento", L"따라오기와 표시"),
             {400, 122, 240, 32}, uid2d::FontTitle, th.textPrimary, DT_LEFT);

        if (opt.failed) {
            text(tr(L"配置保存失败，请检查写入权限"), {590, 126, 240, 26}, uid2d::FontCaption, th.danger, DT_RIGHT);
        } else {
            wstring savedTxt = tr(L"设置自动保存");
            float sw = std::min(198.f, uid2d::engine.measureWidth(savedTxt, uid2d::FontCaption, languageId) + 2.f);
            float tx = 828.f - sw;
            icon(tx - 17.f, 132.f, uiicons::Check, th.success, 13.f);
            text(savedTxt, {int(std::floor(tx)), 125, int(std::ceil(sw)) + 2, 26}, uid2d::FontCaption, th.textMuted, DT_LEFT);
        }
        button(controls[14], tr(L"恢复默认设置"), false, over == 14, dragging == 14,
               true, uiicons::Reset, uid2d::FontCaption);

        // Card 1: 5 Precision Sliders (y: 162..396, h=234)
        card({400, 162, 556, 234});
        const int sliderIcons[5] = {
            uiicons::SliderSize, uiicons::SliderDistance, uiicons::SliderSpeed,
            uiicons::SliderOpacity, uiicons::SliderNap
        };
        for (int i = 0; i < 5; ++i) {
            const auto& s = sliders[i];
            Box b = controls[4 + i];
            int v = opt.*s.field;
            bool hot = (over == 4 + i || dragging == 4 + i);
            if (i) hline(418.f, float(b.y - 1), 520.f);
            icon(float(b.x), float(b.y) + 13.f, sliderIcons[i], hot ? th.accent : th.textMuted, 16.f);
            text(tr(s.title), {b.x + 26, b.y, 128, b.h}, uid2d::FontBody, hot ? th.textPrimary : th.textSecondary, DT_LEFT);
            float frac = float(v - s.lo) / float(s.hi - s.lo);
            slider(float(railX), float(b.y) + 21.f, float(railW), frac, hot, dragging == 4 + i);

            // Fine stepper minus / readout / plus (right side of row)
            int rx = 830;
            Box mBox{rx, b.y + 9, 24, 24}, pBox{rx + 84, b.y + 9, 24, 24};
            bool hotM = hot && hoverX >= mBox.x && hoverX < mBox.x + mBox.w && hoverY >= mBox.y && hoverY < mBox.y + mBox.h;
            bool hotP = hot && hoverX >= pBox.x && hoverX < pBox.x + pBox.w && hoverY >= pBox.y && hoverY < pBox.y + pBox.h;
            roundRect(float(mBox.x), float(mBox.y), float(mBox.w), float(mBox.h), 6.f,
                      hotM ? th.ctrlHover : th.cardInset, 1.f, hotM ? th.borderStrong : th.borderSubtle, 0.9f);
            icon(float(mBox.x) + 6.f, float(mBox.y) + 6.f, uiicons::Minus, v > s.lo ? th.textSecondary : th.textDisabled, 12.f);

            text(std::to_wstring(v) + tr(s.unit), {rx + 25, b.y, 58, b.h}, uid2d::FontMono,
                 hot ? th.accentInk : th.textPrimary, DT_CENTER);

            roundRect(float(pBox.x), float(pBox.y), float(pBox.w), float(pBox.h), 6.f,
                      hotP ? th.ctrlHover : th.cardInset, 1.f, hotP ? th.borderStrong : th.borderSubtle, 0.9f);
            icon(float(pBox.x) + 6.f, float(pBox.y) + 6.f, uiicons::Plus, v < s.hi ? th.textSecondary : th.textDisabled, 12.f);
        }

        // Card 2: Pointer Mode, Smart Behavior Switches & Quick Coat Link (y: 406..630, h=224)
        card({400, 406, 556, 224});
        text(tr(L"显示模式"), {418, 418, 150, 32}, uid2d::FontBody, th.textPrimary, DT_LEFT);
        for (int i = 9; i <= 10; ++i) {
            button(controls[i], tr(i == 9 ? L"普通跟随" : L"沉浸 · 定位环"),
                   opt.dot == (i - 9), over == i, dragging == i, true, -1, uid2d::FontSmall);
        }

        hline(418.f, 459.f, 520.f);

        // Clean 2x2 Behavior Switches
        pillSwitch(controls[22], localText(L"奔跑缩小", L"Shrink on run", L"走ると縮小", L"Réduire en course", L"Reducir al correr", L"달릴 때 축소"),
                   opt.runScale != 0, over == 22, dragging == 22, 22, true, uid2d::FontBody);
        pillSwitch(controls[11], tr(L"打字时隐藏"), opt.typing != 0, over == 11, dragging == 11, 11, true, uid2d::FontBody);
        pillSwitch(controls[12], tr(L"全屏时隐藏"), opt.full != 0, over == 12, dragging == 12, 12, true, uid2d::FontBody);
        pillSwitch(controls[13], tr(L"节能待机"), opt.eco != 0, over == 13, dragging == 13, 13, true, uid2d::FontBody);

        hline(418.f, 553.f, 520.f);

        // Quick Coat Color Banner (controls[21])
        {
            Box b = controls[21];
            bool hot = (over == 21), down = (dragging == 21);
            auto st = opt.activeStyle();
            roundRect(float(b.x), float(b.y), float(b.w), float(b.h), 11.f,
                      down ? th.ctrlDown : hot ? th.ctrlHover : th.cardInset, 1.f,
                      hot ? th.accent : th.borderSubtle, 1.f);
            float cy = float(b.y) + float(b.h) * 0.5f;
            circle(float(b.x) + 24.f, cy - 2.f, 11.f, st.rgb[FoxStyle::Fur], th.borderStrong, 1.1f);
            circle(float(b.x) + 34.f, cy + 7.f, 6.f, st.rgb[FoxStyle::Ear], th.borderStrong, 1.1f);
            text(wstring(tr(L"毛色方案")) + L"  ·  " + furUI::label(),
                 {b.x + 52, b.y + 6, 330, 22}, uid2d::FontSmallBold, th.textPrimary, DT_LEFT);
            text(furUI::modeName(furUI::mode()), {b.x + 52, b.y + 27, 330, 19}, uid2d::FontCaption, th.textMuted, DT_LEFT);
            text(localText(L"自定义 ›", L"Customize ›", L"変更 ›", L"Modifier ›", L"Editar ›", L"꾸미기 ›"),
                 {b.x + b.w - 116, b.y, 102, b.h}, uid2d::FontSmallBold, hot ? th.accent : th.accentInk, DT_RIGHT);
        }
    }

    // End Pass 1 before blitting the 3D Studio Backdrop & Real 3D Fox
    end();

    // Pass 2: Blit cached Studio Backdrop + Composite real 3D Sussurro Fox
    landscape.paint(dc, false);
    turntable.draw(dc);

    // Pass 3: Floating Stage Pill, Keyboard Focus Ring & Topmost Language Dropdown
    if (begin()) {
        drawOverlay();
        end();
    }
}

inline void change(int i, int x, int key = 0) {
    if (i < 0 || !usable(i)) return;
    if (runway.active() && ((i >= 2 && i <= 3) || (i >= 17 && i <= 20) || i == 23 || i == 26)) {
        runway.pick(i == 26 ? 7 : i == 23 ? 6 : i >= 17 ? i - 15 : i - 2, runway.variant, now());
        commitLayout();
        return;
    }
    if (runway.active()) { runway.stop(); refreshUI(); }
    if (i >= 4 && i <= 8) {
        const auto& s = sliders[i - 4];
        int& v = opt.*s.field;
        if (key) {
            v = std::clamp(v + key, s.lo, s.hi);
        } else if (x >= 830 && x < 854) {
            v = std::clamp(v - s.step, s.lo, s.hi);
        } else if (x >= 914 && x < 938) {
            v = std::clamp(v + s.step, s.lo, s.hi);
        } else if (x >= railX - 16 && x <= railX + railW + 16) {
            v = std::clamp(s.lo + MulDiv(x - railX, s.hi - s.lo, railW), s.lo, s.hi);
        } else {
            return;
        }
        refreshUI(); dirty = true; saveAt = now() + .22; wake = true;
        return;
    }
    switch (i) {
    case 0: act(Toggle); return;
    case 1: act(paused ? Resume : Pause); return;
    case 2: case 3: case 17: case 18: case 19: case 20:
        act(FirstOutfit + (i >= 17 ? i - 15 : i - 2)); return;
    case 9: case 10: opt.dot = i - 9; break;
    case 11: opt.typing ^= 1; break;
    case 12: opt.full ^= 1; break;
    case 13: opt.eco ^= 1; break;
    case 14: {
        if (packs::current.data) packs::select({});
        int language = opt.language; toyDemo = 0; opt = Options{}; opt.localDay(); opt.language = language;
        titleTheme();
#ifdef FOX_GPU
        gpuFailed = !compositionLayer;
#endif
        initLanguage(); effects.load(L""); artReady = true; styles.current = 0; styles.changed = true;
        life = Life{}; toys.reset(); paused = false; angle = -.81; turning = false; announcePause();
        break;
    }
    case localePicker::button: localePicker::toggle(); return;
    case 23: act(FirstOutfit + festival::christmas); return;
    case 26: act(LastOutfit); return;
    case 24: if (furUI::open) { studio(610, 0, 0); return; } [[fallthrough]];
    case 21: studio(609, 0, 0); return;
    case 22: opt.runScale ^= 1; break;
    case 15: turning = !turning; refreshUI(); return;
    case 16: act(Quit); return;
    case 27: opt.light ^= 1; titleTheme(); break;
    }
    reconfigure(); refreshTray();
}

inline void place(HWND h, RECT work, int newDpi, int left = -1, int top = -1) {
    scale = std::min({newDpi, MulDiv(work.right - work.left - 24, 96, width), MulDiv(work.bottom - work.top - 64, 96, height)});
    RECT b = rect({0, 0, width, height});
    AdjustWindowRectExForDpi(&b, GetWindowLongW(h, GWL_STYLE), FALSE, 0, newDpi);
    int w = b.right - b.left, k = b.bottom - b.top;
    if (left == -1) { left = (work.left + work.right - w) / 2; top = (work.top + work.bottom - k) / 2; }
    SetWindowPos(h, nullptr,
        std::clamp(left, int(work.left), int(work.right) - w),
        std::clamp(top, int(work.top), int(work.bottom) - k),
        w, k, SWP_NOZORDER | SWP_NOACTIVATE);
}

inline LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    int x = MulDiv(GET_X_LPARAM(lp), 96, scale), y = MulDiv(GET_Y_LPARAM(lp), 96, scale);
    static bool moved;
    switch (msg) {
    case WM_ERASEBKGND: return 1;
    case WM_PRINTCLIENT: if (wp) { Canvas((HDC)wp, false).draw(); return 0; } break;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps);
        if (sheet.fit(z(width), z(height))) {
            RECT view = rect({viewX, viewY, viewSide, viewSide});
            RECT patch = ps.rcPaint;
            if (EqualRect(&view, &patch) && !localePicker::open()) livePreview(sheet.dc);
            else Canvas(sheet.dc, false).draw();
            BitBlt(dc, patch.left, patch.top, patch.right - patch.left, patch.bottom - patch.top,
                   sheet.dc, patch.left, patch.top, SRCCOPY);
        } else {
            Canvas(dc, false).draw();
        }
        EndPaint(h, &ps);
        return 0;
    }
    case WM_DPICHANGED: {
        RECT b = *(RECT*)lp; MONITORINFO info{sizeof(info)};
        GetMonitorInfoW(MonitorFromRect(&b, MONITOR_DEFAULTTONEAREST), &info);
        place(h, info.rcWork, HIWORD(wp), b.left, b.top);
        return 0;
    }
    case WM_TIMER:
        if (!IsIconic(h) && !locked && !suspended) {
            if (runway.update(now())) { titleTheme(); refreshUI(); return 0; }
            if (turning && !runway.active()) angle += .033;
            if (motionUI.step(now())) {
                refreshUI();
            } else {
                auto r = rect({viewX, viewY, viewSide, viewSide});
                InvalidateRect(h, &r, FALSE);
            }
        }
        return 0;
    case WM_KILLFOCUS: case WM_CANCELMODE:
        if (localePicker::open()) localePicker::close();
        break;
    case WM_MOUSEMOVE: {
        hoverX = x; hoverY = y;
        if (localePicker::open()) {
            int row = localePicker::index(x, y);
            if (row != localePicker::hoverRow) {
                localePicker::hoverRow = row; refreshUI();
                TRACKMOUSEEVENT e{sizeof(e), TME_LEAVE, h, 0}; TrackMouseEvent(&e);
            }
            SetCursor(LoadCursorW(nullptr, row >= 0 ? IDC_HAND : IDC_ARROW));
            return 0;
        }
        int next = hit(x, y);
        if (next < 0) next = appHit(x, y);
        bool needPaint = (next != over) || (page == 2 && !furUI::open && next == 600) || (next >= 4 && next <= 8);
        if (next != over) {
            over = next;
            TRACKMOUSEEVENT e{sizeof(e), TME_LEAVE, h, 0}; TrackMouseEvent(&e);
        }
        if (needPaint) refreshUI();
        if (over >= 0) SetCursor(LoadCursorW(nullptr, IDC_HAND));
        if (dragging >= 4 && dragging <= 8 && x >= railX - 24 && x <= railX + railW + 24) change(dragging, x);
        if (dragging == 508) gainAt(x);
        if (dragging == 521) toySizeAt(x);
        if (dragging == 600 && adjust >= 0 && styleSlide(adjust, x)) {
            cache.clear(); tracking.reset(); dirty = true; saveAt = now() + .3; wake = true; refreshUI();
        }
        if (dragging == 15 && abs(x - prevX) > 1) {
            angle += (x - prevX) * .023; prevX = x; turning = false; moved = true; refreshUI();
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        hoverX = hoverY = -1; localePicker::hoverRow = over = -1; refreshUI(); return 0;
    case WM_LBUTTONDOWN:
        hoverX = x; hoverY = y;
        if (localePicker::open()) {
            localePicker::down = localePicker::index(x, y);
            if (localePicker::down < 0) localePicker::close();
            else SetCapture(h);
            return 0;
        }
        focus = -1;
        dragging = appHit(x, y);
        if (dragging < 0) dragging = hit(x, y);
        if (runway.active() && dragging == 15) { runway.stop(); refreshUI(); }
        adjust = dragging == 600 ? styleSlideAt(x, y) : -1;
        moved = false; prevX = x;
        if (dragging >= 0) { SetCapture(h); refreshUI(); }
        if (dragging == 521) toySizeAt(x);
        if (dragging == 508) gainAt(x);
        if (dragging >= 4 && dragging <= 8) {
            // Instant track drag only when pressing on slider rail; steppers activate cleanly on click-up
            if (x >= railX - 16 && x <= railX + railW + 16) change(dragging, x);
        }
        return 0;
    case WM_LBUTTONUP: {
        hoverX = x; hoverY = y;
        if (localePicker::open()) {
            int row = localePicker::index(x, y), pressed = localePicker::down;
            ReleaseCapture();
            if (row >= 0 && row == pressed) localePicker::choose(row);
            else localePicker::close();
            return 0;
        }
        int i = dragging; dragging = -1; ReleaseCapture();
        if (i >= 200) {
            if (i == 600 && adjust >= 0) { styleSlide(adjust, x); configureStudio(); }
            else if (i == appHit(x, y)) studio(i, x, y);
            else refreshUI();
        } else if (i >= 0 && i == hit(x, y) && !moved) {
            if (i >= 4 && i <= 8) {
                if ((x >= 830 && x < 854) || (x >= 914 && x < 938)) change(i, x);
                else refreshUI();
            } else {
                change(i, x);
            }
        } else {
            refreshUI();
        }
        return 0;
    }
    case WM_CAPTURECHANGED: localePicker::down = dragging = -1; refreshUI(); return 0;
    case WM_KEYDOWN:
        if (dragging < 0 && localePicker::key(wp)) return 0;
        if ((wp == VK_F5 || (wp == VK_ESCAPE && runway.active())) && dragging < 0) {
            if (!(lp & (1L << 30))) studio(Runway::command, 0, 0);
            return 0;
        }
        if (wp >= VK_F1 && wp <= VK_F4) { studio(800 + int(wp - VK_F1), 0, 0); return 0; }
        if (wp >= VK_F6 && wp <= VK_F9 && dragging < 0) {
            if (!(lp & (1L << 30))) {
                if (wp == VK_F8) studio(804, 0, 0);
                else if (wp == VK_F9) act(packs::openHelp);
                else act(wp == VK_F6 ? packs::openLibrary : packs::openUpdate);
            }
            return 0;
        }
        if (wp == VK_ESCAPE && furUI::open) { studio(610, 0, 0); return 0; }
        if (wp == VK_ESCAPE && guide && page == 1) { studio(540, 0, 0); return 0; }
        if (wp == VK_ESCAPE && !(lp & (1L << 30))) { PostMessageW(h, WM_CLOSE, 0, 0); return 0; }
        if (wp == VK_TAB) {
            // Unified keyboard tab order covering header, stage, quick outfits, nav tabs, and active page controls!
            std::vector<int> ring;
            const int headerAndStage[] = {localePicker::button, 27, 0, 1, 15, Runway::command, 24, 2, 3, 17, 18, 19, 20, 23, 26, 16};
            for (int cid : headerAndStage) {
                if (cid >= count || usable(cid)) ring.push_back(cid);
            }
            if (page == 0 && !runway.active()) {
                const int p0[] = {800, 804, 801, 802, 803, 14, 4, 5, 6, 7, 8, 9, 10, 22, 11, 12, 13, 21};
                for (int cid : p0) if (cid >= count || usable(cid)) ring.push_back(cid);
            } else {
                for (const auto& s : slots) {
                    if (s.id != Runway::command && std::find(ring.begin(), ring.end(), s.id) == ring.end())
                        ring.push_back(s.id);
                }
            }
            if (!ring.empty()) {
                bool back = (GetKeyState(VK_SHIFT) < 0);
                int n = int(ring.size());
                int at = 0;
                while (at < n && ring[at] != focus) ++at;
                if (at == n) at = back ? 0 : n - 1;
                at = (at + n + (back ? -1 : 1)) % n;
                focus = ring[at];
                refreshUI();
            }
            return 0;
        }
        if (focus >= 4 && focus <= 8 && (wp == VK_LEFT || wp == VK_RIGHT)) {
            int step = sliders[focus - 4].step;
            change(focus, 0, wp == VK_LEFT ? -step : step);
            return 0;
        }
        if ((wp == VK_SPACE || wp == VK_RETURN) && focus >= 0) {
            if (focus < count) change(focus, 0);
            else {
                for (const auto& s : slots) {
                    if (s.id == focus) { studio(focus, s.b.x + s.b.w / 2, s.b.y + s.b.h / 2); break; }
                }
            }
            return 0;
        }
        return 0;
    case WM_CLOSE: DestroyWindow(h); return 0;
    case WM_DESTROY:
        runway.stop();
        localePicker::close();
        KillTimer(h, 1);
        turntable.stop();
        panel = nullptr;
        sheet.clear();
        landscape.clear();
        typography.clear();
        preview.clear();
        motionUI.reset();
        uid2d::engine.release(); // Release D2D/DWrite & unload DLLs cleanly when panel closes!
        turning = false;
        over = focus = dragging = -1;
        hoverX = hoverY = -1;
        if (dirty) { saveAt = now(); profileWriter.submit(); }
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}
} // namespace ui

inline void refreshUI() {
    if (panel) {
        ui::titleTheme();
        InvalidateRect(panel, nullptr, FALSE);
    }
}

inline void showSettings() {
    if (!panel) {
        POINT p; GetCursorPos(&p);
        auto m = MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST);
        MONITORINFO info{sizeof(info)}; GetMonitorInfoW(m, &info);
        UINT dx = 96, dy = 96; GetDpiForMonitor(m, MDT_EFFECTIVE_DPI, &dx, &dy);
        panel = make(L"SuCursorSettings", windowTitle.c_str(), ui::proc, 0, WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX);
        if (!panel) return;
        // Enable Windows 11 rounded corners when available (silently ignored on Win10).
        DWORD pref = 2; // DWMWCP_ROUND
        DwmSetWindowAttribute(panel, 33, &pref, sizeof pref);
        ImmAssociateContextEx(panel, nullptr, 0);
        ui::place(panel, info.rcWork, dx);
        ui::demoStart = now();
        SetTimer(panel, 1, 33, nullptr);
        ui::titleTheme();
    }
    ShowWindow(panel, SW_RESTORE);
    SetForegroundWindow(panel);
}
