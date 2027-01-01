#pragma once
#include "noel-mini.hpp"

// Implementation of Canvas::drawMini using the cached D2D bitmap for minis[8].
inline void Canvas::drawMini(int outfitIdx, float x, float y, float w, float h, bool locked) {
    if (!active) return;
    auto* bmp = uid2d::engine.outfitBitmap(outfitIdx, minis);
    if (!bmp) return;
    rt()->DrawBitmap(bmp, D2D1::RectF(x, y, x + w, y + h), locked ? 0.42f : 1.f,
                     D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
}

// Sculpted Hero Portrait Stage Backdrop rendered once per (theme, outfit, season, DPI)
// into a cached Surface DIB using Direct2D gradients and clean atmospheric geometry.
// The 30fps live preview only blits this cached backdrop + composites the real 3D fox!
struct Backdrop {
    Surface sky;
    int cachedDpi = 0, cachedLight = -1, cachedOutfit = -1, cachedSeason = -1;

    void clear() { sky.clear(); cachedDpi = 0; }

    void paint(HDC dc, bool patchOnly) {
        const int side = z(viewSide);
        const bool winter = opt.snowcap();
        const int activeOutfit = runway.outfit();
        const bool spring = (activeOutfit == festival::qipao) && !winter;
        const int season = spring ? 2 : (winter ? 1 : 0);

        if (!sky.fit(side, side)) return;

        if (cachedDpi != scale || cachedLight != opt.light || cachedOutfit != activeOutfit || cachedSeason != season) {
            cachedDpi = scale;
            cachedLight = opt.light;
            cachedOutfit = activeOutfit;
            cachedSeason = season;

            const auto t = uitokens::buildTheme(opt.light != 0, activeOutfit);
            const float W = float(viewSide);

            if (uid2d::engine.begin(sky.dc, side, side, scale, languageId)) {
                auto* rt = uid2d::engine.rt;
                auto* fac = uid2d::engine.factory;
                auto* br = uid2d::engine.brush;
                auto* st = uid2d::engine.roundStroke;

                // 1. Base clipped rounded chamber background
                rt->Clear(uid2d::argb(t.stageWell, 1.f));

                ID2D1RoundedRectangleGeometry* clipGeo = nullptr;
                fac->CreateRoundedRectangleGeometry(
                    D2D1::RoundedRect(D2D1::RectF(0.f, 0.f, W, W), uitokens::kRadStage, uitokens::kRadStage),
                    &clipGeo);
                ID2D1Layer* layer = nullptr;
                rt->CreateLayer(nullptr, &layer);
                if (clipGeo && layer) {
                    rt->PushLayer(D2D1::LayerParameters(D2D1::InfiniteRect(), clipGeo), layer);
                }

                // 2. Layered vertical atelier lighting backdrop (gentle, never garish)
                uint32_t skyTop = t.light ? uid2d::mixHex(0xF8F5FA, t.accentGlow, 0.28f)
                                          : uid2d::mixHex(0x1C2031, t.accentGlow, 0.22f);
                uint32_t skyMid = t.light ? uid2d::mixHex(0xF2EEF7, t.accentGlow, 0.42f)
                                          : uid2d::mixHex(0x23283D, t.accentGlow, 0.36f);
                uint32_t skyBot = t.light ? uid2d::mixHex(0xE8E2EE, t.accentGlow, 0.30f)
                                          : uid2d::mixHex(0x181B29, t.accentGlow, 0.24f);
                if (winter) {
                    skyTop = t.light ? 0xEDF4F9 : 0x192536;
                    skyMid = t.light ? 0xE1EFF7 : 0x22364C;
                    skyBot = t.light ? 0xD3E6F2 : 0x1B2B3D;
                } else if (spring) {
                    skyTop = t.light ? 0xFDF2EE : 0x2B1C26;
                    skyMid = t.light ? 0xFCE7DF : 0x3C222D;
                    skyBot = t.light ? 0xF5D9CE : 0x241620;
                }

                D2D1_GRADIENT_STOP stops[3] = {
                    {0.00f, uid2d::argb(skyTop)},
                    {0.58f, uid2d::argb(skyMid)},
                    {1.00f, uid2d::argb(skyBot)}
                };
                ID2D1GradientStopCollection* sc = nullptr;
                ID2D1LinearGradientBrush* lgb = nullptr;
                if (SUCCEEDED(rt->CreateGradientStopCollection(stops, 3, &sc))) {
                    if (SUCCEEDED(rt->CreateLinearGradientBrush(
                            D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, 0), D2D1::Point2F(0, W)), sc, &lgb))) {
                        rt->FillRectangle(D2D1::RectF(0, 0, W, W), lgb);
                        lgb->Release();
                    }
                    sc->Release();
                }

                // 3. Soft studio key-light radial halo behind Sussurro's head & ears
                D2D1_GRADIENT_STOP hStops[3] = {
                    {0.00f, uid2d::argb(t.light ? 0xFFFFFF : t.accentInk, t.light ? 0.72f : 0.16f)},
                    {0.52f, uid2d::argb(t.light ? t.accentGlow : t.medic, t.light ? 0.28f : 0.08f)},
                    {1.00f, uid2d::argb(skyMid, 0.f)}
                };
                ID2D1GradientStopCollection* hsc = nullptr;
                ID2D1RadialGradientBrush* rgb = nullptr;
                if (SUCCEEDED(rt->CreateGradientStopCollection(hStops, 3, &hsc))) {
                    if (SUCCEEDED(rt->CreateRadialGradientBrush(
                            D2D1::RadialGradientBrushProperties(D2D1::Point2F(W * 0.50f, W * 0.43f), D2D1::Point2F(0, 0), W * 0.44f, W * 0.42f),
                            hsc, &rgb))) {
                        rt->FillRectangle(D2D1::RectF(0, 0, W, W), rgb);
                        rgb->Release();
                    }
                    hsc->Release();
                }

                // 4. Delicate architectural studio portrait ring (ultra-thin hairline)
                {
                    auto drawArc = [&](float a0, float sweep) {
                        ID2D1PathGeometry* geo = nullptr;
                        if (FAILED(fac->CreatePathGeometry(&geo))) return;
                        ID2D1GeometrySink* sink = nullptr;
                        if (SUCCEEDED(geo->Open(&sink))) {
                            float cx = W * 0.5f, cy = W * 0.44f, rr = W * 0.395f;
                            float r0 = a0 * 3.14159265f / 180.f, r1 = (a0 + sweep) * 3.14159265f / 180.f;
                            sink->BeginFigure(D2D1::Point2F(cx + rr * std::cos(r0), cy + rr * std::sin(r0)), D2D1_FIGURE_BEGIN_HOLLOW);
                            sink->AddArc(D2D1::ArcSegment(D2D1::Point2F(cx + rr * std::cos(r1), cy + rr * std::sin(r1)),
                                D2D1::SizeF(rr, rr), 0.f, D2D1_SWEEP_DIRECTION_CLOCKWISE,
                                sweep > 180.f ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL));
                            sink->EndFigure(D2D1_FIGURE_END_OPEN);
                            sink->Close(); sink->Release();
                            br->SetColor(uid2d::argb(t.light ? 0xFFFFFF : t.accentInk, t.light ? 0.72f : 0.17f));
                            rt->DrawGeometry(geo, br, 1.05f, st);
                        }
                        geo->Release();
                    };
                    drawArc(196.f, 148.f);
                    drawArc(6.f, 134.f);
                }

                // Subtle 4-point Sussurro clinical/starlight accents (restrained, refined)
                auto star = [&](float x, float y, float r, uint32_t col, float a) {
                    ID2D1PathGeometry* geo = nullptr;
                    if (FAILED(fac->CreatePathGeometry(&geo))) return;
                    ID2D1GeometrySink* sink = nullptr;
                    if (SUCCEEDED(geo->Open(&sink))) {
                        float k = r * 0.22f;
                        D2D1_POINT_2F pts[8] = {
                            {x, y - r}, {x + k, y - k}, {x + r, y}, {x + k, y + k},
                            {x, y + r}, {x - k, y + k}, {x - r, y}, {x - k, y - k}
                        };
                        sink->BeginFigure(pts[0], D2D1_FIGURE_BEGIN_FILLED);
                        for (int i = 1; i < 8; ++i) sink->AddLine(pts[i]);
                        sink->EndFigure(D2D1_FIGURE_END_CLOSED);
                        sink->Close(); sink->Release();
                        br->SetColor(uid2d::argb(col, a));
                        rt->FillGeometry(geo, br);
                    }
                    geo->Release();
                };
                star(W * 0.16f, W * 0.20f, 6.0f, t.light ? 0xFFFFFF : 0xFFF8FB, t.light ? 0.85f : 0.55f);
                star(W * 0.85f, W * 0.41f, 6.5f, t.light ? 0xFFFFFF : t.accentInk, t.light ? 0.85f : 0.50f);
                star(W * 0.77f, W * 0.13f, 4.5f, t.accent, t.light ? 0.55f : 0.65f);
                star(W * 0.23f, W * 0.13f, 3.5f, t.medic, t.light ? 0.50f : 0.55f);

                // Whisper-subtle drifting motes (snow flurries in winter, gentle dust otherwise)
                int moteCount = winter ? 38 : 12;
                br->SetColor(uid2d::argb(0xFFFFFF, winter ? (t.light ? 0.78f : 0.55f) : (t.light ? 0.55f : 0.22f)));
                for (int i = 0; i < moteCount; ++i) {
                    float mx = 14.f + float((i * 113 + i * i * 7) % int(W - 28));
                    float my = 14.f + float((i * i * 23 + 41 * i) % int(W * 0.66f));
                    float mr = (i % 5 == 0) ? 1.8f : 1.1f;
                    rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(mx, my), mr, mr), br);
                }

                // 5. Seasonal atmosphere: Christmas alpine horizon OR Qipao silk lanterns
                if (winter) {
                    auto fillPoly = [&](const D2D1_POINT_2F* pts, int n, uint32_t col, float a = 1.f) {
                        ID2D1PathGeometry* geo = nullptr;
                        if (FAILED(fac->CreatePathGeometry(&geo))) return;
                        ID2D1GeometrySink* sink = nullptr;
                        if (SUCCEEDED(geo->Open(&sink))) {
                            sink->BeginFigure(pts[0], D2D1_FIGURE_BEGIN_FILLED);
                            for (int i = 1; i < n; ++i) sink->AddLine(pts[i]);
                            sink->EndFigure(D2D1_FIGURE_END_CLOSED);
                            sink->Close(); sink->Release();
                            br->SetColor(uid2d::argb(col, a));
                            rt->FillGeometry(geo, br);
                        }
                        geo->Release();
                    };
                    D2D1_POINT_2F ridge[] = {
                        {-2, W * 0.63f}, {W * 0.11f, W * 0.55f}, {W * 0.26f, W * 0.65f},
                        {W * 0.42f, W * 0.72f}, {W * 0.66f, W * 0.66f}, {W * 0.88f, W * 0.53f},
                        {W + 2, W * 0.59f}, {W + 2, W}, {-2, W}
                    };
                    fillPoly(ridge, 9, t.light ? 0xC6DCEB : 0x2B445C, 0.82f);

                    auto pine = [&](float px, float ph, float base, bool farTree) {
                        uint32_t col = t.light ? (farTree ? 0xAACBDB : 0x87B2C7) : (farTree ? 0x243F54 : 0x1A3346);
                        for (int k = 0; k < 3; ++k) {
                            float topY = base - ph + k * ph * 0.22f;
                            float halfW = ph * (k + 2.6f) * 0.08f;
                            D2D1_POINT_2F tri[] = {{px, topY}, {px - halfW, topY + ph * 0.45f}, {px + halfW, topY + ph * 0.45f}};
                            fillPoly(tri, 3, col, 0.92f);
                        }
                    };
                    pine(W * 0.07f, 64.f, W * 0.77f, false);
                    pine(W * 0.16f, 40.f, W * 0.76f, true);
                    pine(W * 0.91f, 70.f, W * 0.77f, false);
                    pine(W * 0.81f, 44.f, W * 0.75f, true);
                } else if (spring) {
                    auto lantern = [&](float lx, float ly, float r) {
                        br->SetColor(uid2d::argb(t.light ? 0xC87A54 : 0xE2A670, 0.88f));
                        rt->DrawLine(D2D1::Point2F(lx, 0.f), D2D1::Point2F(lx, ly + r * 2.1f), br, 1.2f);
                        // Warm subtle aura
                        br->SetColor(uid2d::argb(0xFF966E, t.light ? 0.14f : 0.18f));
                        rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(lx, ly), r * 1.9f, r * 1.9f), br);
                        // Silk lantern body
                        br->SetColor(uid2d::argb(t.light ? 0xDF5B63 : 0xCD4650, 1.f));
                        rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(lx, ly), r * 1.05f, r), br);
                        br->SetColor(uid2d::argb(0xF6C77A, 0.95f));
                        rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(lx, ly), r * 0.52f, r), br, 0.9f);
                        rt->FillRectangle(D2D1::RectF(lx - r * 0.45f, ly - r - 1.5f, lx + r * 0.45f, ly - r + 1.5f), br);
                        rt->FillRectangle(D2D1::RectF(lx - r * 0.45f, ly + r - 1.5f, lx + r * 0.45f, ly + r + 1.5f), br);
                        // Tassel
                        br->SetColor(uid2d::argb(t.light ? 0xDF5B63 : 0xE0606A, 0.95f));
                        rt->FillRectangle(D2D1::RectF(lx - 1.2f, ly + r + 3.5f, lx + 1.2f, ly + r + 3.5f + r * 0.9f), br);
                    };
                    lantern(W * 0.13f, W * 0.16f, 11.f);
                    lantern(W * 0.22f, W * 0.09f, 6.8f);
                    lantern(W * 0.87f, W * 0.13f, 9.5f);
                }

                // 6. Sculpted studio floor pedestal (smooth curved horizon + grounded shadow)
                br->SetColor(uid2d::argb(t.light ? uid2d::mixHex(0xECE6F2, t.accentGlow, 0.22f)
                                                 : uid2d::mixHex(0x1E2334, t.accentGlow, 0.16f), 0.95f));
                rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(W * 0.5f, W * 0.96f), W * 0.78f, W * 0.28f), br);

                br->SetColor(uid2d::argb(t.light ? 0xFAF8FC : 0x22273A, 0.96f));
                rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(W * 0.5f, W * 0.99f), W * 0.70f, W * 0.23f), br);

                // Layered elliptical contact shadow right beneath Sussurro's paws
                for (int i = 1; i <= 8; ++i) {
                    float rx = 11.5f * i, ry = 2.6f * i;
                    br->SetColor(uid2d::argb(t.light ? 0x5E5270 : 0x06080F, t.light ? 0.022f : 0.055f));
                    rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(W * 0.5f, W * 0.735f), rx, ry), br);
                }

                // 7. Subtle inner edge highlight + rounded chamber frame
                if (clipGeo && layer) {
                    rt->PopLayer();
                }
                if (clipGeo) clipGeo->Release();
                if (layer) layer->Release();

                br->SetColor(uid2d::argb(t.border, t.light ? 0.85f : 0.75f));
                rt->DrawRoundedRectangle(
                    D2D1::RoundedRect(D2D1::RectF(0.5f, 0.5f, W - 0.5f, W - 0.5f), uitokens::kRadStage - 0.5f, uitokens::kRadStage - 0.5f),
                    br, 1.f);

                uid2d::engine.end();
            }
        }

        // Blit cached studio portrait chamber onto destination DC
        auto r = rect({viewX, viewY, viewSide, viewSide});
        BitBlt(dc, r.left, r.top, r.right - r.left, r.bottom - r.top, sky.dc, 0, 0, SRCCOPY);
        (void)patchOnly;
    }
} landscape;

// Quick 8-outfit switcher strip at bottom of Hero Stage (2 rows x 4 cols = 80x51 each)
const int rack[] = {2, 3, 17, 18, 19, 20, 23, 26};
static_assert(sizeof(rack) / sizeof(*rack) == FoxStyle::outfitCount);

inline void wardrobeCards(Canvas& c) {
    const int activeOutfit = runway.outfit();
    for (int j = 0; j < FoxStyle::outfitCount; ++j) {
        int id = rack[j];
        Box b = controls[id];
        bool hot = (over == id);
        bool down = (dragging == id);
        bool active = (runway.active() || !packs::current.data) && j == activeOutfit;
        bool locked = !opt.allowed(j);
        const auto& oa = uitokens::kOutfitAccents[j];
        uint32_t itemAccent = th.light ? oa.lightAccent : oa.darkAccent;
        uint32_t itemSoft   = th.light ? oa.lightSoft   : oa.darkSoft;
        uint32_t itemInk    = th.light ? oa.lightInk    : oa.darkInk;

        uint32_t fill = active ? itemSoft : (down ? th.ctrlDown : hot ? th.ctrlHover : th.card);
        uint32_t stroke = active ? itemAccent : (hot && !locked ? th.borderStrong : th.borderSubtle);
        c.roundRect(float(b.x), float(b.y), float(b.w), float(b.h), uitokens::kRadMini,
                    fill, 1.f, stroke, active ? 1.5f : 1.f);

        // Crisp 3D outfit miniature centered in top portion of tile
        float mw = 38.f, mh = 33.f;
        c.drawMini(j, float(b.x) + (float(b.w) - mw) * 0.5f, float(b.y) + 2.f, mw, mh, locked);

        if (locked) {
            c.icon(float(b.x + b.w) - 15.f, float(b.y) + 4.f, uiicons::Lock, th.textMuted, 11.f, 0.85f);
        } else if (active) {
            c.circle(float(b.x + b.w) - 8.5f, float(b.y) + 8.5f, 3.6f, itemAccent);
            c.circle(float(b.x + b.w) - 8.5f, float(b.y) + 8.5f, 1.4f, th.card);
        }

        wstring lbl = locked ? L"12/25" : tr(outfits[j]);
        c.text(lbl, {b.x + 2, b.y + 33, b.w - 4, 17},
               active ? uid2d::FontSmallBold : uid2d::FontCaption,
               active ? itemInk : locked ? th.textMuted : th.textSecondary, DT_CENTER);
    }

    // Stage utility strip right above the quick outfit dock:
    // Left: Wardrobe Show (F5) button (drawn via studio slots) | Right: Live Coat Color button (controls[24])
    const Box cb = controls[24];
    auto style = opt.activeStyle();
    bool hot = (over == 24), down = (dragging == 24);
    c.roundRect(float(cb.x), float(cb.y), float(cb.w), float(cb.h), uitokens::kRadCtrl,
                furUI::open ? th.accentSoft : down ? th.ctrlDown : hot ? th.ctrlHover : th.card,
                1.f, furUI::open ? th.accent : hot ? th.borderStrong : th.border, furUI::open ? 1.3f : 1.f);

    // Overlapping triple-swatch gem (ear, fur, iris)
    float sy = float(cb.y) + float(cb.h) * 0.5f;
    c.circle(float(cb.x) + 16.f, sy + 2.f, 5.5f, style.rgb[FoxStyle::Ear], th.border, 0.9f);
    c.circle(float(cb.x) + 23.f, sy - 2.f, 6.2f, style.rgb[FoxStyle::Fur], th.card, 1.2f);
    c.circle(float(cb.x) + 26.f, sy + 4.f, 4.5f, style.rgb[FoxStyle::Iris], th.card, 1.1f);
    c.text(furUI::label(), {cb.x + 36, cb.y, cb.w - 52, cb.h},
           furUI::open ? uid2d::FontSmallBold : uid2d::FontSmall,
           furUI::open ? th.accentInk : th.textPrimary, DT_LEFT);
    c.icon(float(cb.x + cb.w) - 18.f, float(cb.y) + (float(cb.h) - 12.f) * 0.5f,
           uiicons::ChevronRight, th.textMuted, 12.f);
}
