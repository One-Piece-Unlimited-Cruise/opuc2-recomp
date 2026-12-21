// The game's language, for the recompilation's own in-game text (not in the game: the pause Cheats / Debug lists,
// the Items count window, the PC fishing messages). The game picks its language once, in Project::Construct 80103520,
// from SYSCONF IPL.LNG (Project::MapSystemLanguage 80103e48) and keeps the index at Project+0xC;
// Project::GetLanguageIndex 80103e28 is `lwz r3, -0x5BC0(r13); lwz r3, 0xC(r3)`, so Project* is at r13 - 0x5BC0 =
// 0x806977A0 (r13 = 0x8069D360). After the clamp the index is 1 en, 2 fr, 3 de, 4 it, 5 es (the tag table at
// 0x805A9428). UC1 had r13 - 0x5BE0 = 0x8068A2C0; GetLanguageIndex, MapSystemLanguage and the clamp after its call
// (80103594) are the same code as UC1's. Vault
// entities/boot-flow.md "System language".
//
// Wording follows the game's own tables where it has the term (Menu/{lang}/SrcCodeText, StatusText, WinComText,
// item/item_src): HP / SP are TP / SP (de), PV / PS (fr, it), PS / PE (es); Break Rush is Kampfesrausch (de),
// Furie (fr), Break Rush (it), Furia (es); the camp's Development is Entwicklung / Inventer / Costruzione / Desarrollo.
//
// NTSC-J RIUJAF has one language and keeps its text as Shift-JIS bytes (GuestRegion::ReleaseHasUtf16Text false):
// Game() is Ja there whatever Project+0xC holds, and the texts are written through game_text.h. Japanese wording
// follows the JP tables (AquaDesigner/WinComText.atb, item/item_src.atb): full-width ＨＰ / ＳＰ, 【ＢｒｅａｋＲｕｓｈ】,
// 【開発】 (Development), 釣りざお / 釣り糸 (rod / line), "いくつ…しますか？" for the count windows. Vault entities/japanese-release.md "Text".
#pragma once

#include "guest_abi/guest_region.h"
#include "memory.h"

#include <cstdint>

namespace OpucLang {

enum class Lang { En, Fr, De, It, Es, Ja };

const uint32_t kProjectPtr = MKW_GADDR(806977A0);  // r13 - 0x5BC0

inline Lang Game() {
    if (!::GuestRegion::ReleaseHasUtf16Text()) return Lang::Ja;
    const uint32_t project = Memory::Read32(kProjectPtr);
    if (project < 0x80000000u || project >= 0x94000000u) return Lang::En;
    switch (Memory::Read32(project + 0xC)) {
        case 2: return Lang::Fr;
        case 3: return Lang::De;
        case 4: return Lang::It;
        case 5: return Lang::Es;
        default: return Lang::En;
    }
}

// One text in the languages the game can run in: the five of PAL RIUPAF, then Japanese (NTSC-J RIUJAF; a text
// without one shows the English).
struct Text {
    const char16_t* en;
    const char16_t* fr;
    const char16_t* de;
    const char16_t* it;
    const char16_t* es;
    const char16_t* ja = nullptr;
};

inline const char16_t* Pick(const Text& t) {
    switch (Game()) {
        case Lang::Fr: return t.fr;
        case Lang::De: return t.de;
        case Lang::It: return t.it;
        case Lang::Es: return t.es;
        case Lang::Ja: return t.ja ? t.ja : t.en;
        default: return t.en;
    }
}

}  // namespace OpucLang

// Shared by the pause lists (dev_pages.cpp, ai_view.cpp, dev_menu.cpp).
namespace OpucLang {

inline const char16_t* OnOff(bool on) {
    return on ? Pick({u"ON", u"OUI", u"AN", u"SÌ", u"SÍ", u"ON"}) : Pick({u"OFF", u"NON", u"AUS", u"NO", u"NO", u"OFF"});
}
inline const char16_t* HelpOpen() { return Pick({u"A: open", u"A : ouvrir", u"A: Öffnen", u"A: apri", u"A: abrir", u"A：ひらく"}); }
inline const char16_t* HelpSwitch() {
    return Pick({u"A: switch", u"A : activer/désactiver", u"A: Umschalten", u"A: attiva/disattiva", u"A: activar/desactivar",
                 u"A：きりかえ"});
}

}  // namespace OpucLang
