#pragma once
#include <cstdint>
#include <algorithm>
#include <cmath>
#include "ui-d2d.hpp"

// su-cursor Atelier Design System Tokens
// Character: Sussurro (gentle, clinical precision, pink fox ears, blue eyes, ahoge).
// Two carefully crafted themes (Velvet Night Atelier & Warm Clinical Porcelain)
// with subtle, harmonious outfit-reactive accent shifts.
namespace uitokens {

// Unified Layout Dimensions (Logical DIPs, 4px spatial rhythm)
constexpr int kWinW = 980;
constexpr int kWinH = 656;
constexpr int kHeaderH = 56;
constexpr int kStageColW = 376;
constexpr int kStagePad = 18;
constexpr int kViewX = 18;
constexpr int kViewY = 104;
constexpr int kViewSide = 340;
constexpr int kWorkX = 400;
constexpr int kWorkW = 556;

// Radii
constexpr float kRadStage = 18.f;
constexpr float kRadCard  = 14.f;
constexpr float kRadCtrl  = 9.f;
constexpr float kRadPill  = 16.f;
constexpr float kRadMini  = 10.f;

struct OutfitAccent {
    uint32_t darkAccent, darkSoft, darkInk, darkGlow;
    uint32_t lightAccent, lightSoft, lightInk, lightGlow;
    uint32_t swatchA, swatchB;
};

// Tasteful outfit-reactive accents (restrained saturation, AA+ legibility in both themes)
inline constexpr OutfitAccent kOutfitAccents[8] = {
    // 0: Original Cape — Sussurro Signature Sakura Rose + Medical Sky
    {0xF089A8, 0x342130, 0xFFBCD0, 0x4E2E46,  0xC64B74, 0xFBEBF1, 0x992D53, 0xFDE0EA,  0xFFB2C3, 0x56ACBE},
    // 1: Winter — Warm Berry Crimson & Cream
    {0xF0788A, 0x37212A, 0xFFB8C3, 0x522B39,  0xBE3E55, 0xFCEBED, 0x93263C, 0xFCDCE1,  0xFFCADA, 0xC94156},
    // 2: Swim — Soft Wisteria Lilac & Sea Breeze
    {0xBA9BF2, 0x2B243E, 0xDCCBFF, 0x3C3159,  0x7A56B8, 0xF2ECFC, 0x593896, 0xE6DBFA,  0xD7B6E3, 0x62B8CE},
    // 3: Camo — Calm Botanical Sage & Blossom
    {0x7CC79D, 0x1D322B, 0xB3E9CB, 0x26443A,  0x327D57, 0xE8F6EE, 0x205C3D, 0xD7EFE1,  0xFFCADA, 0x6E8E68},
    // 4: Rescue — Clinical Cerulean & Signal Teal
    {0x66CED6, 0x1A3138, 0xAEECF1, 0x23444D,  0x1A7E8B, 0xE4F5F7, 0x125D67, 0xD3EEF2,  0xFFCADA, 0x3AA3AF},
    // 5: Concert — Warm Sunset Rose-Gold
    {0xEE9D7E, 0x362624, 0xFFCBB6, 0x4E342D,  0xB65E3B, 0xFBF0EA, 0x8A4123, 0xF9E0D4,  0xF5A0AC, 0xDFAC68},
    // 6: Noel — Holly Berry & Frost Blue
    {0xF07586, 0x39212A, 0xFFBAC4, 0x4F2A3A,  0xBD354B, 0xFCEBED, 0x912035, 0xFADAE0,  0xFFCADA, 0xD33B4E},
    // 7: Qipao — Cinnabar Silk & Warm Gold
    {0xF07C7C, 0x392225, 0xFFBEBE, 0x552B31,  0xC03A3E, 0xFCECEC, 0x932428, 0xFBDADA,  0xFFCADA, 0xCE3D43},
};

struct Theme {
    bool light = false;
    uint32_t winBg;
    uint32_t headerBg;
    uint32_t stageWell;
    uint32_t card;
    uint32_t cardInset;
    uint32_t ctrl;
    uint32_t ctrlHover;
    uint32_t ctrlDown;
    uint32_t ctrlDisabled;
    uint32_t borderSubtle;
    uint32_t border;
    uint32_t borderStrong;
    uint32_t shadow;

    uint32_t textPrimary;
    uint32_t textSecondary;
    uint32_t textMuted;
    uint32_t textDisabled;

    uint32_t accent;
    uint32_t accentSoft;
    uint32_t accentInk;
    uint32_t accentGlow;

    uint32_t medic;      // Sussurro's blue eyes / clinical cyan
    uint32_t medicSoft;
    uint32_t medicInk;

    uint32_t switchOff;
    uint32_t knob;
    uint32_t danger;
    uint32_t dangerSoft;
    uint32_t gold;
    uint32_t goldSoft;
    uint32_t success;
};

inline Theme buildTheme(bool light, int outfitIndex) {
    int idx = std::clamp(outfitIndex, 0, 7);
    const auto& oa = kOutfitAccents[idx];
    Theme t{};
    t.light = light;
    if (!light) {
        // Velvet Night Atelier
        t.winBg        = 0x151823;
        t.headerBg     = 0x191D2A;
        t.stageWell    = 0x1A1E2C;
        t.card         = 0x1E2332;
        t.cardInset    = 0x191D2B;
        t.ctrl         = 0x252B3D;
        t.ctrlHover    = 0x2E364C;
        t.ctrlDown     = 0x1D2231;
        t.ctrlDisabled = 0x1B1F2D;
        t.borderSubtle = 0x2A3044;
        t.border       = 0x363E57;
        t.borderStrong = 0x4A5575;
        t.shadow       = 0x090B12;

        t.textPrimary  = 0xF5F2F7;
        t.textSecondary= 0xB8BED1;
        t.textMuted    = 0x7E869E;
        t.textDisabled = 0x565D73;

        t.accent       = oa.darkAccent;
        t.accentSoft   = oa.darkSoft;
        t.accentInk    = oa.darkInk;
        t.accentGlow   = oa.darkGlow;

        t.medic        = 0x5ECAD6;
        t.medicSoft    = 0x1B323C;
        t.medicInk     = 0xA8EDF5;

        t.switchOff    = 0x3B435B;
        t.knob         = 0xFFFDFB;
        t.danger       = 0xF2778A;
        t.dangerSoft   = 0x3A2029;
        t.gold         = 0xF2C679;
        t.goldSoft     = 0x362C1E;
        t.success      = 0x6FD6A8;
    } else {
        // Warm Clinical Porcelain
        t.winBg        = 0xF6F3F7;
        t.headerBg     = 0xFCFBFD;
        t.stageWell    = 0xEFEAF3;
        t.card         = 0xFFFFFF;
        t.cardInset    = 0xF8F5FA;
        t.ctrl         = 0xFBF9FC;
        t.ctrlHover    = 0xF2EBF5;
        t.ctrlDown     = 0xE7DDEC;
        t.ctrlDisabled = 0xF4F1F6;
        t.borderSubtle = 0xE8E1EC;
        t.border       = 0xD8CEDE;
        t.borderStrong = 0xBEB1C7;
        t.shadow       = 0xB8AEC2;

        t.textPrimary  = 0x24202F;
        t.textSecondary= 0x5D566B;
        t.textMuted    = 0x8D859B;
        t.textDisabled = 0xB4ADC0;

        t.accent       = oa.lightAccent;
        t.accentSoft   = oa.lightSoft;
        t.accentInk    = oa.lightInk;
        t.accentGlow   = oa.lightGlow;

        t.medic        = 0x1A8193;
        t.medicSoft    = 0xE4F4F7;
        t.medicInk     = 0x116271;

        t.switchOff    = 0xC6BDCE;
        t.knob         = 0xFFFFFF;
        t.danger       = 0xC73654;
        t.dangerSoft   = 0xFCEBED;
        t.gold         = 0xB37618;
        t.goldSoft     = 0xFDF4E3;
        t.success      = 0x278F63;
    }
    return t;
}

// Lightweight UI micro-animation state (smooth toggle thumb + tab indicator)
struct MicroMotion {
    static constexpr int kMaxTracks = 24;
    struct Track { int id = -1; float val = 0.f; float target = 0.f; };
    Track tracks[kMaxTracks]{};
    double lastTick = 0.;

    float sample(int id, float desired) {
        for (auto& tr : tracks) {
            if (tr.id == id) {
                tr.target = desired;
                return tr.val;
            }
        }
        for (auto& tr : tracks) {
            if (tr.id < 0) {
                tr = {id, desired, desired};
                return desired;
            }
        }
        return desired;
    }

    // Returns true if any track is still moving and needs another UI repaint.
    bool step(double nowSec) {
        if (lastTick <= 0.) { lastTick = nowSec; return false; }
        float dt = float(std::clamp(nowSec - lastTick, 0.001, 0.08));
        lastTick = nowSec;
        float k = 1.f - std::exp(-20.f * dt);
        bool moving = false;
        for (auto& tr : tracks) {
            if (tr.id < 0) continue;
            float diff = tr.target - tr.val;
            if (std::abs(diff) < 0.008f) {
                if (tr.val != tr.target) { tr.val = tr.target; moving = true; }
            } else {
                tr.val += diff * k;
                moving = true;
            }
        }
        return moving;
    }

    void reset() {
        for (auto& tr : tracks) tr = {-1, 0.f, 0.f};
        lastTick = 0.;
    }
};

} // namespace uitokens
