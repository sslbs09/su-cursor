#pragma once
#include "ui-d2d.hpp"
#include <cmath>

// Unified original Direct2D vector icon library for SU-PET Sussurro Atelier.
// All icons are designed on a crisp 16x16 logical grid with 1.55px rounded strokes
// and soft geometric proportions matching Sussurro's gentle, clinical identity.
namespace uiicons {

enum Icon : int {
    Check = 0,
    Pause,
    Play,
    Reset,
    Spin,
    Quit,
    NavFollow,
    NavPlay,
    NavStyle,
    NavMore,
    NavWardrobe,
    SliderSize,
    SliderDistance,
    SliderSpeed,
    SliderOpacity,
    SliderNap,
    Globe,
    ChevronDown,
    ChevronUp,
    ChevronLeft,
    ChevronRight,
    Sun,
    Moon,
    Sparkle,
    Lock,
    Guide,
    Bones,
    Plus,
    Minus,
    Folder,
    Copy,
    Dice,
    EditPen,
    Trash,
    Volume,
    SoundOff,
    ImportDoc,
    ExportDoc,
    // Character-themed action & toy icons
    ActCheek,
    ActBoop,
    ActHug,
    ActBelly,
    ActNip,
    ActHiss,
    ActMedic,
    ActSleep,
    ActPaw,
    ActRun,
    ActSnow,
    ActStar,
    ToyNone,
    ToyYarn,
    ToyMouse,
    ToyFeather,
    ToyFish,
    ToyRandom,
    Eye,
    GpuChip,
    Keyboard,
};

// Sussurro's signature curved ahoge + fox ears brand mark rendered cleanly in Direct2D.
inline void drawSussurroMark(ID2D1RenderTarget* rt, ID2D1Factory* fac, ID2D1SolidColorBrush* br,
                             float x, float y, float side, uint32_t hex, float alpha = 1.f) {
    if (!rt || !fac || !br) return;
    D2D1_MATRIX_3X2_F saved;
    rt->GetTransform(&saved);
    float s = side / 128.f;
    rt->SetTransform(D2D1::Matrix3x2F::Scale(s, s) * D2D1::Matrix3x2F::Translation(x, y) * saved);
    br->SetColor(uid2d::argb(hex, alpha));

    auto fillCubic = [&](const float (*pts)[6], int count, float sx, float sy) {
        ID2D1PathGeometry* geo = nullptr;
        if (FAILED(fac->CreatePathGeometry(&geo))) return;
        ID2D1GeometrySink* sink = nullptr;
        if (SUCCEEDED(geo->Open(&sink))) {
            sink->BeginFigure(D2D1::Point2F(sx, sy), D2D1_FIGURE_BEGIN_FILLED);
            for (int i = 0; i < count; ++i) {
                sink->AddBezier(D2D1::BezierSegment(
                    D2D1::Point2F(pts[i][0], pts[i][1]),
                    D2D1::Point2F(pts[i][2], pts[i][3]),
                    D2D1::Point2F(pts[i][4], pts[i][5])));
            }
            sink->EndFigure(D2D1_FIGURE_END_CLOSED);
            sink->Close();
            sink->Release();
            rt->FillGeometry(geo, br);
        }
        geo->Release();
    };

    static const float p1[][6] = {
        {48,13, 58,5, 70,9}, {84,13, 86,29, 70,43}, {47,76, 87,67, 91,86},
        {95,102, 70,119, 41,112}, {74,106, 87,87, 71,82}, {38,73, 46,53, 66,41},
        {78,21, 61,11, 45,26}
    };
    static const float p2[][6] = {
        {19,30, 33,33, 47,44}, {54,41, 60,41, 67,41}, {56,46, 47,54, 40,65},
        {40,60, 42,54, 44,51}, {36,48, 26,44, 17,43}, {19,56, 24,66, 31,72},
        {21,70, 11,61, 7,36},  {7,33, 7,32, 9,31}
    };
    static const float p3[][6] = {
        {105,30, 92,35, 81,44}, {79,44, 76,43, 73,43}, {81,48, 90,57, 94,66},
        {96,60, 92,54, 88,51}, {95,48, 103,44, 111,43}, {109,56, 104,66, 97,72},
        {108,70, 118,58, 121,36}, {121,33, 121,32, 119,31}
    };
    static const float p4[][6] = {
        {32,78, 23,86, 16,98}, {36,97, 46,93, 54,83}, {48,85, 42,85, 38,84}
    };
    fillCubic(p1, 7, 45, 26);
    fillCubic(p2, 8, 9, 31);
    fillCubic(p3, 8, 119, 31);
    fillCubic(p4, 3, 44, 70);

    rt->SetTransform(saved);
}

inline void draw(ID2D1RenderTarget* rt, ID2D1Factory* fac, ID2D1SolidColorBrush* br,
                 ID2D1StrokeStyle* st, float x, float y, float size, int kind,
                 uint32_t hex, float alpha = 1.f, float strokeW = 1.55f) {
    if (!rt || !fac || !br) return;
    D2D1_MATRIX_3X2_F saved;
    rt->GetTransform(&saved);
    float sc = size / 16.f;
    rt->SetTransform(D2D1::Matrix3x2F::Scale(sc, sc) * D2D1::Matrix3x2F::Translation(x, y) * saved);
    br->SetColor(uid2d::argb(hex, alpha));

    auto L = [&](float x1, float y1, float x2, float y2) {
        rt->DrawLine(D2D1::Point2F(x1, y1), D2D1::Point2F(x2, y2), br, strokeW, st);
    };
    auto C = [&](float cx, float cy, float rx, float ry, bool fill = false) {
        D2D1_ELLIPSE e = D2D1::Ellipse(D2D1::Point2F(cx, cy), rx, ry);
        if (fill) rt->FillEllipse(e, br); else rt->DrawEllipse(e, br, strokeW, st);
    };
    auto R = [&](float rx, float ry, float rw, float rh, float rad, bool fill = false) {
        D2D1_ROUNDED_RECT rr = D2D1::RoundedRect(D2D1::RectF(rx, ry, rx + rw, ry + rh), rad, rad);
        if (fill) rt->FillRoundedRectangle(rr, br); else rt->DrawRoundedRectangle(rr, br, strokeW, st);
    };
    auto Arc = [&](float cx, float cy, float rx, float ry, float a0Deg, float sweepDeg) {
        ID2D1PathGeometry* geo = nullptr;
        if (FAILED(fac->CreatePathGeometry(&geo))) return;
        ID2D1GeometrySink* sink = nullptr;
        if (SUCCEEDED(geo->Open(&sink))) {
            constexpr float kD2R = 3.14159265358979f / 180.f;
            float r0 = a0Deg * kD2R, r1 = (a0Deg + sweepDeg) * kD2R;
            D2D1_POINT_2F p0{cx + rx * std::cos(r0), cy + ry * std::sin(r0)};
            D2D1_POINT_2F p1{cx + rx * std::cos(r1), cy + ry * std::sin(r1)};
            sink->BeginFigure(p0, D2D1_FIGURE_BEGIN_HOLLOW);
            sink->AddArc(D2D1::ArcSegment(p1, D2D1::SizeF(rx, ry), 0.f,
                sweepDeg >= 0 ? D2D1_SWEEP_DIRECTION_CLOCKWISE : D2D1_SWEEP_DIRECTION_COUNTER_CLOCKWISE,
                std::abs(sweepDeg) > 180.f ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL));
            sink->EndFigure(D2D1_FIGURE_END_OPEN);
            sink->Close(); sink->Release();
            rt->DrawGeometry(geo, br, strokeW, st);
        }
        geo->Release();
    };
    auto Poly = [&](const D2D1_POINT_2F* pts, int n, bool closed, bool fill = false) {
        ID2D1PathGeometry* geo = nullptr;
        if (FAILED(fac->CreatePathGeometry(&geo))) return;
        ID2D1GeometrySink* sink = nullptr;
        if (SUCCEEDED(geo->Open(&sink))) {
            sink->BeginFigure(pts[0], fill ? D2D1_FIGURE_BEGIN_FILLED : D2D1_FIGURE_BEGIN_HOLLOW);
            for (int i = 1; i < n; ++i) sink->AddLine(pts[i]);
            sink->EndFigure(closed ? D2D1_FIGURE_END_CLOSED : D2D1_FIGURE_END_OPEN);
            sink->Close(); sink->Release();
            if (fill) rt->FillGeometry(geo, br); else rt->DrawGeometry(geo, br, strokeW, st);
        }
        geo->Release();
    };
    auto Heart = [&](float cx, float cy, float r, bool fill = false) {
        ID2D1PathGeometry* geo = nullptr;
        if (FAILED(fac->CreatePathGeometry(&geo))) return;
        ID2D1GeometrySink* sink = nullptr;
        if (SUCCEEDED(geo->Open(&sink))) {
            sink->BeginFigure(D2D1::Point2F(cx, cy + r * 0.85f), fill ? D2D1_FIGURE_BEGIN_FILLED : D2D1_FIGURE_BEGIN_HOLLOW);
            sink->AddBezier(D2D1::BezierSegment(
                D2D1::Point2F(cx - r * 1.15f, cy + r * 0.1f),
                D2D1::Point2F(cx - r * 1.05f, cy - r * 0.95f),
                D2D1::Point2F(cx, cy - r * 0.25f)));
            sink->AddBezier(D2D1::BezierSegment(
                D2D1::Point2F(cx + r * 1.05f, cy - r * 0.95f),
                D2D1::Point2F(cx + r * 1.15f, cy + r * 0.1f),
                D2D1::Point2F(cx, cy + r * 0.85f)));
            sink->EndFigure(D2D1_FIGURE_END_CLOSED);
            sink->Close(); sink->Release();
            if (fill) rt->FillGeometry(geo, br); else rt->DrawGeometry(geo, br, strokeW, st);
        }
        geo->Release();
    };

    switch (kind) {
    case Check:
        L(2.8f, 8.4f, 6.2f, 11.8f); L(6.2f, 11.8f, 13.4f, 4.4f);
        break;
    case Pause:
        R(4.2f, 3.0f, 2.4f, 10.0f, 1.1f, true);
        R(9.4f, 3.0f, 2.4f, 10.0f, 1.1f, true);
        break;
    case Play: {
        D2D1_POINT_2F p[] = {{4.5f, 2.8f}, {13.2f, 8.0f}, {4.5f, 13.2f}};
        Poly(p, 3, true, true);
        break;
    }
    case Reset:
        Arc(8.f, 8.f, 5.4f, 5.4f, -155.f, 285.f);
        L(2.8f, 2.2f, 2.8f, 6.0f); L(2.8f, 6.0f, 6.6f, 6.0f);
        break;
    case Spin:
        Arc(8.f, 8.5f, 6.2f, 3.8f, -72.f, 295.f);
        L(5.6f, 2.0f, 9.2f, 4.8f); L(9.2f, 4.8f, 5.8f, 7.2f);
        break;
    case Quit:
        L(7.5f, 2.5f, 3.0f, 2.5f); L(3.0f, 2.5f, 3.0f, 13.5f); L(3.0f, 13.5f, 7.5f, 13.5f);
        L(7.0f, 8.0f, 14.0f, 8.0f); L(11.0f, 5.0f, 14.0f, 8.0f); L(11.0f, 11.0f, 14.0f, 8.0f);
        break;
    case NavFollow: {
        D2D1_POINT_2F p[] = {{2.6f, 2.2f}, {13.6f, 7.0f}, {8.8f, 8.8f}, {7.0f, 13.6f}};
        Poly(p, 4, true, false);
        break;
    }
    case NavWardrobe:
        Arc(8.f, 3.6f, 1.9f, 1.9f, 170.f, 240.f);
        L(8.f, 5.5f, 8.f, 7.0f);
        {
            D2D1_POINT_2F p[] = {{8.f, 7.0f}, {14.2f, 11.4f}, {13.6f, 13.0f}, {2.4f, 13.0f}, {1.8f, 11.4f}};
            Poly(p, 5, true, false);
        }
        break;
    case NavPlay:
    case ActPaw:
        C(8.0f, 10.6f, 3.2f, 2.4f);
        C(3.2f, 7.4f, 1.25f, 1.45f, true);
        C(6.2f, 4.5f, 1.25f, 1.55f, true);
        C(9.8f, 4.5f, 1.25f, 1.55f, true);
        C(12.8f, 7.4f, 1.25f, 1.45f, true);
        break;
    case NavStyle:
        Arc(8.f, 8.f, 5.9f, 5.9f, 25.f, 295.f);
        C(5.8f, 6.0f, 1.05f, 1.05f, true);
        C(9.8f, 5.3f, 1.05f, 1.05f, true);
        C(11.6f, 8.2f, 1.05f, 1.05f, true);
        C(6.2f, 10.5f, 1.15f, 1.15f, true);
        break;
    case NavMore:
        L(2.0f, 4.8f, 5.2f, 4.8f); L(9.2f, 4.8f, 14.0f, 4.8f); C(7.2f, 4.8f, 1.9f, 1.9f);
        L(2.0f, 11.2f, 8.2f, 11.2f); L(12.2f, 11.2f, 14.0f, 11.2f); C(10.2f, 11.2f, 1.9f, 1.9f);
        break;
    case SliderSize:
        L(2.5f, 6.5f, 2.5f, 2.5f); L(2.5f, 2.5f, 6.5f, 2.5f); L(2.5f, 2.5f, 6.8f, 6.8f);
        L(13.5f, 9.5f, 13.5f, 13.5f); L(13.5f, 13.5f, 9.5f, 13.5f); L(13.5f, 13.5f, 9.2f, 9.2f);
        break;
    case SliderDistance:
        C(8.f, 8.f, 5.6f, 5.6f); C(8.f, 8.f, 2.0f, 2.0f);
        break;
    case SliderSpeed:
        Arc(8.f, 10.5f, 6.0f, 6.0f, 185.f, 170.f);
        L(8.f, 10.5f, 11.2f, 6.4f); C(8.f, 10.5f, 1.2f, 1.2f, true);
        break;
    case SliderOpacity:
        C(8.f, 8.f, 5.6f, 5.6f);
        L(8.f, 2.6f, 8.f, 13.4f);
        L(5.5f, 3.8f, 5.5f, 12.2f);
        break;
    case SliderNap:
    case Moon:
    case ActSleep:
        Arc(8.6f, 8.2f, 5.4f, 5.4f, -40.f, 250.f);
        Arc(10.8f, 6.2f, 4.3f, 4.3f, 30.f, 145.f);
        break;
    case Globe:
        C(8.f, 8.f, 6.0f, 6.0f);
        C(8.f, 8.f, 2.7f, 6.0f);
        L(2.2f, 8.0f, 13.8f, 8.0f);
        break;
    case ChevronDown:  L(4.0f, 6.2f, 8.0f, 10.2f); L(8.0f, 10.2f, 12.0f, 6.2f); break;
    case ChevronUp:    L(4.0f, 10.2f, 8.0f, 6.2f); L(8.0f, 6.2f, 12.0f, 10.2f); break;
    case ChevronLeft:  L(10.0f, 4.0f, 6.0f, 8.0f); L(6.0f, 8.0f, 10.0f, 12.0f); break;
    case ChevronRight: L(6.0f, 4.0f, 10.0f, 8.0f); L(10.0f, 8.0f, 6.0f, 12.0f); break;
    case Sun:
        C(8.f, 8.f, 3.0f, 3.0f);
        for (int i = 0; i < 8; ++i) {
            float a = i * 3.14159265f / 4.f;
            L(8.f + 4.8f * std::cos(a), 8.f + 4.8f * std::sin(a),
              8.f + 6.4f * std::cos(a), 8.f + 6.4f * std::sin(a));
        }
        break;
    case Sparkle:
    case ActStar: {
        D2D1_POINT_2F p[] = {
            {8.f, 1.8f}, {9.6f, 6.4f}, {14.2f, 8.f}, {9.6f, 9.6f},
            {8.f, 14.2f}, {6.4f, 9.6f}, {1.8f, 8.f}, {6.4f, 6.4f}
        };
        Poly(p, 8, true, true);
        break;
    }
    case Lock:
        R(3.5f, 7.2f, 9.0f, 6.6f, 2.0f);
        Arc(8.f, 7.2f, 2.8f, 3.4f, 180.f, 180.f);
        C(8.f, 10.4f, 1.0f, 1.0f, true);
        break;
    case Guide:
        R(2.5f, 2.5f, 11.0f, 11.0f, 2.6f);
        Arc(8.f, 6.4f, 1.8f, 1.7f, 190.f, 240.f);
        L(8.f, 8.2f, 8.f, 9.2f);
        C(8.f, 11.3f, 0.85f, 0.85f, true);
        break;
    case Bones:
        C(4.0f, 12.0f, 1.7f, 1.7f); C(12.0f, 4.0f, 1.7f, 1.7f);
        L(5.3f, 10.7f, 10.7f, 5.3f);
        C(8.0f, 8.0f, 1.1f, 1.1f, true);
        break;
    case Plus:
        L(8.0f, 3.2f, 8.0f, 12.8f); L(3.2f, 8.0f, 12.8f, 8.0f);
        break;
    case Minus:
        L(3.5f, 8.0f, 12.5f, 8.0f);
        break;
    case Folder: {
        D2D1_POINT_2F p[] = {{2.2f, 4.0f}, {6.4f, 4.0f}, {7.8f, 5.6f}, {13.8f, 5.6f}, {13.8f, 12.6f}, {2.2f, 12.6f}};
        Poly(p, 6, true, false);
        break;
    }
    case Copy:
        R(5.4f, 5.4f, 8.0f, 8.0f, 1.8f);
        L(3.0f, 10.4f, 3.0f, 3.0f); L(3.0f, 3.0f, 10.4f, 3.0f);
        break;
    case Dice:
        R(2.6f, 2.6f, 10.8f, 10.8f, 2.4f);
        C(5.8f, 5.8f, 0.9f, 0.9f, true);
        C(10.2f, 10.2f, 0.9f, 0.9f, true);
        C(8.0f, 8.0f, 0.9f, 0.9f, true);
        break;
    case EditPen: {
        D2D1_POINT_2F p[] = {{3.0f, 13.0f}, {3.8f, 9.6f}, {10.6f, 2.8f}, {13.2f, 5.4f}, {6.4f, 12.2f}};
        Poly(p, 5, true, false);
        break;
    }
    case Trash:
        L(3.0f, 4.4f, 13.0f, 4.4f);
        L(6.2f, 2.6f, 9.8f, 2.6f);
        L(4.2f, 4.4f, 4.8f, 13.2f); L(4.8f, 13.2f, 11.2f, 13.2f); L(11.2f, 13.2f, 11.8f, 4.4f);
        break;
    case Volume: {
        D2D1_POINT_2F p[] = {{2.5f, 6.2f}, {5.2f, 6.2f}, {8.5f, 3.4f}, {8.5f, 12.6f}, {5.2f, 9.8f}, {2.5f, 9.8f}};
        Poly(p, 6, true, false);
        Arc(9.6f, 8.f, 2.4f, 3.2f, -50.f, 100.f);
        Arc(10.6f, 8.f, 3.8f, 4.8f, -55.f, 110.f);
        break;
    }
    case SoundOff: {
        D2D1_POINT_2F p[] = {{2.5f, 6.2f}, {5.2f, 6.2f}, {8.5f, 3.4f}, {8.5f, 12.6f}, {5.2f, 9.8f}, {2.5f, 9.8f}};
        Poly(p, 6, true, false);
        L(10.8f, 6.0f, 14.0f, 10.0f); L(14.0f, 6.0f, 10.8f, 10.0f);
        break;
    }
    case ImportDoc:
        L(8.0f, 2.4f, 8.0f, 10.2f); L(5.2f, 7.6f, 8.0f, 10.4f); L(10.8f, 7.6f, 8.0f, 10.4f);
        L(3.0f, 11.6f, 3.0f, 13.4f); L(3.0f, 13.4f, 13.0f, 13.4f); L(13.0f, 13.4f, 13.0f, 11.6f);
        break;
    case ExportDoc:
        L(8.0f, 10.4f, 8.0f, 2.6f); L(5.2f, 5.4f, 8.0f, 2.6f); L(10.8f, 5.4f, 8.0f, 2.6f);
        L(3.0f, 11.6f, 3.0f, 13.4f); L(3.0f, 13.4f, 13.0f, 13.4f); L(13.0f, 13.4f, 13.0f, 11.6f);
        break;

    // --- Character-Themed Action & Toy Icons ---
    case ActCheek: // Gentle curved fox cheek + heart
        Arc(6.2f, 9.0f, 4.2f, 4.2f, 115.f, 180.f);
        Heart(11.4f, 6.6f, 2.8f, true);
        break;
    case ActBoop: // Nose tip + playful boop rays
        C(7.0f, 9.2f, 2.2f, 1.8f, true);
        L(10.4f, 4.8f, 12.8f, 3.2f);
        L(11.4f, 7.8f, 14.0f, 7.6f);
        L(10.4f, 10.8f, 12.6f, 12.4f);
        break;
    case ActHug: // Warm heart nestled inside two curved paws
        Heart(8.0f, 6.6f, 3.4f, false);
        Arc(4.8f, 10.4f, 2.8f, 2.8f, 75.f, 150.f);
        Arc(11.2f, 10.4f, 2.8f, 2.8f, -45.f, 150.f);
        break;
    case ActBelly: // Soft circular belly + gentle wave strokes
        Arc(8.0f, 9.6f, 5.0f, 3.4f, 185.f, 170.f);
        Arc(5.6f, 5.2f, 1.8f, 1.2f, 190.f, 160.f);
        Arc(10.4f, 5.2f, 1.8f, 1.2f, 190.f, 160.f);
        C(8.0f, 10.6f, 1.1f, 1.1f, true);
        break;
    case ActNip: // Cute cheeky smile + single little fang + soothing droplet
        Arc(7.6f, 6.2f, 4.6f, 4.0f, 18.f, 144.f);
        {
            D2D1_POINT_2F f[] = {{9.2f, 9.6f}, {10.4f, 12.2f}, {11.5f, 9.2f}};
            Poly(f, 3, true, true);
        }
        C(5.2f, 5.2f, 1.0f, 1.0f, true);
        C(10.8f, 5.2f, 1.0f, 1.0f, true);
        break;
    case ActHiss: { // Puffed spicy zigzag + perked fox ears
        D2D1_POINT_2F z[] = {{3.0f, 4.2f}, {6.6f, 2.6f}, {5.6f, 6.4f}};
        Poly(z, 3, false, false);
        D2D1_POINT_2F z2[] = {{13.0f, 4.2f}, {9.4f, 2.6f}, {10.4f, 6.4f}};
        Poly(z2, 3, false, false);
        D2D1_POINT_2F bolt[] = {{5.0f, 10.2f}, {7.4f, 8.8f}, {8.6f, 11.4f}, {11.2f, 9.8f}};
        Poly(bolt, 4, false, false);
        break;
    }
    case ActMedic: // Crisp Sussurro clinical cross inside soft badge
        R(2.2f, 2.2f, 11.6f, 11.6f, 3.0f);
        L(8.0f, 5.0f, 8.0f, 11.0f);
        L(5.0f, 8.0f, 11.0f, 8.0f);
        break;
    case ActRun:
        L(2.4f, 5.4f, 7.6f, 5.4f);
        L(3.6f, 8.6f, 9.6f, 8.6f);
        L(2.0f, 11.8f, 6.8f, 11.8f);
        {
            D2D1_POINT_2F a[] = {{10.4f, 4.8f}, {13.6f, 8.0f}, {10.4f, 11.2f}};
            Poly(a, 3, false, false);
        }
        break;
    case ActSnow:
        L(8.0f, 2.2f, 8.0f, 13.8f);
        L(3.0f, 5.1f, 13.0f, 10.9f);
        L(13.0f, 5.1f, 3.0f, 10.9f);
        C(8.0f, 8.0f, 1.3f, 1.3f, true);
        break;
    case ToyNone:
        C(8.0f, 8.0f, 5.2f, 5.2f);
        L(4.4f, 11.6f, 11.6f, 4.4f);
        break;
    case ToyYarn:
        C(7.4f, 7.6f, 4.8f, 4.8f);
        Arc(5.6f, 6.6f, 4.2f, 3.6f, -35.f, 115.f);
        Arc(9.4f, 8.6f, 4.2f, 3.6f, 145.f, 115.f);
        Arc(12.2f, 12.6f, 2.2f, 1.4f, 170.f, 170.f);
        break;
    case ToyMouse:
        C(7.4f, 9.4f, 4.0f, 2.7f);
        C(4.6f, 6.2f, 1.6f, 1.6f);
        C(4.0f, 9.0f, 0.7f, 0.7f, true);
        Arc(12.6f, 10.4f, 2.4f, 2.2f, -110.f, 210.f);
        break;
    case ToyFeather: {
        ID2D1PathGeometry* geo = nullptr;
        if (SUCCEEDED(fac->CreatePathGeometry(&geo))) {
            ID2D1GeometrySink* sink = nullptr;
            if (SUCCEEDED(geo->Open(&sink))) {
                sink->BeginFigure(D2D1::Point2F(3.2f, 12.8f), D2D1_FIGURE_BEGIN_HOLLOW);
                sink->AddBezier(D2D1::BezierSegment(
                    D2D1::Point2F(4.0f, 6.0f), D2D1::Point2F(8.0f, 3.0f), D2D1::Point2F(13.2f, 2.8f)));
                sink->AddBezier(D2D1::BezierSegment(
                    D2D1::Point2F(12.6f, 8.2f), D2D1::Point2F(9.4f, 11.8f), D2D1::Point2F(3.2f, 12.8f)));
                sink->EndFigure(D2D1_FIGURE_END_OPEN);
                sink->Close(); sink->Release();
                rt->DrawGeometry(geo, br, strokeW, st);
            }
            geo->Release();
        }
        L(2.4f, 13.6f, 10.8f, 5.2f);
        break;
    }
    case ToyFish: {
        C(6.8f, 8.0f, 4.4f, 3.0f);
        D2D1_POINT_2F tail[] = {{11.0f, 8.0f}, {14.0f, 5.2f}, {14.0f, 10.8f}};
        Poly(tail, 3, true, false);
        C(4.6f, 7.6f, 0.85f, 0.85f, true);
        break;
    }
    case ToyRandom:
        R(2.8f, 2.8f, 10.4f, 10.4f, 2.5f);
        C(5.8f, 5.8f, 0.9f, 0.9f, true);
        C(10.2f, 5.8f, 0.9f, 0.9f, true);
        C(5.8f, 10.2f, 0.9f, 0.9f, true);
        C(10.2f, 10.2f, 0.9f, 0.9f, true);
        break;
    case Eye:
        Arc(8.0f, 9.6f, 6.2f, 4.8f, 210.f, 120.f);
        Arc(8.0f, 6.4f, 6.2f, 4.8f, 30.f, 120.f);
        C(8.0f, 8.0f, 2.1f, 2.1f);
        break;
    case GpuChip:
        R(4.0f, 4.0f, 8.0f, 8.0f, 1.8f);
        R(6.4f, 6.4f, 3.2f, 3.2f, 0.6f, true);
        L(6.2f, 2.0f, 6.2f, 4.0f); L(9.8f, 2.0f, 9.8f, 4.0f);
        L(6.2f, 12.0f, 6.2f, 14.0f); L(9.8f, 12.0f, 9.8f, 14.0f);
        L(2.0f, 6.2f, 4.0f, 6.2f); L(2.0f, 9.8f, 4.0f, 9.8f);
        L(12.0f, 6.2f, 14.0f, 6.2f); L(12.0f, 9.8f, 14.0f, 9.8f);
        break;
    case Keyboard:
        R(1.8f, 4.2f, 12.4f, 7.6f, 1.8f);
        L(4.2f, 6.8f, 5.2f, 6.8f); L(7.5f, 6.8f, 8.5f, 6.8f); L(10.8f, 6.8f, 11.8f, 6.8f);
        L(5.0f, 9.4f, 11.0f, 9.4f);
        break;
    }

    rt->SetTransform(saved);
}

} // namespace uiicons
