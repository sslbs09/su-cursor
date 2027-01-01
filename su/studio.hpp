#pragma once
int login = -2;
int adjust = -1;
int playTab = 0; // 0: Cuddles & Signature, 1: Basics & Sleep, 2: Special, 3: Toys

#include "style-panel.hpp"
#include "card-panel.hpp"
#include "gestures.hpp"
#include "template.hpp"

constexpr int order[] = {7,8,11,12,9,13,14,3,4,10,5,6,1,2,21,22,15,16,17,18,19,20,0,Life::Hiss};
static_assert(sizeof(order) / sizeof(order[0]) == Life::Last);

namespace localePicker { void toggle(); }

struct CommandBox { Box b; int id; };
std::vector<CommandBox> slots;

#include "fur-panel.hpp"

// Map action IDs to character-themed original vector icons
inline int actionIcon(int cue) {
    switch (cue) {
    case Sequence::Cheek: return uiicons::ActCheek;
    case Sequence::Boop:  return uiicons::ActBoop;
    case Sequence::Hug:   return uiicons::ActHug;
    case Sequence::Belly: return uiicons::ActBelly;
    case Sequence::Nuzzle:return uiicons::ActNip;
    case Life::Hiss:      return uiicons::ActHiss;
    case Life::Heal:
    case Life::Rest:      return uiicons::ActMedic;
    case Life::Sleep:
    case Life::Wake:      return uiicons::ActSleep;
    case Life::Run:
    case Life::Walk:      return uiicons::ActRun;
    case Life::Snow:
    case Life::Hunt:      return uiicons::ActSnow;
    case Life::Purr:      return uiicons::ActHug;
    case Sequence::One:
    case Sequence::Two:   return uiicons::Sparkle;
    default:              return uiicons::ActPaw;
    }
}

inline int toyIcon(int t) {
    switch (t) {
    case 0: return uiicons::ToyNone;
    case 1: return uiicons::ToyYarn;
    case 2: return uiicons::ToyMouse;
    case 3: return uiicons::ToyFeather;
    case 4: return uiicons::ToyFish;
    default: return uiicons::ToyRandom;
    }
}

inline void pages(Canvas& c) {
    slots.clear();
    auto button = [&](Box b, int id, const wstring& text, bool active = false,
                      int ic = -1, uid2d::FontRole role = uid2d::FontSmall, bool enabled = true) {
        slots.push_back({b, id});
        c.button(b, text, active, over == id, dragging == id, enabled, ic, role);
    };
    auto flip = [&](Box b, int id, const wstring& title, bool active,
                    uid2d::FontRole role = uid2d::FontSmall, bool useMedic = false) {
        slots.push_back({b, id});
        c.pillSwitch(b, title, active, over == id, dragging == id, id, true, role, useMedic);
    };

    // 1. Stage Runway Button right below 3D viewport (x: 18..198, y: 452..486)
    {
        auto title = runway.active()
            ? localText(L"结束巡演  Esc", L"End show  Esc", L"終了  Esc", L"Fin  Esc", L"Fin  Esc", L"종료  Esc")
            : localText(L"衣橱巡演  F5", L"Runway  F5", L"ショー  F5", L"Défilé  F5", L"Desfile  F5", L"의상 쇼  F5");
        button({18, 452, 178, 34}, Runway::command, title, runway.active(),
               runway.active() ? uiicons::Pause : uiicons::Sparkle, uid2d::FontSmall);
    }

    // 2. Top Right 5-Tab Segmented Navigation Bar (x: 400..956, y: 68..110)
    // Visual order: Follow (0), Wardrobe (4), Play (1), Style (2), More (3)
    // Preserves F1..F4 / page 0..3 backward compatibility!
    {
        c.roundRect(400.f, 68.f, 556.f, 42.f, 12.f, th.cardInset, 1.f, th.borderSubtle, 1.f);
        struct TabDef { int pg; int cmd; int ic; const wchar_t* label; };
        const TabDef nav[5] = {
            {0, 800, uiicons::NavFollow,   tr(L"跟随")},
            {4, 804, uiicons::NavWardrobe, localText(L"衣橱", L"Wardrobe", L"衣装", L"Tenues", L"Armario", L"옷장")},
            {1, 801, uiicons::NavPlay,     localText(L"动作与玩具", L"Play & toys", L"遊び方", L"Jeux", L"Juegos", L"동작·놀이")},
            {2, 802, uiicons::NavStyle,    tr(L"造型")},
            {3, 803, uiicons::NavMore,     tr(L"偏好")}
        };
        const int widths[5] = {96, 108, 134, 102, 100}; // sum=540 + 4*2 + 8 pad = 556
        int tx = 404;
        for (int i = 0; i < 5; ++i) {
            Box b{tx, 72, widths[i], 34};
            tx += widths[i] + 2;
            slots.push_back({b, nav[i].cmd});
            bool selected = !runway.active() && (page == nav[i].pg);
            bool hot = (over == nav[i].cmd);
            bool down = (dragging == nav[i].cmd);
            if (selected) {
                c.roundRect(float(b.x), float(b.y) + 1.f, float(b.w), float(b.h), 9.f,
                            th.shadow, th.light ? 0.08f : 0.25f);
                c.roundRect(float(b.x), float(b.y), float(b.w), float(b.h), 9.f,
                            th.card, 1.f, th.border, 1.f);
                // Refined signature underline indicator
                c.roundRect(float(b.x) + float(b.w) * 0.28f, float(b.y + b.h) - 3.f,
                            float(b.w) * 0.44f, 2.5f, 1.25f, th.accent, 1.f);
            } else if (hot || down) {
                c.roundRect(float(b.x), float(b.y), float(b.w), float(b.h), 9.f,
                            down ? th.ctrlDown : th.ctrlHover, 1.f);
            }

            uid2d::FontRole role = selected ? uid2d::FontSmallBold : uid2d::FontSmall;
            float iconSz = 14.f, gap = 6.f;
            float tw = uid2d::engine.measureWidth(nav[i].label, role, languageId);
            float avail = float(b.w) - 12.f;
            float textW = std::min(tw + 2.f, std::max(10.f, avail - iconSz - gap));
            float sx = float(b.x) + (float(b.w) - (iconSz + gap + textW)) * 0.5f;
            c.icon(sx, float(b.y) + (float(b.h) - iconSz) * 0.5f, nav[i].ic,
                   selected ? th.accent : hot ? th.textPrimary : th.textMuted, iconSz);
            c.text(nav[i].label, {int(std::floor(sx + iconSz + gap)), b.y, int(std::ceil(textW)) + 1, b.h},
                   role, selected ? th.textPrimary : hot ? th.textPrimary : th.textSecondary, DT_LEFT);
        }
    }

    // 3. Runway Show Playbill Mode (F5)
    if (runway.active()) {
        c.text(localText(L"衣橱巡演", L"Wardrobe show", L"衣装ショー", L"Défilé", L"Desfile", L"의상 쇼"),
               {400, 122, 260, 32}, uid2d::FontTitle, th.textPrimary, DT_LEFT);
        c.roundRect(706.f, 126.f, 148.f, 24.f, 12.f, th.medicSoft, 1.f, th.medic, 0.9f);
        c.text(localText(L"仅预览 · 不改桌面", L"Preview only", L"プレビューのみ", L"Aperçu seul", L"Solo vista previa", L"미리보기 전용"),
               {712, 126, 136, 24}, uid2d::FontCaption, th.medicInk, DT_CENTER);
        button({862, 122, 94, 30}, Runway::command,
               localText(L"结束 Esc", L"End Esc", L"終了 Esc", L"Fin Esc", L"Fin Esc", L"종료 Esc"),
               true, -1, uid2d::FontCaption);

        c.card({400, 162, 556, 468});
        for (int i = 0; i < FoxStyle::outfitCount; ++i) {
            int ry = 172 + i * 56;
            bool on = (i == runway.look);
            bool locked = !opt.allowed(i);
            if (i) c.hline(418.f, float(ry - 5), 520.f);
            if (on) {
                c.roundRect(410.f, float(ry - 2), 536.f, 48.f, 10.f, th.accentSoft, 0.55f);
            }
            c.drawMini(i, 418.f, float(ry + 3), 42.f, 36.f, locked);
            c.text(tr(outfits[i]), {468, ry, 108, 42}, on ? uid2d::FontBodyBold : uid2d::FontBody,
                   on ? th.accentInk : locked ? th.textMuted : th.textPrimary, DT_LEFT);
            if (locked) {
                c.roundRect(584.f, float(ry + 7), 350.f, 28.f, 8.f, th.cardInset, 1.f, th.borderSubtle, 1.f);
                c.icon(722.f, float(ry + 14), uiicons::Lock, th.textMuted, 13.f);
                c.text(L"12 / 25", {740, ry + 7, 72, 28}, uid2d::FontMono, th.textMuted, DT_LEFT);
            } else {
                for (int j = 0; j < 2; ++j) {
                    button({584 + 178 * j, ry + 5, 170, 32}, Runway::base + 2 * i + j,
                           tr(signatures[i][j]), on && runway.variant == j,
                           uiicons::Sparkle, uid2d::FontSmall);
                }
            }
        }
        return;
    }

    // Page 0 (Follow & Display) is drawn by Canvas::draw()
    if (page == 0) return;

    // 4. Page 4: Boutique Wardrobe Gallery (NEW!)
    if (page == 4) {
        c.text(localText(L"苏苏洛的衣橱", L"Sussurro's Wardrobe", L"ススーロの衣装室", L"Garde-robe", L"Armario", L"수수로의 옷장"),
               {400, 122, 280, 32}, uid2d::FontTitle, th.textPrimary, DT_LEFT);
        button({636, 122, 164, 30}, packs::openLibrary, packs::title(), bool(packs::current.data),
               uiicons::Folder, uid2d::FontSmall);
        button({810, 122, 146, 30}, Runway::command,
               localText(L"衣橱巡演  F5", L"Runway  F5", L"ショー  F5", L"Défilé  F5", L"Desfile  F5", L"의상 쇼  F5"),
               false, uiicons::Sparkle, uid2d::FontCaption);

        for (int i = 0; i < FoxStyle::outfitCount; ++i) {
            int col = i % 2, row = i / 2;
            Box cardBox{400 + col * 284, 162 + row * 102, 272, 94};
            int cardId = 920 + i;
            bool active = !packs::current.data && opt.outfit == i;
            bool locked = !opt.allowed(i);
            bool hot = (over == cardId);
            const auto& oa = uitokens::kOutfitAccents[i];
            uint32_t itemAccent = th.light ? oa.lightAccent : oa.darkAccent;
            uint32_t itemSoft   = th.light ? oa.lightSoft   : oa.darkSoft;
            uint32_t itemInk    = th.light ? oa.lightInk    : oa.darkInk;

            // Card container
            c.roundRect(float(cardBox.x), float(cardBox.y) + 2.f, float(cardBox.w), float(cardBox.h), 13.f,
                        th.shadow, th.light ? 0.10f : 0.30f);
            c.roundRect(float(cardBox.x), float(cardBox.y), float(cardBox.w), float(cardBox.h), 13.f,
                        active ? itemSoft : hot ? th.ctrlHover : th.card, 1.f,
                        active ? itemAccent : hot ? th.borderStrong : th.borderSubtle, active ? 1.5f : 1.f);

            // Portrait bay on left of card
            Box bay{cardBox.x + 8, cardBox.y + 10, 72, 74};
            c.roundRect(float(bay.x), float(bay.y), float(bay.w), float(bay.h), 10.f,
                        active ? th.card : th.cardInset, 0.92f, th.borderSubtle, 0.8f);
            c.drawMini(i, float(bay.x) + 3.f, float(bay.y) + 9.f, 66.f, 56.f, locked);

            // Clickable region for equipping the outfit (card header + portrait bay)
            if (!locked) {
                slots.push_back({{cardBox.x, cardBox.y, cardBox.w, 56}, cardId});
                slots.push_back({bay, cardId});
            }

            // Outfit title + badge
            c.text(tr(outfits[i]), {cardBox.x + 88, cardBox.y + 9, 100, 22},
                   active ? uid2d::FontSubhead : uid2d::FontBodyBold,
                   active ? itemInk : locked ? th.textMuted : th.textPrimary, DT_LEFT);

            // Theme swatches
            c.circle(float(cardBox.x + 93), float(cardBox.y + 39), 4.5f, oa.swatchA, th.border, 0.7f);
            c.circle(float(cardBox.x + 105), float(cardBox.y + 39), 4.5f, oa.swatchB, th.border, 0.7f);

            // Status / Holiday tag on top right
            if (active) {
                c.roundRect(float(cardBox.x + 194), float(cardBox.y + 10), 68.f, 20.f, 10.f, itemAccent, 1.f);
                c.text(localText(L"穿戴中", L"Worn", L"着用中", L"Porté", L"Actual", L"착용 중"),
                       {cardBox.x + 194, cardBox.y + 10, 68, 20}, uid2d::FontCaption,
                       th.light ? 0xFFFFFF : 0x151823, DT_CENTER);
            } else if (i == festival::christmas) {
                c.roundRect(float(cardBox.x + 192), float(cardBox.y + 10), 70.f, 20.f, 10.f, th.cardInset, 1.f, th.border, 0.8f);
                c.text(L"12/25", {cardBox.x + 192, cardBox.y + 10, 70, 20}, uid2d::FontCaption, th.textMuted, DT_CENTER);
            } else if (i == festival::qipao) {
                c.roundRect(float(cardBox.x + 194), float(cardBox.y + 10), 68.f, 20.f, 10.f, th.goldSoft, 1.f);
                c.text(localText(L"新春", L"Lunar", L"春節", L"Nouvel An", L"Año Nuevo", L"설날"),
                       {cardBox.x + 194, cardBox.y + 10, 68, 20}, uid2d::FontCaption, th.gold, DT_CENTER);
            }

            // 2 direct signature move preview pills inside each unlocked card
            if (locked) {
                c.icon(float(cardBox.x + 88), float(cardBox.y + 62), uiicons::Lock, th.textMuted, 13.f);
                c.text(localText(L"12 月 25 日限定解锁", L"Unlocks Dec 25", L"12月25日限定", L"Dispo le 25 déc.", L"Solo 25 dic.", L"12월 25일 한정"),
                       {cardBox.x + 106, cardBox.y + 57, 156, 24}, uid2d::FontCaption, th.textMuted, DT_LEFT);
            } else {
                for (int v = 0; v < 2; ++v) {
                    Box sb{cardBox.x + 88 + v * 90, cardBox.y + 57, 86, 26};
                    int sid = 940 + 2 * i + v;
                    bool sAct = active && demo == (Sequence::One + v);
                    wstring sigLbl = tr(signatures[i][v]);
                    // Compact localized labels for ultra-long FR/ES Qipao signature strings inside mini card chips
                    if (i == festival::qipao && (languageId == 3 || languageId == 4)) {
                        if (v == 0) sigLbl = (languageId == 3) ? L"Vœux" : L"Saludo";
                        else sigLbl = (languageId == 3) ? L"Jade" : L"Jade";
                    }
                    button(sb, sid, sigLbl, sAct, -1, uid2d::FontCaption);
                }
            }
        }

        // Bottom holiday & fur palette strip (y: 574..630)
        c.card({400, 574, 556, 56});
        c.icon(416.f, 594.f, uiicons::Sparkle, th.gold, 15.f);
        c.text(localText(
            L"春节自动换穿旗袍 · 圣诞节解锁圣诞限定与圣诞帽联动",
            L"Qipao on Lunar New Year · Noël & Santa hat unlock on Dec 25",
            L"春節はチャイナ服・12/25は聖夜衣装とサンタ帽が解放",
            L"Qipao au Nouvel An · Noël et bonnet le 25 déc.",
            L"Qipao en Año Nuevo · Navidad y gorro el 25 dic.",
            L"설날 치파오 자동 착용 · 12/25 성탄 의상·산타 모자 해제"),
            {438, 574, 370, 56}, uid2d::FontCaption, th.textSecondary, DT_LEFT);
        button({816, 585, 126, 34}, 609,
               localText(L"毛色方案 ›", L"Fur palette ›", L"毛色設定 ›", L"Pelage ›", L"Pelaje ›", L"털색 설정 ›"),
               false, -1, uid2d::FontSmall);
        return;
    }

    // 5. Page 2: Style Atelier & Fur Palette
    if (page == 2) {
        c.text(furUI::open ? tr(L"毛色方案") : localText(L"造型工坊", L"Style Atelier", L"スタイル工房", L"Atelier style", L"Taller de estilo", L"스타일 공방"),
               {400, 122, 232, 32}, uid2d::FontTitle, th.textPrimary, DT_LEFT);

        // Clear 2-segment toggle between Look Gallery and Fur Palette
        c.roundRect(706.f, 122.f, 250.f, 32.f, 10.f, th.cardInset, 1.f, th.borderSubtle, 1.f);
        {
            Box bA{709, 125, 121, 26}, bB{832, 125, 121, 26};
            slots.push_back({bA, 610});
            slots.push_back({bB, 609});
            bool onA = !furUI::open, onB = furUI::open;
            c.roundRect(float(bA.x), float(bA.y), float(bA.w), float(bA.h), 7.f,
                        onA ? th.accentSoft : over == 610 ? th.ctrlHover : 0xFFFFFFFFu,
                        onA || over == 610 ? 1.f : 0.f, onA ? th.accent : 0xFFFFFFFFu, 1.1f);
            c.text(localText(L"造型与体型", L"Looks & shape", L"外見・体形", L"Style", L"Estilo", L"외형·체형"),
                   bA, onA ? uid2d::FontSmallBold : uid2d::FontSmall, onA ? th.accentInk : th.textSecondary, DT_CENTER);

            c.roundRect(float(bB.x), float(bB.y), float(bB.w), float(bB.h), 7.f,
                        onB ? th.accentSoft : over == 609 ? th.ctrlHover : 0xFFFFFFFFu,
                        onB || over == 609 ? 1.f : 0.f, onB ? th.accent : 0xFFFFFFFFu, 1.1f);
            c.text(tr(L"毛色方案"), bB, onB ? uid2d::FontSmallBold : uid2d::FontSmall,
                   onB ? th.accentInk : th.textSecondary, DT_CENTER);
        }

        if (furUI::open) { furUI::draw(c); return; }

        styleDraw(c);

        // Footer bar: Personal feedback & Import/Export .sulook (y: 570..630)
        c.card({400, 568, 556, 62});
        const auto& card = styles.cards[styles.current];
        auto phrase = localText(L"专属短句", L"Phrase", L"ひとこと", L"Message", L"Frase", L"전용 문구");
        button({414, 581, 148, 36}, 550, card.phrase.empty() ? phrase : card.phrase, !card.phrase.empty(), uiicons::EditPen, uid2d::FontCaption);

        // Particle tint swatch button
        {
            Box b{570, 581, 108, 36};
            slots.push_back({b, 551});
            bool hot = (over == 551), down = (dragging == 551);
            c.roundRect(float(b.x), float(b.y), float(b.w), float(b.h), 9.f,
                        down ? th.ctrlDown : hot ? th.ctrlHover : th.ctrl, 1.f,
                        hot ? th.accent : th.border, 1.f);
            uint32_t acc = card.accent <= 0xffffff ? card.accent : 0xff85ae;
            c.circle(float(b.x) + 18.f, float(b.y) + 18.f, 7.5f, acc, th.borderStrong, 1.f);
            c.text(localText(L"粒子色", L"Tint", L"光の色", L"Teinte", L"Tono", L"입자 색"),
                   {b.x + 32, b.y, b.w - 38, b.h}, uid2d::FontCaption, th.textPrimary, DT_LEFT);
        }

        button({686, 581, 96, 36}, 552, localText(L"恢复共用", L"Inherit", L"共通に戻す", L"Défaut", L"Restaurar", L"공통 설정"),
               card.personal(), -1, uid2d::FontCaption, card.personal());
        button({794, 581, 72, 36}, 553, localText(L"导入", L"Import", L"読込", L"Import", L"Importar", L"가져오기"),
               false, -1, uid2d::FontCaption);
        button({872, 581, 72, 36}, 554, localText(L"导出", L"Export", L"書出", L"Export", L"Exportar", L"내보내기"),
               false, -1, uid2d::FontCaption);
        return;
    }

    // 6. Page 1: Actions, Cuddles & Toys (Categorized Preview vs Real Switches!)
    if (page == 1) {
        const auto help = localText(L"互动指南", L"Guide", L"遊び方", L"Guide", L"Guía", L"동작 안내");
        if (guide) {
            c.text(help, {400, 122, 310, 32}, uid2d::FontTitle, th.textPrimary, DT_LEFT);
            button({834, 122, 122, 32}, 540,
                   localText(L"返回动作", L"Back", L"戻る", L"Retour", L"Volver", L"돌아가기"),
                   false, uiicons::ChevronLeft, uid2d::FontSmall);
            c.text(localText(
                L"点击任一项在左侧实时演示；灰色圆点表示该自动触发当前已关闭。",
                L"Click to preview on stage. Dimmed dot means trigger is off.",
                L"項目をクリックして左側でプレビュー。薄い点は現在オフです。",
                L"Cliquez pour l'aperçu. Un point grisé indique un déclencheur inactif.",
                L"Pulsa para previsualizar. El punto gris indica inactivo.",
                L"항목을 누르면 왼쪽에서 미리 봐요. 회색 점은 현재 꺼져 있어요."),
                {402, 158, 552, 24}, uid2d::FontCaption, th.textMuted, DT_LEFT);

            for (int i = 0; i < 14; ++i) {
                auto action = gesture(i);
                int k = action.cue, id = 560 + i;
                Box b{400 + 282 * (i % 2), 188 + 56 * (i / 2), 274, 48};
                slots.push_back({b, id});
                bool on = (demo == k && !toyDemo);
                bool enabled = gestureOn(k);
                bool hot = (over == id), down = (dragging == id);
                c.roundRect(float(b.x), float(b.y), float(b.w), float(b.h), 11.f,
                            on ? th.accentSoft : down ? th.ctrlDown : hot ? th.ctrlHover : th.card, 1.f,
                            on ? th.accent : hot ? th.borderStrong : th.borderSubtle, on ? 1.3f : 1.f);
                c.circle(float(b.x + 15), float(b.y + 24), 4.f, enabled ? th.success : th.textDisabled);
                c.text(action.label, {b.x + 27, b.y, 146, b.h}, uid2d::FontSmall,
                       enabled ? th.textPrimary : th.textMuted, DT_LEFT);
                c.roundRect(float(b.x + 176), float(b.y + 11), 88.f, 26.f, 8.f,
                            on ? th.accent : th.cardInset, on ? 0.22f : 1.f);
                c.text(response(k), {b.x + 178, b.y + 11, 84, 26}, uid2d::FontCaption,
                       on ? th.accentInk : th.medic, DT_CENTER);
            }
            c.text(localText(
                L"仅在窗口内演示动作，不会改变开关，也不会触发桌宠日期事件。",
                L"Preview only. Settings and calendar events stay untouched.",
                L"設定や日付のイベントには影響しません。",
                L"Aperçu seul. Les réglages et dates restent inchangés.",
                L"Solo vista previa. Ajustes y fechas sin cambios.",
                L"미리보기 전용이에요. 설정이나 기념일 이벤트에는 영향이 없어요."),
                {400, 588, 556, 36}, uid2d::FontCaption, th.textMuted, DT_CENTER);
            return;
        }

        // Page 1 Main Header (y: 122..154)
        c.text(localText(L"动作与玩具", L"Play & toys", L"動作とおもちゃ", L"Jeux & jouets", L"Acciones y juegos", L"동작과 놀이"),
               {400, 122, 230, 32}, uid2d::FontTitle, th.textPrimary, DT_LEFT);
        button({716, 122, 114, 32}, 540, help, false, uiicons::Guide, uid2d::FontSmall);
        button({838, 122, 118, 32}, 700, tr(L"骨骼"), bones, uiicons::Bones, uid2d::FontSmall);

        // Card 1: Action & Toy Preview Studio (y: 162..474, h=312)
        c.card({400, 162, 556, 312});

        // 4 Category Pills inside Preview Card
        const wchar_t* catLabels[4] = {
            localText(L"亲密与专属", L"Cuddles & Outfit", L"ふれあい・専用", L"Câlins & Tenue", L"Mimos y Traje", L"애교·의상"),
            localText(L"日常与睡眠", L"Basics & Sleep", L"日常・睡眠", L"Base & Sieste", L"Básicos y Siesta", L"일상·수면"),
            localText(L"趣味特殊", L"Special", L"特別な動作", L"Spéciaux", L"Especiales", L"특별 동작"),
            localText(L"桌面玩具", L"Toys", L"おもちゃ", L"Jouets", L"Juguetes", L"장난감")
        };
        int catW[4] = {148, 134, 122, 114};
        int cx = 414;
        for (int i = 0; i < 4; ++i) {
            Box b{cx, 173, catW[i], 30};
            cx += catW[i] + 4;
            slots.push_back({b, 820 + i});
            bool sel = (playTab == i);
            bool hot = (over == 820 + i);
            c.roundRect(float(b.x), float(b.y), float(b.w), float(b.h), 8.f,
                        sel ? th.accentSoft : hot ? th.ctrlHover : th.cardInset, 1.f,
                        sel ? th.accent : th.borderSubtle, sel ? 1.2f : 0.8f);
            c.text(catLabels[i], b, sel ? uid2d::FontSmallBold : uid2d::FontSmall,
                   sel ? th.accentInk : th.textSecondary, DT_CENTER);
        }

        auto actionTile = [&](Box b, int k, const wstring& name, bool highlightAccent = false) {
            int id = 200 + k;
            slots.push_back({b, id});
            bool sel = (!toyDemo && demo == k);
            bool hot = (over == id), down = (dragging == id);
            uint32_t fill = sel ? th.accentSoft : down ? th.ctrlDown : hot ? th.ctrlHover : th.cardInset;
            uint32_t stroke = sel ? th.accent : hot ? th.borderStrong : th.borderSubtle;
            c.roundRect(float(b.x), float(b.y), float(b.w), float(b.h), 10.f, fill, 1.f, stroke, sel ? 1.35f : 1.f);
            c.icon(float(b.x) + 12.f, float(b.y) + (float(b.h) - 15.f) * 0.5f,
                   actionIcon(k), sel ? th.accent : highlightAccent ? th.medic : th.textSecondary, 15.f);
            c.text(name, {b.x + 34, b.y, b.w - 42, b.h}, sel ? uid2d::FontSmallBold : uid2d::FontSmall,
                   sel ? th.accentInk : th.textPrimary, DT_LEFT);
            if (sel) {
                c.circle(float(b.x + b.w) - 11.f, float(b.y) + float(b.h) * 0.5f, 3.2f, th.accent);
            }
        };

        if (playTab == 0) {
            // Featured: Current Outfit's 2 Signature Moves + 6 Beloved Close Interactions!
            c.text(wstring(tr(L"服装专属")) + L"  ·  " + tr(outfits[opt.outfit]),
                   {416, 210, 320, 20}, uid2d::FontCaption, th.accentInk, DT_LEFT);
            for (int i = 0; i < 2; ++i) {
                int k = Sequence::One + i;
                actionTile({414 + i * 268, 233, 260, 40}, k, tr(signatures[opt.outfit][i]), true);
            }

            c.text(localText(L"亲密撒娇与互动（点击立即在左侧示范，并在桌面触发）",
                             L"Close interactions (click to preview & play on desktop)",
                             L"ふれあいアクション（クリックでデモ＆実行）",
                             L"Interactions proches (aperçu et exécution)",
                             L"Interacciones cercanas (vista previa y acción)",
                             L"가까운 교감 동작 (클릭하면 시연 및 실행)"),
                   {416, 281, 524, 20}, uid2d::FontCaption, th.textMuted, DT_LEFT);

            const int featured[6] = {
                Sequence::Cheek, Sequence::Boop, Sequence::Hug,
                Sequence::Belly, Sequence::Nuzzle, Life::Hiss
            };
            for (int i = 0; i < 6; ++i) {
                int k = featured[i];
                wstring nm = (k == Life::Hiss) ? tr(L"凶凶哈气") : closeName(k);
                actionTile({414 + (i % 3) * 178, 305 + (i / 3) * 52, 172, 44}, k, nm, k != Life::Hiss);
            }

            // Contextual interaction instruction banner at bottom of Preview card
            c.roundRect(414.f, 415.f, 528.f, 46.f, 10.f, th.cardInset, 1.f, th.borderSubtle, 0.8f);
            wstring tip;
            if (!toyDemo && demo == Sequence::Belly) {
                tip = localText(L"等它侧躺后，在肚皮上轻轻来回移动鼠标（不用按键），移开即可结束。",
                                L"Wait for the roll, then stroke gently without clicking. Move away to stop.",
                                L"横になったらお腹をそっとなでてね。クリック不要。離すと終了。",
                                L"Attendez la roulade, caressez sans cliquer. Éloignez pour finir.",
                                L"Espera a que se tumbe y acaricia sin pulsar. Aléjate para terminar.",
                                L"누우면 클릭 없이 배를 살살 쓰다듬어요. 멀리 움직이면 끝나요.");
            } else if (!toyDemo && demo >= Sequence::Cheek && demo < Sequence::Limit) {
                tip = localText(L"停住鼠标等它靠近贴贴 · 随时移动鼠标即可松开 · 下方可开启自动贴贴。",
                                L"Hold still for cuddles · Move to release · Toggle auto-cuddles below.",
                                L"マウスを止めて待ってね · 動かすと離れます · 下から自動設定も可能。",
                                L"Restez immobile · Bougez pour libérer · Auto-câlins ci-dessous.",
                                L"Deja quieto el ratón · Mueve para soltar · Activa mimos abajo.",
                                L"마우스를 멈추고 기다려요 · 움직이면 놓아줘요 · 아래에서 자동 켜기.");
            } else if (!toyDemo && demo == Sequence::Nuzzle) {
                tip = localText(L"停住鼠标约 4 秒看它误咬后舔舔道歉 · 移动可打断 · 下方可开启偶发互动。",
                                L"Hold still ~4s for a nip & apologetic lick · Move to cancel · Toggle auto below.",
                                L"約4秒止めると甘噛みペロ · 動かすと中断 · 下から自動設定も可能。",
                                L"Restez immobile 4 s · Bougez pour annuler · Option auto ci-dessous.",
                                L"Quieto 4 s para el mordisquito · Mueve para cancelar · Auto abajo.",
                                L"약 4초 멈추면 살짝 물고 핥아요 · 움직이면 중단 · 아래서 자동 켜기.");
            } else if (!toyDemo && demo == Life::Hiss) {
                tip = tr(L"连点四次后停手触发，移动鼠标可打断");
            } else {
                tip = localText(L"点选上方任意亲密动作或服装专属动作，在左侧大舞台实时预览效果。",
                                L"Select any move above to preview live on the 3D stage on the left.",
                                L"上のアクションを選ぶと左のステージでリアルタイム再生されます。",
                                L"Sélectionnez un geste ci-dessus pour l'aperçu 3D en direct.",
                                L"Elige una acción arriba para verla en vivo en el escenario 3D.",
                                L"위 동작을 선택하면 왼쪽 3D 무대에서 바로 미리 볼 수 있어요.");
            }
            c.icon(426.f, 431.f, uiicons::Sparkle, th.medic, 13.f);
            c.text(tip, {445, 417, 486, 42}, uid2d::FontCaption, th.textSecondary, DT_LEFT);
        } else if (playTab == 1) {
            // Basics, Paws & Sleep (11 moves)
            const int basics[11] = {
                Life::None, Life::Walk, Life::Run, Life::Sit, Life::Stretch,
                Life::Sleep, Life::Wake, Life::Tap, Life::Other, Life::Both, Life::Pull
            };
            for (int i = 0; i < 11; ++i) {
                actionTile({414 + (i % 3) * 178, 216 + (i / 3) * 52, 172, 44}, basics[i], tr(moves[basics[i]]));
            }
        } else if (playTab == 2) {
            // Special & Reactive Acts (12 moves)
            const int specials[12] = {
                Life::Heal, Life::Rest, Life::Purr, Life::Tumble,
                Life::Roll, Life::Snow, Life::Hunt, Life::Chase,
                Life::Sniff, Life::Hood, Life::Wait, Life::Voice
            };
            for (int i = 0; i < 12; ++i) {
                actionTile({414 + (i % 3) * 178, 216 + (i / 3) * 52, 172, 44}, specials[i], tr(moves[specials[i]]));
            }
        } else {
            // Toys Workshop (playTab == 3)
            c.text(tr(L"现在投放"), {416, 212, 220, 22}, uid2d::FontSmallBold, th.textPrimary, DT_LEFT);
            for (int i = 0; i < 6; ++i) {
                Box b{414 + i * 89, 238, 83, 66};
                int id = 300 + i;
                bool active = (i && i == toys.offered()) || (toyDemo && toyDemo == i);
                bool hot = (over == id), down = (dragging == id);
                slots.push_back({b, id});
                c.roundRect(float(b.x), float(b.y), float(b.w), float(b.h), 11.f,
                            active ? th.accentSoft : down ? th.ctrlDown : hot ? th.ctrlHover : th.cardInset,
                            1.f, active ? th.accent : hot ? th.borderStrong : th.borderSubtle, active ? 1.4f : 1.f);
                c.icon(float(b.x) + (float(b.w) - 22.f) * 0.5f, float(b.y) + 12.f,
                       toyIcon(i), active ? th.accent : th.textSecondary, 22.f);
                c.text(tr(things[i]), {b.x + 3, b.y + 40, b.w - 6, 22},
                       active ? uid2d::FontSmallBold : uid2d::FontCaption,
                       active ? th.accentInk : th.textPrimary, DT_CENTER);
            }

            c.text(tr(L"闲置玩具"), {416, 316, 100, 32}, uid2d::FontSmallBold, th.textSecondary, DT_LEFT);
            for (int i = 0; i < 6; ++i) {
                button({520 + i * 71, 316, 66, 32}, 320 + i, tr(things[i]), opt.autoToy == i, -1, uid2d::FontCaption);
            }

            c.hline(416.f, 360.f, 524.f);

            // Toy size slider
            c.text(localText(L"玩具大小", L"Toy size", L"おもちゃサイズ", L"Taille jouet", L"Tamaño", L"장난감 크기"),
                   {416, 372, 130, 34}, uid2d::FontBody, th.textPrimary, DT_LEFT);
            float frac = float(opt.toySize - 35) / 65.f;
            c.slider(554.f, 389.f, 294.f, frac, over == 521 || dragging == 521, dragging == 521);
            slots.push_back({{544, 372, 314, 34}, 521});
            c.text(std::to_wstring(opt.toySize) + L"%", {864, 372, 76, 34}, uid2d::FontMono, th.accentInk, DT_RIGHT);

            c.roundRect(414.f, 418.f, 528.f, 42.f, 10.f, th.cardInset, 1.f, th.borderSubtle, 0.8f);
            c.text(localText(
                L"毛线球可在桌面直接拖拽投掷，右键点击收起 · 指针点击仍会透传给下方窗口。",
                L"Drag & toss yarn on the desktop, right-click to put away · Clicks pass through.",
                L"毛糸玉はデスクトップでドラッグ＆投擲、右クリックで片付けできます。",
                L"Glissez la pelote sur le bureau, clic droit pour ranger.",
                L"Arrastra y lanza el ovillo en el escritorio; clic derecho para guardar.",
                L"실뭉치는 바탕화면에서 드래그해 던지고 우클릭으로 치울 수 있어요."),
                {426, 419, 504, 40}, uid2d::FontCaption, th.textSecondary, DT_LEFT);
        }

        // Card 2: CLEARLY SEPARATED Real Desktop Behavior Switches (y: 484..630, h=146)
        c.card({400, 484, 556, 146});
        c.icon(418.f, 498.f, uiicons::Sparkle, th.medic, 14.f);
        c.text(localText(L"桌面自动触发开关", L"Desktop Auto-Triggers", L"自動アクション設定", L"Déclencheurs auto", L"Activación automática", L"바탕화면 자동 동작 스위치"),
               {438, 494, 240, 22}, uid2d::FontSmallBold, th.textPrimary, DT_LEFT);
        c.text(localText(L"独立于上方预览 · 实时生效", L"Separate from preview · Live", L"プレビューとは独立", L"Séparé de l'aperçu", L"Separado de vista previa", L"미리보기와 별도 · 즉시 적용"),
               {686, 494, 254, 22}, uid2d::FontCaption, th.textMuted, DT_RIGHT);
        c.hline(418.f, 523.f, 520.f);

        flip({418, 533, 162, 38}, 501, tr(L"特色动作"), opt.special, uid2d::FontSmall);
        flip({597, 533, 162, 38}, 502, tr(L"滚轮翻身"), opt.roll, uid2d::FontSmall);
        flip({776, 533, 162, 38}, 503, tr(L"空闲打盹"), opt.naps, uid2d::FontSmall);

        c.hline(418.f, 579.f, 520.f);

        flip({418, 585, 162, 38}, 520, tr(L"连点哈气"), opt.hiss, uid2d::FontSmall);
        flip({597, 585, 162, 38}, 522, tr(L"撒娇后贴贴"), opt.cuddles, uid2d::FontSmall, true);
        flip({776, 585, 162, 38}, 523, localText(L"撒娇后误咬", L"Occasional nip", L"時々甘噛み", L"Mordiller", L"Mordisquito", L"가끔 살짝 물기"),
             opt.nuzzle, uid2d::FontSmall, true);
        return;
    }

    // 7. Page 3: Preferences & System (Clean 4-card architecture)
    c.text(localText(L"偏好与系统", L"Preferences", L"環境設定", L"Préférences", L"Preferencias", L"환경 설정"),
           {400, 122, 198, 32}, uid2d::FontTitle, th.textPrimary, DT_LEFT);
    c.text(L"su-cursor  ·  Neatb", {601, 126, 161, 26}, uid2d::FontCaption, th.textMuted, DT_RIGHT);
    button({778, 122, 178, 30}, packs::openHelp, wstring(packs::helpTitle())+L"   F9",false,uiicons::Sparkle,uid2d::FontCaption);

    // Card 1: Sensory, Audio & Effects (y: 162..326, h=164)
    c.card({400, 162, 556, 164});
    flip({418, 170, 162, 38}, 504, tr(L"忙碌等待"), opt.wait, uid2d::FontSmall);
    flip({597, 170, 162, 38}, 505, tr(L"菜单避让"), opt.shrink, uid2d::FontSmall);
    flip({776, 170, 162, 38}, 506, tr(L"音量响应"), opt.respond, uid2d::FontSmall);

    c.hline(418.f, 215.f, 520.f);

    flip({418, 223, 162, 38}, 507, tr(L"动作音效"), opt.sound, uid2d::FontSmall);
    c.icon(597.f, 234.f, opt.sound ? uiicons::Volume : uiicons::SoundOff, opt.sound ? th.accent : th.textMuted, 16.f);
    c.text(tr(L"音效音量"), {620, 223, 86, 38}, uid2d::FontSmall, th.textSecondary, DT_LEFT);
    c.slider(710.f, 242.f, 174.f, opt.gain / 100.f, over == 508 || dragging == 508, dragging == 508);
    slots.push_back({{700, 223, 194, 38}, 508});
    c.text(std::to_wstring(opt.gain) + L"%", {890, 223, 48, 38}, uid2d::FontMono, opt.sound ? th.accentInk : th.textMuted, DT_RIGHT);

    c.hline(418.f, 269.f, 520.f);

    flip({418, 277, 162, 38}, 509, tr(L"光效"), opt.fx, uid2d::FontSmall);
    {
        Box b{597, 279, 341, 34};
        slots.push_back({b, 510});
        bool hot = (over == 510), down = (dragging == 510);
        c.roundRect(float(b.x), float(b.y), float(b.w), float(b.h), 9.f,
                    (opt.fx && opt.theme) ? th.accentSoft : down ? th.ctrlDown : hot ? th.ctrlHover : th.cardInset,
                    1.f, (opt.fx && opt.theme) ? th.accent : hot ? th.borderStrong : th.border, 1.f);
        c.icon(float(b.x) + 14.f, float(b.y) + 11.f, uiicons::ChevronLeft, th.textMuted, 12.f);
        c.text(tr(powers[opt.theme]), {b.x + 34, b.y, b.w - 68, b.h},
               (opt.fx && opt.theme) ? uid2d::FontSmallBold : uid2d::FontSmall,
               (opt.fx && opt.theme) ? th.accentInk : th.textPrimary, DT_CENTER);
        c.icon(float(b.x + b.w) - 26.f, float(b.y) + 11.f, uiicons::ChevronRight, th.textMuted, 12.f);
    }

    // Card 2: Click Phrase & PNG Sticker (y: 336..424, h=88)
    c.card({400, 336, 556, 88});
    button({418, 348, 174, 34}, 512, tr(L"点击短句"), !opt.word.empty(), uiicons::EditPen, uid2d::FontSmall);
    button({602, 348, 174, 34}, 513, tr(L"自选贴纸"), !opt.stamp.empty() && artReady, uiicons::ImportDoc, uid2d::FontSmall);
    button({786, 348, 152, 34}, 514, tr(L"清除"), false, uiicons::Trash, uid2d::FontSmall);
    c.text(!styles.cards[styles.current].phrase.empty()
               ? localText(L"当前造型使用专属短句 · 可在造型页恢复共用", L"Look-specific phrase active · Inherit in Style",
                           L"専用のひとことを使用中 · 外見で解除", L"Message du style actif · Rétablir dans Style",
                           L"Frase del estilo activa · Restaurar en Estilo", L"전용 문구 사용 중 · 꾸미기에서 복원")
               : !opt.word.empty() ? opt.word
               : !artReady ? tr(L"需要重新选择贴纸")
               : !opt.stamp.empty() ? tr(L"已启用贴纸")
               : tr(L"点击优先显示短句 · 清除后可选 PNG"),
           {418, 388, 520, 26}, uid2d::FontCaption, th.textMuted, DT_CENTER);

    // Card 3: Appearance & Custom Languages (y: 434..526, h=92)
    c.card({400, 434, 556, 92});
    // Row 1: Theme segmented switch + Language quick jump
    c.text(localText(L"界面主题", L"Appearance", L"外観テーマ", L"Apparence", L"Apariencia", L"화면 테마"),
           {418, 444, 96, 32}, uid2d::FontSmallBold, th.textSecondary, DT_LEFT);
    button({520, 444, 96, 32}, 524, localText(L"深色", L"Dark", L"ダーク", L"Sombre", L"Oscuro", L"다크"),
           !opt.light, uiicons::Moon, uid2d::FontCaption);
    button({620, 444, 96, 32}, 525, localText(L"浅色", L"Light", L"ライト", L"Clair", L"Claro", L"라이트"),
           opt.light != 0, uiicons::Sun, uid2d::FontCaption);
    button({732, 444, 206, 32}, 526,
           wstring(L"Language · ") + (opt.language == 5 ? L"Auto" : languages[opt.language]),
           false, uiicons::Globe, uid2d::FontCaption);

    // Row 2: Custom translation import/export
    c.hline(418.f, 483.f, 520.f);
    c.text(localText(L"自定义翻译文件", L"Custom translation", L"翻訳ファイル", L"Traduction", L"Traducción", L"사용자 번역 파일"),
           {418, 488, 194, 32}, uid2d::FontSmall, th.textSecondary, DT_LEFT);
    button({620, 489, 154, 30}, 515, tr(L"导入语言"), opt.language == 6, uiicons::ImportDoc, uid2d::FontCaption);
    button({782, 489, 156, 30}, 516, tr(L"导出模板"), false, uiicons::ExportDoc, uid2d::FontCaption);

    // Card 4: System Integration & Render Engine (y: 536..630, h=94)
    c.card({400, 536, 556, 94});
    if (!parent) {
        if (login == -2) login = loginState();
        flip({418, 544, 232, 36}, 517, login < 0 ? tr(L"无法更改启动项") : tr(L"开机启动"), login == 1, uid2d::FontSmall);
        flip({674, 544, 264, 36}, 518, opt.hot && !hasKey ? tr(L"快捷键已占用") : L"Ctrl + Alt + Shift + C", hasKey, uid2d::FontSmall);
    } else {
        c.text(tr(L"由桌宠管理"), {418, 544, 520, 36}, uid2d::FontSmall, th.textMuted, DT_CENTER);
    }
    c.hline(418.f, 586.f, 520.f);

#ifdef FOX_GPU
    {
        Box b{418, 593, 180, 30};
        slots.push_back({b, 519});
        bool gpuActive = opt.direct && !gpuFailed;
        bool hot = (over == 519), down = (dragging == 519);
        c.roundRect(float(b.x), float(b.y), float(b.w), float(b.h), 8.f,
                    gpuActive ? th.medicSoft : down ? th.ctrlDown : hot ? th.ctrlHover : th.cardInset,
                    1.f, gpuActive ? th.medic : hot ? th.borderStrong : th.borderSubtle, 1.f);
        c.circle(float(b.x + 16), float(b.y + 15), 4.f, gpuActive ? th.success : (opt.direct ? th.gold : th.textMuted));
        c.icon(float(b.x + 28), float(b.y + 8), uiicons::GpuChip, gpuActive ? th.medic : th.textMuted, 14.f);
        wstring label = opt.direct
            ? (gpuFailed
                ? localText(L"重试 GPU", L"Retry GPU", L"GPU 再試行", L"Réessayer GPU", L"Reintentar GPU", L"GPU 재시도")
                : L"GPU")
            : localText(L"软件渲染 · CPU", L"Software · CPU", L"ソフトウェア · CPU", L"Logiciel · CPU", L"Software · CPU", L"소프트웨어 · CPU");
        c.text(label, {b.x + 48, b.y, b.w - 64, b.h}, gpuActive ? uid2d::FontSmallBold : uid2d::FontSmall,
               gpuActive ? th.medicInk : th.textSecondary, DT_LEFT);
    }
#else
    c.text(L"CPU",
           {418, 593, 180, 30}, uid2d::FontCaption, th.textMuted, DT_CENTER);
#endif
    button({606,593,166,30},packs::openLibrary,packs::title(),bool(packs::current.data),uiicons::Folder);
    if (!parent) button({780,593,158,30},packs::openUpdate,packs::updates(),false,uiicons::Reset);
}

inline int appHit(int x, int y) {
    for (auto it = slots.rbegin(); it != slots.rend(); ++it)
        if (tailor::contains(it->b, x, y)) return it->id;
    if (runway.active()) return -1;
    if (page == 2 && !furUI::open) {
        if (tailor::contains(tailor::colorBox(FoxStyle::Fur), x, y)) return 609;
        if (tailor::contains(tailor::colorBox(FoxStyle::Ear), x, y)) return 608;
        for (auto& b : tailor::buttons) if (tailor::contains(b, x, y)) return 600;
        for (int i = 0; i < FoxStyle::Colors; i++) if (tailor::contains(tailor::colorBox(i), x, y)) return 600;
        if (styleSlideAt(x, y) >= 0) return 600;
    }
    return -1;
}

inline void toySizeAt(int x) {
    int n = std::clamp(35 + MulDiv(x - 554, 65, 294), 35, 100);
    if (n != opt.toySize) { opt.toySize = n; dirty = true; saveAt = now() + .25; wake = true; refreshUI(); }
}

inline void configureStudio() {
    reconfigure(); refreshTray(); refreshUI();
}

inline void gainAt(int x) {
    opt.gain = std::clamp(MulDiv(x - 710, 100, 174), 0, 100);
    dirty = true; saveAt = now() + .28; refreshUI();
}

inline void pickFile(int id) {
    bool save = (id == 516), png = (id == 513);
    wchar_t path[520]{};
    OPENFILENAMEW file{sizeof(file)};
    file.hwndOwner = panel; file.lpstrFile = path; file.nMaxFile = 520;
    file.lpstrFilter = png ? L"PNG\0*.png\0\0" : L"su-cursor UTF-8\0*.txt\0\0";
    file.lpstrDefExt = png ? L"png" : L"txt";
    file.Flags = OFN_NOCHANGEDIR | OFN_DONTADDTORECENT | OFN_PATHMUSTEXIST | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    if (!(save ? GetSaveFileNameW(&file) : GetOpenFileNameW(&file))) return;
    bool ok = false;
    if (png) {
        if ((ok = effects.load(path))) {
            opt.stamp = path; artReady = true; opt.word.clear(); opt.fx = 1; act(201);
        }
    } else if (save) {
        if (auto f = _wfopen(path, L"wb")) {
            ok = fwrite(wordsTemplate, 1, sizeof(wordsTemplate) - 1, f) == sizeof(wordsTemplate) - 1;
            if (fclose(f)) ok = false;
        }
    } else if (readWords(path)) {
        auto dest = translationFile();
        if ((ok = !_wcsicmp(path, dest.c_str()) || CopyFileW(path, dest.c_str(), FALSE))) {
            opt.language = 6; initLanguage();
        }
    }
    if (!ok) MessageBoxW(panel, tr(L"文件不可用"), windowTitle.c_str(), MB_ICONWARNING);
}

inline void commitLayout() {
    over = focus = -1;
    refreshUI();
    if (panel) UpdateWindow(panel);
}

inline void studio(int id, int x, int y) {
    ModalTracking keep;
    if (id == packs::openLibrary || id == packs::openUpdate || id == packs::openHelp) { act(id); return; }
    if (Runway::numbered(id)) {
        int which = id - Runway::base;
        runway.pick(which / 2, which % 2, now());
        commitLayout();
        return;
    }
    if (id == Runway::command) { runway.toggle(now()); commitLayout(); return; }
    runway.stop();

    // Wardrobe Gallery card outfit selection (920..927)
    if (id >= 920 && id < 920 + FoxStyle::outfitCount) {
        int target = id - 920;
        if (opt.allowed(target)) {
            demo = 0;
            act(FirstOutfit + target);
            commitLayout();
        }
        return;
    }
    // Wardrobe Gallery signature move quick-preview (940..955)
    if (id >= 940 && id < 940 + FoxStyle::outfitCount * 2) {
        int which = id - 940;
        int target = which / 2, variant = which % 2;
        if (opt.allowed(target)) {
            if (packs::current.data || opt.outfit != target) act(FirstOutfit + target);
            toyDemo = 0;
            demo = Sequence::One + variant;
            demoStart = now();
            act(200 + demo);
            refreshUI();
        }
        return;
    }

    if (id == 609) { furUI::enter(); commitLayout(); return; }
    if (furUI::open && id >= 610 && id <= 630) {
        if (furUI::command(id)) configureStudio();
        commitLayout();
        return;
    }
    if (id == 610) { furUI::open = false; commitLayout(); return; }
    if (id == 608) {
        if (furUI::edit(true)) configureStudio();
        return;
    }
    if (id == 540) {
        guide = !guide; toyDemo = 0; demo = guide ? Life::Tap : 0; demoStart = now();
        commitLayout();
        return;
    }
    if (id >= 560 && id < 574 && guide) {
        toyDemo = 0; demo = gesture(id - 560).cue; demoStart = now(); refreshUI(); return;
    }
    // Main tab switches: 800..804 -> page 0..4
    if (id >= 800 && id <= 804) {
        furUI::open = false;
        if (guide) demo = 0;
        guide = false;
        page = id - 800;
        commitLayout();
        return;
    }
    // Play & Toys sub-category switches: 820..823
    if (id >= 820 && id <= 823) {
        playTab = id - 820;
        commitLayout();
        return;
    }
    if ((id >= 200 && id < 200 + Sequence::Birthday) || Sequence::atCursor(id - 200)) {
        toyDemo = 0; demo = id - 200; demoStart = now();
        if (demo) act(id); else life = Life{};
        refreshUI();
        return;
    }
    if (id >= 300 && id <= 305) {
        toyDemo = id - 300; demo = 0; demoStart = now(); act(id); refreshUI(); return;
    }
    if (id >= 320 && id <= 325) {
        toyDemo = opt.autoToy = id - 320; demo = 0; demoStart = now();
        if (!opt.autoToy && toys.playing()) act(300);
    }
    else if ((id >= 530 && id < 536) || id == 530 + Korean) { chooseLanguage(id - 530); return; }
    else switch (id) {
    case 550: case 551: case 552: case 553: case 554:
        if (!tailor::sign(id)) return;
        signatureAt = now();
        break;
    case 521: toySizeAt(x); return;
    case 520: opt.hiss ^= 1; break;
    case 522: act(121); return; // Cuddles after play (synced with tray!)
    case 523: act(120); return; // Occasional nip after play (synced with tray!)
    case 524: if (opt.light) { opt.light = 0; titleTheme(); } break;
    case 525: if (!opt.light) { opt.light = 1; titleTheme(); } break;
    case 526: localePicker::toggle(); return;
    case 501: opt.special ^= 1; break;
    case 502: opt.roll ^= 1; break;
    case 503: opt.naps ^= 1; break;
    case 504: opt.wait ^= 1; break;
    case 505: opt.shrink ^= 1; break;
    case 506: opt.respond ^= 1; break;
    case 507: opt.sound ^= 1; if (opt.sound) sounds.play(Life::Voice, now(), opt.gain); break;
    case 508: gainAt(x); if (opt.sound) sounds.play(1, now(), opt.gain); return;
    case 509: opt.fx ^= 1; break;
    case 510: opt.fx = 1; opt.theme = (opt.theme + (x < 768 ? 6 : 1)) % 7; act(201); break;
    case 511: opt.light ^= 1; titleTheme(); break;
    case 512: {
        struct alignas(4) Setup { DLGTEMPLATE dlg; WORD menu, cls, caption; } setup{};
        setup.dlg.style = WS_CAPTION | WS_POPUP | WS_SYSMENU | DS_MODALFRAME;
        tailor::phraseMode = true;
        auto rc = DialogBoxIndirectParamW(GetModuleHandleW(nullptr), &setup.dlg, panel, tailor::nameProc, LPARAM(&opt.word));
        tailor::phraseMode = false;
        if (rc == IDOK) { effects.primeText(opt.clickWord()); opt.fx = 1; act(201); }
        break;
    }
    case 513: case 515: case 516: pickFile(id); break;
    case 514: opt.word.clear(); opt.stamp.clear(); effects.load(L""); artReady = true; break;
    case 517:
        if (parent || login < 0) return;
        if (!login && MessageBoxW(panel, tr(L"本机登录时启动这个副本？"), windowTitle.c_str(),
                                  MB_YESNO | MB_DEFBUTTON2 | MB_ICONQUESTION) != IDYES) return;
        if ((login = loginState(!login)) < 0)
            MessageBoxW(panel, tr(L"无法更改启动项"), windowTitle.c_str(), MB_ICONWARNING);
        break;
#ifdef FOX_GPU
    case 519:
        opt.direct = (!opt.direct || gpuFailed);
        if (!opt.direct) releaseGPU();
        gpuFailed = !opt.direct;
        tracking.reset();
        break;
#endif
    case 518: if (!parent) opt.hot ^= 1; break;
    case 600: if (!styleClick(x, y)) return; signatureAt = now(); break;
    case 700: bones = !bones; refreshUI(); return;
    default: return;
    }
    configureStudio();
}
