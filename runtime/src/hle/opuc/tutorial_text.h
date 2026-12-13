// The tutorial window's PC wording (not in the game; used by pc_pictures.cpp while AquaDesignerTutorialWindow::LayoutText
// 8015d7f8 copies its WinComText row). Row 2 "[icon:6] [icon:6] (Hold): Dash": C C held is one held dodge key; row 4
// "[icon:7]: Dodge": A + B is the same key tapped. The rows in the other packs (vault entities/menus.md 8g):
// de "[icon:6] [icon:6] (Halten):", "[icon:7]: Ausweichen"; fr "[icon:6] [icon:6] (Maintenir) :", "[icon:7] : Esquive"
// (a space before the colon); it "(Tieni prem.):", "[icon:7]: Schivata."; es "(Mantener):", "[icon:7]: Esquivar". No
// other row has these tags. So the icon pair becomes one icon whatever word follows, and the tap word goes after
// [icon:7] when a colon follows it, directly or after a space. Pure string code.
#pragma once

#include <string>
#include <string_view>

namespace OpucPcArt {

inline std::u16string RewordTutorial(std::u16string s, std::u16string_view tapWord) {
    constexpr std::u16string_view kPair = u"[icon:6] [icon:6]", kDodge = u"[icon:7]";
    if (const size_t i = s.find(kPair); i != std::u16string::npos) s.replace(i, kPair.size(), u"[icon:6]");
    if (const size_t i = s.find(kDodge); i != std::u16string::npos) {
        const size_t j = i + kDodge.size();
        if (s.compare(j, 1, u":") == 0 || s.compare(j, 2, u" :") == 0) s.insert(j, std::u16string(u" ") + std::u16string(tapWord));
    }
    return s;
}

// The tap word in each language (en, fr, de, it, es), next to the game's own "(Hold)" words.
inline constexpr const char16_t* kTapWord[5] = {u"(Tap)", u"(Appuyer)", u"(Tippen)", u"(Premi)", u"(Pulsar)"};

}  // namespace OpucPcArt
