#pragma once
// Global Language Selector — permanently visible in the top header bar regardless of active
// language or tab, always labelled with the globe icon + "Language" + ISO code.
// Never translates native language endonyms through a language pack.
namespace localePicker {
constexpr int button = 25;
int cursor = -1, hoverRow = -1, down = -1;
bool open() { return cursor >= 0; }

// Popup anchored directly beneath the top-bar Language pill (x=242, y=12, w=146, h=32)
constexpr int menuX = 242, menuY = 48, menuW = 224, rowH = 34;

Box row(int i) {
    return {menuX + 8, menuY + 8 + rowH * i + (i == 6 ? 9 : 0), menuW - 16, rowH - 2};
}

Box customImportRow() {
    return {menuX + 8, menuY + 8 + rowH * localeCount + 10, menuW - 16, rowH - 2};
}

int totalMenuH() { return 16 + rowH * (localeCount + 1) + 12; }

int index(int x, int y) {
    for (int i = 0; i < localeCount; ++i)
        if (tailor::contains(row(i), x, y)) return i;
    if (tailor::contains(customImportRow(), x, y)) return localeCount;
    return -1;
}

void close() {
    cursor = hoverRow = down = -1;
    over = -1;
    refreshUI();
}

void toggle() {
    if (open()) { close(); return; }
    focus = -1; hoverRow = down = -1; cursor = 0;
    for (int i = 0; i < localeCount; ++i)
        if (localeOrder[i] == opt.language) cursor = i;
    if (opt.language == 6) cursor = localeCount;
    refreshUI();
}

void choose(int i) {
    close();
    if (i >= 0 && i < localeCount) {
        chooseLanguage(localeOrder[i]);
    } else if (i == localeCount) {
        studio(515, 0, 0); // Import custom UTF-8 language file
    }
}

bool key(WPARAM k) {
    if (k == 'L' && (GetKeyState(VK_CONTROL) & 0x8000)) { toggle(); return true; }
    if (!open()) return false;
    const int nRows = localeCount + 1;
    int delta = 0;
    if (k == VK_ESCAPE || (k >= VK_F6 && k <= VK_F9) || k == VK_F5 || k == VK_F4 || k == VK_F3 || k == VK_F2 || k == VK_F1) {
        close();
        return k == VK_ESCAPE;
    }
    if (k == VK_SPACE || k == VK_RETURN) { choose(cursor); return true; }
    if (k == VK_DOWN || k == VK_RIGHT) delta = 1;
    if (k == VK_UP || k == VK_LEFT) delta = -1;
    if (k == VK_TAB) delta = (GetKeyState(VK_SHIFT) < 0) ? -1 : 1;
    cursor = (cursor + delta + nRows) % nRows;
    if (k == VK_HOME) cursor = 0;
    if (k == VK_END) cursor = nRows - 1;
    hoverRow = -1;
    refreshUI();
    return true;
}

void badge(Canvas& c) {
    Box b = controls[button];
    bool isOpen = open();
    bool hot = (over == button) || isOpen;
    bool pressed = (dragging == button);
    uint32_t fill = isOpen ? th.medicSoft : pressed ? th.ctrlDown : hot ? th.ctrlHover : th.ctrl;
    uint32_t stroke = isOpen ? th.medic : hot ? th.borderStrong : th.border;
    c.roundRect(float(b.x), float(b.y), float(b.w), float(b.h), 10.f, fill, 1.f, stroke, isOpen ? 1.3f : 1.f);
    c.icon(float(b.x) + 10.f, float(b.y) + (float(b.h) - 15.f) * 0.5f, uiicons::Globe, th.medic, 15.f);
    c.text(L"Language", {b.x + 29, b.y, 64, b.h}, uid2d::FontSmallBold, isOpen ? th.medicInk : th.textPrimary, DT_LEFT);
    // Compact language code pill
    c.roundRect(float(b.x + 95), float(b.y + 7), 26.f, float(b.h - 14), 5.f,
                isOpen ? th.medic : th.cardInset, isOpen ? 0.20f : 1.f, th.borderSubtle, 0.8f);
    c.text(localeCode[languageId], {b.x + 95, b.y, 26, b.h}, uid2d::FontCaption, isOpen ? th.medicInk : th.textSecondary, DT_CENTER);
    c.icon(float(b.x + b.w) - 19.f, float(b.y) + (float(b.h) - 12.f) * 0.5f,
           isOpen ? uiicons::ChevronUp : uiicons::ChevronDown, th.textMuted, 12.f);
}

void draw(Canvas& c) {
    if (!open()) return;
    int h = totalMenuH();
    // Soft multi-layer elevation shadow
    c.roundRect(float(menuX) + 1.f, float(menuY) + 6.f, float(menuW), float(h), 14.f, th.shadow, th.light ? 0.16f : 0.45f);
    c.roundRect(float(menuX), float(menuY) + 2.f, float(menuW), float(h), 14.f, th.shadow, th.light ? 0.10f : 0.28f);
    c.roundRect(float(menuX), float(menuY), float(menuW), float(h), 14.f, th.card, 1.f, th.border, 1.f);

    // Hairline before Auto + Custom section
    c.hline(float(menuX + 14), float(menuY + 8 + rowH * 6 + 3), float(menuW - 28));

    for (int i = 0; i < localeCount; ++i) {
        int id = localeOrder[i];
        bool checked = (opt.language == id);
        bool active = (hoverRow >= 0 ? hoverRow : cursor) == i;
        Box r = row(i);
        if (checked || active) {
            c.roundRect(float(r.x), float(r.y), float(r.w), float(r.h), 8.f,
                        checked ? th.medicSoft : th.ctrlHover, 1.f,
                        checked ? th.medic : active ? th.borderStrong : 0xFFFFFFFFu, checked ? 1.1f : 0.8f);
        }
        if (checked) {
            c.icon(float(r.x) + 10.f, float(r.y) + (float(r.h) - 13.f) * 0.5f, uiicons::Check, th.medic, 13.f);
        }
        const wchar_t* name = (id == 5) ? L"Auto (System)" : languages[id];
        c.text(name, {r.x + 30, r.y, 128, r.h}, checked ? uid2d::FontBodyBold : uid2d::FontBody,
               checked ? th.medicInk : th.textPrimary, DT_LEFT);
        const wchar_t* code = (id == 5) ? localeCode[systemLocale(GetUserDefaultUILanguage())] : localeCode[id];
        c.text(code, {r.x + 160, r.y, 38, r.h}, uid2d::FontMono, checked ? th.medic : th.textMuted, DT_RIGHT);
    }

    // Custom translation file entry
    {
        Box r = customImportRow();
        bool checked = (opt.language == 6);
        bool active = (hoverRow >= 0 ? hoverRow : cursor) == localeCount;
        if (checked || active) {
            c.roundRect(float(r.x), float(r.y), float(r.w), float(r.h), 8.f,
                        checked ? th.medicSoft : th.ctrlHover, 1.f,
                        checked ? th.medic : active ? th.borderStrong : 0xFFFFFFFFu, checked ? 1.1f : 0.8f);
        }
        c.icon(float(r.x) + 10.f, float(r.y) + (float(r.h) - 13.f) * 0.5f,
               checked ? uiicons::Check : uiicons::ImportDoc, checked ? th.medic : th.textMuted, 13.f);
        c.text(tr(L"自定义语言"), {r.x + 30, r.y, 128, r.h}, checked ? uid2d::FontBodyBold : uid2d::FontSmall,
               checked ? th.medicInk : th.textSecondary, DT_LEFT);
        c.text(L"UTF-8", {r.x + 154, r.y, 44, r.h}, uid2d::FontCaption, th.textMuted, DT_RIGHT);
    }
}
} // namespace localePicker
