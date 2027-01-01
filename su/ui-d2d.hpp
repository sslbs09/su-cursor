#pragma once
#include <d2d1.h>
#include <dwrite.h>
#include <cmath>
#include <algorithm>
#include <string>

// Lightweight dynamically-loaded Direct2D + DirectWrite graphics layer.
// Zero extra linker flags, zero DLLs loaded until the settings or tray UI opens,
// and complete resource teardown when the window closes.
namespace uid2d {

inline constexpr GUID kIID_ID2D1Factory =
    {0x06152247, 0x6f50, 0x465a, {0x92, 0x45, 0x11, 0x8b, 0xfd, 0x3b, 0x60, 0x07}};
inline constexpr GUID kIID_IDWriteFactory =
    {0xb859ee5a, 0xd838, 0x4b5b, {0xa2, 0xe8, 0x1a, 0xdc, 0x7d, 0x93, 0xdb, 0x48}};

using FnD2D1CreateFactory = HRESULT(WINAPI*)(D2D1_FACTORY_TYPE, REFIID, const D2D1_FACTORY_OPTIONS*, void**);
using FnDWriteCreateFactory = HRESULT(WINAPI*)(DWRITE_FACTORY_TYPE, REFIID, IUnknown**);

template <class T>
inline void safeRelease(T*& p) {
    if (p) { p->Release(); p = nullptr; }
}

inline D2D1_COLOR_F argb(uint32_t hex, float alpha = 1.f) {
    return D2D1::ColorF(
        ((hex >> 16) & 255) / 255.f,
        ((hex >> 8) & 255) / 255.f,
        (hex & 255) / 255.f,
        alpha);
}

inline D2D1_COLOR_F fromColorRef(COLORREF c, float alpha = 1.f) {
    return D2D1::ColorF(GetRValue(c) / 255.f, GetGValue(c) / 255.f, GetBValue(c) / 255.f, alpha);
}

inline COLORREF toColorRef(uint32_t hex) {
    return RGB((hex >> 16) & 255, (hex >> 8) & 255, hex & 255);
}

inline uint32_t mixHex(uint32_t a, uint32_t b, float t) {
    t = std::clamp(t, 0.f, 1.f);
    auto ch = [&](int s) -> uint32_t {
        float va = float((a >> s) & 255), vb = float((b >> s) & 255);
        return uint32_t(std::clamp(int(std::lround(va + (vb - va) * t)), 0, 255)) << s;
    };
    return ch(16) | ch(8) | ch(0);
}

enum FontRole {
    FontCaption = 0,   // 11.0 DIP regular - micro hints, sub-labels
    FontSmall,         // 12.0 DIP medium  - chips, pills, badges
    FontSmallBold,     // 12.0 DIP semibold- active chips, pills
    FontBody,          // 13.0 DIP regular - standard control labels
    FontBodyBold,      // 13.0 DIP semibold- emphasized labels, tab active
    FontSubhead,       // 14.5 DIP semibold- card headers, character name
    FontTitle,         // 18.5 DIP bold    - page section title
    FontBrand,         // 15.5 DIP bold    - su-cursor wordmark
    FontMono,          // 11.5 DIP medium  - hex codes, numeric counters
    FontCount
};

struct Engine {
    HMODULE d2dMod = nullptr;
    HMODULE dwMod = nullptr;
    ID2D1Factory* factory = nullptr;
    IDWriteFactory* dwrite = nullptr;
    ID2D1DCRenderTarget* rt = nullptr;
    ID2D1SolidColorBrush* brush = nullptr;
    ID2D1StrokeStyle* roundStroke = nullptr;
    ID2D1StrokeStyle* dashStroke = nullptr;
    IDWriteTextFormat* formats[FontCount]{};
    IDWriteInlineObject* ellipsis[FontCount]{};
    ID2D1Bitmap* outfitMinis[8]{};
    int loadedLocale = -1;
    bool initialized = false;
    bool failed = false;

    bool ensure() {
        if (initialized) return true;
        if (failed) return false;
        d2dMod = LoadLibraryExW(L"d2d1.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        dwMod = LoadLibraryExW(L"dwrite.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!d2dMod || !dwMod) { failed = true; release(); return false; }
        auto pD2D = reinterpret_cast<FnD2D1CreateFactory>(GetProcAddress(d2dMod, "D2D1CreateFactory"));
        auto pDW = reinterpret_cast<FnDWriteCreateFactory>(GetProcAddress(dwMod, "DWriteCreateFactory"));
        if (!pD2D || !pDW) { failed = true; release(); return false; }
        if (FAILED(pD2D(D2D1_FACTORY_TYPE_SINGLE_THREADED, kIID_ID2D1Factory, nullptr, reinterpret_cast<void**>(&factory)))) {
            failed = true; release(); return false;
        }
        if (FAILED(pDW(DWRITE_FACTORY_TYPE_SHARED, kIID_IDWriteFactory, reinterpret_cast<IUnknown**>(&dwrite)))) {
            failed = true; release(); return false;
        }
        D2D1_RENDER_TARGET_PROPERTIES props = D2D1::RenderTargetProperties(
            D2D1_RENDER_TARGET_TYPE_DEFAULT,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED),
            96.f, 96.f, D2D1_RENDER_TARGET_USAGE_GDI_COMPATIBLE);
        if (FAILED(factory->CreateDCRenderTarget(&props, &rt))) {
            failed = true; release(); return false;
        }
        rt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
        if (FAILED(rt->CreateSolidColorBrush(D2D1::ColorF(1.f, 1.f, 1.f, 1.f), &brush))) {
            failed = true; release(); return false;
        }
        D2D1_STROKE_STYLE_PROPERTIES sp{};
        sp.startCap = D2D1_CAP_STYLE_ROUND;
        sp.endCap = D2D1_CAP_STYLE_ROUND;
        sp.dashCap = D2D1_CAP_STYLE_ROUND;
        sp.lineJoin = D2D1_LINE_JOIN_ROUND;
        sp.miterLimit = 4.f;
        factory->CreateStrokeStyle(&sp, nullptr, 0, &roundStroke);

        D2D1_STROKE_STYLE_PROPERTIES dsp = sp;
        dsp.dashStyle = D2D1_DASH_STYLE_CUSTOM;
        const float dashes[] = {2.5f, 3.0f};
        factory->CreateStrokeStyle(&dsp, dashes, 2, &dashStroke);

        initialized = true;
        return true;
    }

    void clearFormats() {
        for (int i = 0; i < FontCount; ++i) {
            safeRelease(ellipsis[i]);
            safeRelease(formats[i]);
        }
        loadedLocale = -1;
    }

    void ensureFormats(int localeId) {
        if (!ensure()) return;
        if (loadedLocale == localeId && formats[0]) return;
        clearFormats();
        loadedLocale = localeId;

        const wchar_t* uiFamily =
            localeId == 7 ? L"Malgun Gothic" :
            localeId == 2 ? L"Yu Gothic UI" :
            (localeId == 0 || localeId == 6) ? L"Microsoft YaHei UI" : L"Segoe UI";
        const wchar_t* locName =
            localeId == 7 ? L"ko-KR" :
            localeId == 2 ? L"ja-JP" :
            localeId == 3 ? L"fr-FR" :
            localeId == 4 ? L"es-ES" :
            localeId == 1 ? L"en-US" : L"zh-CN";

        struct Spec { float size; DWRITE_FONT_WEIGHT weight; const wchar_t* family; };
        const Spec specs[FontCount] = {
            {11.0f, DWRITE_FONT_WEIGHT_NORMAL,    uiFamily},     // FontCaption
            {12.0f, DWRITE_FONT_WEIGHT_NORMAL,    uiFamily},     // FontSmall
            {12.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD, uiFamily},     // FontSmallBold
            {13.0f, DWRITE_FONT_WEIGHT_NORMAL,    uiFamily},     // FontBody
            {13.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD, uiFamily},     // FontBodyBold
            {14.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD, uiFamily},     // FontSubhead
            {18.5f, DWRITE_FONT_WEIGHT_BOLD,      uiFamily},     // FontTitle
            {15.5f, DWRITE_FONT_WEIGHT_BOLD,      L"Segoe UI"},  // FontBrand
            {11.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD, L"Consolas"},  // FontMono
        };
        for (int i = 0; i < FontCount; ++i) {
            dwrite->CreateTextFormat(
                specs[i].family, nullptr, specs[i].weight,
                DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                specs[i].size, locName, &formats[i]);
            if (formats[i]) {
                formats[i]->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
                formats[i]->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                dwrite->CreateEllipsisTrimmingSign(formats[i], &ellipsis[i]);
                DWRITE_TRIMMING trim{DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0};
                formats[i]->SetTrimming(&trim, ellipsis[i]);
            }
        }
    }

    ID2D1Bitmap* outfitBitmap(int index, const unsigned (*miniTable)[88 * 76]) {
        if (!ensure() || index < 0 || index >= 8) return nullptr;
        if (outfitMinis[index]) return outfitMinis[index];
        D2D1_BITMAP_PROPERTIES bp = D2D1::BitmapProperties(
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
        rt->CreateBitmap(D2D1::SizeU(88, 76), miniTable[index], 88 * 4, &bp, &outfitMinis[index]);
        return outfitMinis[index];
    }

    float measureWidth(const std::wstring& s, FontRole role, int localeId) {
        ensureFormats(localeId);
        if (!dwrite || !formats[role] || s.empty()) return 0.f;
        IDWriteTextLayout* layout = nullptr;
        if (FAILED(dwrite->CreateTextLayout(s.c_str(), UINT32(s.size()), formats[role], 2000.f, 60.f, &layout)))
            return 0.f;
        DWRITE_TEXT_METRICS m{};
        layout->GetMetrics(&m);
        layout->Release();
        return m.widthIncludingTrailingWhitespace;
    }

    bool begin(HDC dc, int physW, int physH, int dpiScale, int localeId) {
        if (!ensure()) return false;
        ensureFormats(localeId);
        RECT rc{0, 0, physW, physH};
        if (FAILED(rt->BindDC(dc, &rc))) return false;
        rt->BeginDraw();
        float s = dpiScale / 96.f;
        rt->SetTransform(D2D1::Matrix3x2F::Scale(s, s));
        return true;
    }

    void end() {
        if (!rt) return;
        HRESULT hr = rt->EndDraw();
        if (hr == static_cast<HRESULT>(D2DERR_RECREATE_TARGET)) {
            releaseDeviceResources();
        }
    }

    void releaseDeviceResources() {
        for (auto& b : outfitMinis) safeRelease(b);
        safeRelease(brush);
        safeRelease(rt);
        initialized = false;
    }

    void release() {
        clearFormats();
        for (auto& b : outfitMinis) safeRelease(b);
        safeRelease(dashStroke);
        safeRelease(roundStroke);
        safeRelease(brush);
        safeRelease(rt);
        safeRelease(dwrite);
        safeRelease(factory);
        initialized = false;
        failed = false;
    }

    void unloadModules() {
        release();
        if (dwMod) { FreeLibrary(dwMod); dwMod = nullptr; }
        if (d2dMod) { FreeLibrary(d2dMod); d2dMod = nullptr; }
    }

    ~Engine() { unloadModules(); }
};

inline Engine engine;

} // namespace uid2d
