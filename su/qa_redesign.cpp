// Comprehensive offscreen QA & visual verification suite for the redesigned su-cursor UI.
// Renders all pages, 8 outfits, dark/light themes, 6 languages, 5 DPIs (100-200%),
// keyboard focus state, Language dropdown, Runway, Guide, Fur Palette, and Tray Flyout.
#define FOX_QA_LAYOUT
#include "host.cpp"
#include <cassert>

static void saveSurfacePng(const Surface& surf, const wstring& path) {
    const CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0, 0, 0xf8, 0x1e, 0xf3, 0x2e}};
    GdiFlush();
    Gdiplus::Bitmap bmp(surf.n, surf.rows, surf.n * 4, PixelFormat32bppRGB, (BYTE*)surf.pixels);
    assert(bmp.Save(path.c_str(), &png, nullptr) == Gdiplus::Ok);
}

static void assertAllHits() {
    using namespace ui;
    for (int i = 0; i < count; ++i) {
        if ((page != 0 || runway.active()) && ((i >= 4 && i <= 14) || i == 21 || i == 22)) continue;
        Box b = controls[i];
        if (i == 23 && !opt.snowcap()) {
            assert(hit(b.x + b.w / 2, b.y + b.h / 2) < 0);
            continue;
        }
        if (usable(i)) {
            assert(hit(b.x + b.w / 2, b.y + b.h / 2) == i);
        }
    }
    for (const auto& s : slots) {
        Box b = s.b;
        assert(b.x >= 0 && b.y >= 0 && b.x + b.w <= width && b.y + b.h <= height);
        int got = appHit(b.x + b.w / 2, b.y + b.h / 2);
        assert(got == s.id);
    }
}

int wmain(int argc, wchar_t** argv) {
    if (argc != 2) return 1;
    wstring outDir = argv[1];
    Gdiplus::GdiplusStartupInput gd; ULONG_PTR token = 0;
    assert(Gdiplus::GdiplusStartup(&token, &gd, nullptr) == Gdiplus::Ok);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    using namespace ui;
    login = 0;
    ini = outDir + L"\\qa_redesign.ini";

    // 1. Verify persistence, localeMenu, and festival rules
    opt = Options{};
    opt.language = 5; opt.sync(true); initLanguage();
    for (int id : localeOrder) {
        chooseLanguage(id);
        opt.sync(true); assert(!opt.failed);
        Options loaded; loaded.sync(false); assert(loaded.language == id);
        HMENU m = localeMenu(); assert(m && GetMenuItemCount(m) == localeCount + 1);
        DestroyMenu(m);
    }
    puts("PASS locale persistence & localeMenu compatibility");

    // 2. Render key screens at 200% DPI (192) in Dark & Light (ZH + EN)
    auto renderShot = [&](const wstring& name) {
        assert(sheet.fit(z(width), z(height)));
        turntable.stop();
        Canvas(sheet.dc, false).draw();
        for (int k = 0; k < 2; ++k) { Sleep(15); livePreview(sheet.dc); }
        Canvas(sheet.dc, false).draw();
        assertAllHits();
        if (!runway.active() && (page == 3 || page == 4)) {
            auto entry = [](int cmd) {
                return std::count_if(slots.begin(), slots.end(), [=](const auto& s) { return s.id == cmd; });
            };
            assert(entry(packs::openLibrary) == 1);
            if (page == 3) assert(entry(packs::openUpdate) == 1);
        }
        saveSurfacePng(sheet, outDir + L"\\" + name + L".png");
    };

    scale = 192;
    for (int light : {0, 1}) {
        wstring thm = light ? L"light" : L"dark";
        opt = Options{}; opt.language = 0; opt.light = light;
        opt.day(2026, 12, 31); opt.selectOutfit(1); // Winter
        styles = StyleBook{}; initLanguage();
        angle = -.85; turning = false; focus = -1; runway.stop();

        // Page 0: Follow & Display
        page = 0; guide = false; furUI::open = false; playTab = 0;
        renderShot(L"01_follow_" + thm);

        // Language Picker Dropdown Open
        change(localePicker::button, 0);
        assert(localePicker::open());
        Canvas(sheet.dc, false).draw();
        for (int i = 0; i < localeCount; ++i) {
            auto b = localePicker::row(i);
            assert(localePicker::index(b.x + b.w / 2, b.y + b.h / 2) == i);
        }
        saveSurfacePng(sheet, outDir + L"\\02_lang_open_" + thm + L".png");
        localePicker::close();

        // Page 4: Boutique Wardrobe Gallery
        page = 4; opt.selectOutfit(7); angle = -.62;
        renderShot(L"03_wardrobe_" + thm);

        // Page 1: Actions - Tab 0 (Cuddles & Outfit)
        page = 1; playTab = 0; demo = Sequence::Cheek; toyDemo = 0; demoStart = now() - 1.25;
        renderShot(L"04_play_cuddles_" + thm);

        // Page 1: Actions - Tab 1 (Basics & Sleep)
        playTab = 1; demo = Life::Sleep; demoStart = now() - 1.5;
        renderShot(L"05_play_basics_" + thm);

        // Page 1: Actions - Tab 2 (Special)
        playTab = 2; demo = Life::Heal; demoStart = now() - 0.9;
        renderShot(L"06_play_special_" + thm);

        // Page 1: Actions - Tab 3 (Toys)
        playTab = 3; demo = 0; toyDemo = 1; demoStart = now() - 1.8;
        renderShot(L"07_play_toys_" + thm);

        // Page 1: Interactive Guide
        guide = true; toyDemo = 0; demo = Life::Purr; demoStart = now() - 0.6;
        renderShot(L"08_guide_" + thm);
        guide = false;

        // Page 2: Style Atelier
        page = 2; furUI::open = false; demo = 0; toyDemo = 0;
        renderShot(L"09_style_" + thm);

        // Page 2: Fur Palette
        furUI::enter();
        renderShot(L"10_fur_" + thm);
        furUI::open = false;

        // Page 3: Preferences
        page = 3;
        renderShot(L"11_prefs_" + thm);

        // Runway Mode (F5)
        page = 0; studio(Runway::command, 0, 0);
        runway.pick(0, 0, now() - 0.9);
        renderShot(L"12_runway_" + thm);
        runway.stop();

        // Keyboard Focus State showcase
        page = 0; focus = 4; // Slider 0 focused
        renderShot(L"13_focus_" + thm);
        focus = -1;

        // Direct2D Tray Flyout + Language & Actions Sub-Flyout composite!
        {
            Surface traySnap;
            int cw = z(trayMenu::kMainW + 16 + trayMenu::kSubW);
            int ch = z(trayMenu::kMainH + 24);
            assert(traySnap.fit(cw, ch));
            // Fill neutral backdrop
            uint32_t bgCol = light ? 0xFFE6E1EB : 0xFF0E1018;
            std::fill(traySnap.pixels, traySnap.pixels + cw * ch, bgCol);

            Surface mainS, subS;
            assert(mainS.fit(z(trayMenu::kMainW), z(trayMenu::kMainH)));
            std::vector<trayMenu::Slot> ms, ss;
            trayMenu::paintMainClean(mainS.dc, scale, Settings, -1, trayMenu::SubActions, ms);
            BitBlt(traySnap.dc, z(8), z(12), mainS.n, mainS.rows, mainS.dc, 0, 0, SRCCOPY);

            int sh = trayMenu::subHeight(trayMenu::SubActions);
            assert(subS.fit(z(trayMenu::kSubW), z(sh)));
            trayMenu::paintSub(subS.dc, scale, trayMenu::SubActions, 200 + Sequence::Belly, ss);
            BitBlt(traySnap.dc, z(trayMenu::kMainW + 16), z(42), subS.n, subS.rows, subS.dc, 0, 0, SRCCOPY);

            auto has = [](const auto& menu, int id) {
                return std::count_if(menu.begin(), menu.end(), [=](const auto& s){return s.cmd == id;}) == 1;
            };
            assert(has(ms, packs::openLibrary) && has(ms, packs::openUpdate));
            const int before = styles.count;
            styles.count = StyleBook::capacity;
            for (int kind : {trayMenu::SubActions, trayMenu::SubLooks}) {
                std::vector<trayMenu::Slot> all;
                for (int i = 0; i < trayMenu::pages(kind); ++i) {
                    trayMenu::st.page = i;
                    const int height = trayMenu::subHeight(kind);
                    assert(subS.fit(z(trayMenu::kSubW), z(height)));
                    trayMenu::paintSub(subS.dc, scale, kind, -1, ss);
                    assert(has(ss, trayMenu::pageBack) == (i > 0));
                    assert(has(ss, trayMenu::pageNext) == (i + 1 < trayMenu::pages(kind)));
                    int bottom = 0;
                    for (const auto& entry : ss) {
                        const auto& b = entry.b;
                        assert(b.y >= bottom && b.y + b.h <= height);
                        if (entry.cmd < trayMenu::pageBack) bottom = b.y + b.h;
                        all.push_back(entry);
                    }
                }
                if (kind == trayMenu::SubActions) {
                    for (int k = 1; k < Life::Last; ++k) assert(has(all, 200+k));
                } else {
                    for (int k = 0; k < styles.count; ++k) assert(has(all, 400+k));
                }
            }
            styles.count = before;
            trayMenu::st.page = 0;
            puts("PASS model library, updater, full tray action and style lists");
            saveSurfacePng(traySnap, outDir + L"\\14_tray_" + thm + L".png");
        }
    }

    // 3. All 8 Outfits Showcase (including Christmas unlocked on 12/25!)
    scale = 192; opt.light = 0; opt.language = 0; initLanguage(); page = 4;
    for (int i = 0; i < 8; ++i) {
        if (i == 6) opt.day(2026, 12, 25);
        else opt.day(2026, 12, 31);
        assert(opt.selectOutfit(i));
        angle = -.78; demo = Sequence::One; demoStart = now() - 0.7;
        renderShot(L"outfit_" + std::to_wstring(i));
    }

    // 4. All 6 Built-in Languages Check (Dark & Light, Follow + Play + Style + Prefs + Wardrobe)
    scale = 144; // 150% DPI
    opt.day(2026, 12, 31); opt.selectOutfit(0);
    for (int lang : {0, 1, 2, 3, 4, 7}) {
        opt.language = lang; opt.light = (lang == 1 || lang == 3) ? 1 : 0;
        initLanguage();
        for (int pg : {0, 4, 1, 2, 3}) {
            page = pg; playTab = 0; furUI::open = false; guide = false;
            renderShot(L"lang_" + std::to_wstring(lang) + L"_p" + std::to_wstring(pg));
        }
    }

    // 5. All 5 DPI Scales (100%, 125%, 150%, 175%, 200%)
    opt = Options{}; opt.language = 0; opt.light = 0; opt.day(2026, 12, 31); opt.selectOutfit(1);
    initLanguage(); page = 0;
    for (int dpi : {96, 120, 144, 168, 192}) {
        scale = dpi;
        renderShot(L"dpi_" + std::to_wstring(dpi));
    }

    // 6. Clean Teardown Verification
    turntable.stop();
    sheet.clear();
    preview.clear();
    landscape.clear();
    typography.clear();
    uid2d::engine.release();
    Gdiplus::GdiplusShutdown(token);
    puts("PASS qa_redesign: all pages, 8 outfits, 2 themes, 6 languages, 5 DPIs, tray, focus, hit-boxes");
    return 0;
}
