# Language inventory: recompilation additions that assume English

Since 1.0.2 (`50c1467`) the setup writes a SYSCONF with the chosen IPL.LNG, so the game can start in English, German,
French, Italian or Spanish (vault `entities/boot-flow` § System language; Korean is clamped to English, so it needs
nothing). This inventory lists every part of **our own additions** that was made against the English disc and has to
be adjusted for the other four languages. The game's own text and art switch by themselves and are not listed.

> **Episode 2 port (2026-12-13).** This is the Unlimited Cruise 1 survey (opuc1-recomp `4a2b052`), ported to RIUPAF.
> Addresses, picture ids and table rows below are the RIUPAF ones: `Project*` at r13 - 0x5BC0 = 0x806977A0
> (`GetLanguageIndex` 80103e28, `MapSystemLanguage` 80103e48, same code as UC1), the PlayGuide pictures at
> 0xA0049A-0xA004A0 (UC1 0xA00498-0xA0049E; vault `entities/menus.md`), Fishing Line Upgrade at item_src row 171 (UC1
> 169), Item Bag at WinComText 63 (UC1 61), the count-window rows at WinComText 46-49 (UC1 44-47). The tutorial rows 2 / 4,
> SrcCodeText 3 / 4 / 23 / 34 and WinComText 21 hold the same words in all five RIUPAF packs. File references name the
> file only, since the line numbers were UC1's. "Checked in game" notes below describe the UC1 runs; on RIUPAF,
> `pc_art.inc` was regenerated from the five RIUPAF Menu packs (55 pictures, 145 entries, every picture covered in all
> five languages, max replay difference 4) and `fishing_glyphs.inc` came out byte-identical to UC1's.

Surveyed 2026-12-13: `runtime/src/hle/opuc/*`, `tools/pcart_gen`, `tools/fishing_glyphs`, `tools/make-icon.mjs`, and
the extracted `Menu/{En,De,Fr,It,Es}` packs, `item/item_src.*.atb` and `memcard/banner_ep2.*.tpl`. The comparisons were
made with the Play app's format readers (`programs/apps/shared/web/formats`): file bytes, picture sizes, and pixel
differences inside and outside each glyph rectangle of `pc_art.inc`.

## Summary

| # | Addition | What is English-only | Effect in De / Fr / It / Es (before the fix) | Work | Status |
|---|---|---|---|---|---|
| 1 | Pause top: Cheats / Debug buttons | 2 labels and breadcrumbs | English words in a localized menu | translate | **done** 2026-12-13 |
| 2 | Cheats / Debug lists | titles, help lines, 12 rows (name + description), ON / OFF, None | English | translate | **done** 2026-12-13 |
| 3 | Cheats > Items count window | "Add how many?" | English heading over a localized item name | translate | **done** 2026-12-13 |
| 4 | Debug > AI list | 11 rows + title (and the ImGui panels) | English | translate the pause rows, keep ImGui English | **done** 2026-12-13 (pause rows; ImGui panels and in-world labels stay English) |
| 5 | PC fishing messages | 7 INFORMATION lines | English | translate (one names game menus) | **done** 2026-12-13 (the long line is now two lines) |
| 6 | Tutorial text rewording | matches English words, inserts "(Tap)" | row 2 never matches; row 4 gets English "(Tap)" (Fr: no match) | per-language patterns | **done** 2026-12-13 |
| 7 | PC button art (`pc_art.inc`) | made from the En pictures only | 15–20 pictures per language keep the Wii art; up to 15 get English geometry over foreign art | regenerate per language | **done** 2026-12-13 |
| 8 | PC fishing / tool guides (`fishing_guide_image.h`) | captions cut from English baked letters | garbled or missing captions, English words | captions rendered from a font per language | **done** 2026-12-13 |
| 9 | Fishing assist gauges | root offset fitted to En | Fr / It / Es: bar 2 px right / 1 px lower than the markers | read the offset from the layout | open |

Checked and language-free (no work): the Cheats / Debug button positions, the label hook, the Items page, the
fishing HUD pictures, the small button icons, the exe icon, and every feature without text (section 10).

How the language is chosen: the setup lists the five languages and writes them as SYSCONF `IPL.LNG`
(`launcher/Opuc2Recomp.Setup.Common/SysconfLanguage.cs`), and the runtime's `SCCheckStatus`
wrapper lets the game parse that SYSCONF (`runtime/src/hle/sc.cpp`). Neither needs a change for this inventory.

The runtime reads the game language through `runtime/src/hle/opuc/opuc_lang.h` (added 2026-12-13 for items 1–5):
`Project::GetLanguageIndex` (`80103e28`) is `lwz r3, -0x5BC0(r13); lwz r3, 0xC(r3)`, so `Project*` is at 0x806977A0
(1 en, 2 fr, 3 de, 4 it, 5 es after the clamp; vault `entities/boot-flow` § System language). It is set in
`Project::Construct`, before any menu or picture loads. `OpucLang::Pick({en, fr, de, it, es})` returns the text for
it; items 6–9 can use the same accessor.

**Done 2026-12-13 (items 1–5).** Wording follows the game's own tables where it has the term: HP / SP = TP / SP (de),
PV / PS (fr, it), PS / PE (es) (SrcCodeText rows 3 / 4); Break Rush = Kampfesrausch / Furie / Break Rush / Furia
(SrcCodeText 23); Items = Items / Objets / Oggetti / Objetos (SrcCodeText 34); item bag = Item-Tasche / Sac / Borsa
degli oggetti / Bolsa objetos (WinComText 63); Development = Entwicklung / Inventer / Costruzione / Desarrollo
(WinComText 21); Fishing Line Upgrade = item_src row 171 in each language; the count window follows WinComText
46–49 ("How many will you discard?"…). Checked by script with screenshots (`build/logs/lang/`): German and French
pause top, Cheats list, General, Items count window, Debug > AI (German, long descriptions wrap); the fishing
messages in German, French, Italian and English through `OPUC_TEST_FISHING_MESSAGES`; Spanish loaded and showed the
game's "Mejora de sedal" (the fishing session itself could not be started by script: see STATUS.md). The save
files were unchanged after every run (MD5).

## 1. Pause top: Cheats / Debug buttons

**Done 2026-12-13** (en / fr / de / it / es): Cheats / Astuces / Cheats / Trucchi / Trucos and Debug / Débogage /
Debug / Debug / Depuración. German and French checked on screen; both fit the button.

- `dev_menu.cpp` `KindLabel` (was English only); the same text goes to the button label (`SetLabel`,
  `OpucDev_SetTableText`) and the breadcrumb (`PushTableRow` → `MenuBreadcrumb::Push`).
- The label width is the button's TXTM; German or Italian words longer than "Information" (WBC6) may need checking on
  screen.
- No change for position: WBC6 sits at x 70 (En), 76 (De / Fr / Es) and 88 (It), y 284, in `PauseMenuTop` 0xA00200's
  constant motion, and `CreateTopButton` (`dev_menu.cpp`) copies WBC6's posture at run time, so the buttons
  follow it. The label hook recognises the node (TXTM under WBC7 / WBC8 with kind 8 / 9), not the text.

## 2. Cheats / Debug lists (`dev_pages.cpp`, `dev_menu.cpp`)

**Done 2026-12-13:** every string below goes through `OpucLang::Pick`; ON / OFF are AN / AUS (de), OUI / NON (fr),
SÌ / NO (it), SÍ / NO (es); the help lines say A: Öffnen / A : ouvrir / … (`opuc_lang.h` `OnOff`, `HelpOpen`,
`HelpSwitch`). German and French checked on screen; long German descriptions wrap in the detail pane.

| Where | Strings |
|---|---|
| `dev_pages.cpp` | page titles "Cheats", "Debug"; help "A: open" |
| `dev_pages.cpp` | Cheats rows: General ("HP, SP, Break Rush, knockdowns, skill levels and enemies."), Fishing ("Fishing line length and strength."), Items ("Add any item to your bag."); help "A: switch"; Debug row: AI ("Show what each enemy’s AI sees and decides.") |
| `dev_pages.cpp` | General: Infinite HP, Infinite SP, Always Breakrush, No Knockdown, Instant Level Up, Freeze Enemies, each with a one-line description |
| `dev_pages.cpp` | Fishing: Max Line, Infinite Line Strength, with descriptions |
| `dev_pages.cpp`, `ai_view.cpp` | value column "ON" / "OFF" |
| `dev_menu.cpp` | "None" (empty list row), "None set yet." (detail of an empty list) |

- "A: open" / "A: switch" name the Wii A button; with the PC scheme that is E / LMB. Worth deciding together with the
  translation.
- Some words have the game's own localized form in its tables (the pause's "Items", the "Fishing" of the PlayGuide).
  Reading those rows instead of hardcoding them would localize them for free ^[inferred: not looked up row by row].
- The game font covers the accented letters of all four languages (the game's own text uses them).

## 3. Cheats > Items count window

**Done 2026-12-13:** worded like the game's own count windows (WinComText 46–49): Combien veux-tu en ajouter ? /
Wie viele möchtest du hinzufügen? / Quanti ne vuoi aggiungere? / ¿Cuántos quieres añadir? (French checked on screen).

- `dev_menu.cpp`: the heading + the item name. The item name is already localized: it is read from the
  loaded `item_src` table (`ItemName`, `dev_menu.cpp`).
- The valid-item list needs no change: `item_src.{en,de,fr,it,es}.atb` all give the same 215 ids (1–249 with a name
  and no CJK character).

## 4. Debug > AI list (`ai_view.cpp`)

**Done 2026-12-13:** the pause rows (title KI / IA, 11 rows with descriptions, ON / OFF, help) are translated; the
ImGui panels, `ai_view_names.h` and the in-world stroke labels stay English, as decided. German checked on screen.

- `ai_view.cpp`: the AI page title and 11 rows (View, Mob rings, Group rings, Boss rings, Target lines,
  Labels, Through walls, Inspector, Planner, Decision log, Timeline), each with a description.
- The ImGui panels (45 `ImGui::` calls), the state / behaviour names (`ai_view_names.h`, from the vault and the
  Character editor) and the in-world labels (`ai_view_font.h`, an ASCII stroke font) are English developer text.
- Decision needed: this is a debug view; keeping it English (only the pause-menu rows, or nothing) is a valid choice.

## 5. PC fishing messages (`fishing_pc.cpp`)

**Done 2026-12-13:** the messages are one table, `MsgText` (`fishing_pc.cpp`). The long one is now two lines
(the statement and the "(Fishing Line Upgrade at Development)" hint, in each language's item and menu names): in
French and German one line ran off the screen. The English statement now reads "No fish here bites within this
line". `OPUC_TEST_FISHING_MESSAGES=<numbers 0-7 | all>` pushes them once when the pause first closes (the list shows
the newest four). Checked on screen in German, French, Italian and English.

Shown through `AquaDesignerInformation::PushLine`:

- "No fish here bite within this line (Fishing Line Upgrade at Development)" (names the game's camp menus; the
  translation should use each language's names for them)
- "Too weak - no cast"
- "The line snapped - cast shorter"
- "The float landed on the ground"
- "No fish here - cast somewhere else"
- "Too early - that was a nibble"
- "Nothing on the hook yet"

## 6. Tutorial text rewording (`tutorial_text.h`, `pc_pictures.cpp`)

**Done 2026-12-13.** `OpucPcArt::RewordTutorial` (`runtime/src/hle/opuc/tutorial_text.h`) turns the icon pair into one
icon whatever hold word follows, and puts the language's tap word after `[icon:7]` when a colon follows, directly or
after a space: (Tap) / (Appuyer) / (Tippen) / (Premi) / (Pulsar) for en / fr / de / it / es. `SwapTutorialText`
(`pc_pictures.cpp`) applies it with the game language while `LayoutText` 8015d7f8 copies the
row through `wstr::Copy` 802b3d7c. Checked: all ten real rows (rows 2 and 4 of the five packs) in a host
build (`build/logs/lang/tutorial_reword_test.txt`, e.g. fr row 4 → `[icon:7] (Appuyer) : Esquive`); the Dash window
in German and French on screen (`build/logs/lang/de_tutorial_dash.png`, `fr_tutorial_dash.png`: one Shift key, the
game's own hold word). The Dodge entry is still locked on the test save, so row 4 was not seen in game. The ctest
`opuc_tutorial_text_tests` (`runtime/tests/tutorial_text_tests.cpp`) checks the row shapes without the game's text.

Before: the tutorial window's WinComText rows 2 and 4 were rewritten by two English-only `replace` calls:
`"[icon:6] [icon:6] (Hold)"` → `"[icon:6] (Hold)"` and `"[icon:7]:"` → `"[icon:7] (Tap):"`. The rows in each pack:

| Lang | Row 2 | Row 4 |
|---|---|---|
| En | `[icon:6] [icon:6] (Hold): Dash` | `[icon:7]: Dodge` |
| De | `[icon:6] [icon:6] (Halten): Sprinten` | `[icon:7]: Ausweichen` |
| Fr | `[icon:6] [icon:6] (Maintenir) : Accélération` | `[icon:7] : Esquive` |
| It | `[icon:6] [icon:6] (Tieni prem.): Scatto.` | `[icon:7]: Schivata.` |
| Es | `[icon:6] [icon:6] (Mantener): Esprintar` | `[icon:7]: Esquivar` |

Before the fix row 2 was never rewritten outside English (the C C pair stays, though the PC dodge key is held once), and row 4
gets the English "(Tap)" in De / It / Es and nothing in Fr (`" :"` with a space). Fix: drop the second `[icon:6] `
whatever the word after it, and insert a per-language "(Tap)" word after `[icon:7]` with or without the space. The
Play tab's `pcart.js` TEXT table has the same English-only patterns.

## 7. PC button art (`pc_art.inc`, `pc_pictures.cpp`, `tools/pcart_gen`)

**Done 2026-12-13.** `tools/pcart_gen` now runs the Play tab's PcArt on all five language packs
(`Menu/{En,Fr,De,It,Es}/`; the language-free `SimpleWindow.aar` once) and writes one `pc_art.inc` entry per distinct
result with a language mask (`langs`, bit = `OpucLang::Lang`): 257 pictures, 140 entries (identical results merge,
for example the `[icon:k]` pictures and the mission bars serve all five). `FindArt` in `pc_pictures.cpp` picks the
entry of the game's language, and only for the very picture it was made from (source hash and size, see below). `pcart.js` (shared with the Play tab) changed where
the other packs differ: the check bubbles search the A in the first 64 columns (es "Ver": x 34-55), the title's
"PRESS (A)" in its last 44 columns (fr is 190 wide), the dimmed "Can't Use" bar 0xA000C2 with a lower white level
(108: fr / de / it / es fill 112-127), and the help strips are rebuilt on a generated backdrop: a black rectangle
with half-circle ends over a fainter copy offset down and right as its shadow (both drawn anew from the strip's own
measurements: body rows, alpha and ends), the caption's letters copied without the picture's backdrop (a keyed copy:
black texels with alpha up to 0xB8 are dropped) and the key. Earlier attempts that reused the picture's own backdrop
(stretched columns, copied or mirrored ends) left stubs and blobs at the right end (en "Change Display", "Select All",
"Switch", "Zoom-"); the generated backdrop was approved as a prototype first. In `pc_art.inc` the backdrop is an
"under" layer (our own shapes, no game pixels) replayed before the operations, and an operation can be keyed.
The guard is the source picture itself: per entry and language an FNV-1a hash of its two CMPR layers (`srcHash`),
checked against the loaded image object before the replay (`BuiltArt`); in game the hashes matched in de and fr.
The generator page now shows a review sheet (one row per picture, one column per language) at the
top. Checked: every picture of the sheet by eye (all five languages); in game the title "DRÜCKE [E]" / "APPUYER SUR
[E]", the camp hub's "Shift Pausenmenü" and the pause top's "Shift Karte zoomen" / "Shift Zoom carte"
(`build/logs/lang/de_title_press.png`, `de_camp_strip.png`, `de_pause_strip.png`, `fr_title_press.png`,
`fr_pause_strip.png`), and the check bubble "Überprüfen!" / "Regarde!" at the Fst chest (`de_check_bubble.png`,
`fr_check_bubble.png`). English changed too: every help strip has the generated backdrop, and the dimmed "Can't Use"
bar's key is placed from the lower white level (0xA000C2 glyph at 12,7 49 × 49, was 16,10 45 × 45). `pc_art.inc` grew from 1.3 to 9.5 MB of
source (140 entries; the generated backdrops are stored as pixels).

Before the fix:

`tools/pcart_gen/generate.html` runs the Play tab's PcArt on `Menu/En/...` only, and `pc_art.inc` stores per picture
the En source size, the drawing operations (copies, stretches, clears at English pixel positions) and a glyph layer
placed at the English button's position. The runtime's only guard is the source size (`BuiltArt`,
`pc_pictures.cpp`). Comparison of the 54 source pictures:

**Identical in all five languages (no work, 22):** `[icon:k]` pictures 0xA00057–0xA0005F and 0xA00061, bubble
"(A) Sunny" 0xA00490, window A prompt 0xA00000 / 01 (language-free pack), PauseMenu 0xA00202 / 03 / 04 / 0A,
StatusDetail 0xA00268, MakeItemTree 0xA00337, DataBase 0xA00359 / 5A, TitleMenu C 0xA1000E. Also identical:
CostumeChange 0xA003B2 in Fr, PictBook 0xA00377 in De.

**Size differs: the game's Wii art stays (feature lost silently):**

| Lang | Pictures (count) |
|---|---|
| De (15) | Tutorial 0xA00051, 52, 54, 55; PauseMenu 0xA00200, 01; StatusDetail 0xA00273; MakeItemTree 0xA0033B; BaseMenu 0xA00301; CostumeChange 0xA003B2; DataBase 0xA00356; EndMakeItem 0xA0039E; ItemMenu 0xA002E4; NextIsland 0xA00341; PictBook 0xA00373 |
| Fr (20) | Tutorial 0xA00051–55; PauseMenu 0xA00200, 01; 0xA00273; 0xA0033B; 0xA00301; DataBase 0xA00356, 57; 0xA0039E; ItemMenu 0xA002E2–E4; NextIsland 0xA00341, 42; 0xA00373; title PRESS (A) 0xA10040 |
| It (19) | Tutorial 0xA00051, 52, 54, 55; PauseMenu 0xA00200, 01; 0xA00273; 0xA0033B; 0xA00301; 0xA003B2; DataBase 0xA00356, 57; 0xA0039E; ItemMenu 0xA002E2–E4; NextIsland 0xA00341, 42; 0xA00373 |
| Es (20) | Tutorial 0xA00051, 52, 54, 55, 56; PauseMenu 0xA00200, 01; 0xA00273; 0xA0033B; 0xA00301; 0xA003B2; DataBase 0xA00357; 0xA0039E; ItemMenu 0xA002E2–E4; NextIsland 0xA00341, 42; PictBook 0xA00373, 77 |

**Same size, other content: the English geometry is replayed on it (wrong today).** "Glyph" is the share of pixels
that differ from En inside the key glyph's rectangle (where the Wii button was in En), "rest" outside it:

| Picture | Langs | Glyph / rest | What goes wrong |
|---|---|---|---|
| Check bubbles 0xA00493 "Check!", 0xA00494 "EXIT", 0xA00495 "Talk" | De Fr It Es | 59–87 % / 15–46 % | the button is elsewhere: the key glyph is drawn over the word, the A button stays |
| Mission bars 0xA000C0, C1, C2 | De Fr It Es | 8–49 % / 20–50 % | button probably moved (C2 ~47 %); needs a look on screen |
| Tutorial reminder 0xA00050 (Dashing) | De Fr It Es | 2–3 % / 30–32 % | button in place, but the band ops (clear rows 31–61, copy row 61) cut through the foreign caption layout |
| Tutorial reminder 0xA00053 (Select Character) | De It Es | 3 % / 27–29 % | as 0xA00050 |
| Tutorial reminder 0xA00056 (Camp Menu) | De Fr It | 22 % / 26–28 % | as 0xA00050, and the button differs too |
| Help strips (5 ops: the caption is cut and shifted at English columns) | 0xA00356 Es; 0xA00357 De; 0xA00358 De Fr It Es; 0xA002E2 De; 0xA002E3 De; 0xA00342 De; 0xA00377 Fr It | 0–13 % / 15–34 % | caption letters cut at the English word positions |
| Title PRESS (A) 0xA10040 | De It Es | 0 % / 25–31 % | fine: one straight copy, the A circle is where the glyph goes |

Fix: make `pcart_gen` loop over the five languages (`PICS` keys are `En/...`), store per-language tables (or one table
keyed by language and id), and select by the language index. Replace the size guard with a hash of the source
picture, so a picture that is not the one the table was made from never gets the replay. The Play tab's PcArt finds
the button by colour within spec hints (`xmin` / `xmax` / `white` in `pcart.js`), so most pictures should generate as
they are; the hints were set on En (for example 0xA10040 `xmin 80, xmax 124`, and Fr's picture is 190 wide) and need
checking per language. Each generated picture needs a look, as the En set had.

## 8. PC fishing / tool PlayGuides (`fishing_guide_image.h`, `pc_pictures.cpp`)

**Done 2026-12-13.** The captions are no longer cut from the game's baked letters. `tools/fishing_glyphs` renders them
for each language in Cambria Bold 16 px (white with a 2-px black outline and a pale lower edge), the installed face
closest to the game's caption face (compared on "Release A Button / While Swinging": 124 / 114 px wide against the
game's 128 / 119), into `fishing_glyphs.inc` (`kCaptions`, per language and key, one or two lines). The wording
follows each language's own captions of these pictures, reworded where the PC control differs (en "Release Button /
While Charging", fr "Relâcher le bouton / pendant la charge", de "Knopf loslassen / beim Aufladen", it "Rilascia il
pulsante / durante la carica", es "Suelta el botón / al cargar"; the table is in `tools/fishing_glyphs/generate.html`).
`BuildGuide` places a glyph row and a caption image per row, keeps the game's localized title strip, and widens the
picture (in whole 4-px tiles) when the title or a caption needs it (fr "Maintenir le bouton": 164 px). The
`CaptionFont` letter cutting is gone. `tools/guide_preview` (`node programs/Recomp/tools/guide_preview/preview.mjs`,
clang++ on PATH) builds the runtime's own `BuildGuide` on the host for all five languages and writes
`build/logs/guide_preview.png` (game picture and PC picture side by side): all 35 checked by eye. In game: the
pickaxe's guide in German, French and English (`build/logs/lang/de_tool_guide.png`, `fr_tool_guide.png`,
`en_tool_guide.png`). The fishing guides themselves were not reached in game (no scripted fishing session, see
STATUS.md); they come from the same builder and data as the pickaxe's.

Before the fix:

`CaptionFont` cuts letters from the baked captions of the En pictures at fixed rows (`Specs()`: "Hold Button" at row
69, "Release A Button" 88, "While Swinging" 104 with 13 hand-set letter spans, "Raise", "Reel in", "Rod Control",
"Swing", "Press") and `GuideRows` sets English captions ("Hold Button", "Release Button", "While Charging", "Raise",
"Reel in", "Rod Control", "While Swinging", "Swing", "Press") from those letters. `BuildGuide` makes a 156-wide picture
and does not check the source.

| Picture | En | De | Fr | It | Es |
|---|---|---|---|---|---|
| 0xA0049A tool / nets | 156×108 | 172×112 | 156×108 (other art) | 170×108 | 172×108 |
| 0xA0049B Cast (Hold) | 156×90 | 158×92 | 168×92 | 176×112 | 172×112 |
| 0xA0049C Cast (Release) | 176×130 | 172×128 | 156×144 | 160×156 | 158×144 |
| 0xA0049D Hooking | 166×112 | 170×108 | 156×108 | 176×108 | 160×108 |
| 0xA0049E Action (reel) | 156×168 | 172×172 | 156×168 (other art) | 170×168 | 170×168 |
| 0xA0049F vacuum | 156×108 | 172×112 | 156×108 (other art) | 170×108 | 172×108 |
| 0xA004A0 trap | 156×90 | 172×96 | 156×92 | 170×92 | 172×92 |

Outside En the letters are cut from other words at the English rows, so captions come out garbled, partly missing or
English; the title strip is copied from the foreign picture (wider than 156: cropped), so the result mixes languages.
Options: per-language `Specs()` and `GuideRows()` (the foreign captions' rows, letter spans and words), or keep the
game's pictures outside En until that exists (the same switch as `[game] fishing_pc_guide` off).

## 9. Fishing assist gauges (`fishing_pc.cpp`)

`kX = 192` puts the gauge roots at the Play tab's X 220 − 28, where 28 is En's `FRML` x in GaugeSP 0xA00458. In the
Fr / It / Es `PlayStatus.aar` FRML is at (30, 1) (De as En), so the bar sits 2 px right and 1 px lower than the
markers and needle placed from the root. Small; reading FRML's position from the built layout would fix all five.
The pictures the assist uses (`Fishing.aar` float 0xA004F8, digits 0xA004F9, point 0xA004FA, "m" 0xA004FB) are
identical in all languages, and GaugeHP 0xA00457 / blink 0xA00459 too.

## 10. Checked, no change needed

- Cheats / Debug button position and label hook (section 1).
- `SlateList.aar` (the lists, rows, scroll bar 0xA002D0–D9): identical in all five languages.
- Items page: `ItemMenu.aar` BaseMenuItem 0xA002E1 differs in all four languages (De / Es set HELP / HLP1 at
  (468, 48) / (372, 48); the Fr / It bytes differ without a position change; layout 0xA002E0 differs too, not looked
  into). The prompts HELP / HLP1 show are the ones the Dev page hides (`SetupHelpPrompts`), so no change is expected
  ^[inferred: not seen on screen in another language]; the item list is the same 215 ids with localized names.
- PauseMenu layouts other than 0xA00200 / 0xA00218 and the 0xA00204 motion: identical.
- Exe / window icon (`tools/make-icon.mjs`, `banner_ep2.en.tpl` image 1): image 1 is the same 48×48 picture in all
  five TPLs (only the 192×64 banner, image 0, differs).
- Features with no text or art: keyboard / mouse scheme and the "ui" switch, mouse camera, pickaxe / net swings, Wii
  Remote speaker sounds, battery answer, Infinite HP / SP, Always Breakrush, No Knockdown, Instant Level Up, Freeze
  Enemies, Max Line, Infinite Line Strength (only their labels, section 2).
- Korean: not reachable (index 7 is clamped to English).

## 11. Outside the game's screen (decide separately)

- The F10 runtime overlay (`[game]` switches such as `dev_menu`, `pc_button_art`, `fishing_pc_guide`, mouse camera)
  and the setup / launcher UI are the recompilation's own English application UI, not the game's language. They follow
  the host app, not IPL.LNG.
- Log lines and `OPUC_*` test switches stay English.
