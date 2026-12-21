// OpucPcArt::RewordTutorial / RewordTutorialJa (hle/opuc/tutorial_text.h): the tutorial rows 2 and 4 in the shapes the
// five PAL WinComText packs and the RIUJAF one use (vault entities/menus.md 8g, entities/japanese-release.md). Only the
// shapes are written here, not the game's text.
#include "../src/hle/opuc/tutorial_text.h"

#include <cstdio>
#include <string>

namespace {

int g_failures = 0;

void Expect(const std::u16string& got, const std::u16string& want, const char* what) {
    if (got == want) return;
    ++g_failures;
    std::printf("FAIL %s\n", what);
}

}  // namespace

int main() {
    using OpucPcArt::RewordTutorial;
    // Row 2: the icon pair becomes one icon, whatever hold word and colon spacing follow.
    Expect(RewordTutorial(u"[icon:6] [icon:6] (Hold): X\nrest", u"(Tap)"), u"[icon:6] (Hold): X\nrest", "en row 2");
    Expect(RewordTutorial(u"[icon:6] [icon:6] (W) : X\nrest", u"(T)"), u"[icon:6] (W) : X\nrest", "fr row 2 (space before colon)");
    Expect(RewordTutorial(u"[icon:6] [icon:6] (W w.): X.\nrest", u"(T)"), u"[icon:6] (W w.): X.\nrest", "it row 2");
    // Row 4: the tap word after [icon:7], before a colon written directly or after a space.
    Expect(RewordTutorial(u"[icon:7]: X\nrest", u"(Tap)"), u"[icon:7] (Tap): X\nrest", "en row 4");
    Expect(RewordTutorial(u"[icon:7] : X\nrest", u"(Appuyer)"), u"[icon:7] (Appuyer) : X\nrest", "fr row 4");
    Expect(RewordTutorial(u"[icon:7]: X\nrest", u"(Tippen)"), u"[icon:7] (Tippen): X\nrest", "de row 4");
    // A second pass changes nothing (the row may be laid out again).
    const std::u16string once = RewordTutorial(u"[icon:7] : X", u"(T)");
    Expect(RewordTutorial(once, u"(T)"), once, "row 4 twice");
    Expect(RewordTutorial(RewordTutorial(u"[icon:6] [icon:6] (H): X", u"(T)"), u"(T)"), u"[icon:6] (H): X", "row 2 twice");
    // Rows without the tags, or [icon:7] not followed by a colon, stay as they are.
    Expect(RewordTutorial(u"Press [icon:5] to lock on.", u"(T)"), u"Press [icon:5] to lock on.", "other row");
    Expect(RewordTutorial(u"[icon:7] and more", u"(T)"), u"[icon:7] and more", "icon 7 without colon");
    // RIUJAF (Shift-JIS rows read as UTF-16): the pair has no space between the icons, [icon:7] has no colon after it.
    using OpucPcArt::RewordTutorialJa;
    Expect(RewordTutorialJa(u"[icon:6][icon:6]（W）　X\nrest", u"（T）"), u"[icon:6]（W）　X\nrest", "ja row 2");
    Expect(RewordTutorialJa(u"[icon:7] X\nrest", u"（T）"), u"[icon:7]（T） X\nrest", "ja row 4");
    Expect(RewordTutorialJa(RewordTutorialJa(u"[icon:7] X", u"（T）"), u"（T）"), u"[icon:7]（T） X", "ja row 4 twice");
    Expect(RewordTutorialJa(u"[icon:5] X", u"（T）"), u"[icon:5] X", "ja other row");
    // Each language has a tap word.
    for (const char16_t* w : OpucPcArt::kTapWord) Expect(std::u16string(w).empty() ? u"" : u"x", u"x", "tap word");
    std::printf("%d failures\n", g_failures);
    return g_failures != 0;
}
