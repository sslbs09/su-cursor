#pragma once
#include "sussurro-mark.hpp"

// Shared palette/theme bridge + Direct2D/DirectWrite Canvas primitives.
// Included inside namespace ui in panel.hpp.
uitokens::Theme th;
uitokens::MicroMotion motionUI;

// Legacy COLORREF globals kept for titleTheme() DWM integration.
COLORREF bg, fg;

inline void palette(int outfitIdx = -1) {
    int idx = outfitIdx >= 0 ? outfitIdx : opt.outfit;
    th = uitokens::buildTheme(opt.light != 0, idx);
    bg = uid2d::toColorRef(th.headerBg);
    fg = uid2d::toColorRef(th.textPrimary);
}

struct FontBook {
    void clear() { uid2d::engine.clearFormats(); }
    void init() { uid2d::engine.ensureFormats(languageId); }
} typography;

struct Canvas {
    HDC dc = nullptr;
    bool active = false;

    Canvas(HDC target, bool autoBegin = true) : dc(target) {
        palette(runway.active() ? runway.outfit() : opt.outfit);
        if (autoBegin) begin();
    }

    ~Canvas() { end(); }

    bool begin() {
        if (active) return true;
        active = uid2d::engine.begin(dc, z(width), z(height), scale, languageId);
        return active;
    }

    void end() {
        if (!active) return;
        uid2d::engine.end();
        active = false;
    }

    ID2D1DCRenderTarget* rt() const { return uid2d::engine.rt; }
    ID2D1Factory* fac() const { return uid2d::engine.factory; }
    ID2D1SolidColorBrush* br() const { return uid2d::engine.brush; }
    ID2D1StrokeStyle* st() const { return uid2d::engine.roundStroke; }

    void fillRect(float x, float y, float w, float h, uint32_t hex, float alpha = 1.f) {
        if (!active || w <= 0 || h <= 0) return;
        br()->SetColor(uid2d::argb(hex, alpha));
        rt()->FillRectangle(D2D1::RectF(x, y, x + w, y + h), br());
    }

    void roundRect(float x, float y, float w, float h, float r,
                   uint32_t fillHex, float fillAlpha = 1.f,
                   uint32_t strokeHex = 0xFFFFFFFFu, float strokeW = 1.f, float strokeAlpha = 1.f) {
        if (!active || w <= 0 || h <= 0) return;
        float rad = std::min({r, w * 0.5f, h * 0.5f});
        if (fillAlpha > 0.f && fillHex != 0xFFFFFFFFu) {
            br()->SetColor(uid2d::argb(fillHex, fillAlpha));
            if (rad <= 0.1f) rt()->FillRectangle(D2D1::RectF(x, y, x + w, y + h), br());
            else rt()->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x, y, x + w, y + h), rad, rad), br());
        }
        if (strokeHex != 0xFFFFFFFFu && strokeW > 0.f && strokeAlpha > 0.f) {
            float half = strokeW * 0.5f;
            br()->SetColor(uid2d::argb(strokeHex, strokeAlpha));
            D2D1_RECT_F sr = D2D1::RectF(x + half, y + half, x + w - half, y + h - half);
            if (rad <= 0.1f) rt()->DrawRectangle(sr, br(), strokeW);
            else rt()->DrawRoundedRectangle(D2D1::RoundedRect(sr, std::max(0.f, rad - half), std::max(0.f, rad - half)), br(), strokeW);
        }
    }

    void box(Box b, uint32_t fillHex, float radius = 0.f, uint32_t strokeHex = 0xFFFFFFFFu, float strokeW = 1.f) {
        roundRect(float(b.x), float(b.y), float(b.w), float(b.h), radius, fillHex, 1.f, strokeHex, strokeW, 1.f);
    }

    void hline(float x, float y, float w, uint32_t hex = 0xFFFFFFFFu, float alpha = 1.f) {
        if (!active) return;
        uint32_t c = hex == 0xFFFFFFFFu ? th.borderSubtle : hex;
        br()->SetColor(uid2d::argb(c, alpha));
        rt()->FillRectangle(D2D1::RectF(x, y, x + w, y + 1.f), br());
    }

    void circle(float cx, float cy, float r, uint32_t fillHex, uint32_t strokeHex = 0xFFFFFFFFu, float strokeW = 1.f, float alpha = 1.f) {
        if (!active || r <= 0.f) return;
        D2D1_ELLIPSE e = D2D1::Ellipse(D2D1::Point2F(cx, cy), r, r);
        if (fillHex != 0xFFFFFFFFu) {
            br()->SetColor(uid2d::argb(fillHex, alpha));
            rt()->FillEllipse(e, br());
        }
        if (strokeHex != 0xFFFFFFFFu && strokeW > 0.f) {
            br()->SetColor(uid2d::argb(strokeHex, alpha));
            rt()->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), r - strokeW * 0.5f, r - strokeW * 0.5f), br(), strokeW);
        }
    }

    void card(Box b, float radius = uitokens::kRadCard) {
        if (!active) return;
        // Soft subtle elevation shadow beneath card
        roundRect(float(b.x), float(b.y) + (th.light ? 2.f : 2.5f), float(b.w), float(b.h), radius,
                  th.shadow, th.light ? 0.12f : 0.34f);
        roundRect(float(b.x), float(b.y), float(b.w), float(b.h), radius,
                  th.card, 1.f, th.borderSubtle, 1.f, 1.f);
    }

    void icon(float x, float y, int kind, uint32_t hex, float size = 16.f, float alpha = 1.f) {
        if (!active) return;
        uiicons::draw(rt(), fac(), br(), st(), x, y, size, kind, hex, alpha);
    }

    void text(const wstring& s, Box b, uid2d::FontRole role = uid2d::FontBody,
              uint32_t hex = 0xFFFFFFFFu, UINT align = DT_LEFT, float alpha = 1.f) {
        if (!active || s.empty() || b.w <= 0 || b.h <= 0) return;
        auto* fmt = uid2d::engine.formats[role];
        if (!fmt) return;
        uint32_t ink = hex == 0xFFFFFFFFu ? th.textPrimary : hex;

#ifdef FOX_QA_LAYOUT
        {
            float measured = uid2d::engine.measureWidth(s, role, languageId);
            if (measured > float(b.w) + 1.5f) {
                char buf[1024]{};
                WideCharToMultiByte(CP_UTF8, 0, s.c_str(), -1, buf, sizeof(buf) - 1, nullptr, nullptr);
                static std::vector<wstring> reported;
                wstring key = std::to_wstring(languageId) + L"|" + std::to_wstring(b.w) + L"|" + s;
                if (std::find(reported.begin(), reported.end(), key) == reported.end()) {
                    reported.push_back(key);
                    printf("wide lang=%d %.1f/%d %s\n", languageId, measured, b.w, buf);
                }
            }
        }
#endif

        DWRITE_TEXT_ALIGNMENT ta =
            (align & DT_CENTER) ? DWRITE_TEXT_ALIGNMENT_CENTER :
            (align & DT_RIGHT)  ? DWRITE_TEXT_ALIGNMENT_TRAILING :
                                  DWRITE_TEXT_ALIGNMENT_LEADING;
        fmt->SetTextAlignment(ta);
        br()->SetColor(uid2d::argb(ink, alpha));
        rt()->DrawText(s.c_str(), UINT32(s.size()), fmt,
                       D2D1::RectF(float(b.x), float(b.y), float(b.x + b.w), float(b.y + b.h)),
                       br(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
    }

    // Pill button with optional leading vector icon, distinct normal/hover/pressed/active/disabled states.
    void button(Box b, const wstring& label, bool activeState = false, bool hot = false,
                bool pressed = false, bool enabled = true, int iconKind = -1,
                uid2d::FontRole role = uid2d::FontSmall, bool dangerStyle = false, float radius = uitokens::kRadCtrl) {
        uint32_t fill = !enabled ? th.ctrlDisabled :
                        dangerStyle ? (pressed ? th.dangerSoft : hot ? th.dangerSoft : th.ctrl) :
                        activeState ? th.accentSoft :
                        pressed ? th.ctrlDown :
                        hot ? th.ctrlHover : th.ctrl;
        uint32_t stroke = !enabled ? th.borderSubtle :
                          dangerStyle ? (hot ? th.danger : th.border) :
                          activeState ? th.accent :
                          hot ? th.borderStrong : th.border;
        uint32_t ink = !enabled ? th.textDisabled :
                       dangerStyle ? (hot ? th.danger : th.textSecondary) :
                       activeState ? th.accentInk :
                       hot ? th.textPrimary : th.textPrimary;
        uint32_t iconInk = !enabled ? th.textDisabled :
                           dangerStyle ? (hot ? th.danger : th.textMuted) :
                           activeState ? th.accent :
                           hot ? th.accent : th.textSecondary;

        uid2d::FontRole useRole = (activeState && role == uid2d::FontSmall) ? uid2d::FontSmallBold : role;
        roundRect(float(b.x), float(b.y), float(b.w), float(b.h), radius, fill, 1.f, stroke, activeState ? 1.3f : 1.f);

        if (iconKind >= 0) {
            float iconSz = 14.f;
            float gap = 6.f;
            float tw = uid2d::engine.measureWidth(label, useRole, languageId);
            float avail = float(b.w) - 16.f;
            float textW = std::min(tw + 2.f, std::max(8.f, avail - iconSz - gap));
            float totalW = iconSz + gap + textW;
            float startX = float(b.x) + (float(b.w) - totalW) * 0.5f;
            icon(startX, float(b.y) + (float(b.h) - iconSz) * 0.5f, iconKind, iconInk, iconSz);
            text(label, {int(std::floor(startX + iconSz + gap)), b.y, int(std::ceil(textW)) + 1, b.h}, useRole, ink, DT_LEFT);
        } else {
            text(label, {b.x + 6, b.y, b.w - 12, b.h}, useRole, ink, DT_CENTER);
        }
    }

    // Modern smooth animated pill toggle switch
    void pillSwitch(Box b, const wstring& title, bool on, bool hot = false,
                    bool pressed = false, int animId = -1, bool enabled = true,
                    uid2d::FontRole role = uid2d::FontBody, bool useMedicColor = false) {
        const float swW = 36.f, swH = 20.f;
        float sx = float(b.x + b.w) - swW;
        float sy = float(b.y) + (float(b.h) - swH) * 0.5f;

        if (!title.empty()) {
            uint32_t labelInk = !enabled ? th.textDisabled : (hot ? th.textPrimary : th.textPrimary);
            text(title, {b.x, b.y, int(sx - float(b.x) - 8.f), b.h}, role, labelInk, DT_LEFT);
        }

        float pos = (animId >= 0) ? motionUI.sample(animId, on ? 1.f : 0.f) : (on ? 1.f : 0.f);
        uint32_t activeCol = useMedicColor ? th.medic : th.accent;
        uint32_t trackCol = !enabled ? th.borderSubtle : uid2d::mixHex(th.switchOff, activeCol, pos);
        if (hot && enabled) {
            trackCol = uid2d::mixHex(trackCol, th.light ? 0x000000 : 0xFFFFFF, 0.08f);
        }

        roundRect(sx, sy, swW, swH, swH * 0.5f, trackCol, 1.f);
        float knobR = pressed ? 7.4f : (hot ? 7.2f : 6.8f);
        float travel = swW - 20.f;
        float kx = sx + 10.f + travel * pos;
        float ky = sy + swH * 0.5f;
        circle(kx, ky + 0.8f, knobR, th.shadow, 0xFFFFFFFFu, 0.f, th.light ? 0.16f : 0.30f);
        circle(kx, ky, knobR, enabled ? th.knob : th.textMuted);
    }

    // Precision Direct2D slider with accent fill, crisp thumb & hover halo
    void slider(float x, float y, float w, float frac, bool hot = false, bool drag = false, bool useMedic = false) {
        if (!active) return;
        frac = std::clamp(frac, 0.f, 1.f);
        uint32_t fillCol = useMedic ? th.medic : th.accent;
        float trackH = 4.5f;
        roundRect(x, y - trackH * 0.5f, w, trackH, trackH * 0.5f, th.border, 1.f);
        float fillW = w * frac;
        if (fillW > 1.f) {
            roundRect(x, y - trackH * 0.5f, fillW, trackH, trackH * 0.5f, fillCol, 1.f);
        }
        float cx = x + fillW;
        if (hot || drag) {
            circle(cx, y, drag ? 12.f : 10.5f, fillCol, 0xFFFFFFFFu, 0.f, th.light ? 0.16f : 0.22f);
        }
        float r = drag ? 8.2f : (hot ? 7.8f : 7.0f);
        circle(cx, y + 1.f, r, th.shadow, 0xFFFFFFFFu, 0.f, th.light ? 0.18f : 0.35f);
        circle(cx, y, r, fillCol);
        circle(cx, y, r - 2.6f, th.knob);
    }

    void focusRing(Box b, float radius = uitokens::kRadCtrl) {
        if (!active) return;
        roundRect(float(b.x) - 2.f, float(b.y) - 2.f, float(b.w) + 4.f, float(b.h) + 4.f,
                  radius + 2.f, 0xFFFFFFFFu, 0.f, th.medic, 2.f, 0.92f);
    }

    // Small outfit portrait drawn with D2D linear interpolation from cached minis[8]
    void drawMini(int outfitIdx, float x, float y, float w, float h, bool locked = false);

    // Draw the top header brand mark & wordmark
    void brandHeader() {
        uint32_t markHex = th.light ? 0xC64B74 : 0xFFBCD0;
        uiicons::drawSussurroMark(rt(), fac(), br(), 16.f, 10.f, 36.f, markHex);
        text(L"SU-PET", {59, 8, 66, 22}, uid2d::FontBrand, th.textPrimary, DT_LEFT);
        // Clean tinted product pill optically aligned next to SU-PET
        wstring tag = tr(L"随行小狐狸");
        float tw = std::min(100.f, uid2d::engine.measureWidth(tag, uid2d::FontCaption, languageId) + 14.f);
        roundRect(123.f, 10.f, tw, 18.f, 9.f, th.accentSoft, 1.f);
        text(tag, {123, 10, int(std::ceil(tw)), 18}, uid2d::FontCaption, th.accentInk, DT_CENTER);
        text(wstring(localText(L"苏苏洛", L"Sussurro", L"ススーロ", L"Sussurro", L"Sussurro", L"수수로")) +
             L"  ·  " + localText(L"作者 Neatb", L"by Neatb", L"作者 Neatb", L"par Neatb", L"por Neatb", L"제작 Neatb"),
             {59, 30, 178, 18}, uid2d::FontCaption, th.textMuted, DT_LEFT);
    }

    void draw();
    void drawOverlay();
};
