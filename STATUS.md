# One Piece: Unlimited Recompilation Episode 2: status

The hand-off between sessions. Read this first; update it last. One iteration of the loop is described in
[LOOP.md](LOOP.md). Measured numbers live in the metrics block below (rewritten by `node programs/Recomp/tools/status.mjs`).

**Ported from the One Piece Grand Adventure recompilation (2026-12-23).**
- Shaders: Dawn's cache is written by one thread of its own, warmup runs on low-priority threads, and a built-in list of 1,038 shader
  setups (`runtime/src/initial_pipelines.bin`) is compiled from the first start on. Extend it with played caches:
  `node tools/make-pipeline-seed.mjs <pipeline_cache.db> ...`.
- Frame interpolation takes extra pictures away after 6 late frames in a second. Two frames in one retrace no longer push every later
  present time a period on.
- Settings are written on a thread of their own and flushed at exit (`RuntimeConfigFile::FlushSettings`).
- Graphics API: Automatic tries Vulkan, Direct3D 12, Direct3D 11; F10 > Graphics chooses one for the next start.
- The Music / Sound Effects / UI / Voices sliders work: `music_attenuation.cpp` scales the volume of the game's nw4r sound players,
  sorted by their names in the BRSAR on the disc; addresses and layouts per release in `hle/opuc/sound_players.h`. Movies follow
  Master only. Muting the music while other media plays is still not ported.
- The AI DMA callback runs like an interrupt handler (interrupts off, the interrupted thread's state restored).
- Freeze log: `[opuc] hitch` for every present over 100 ms (`hle/opuc/hitch_watch.cpp`, `OPUC_HLE_HITCH=0` turns it off,
  `OPUC_TEST_HITCH=<ms>` makes one).
- Uninstall keeps the settings and the NAND when they lie inside the install folder.
- New here: files the game writes to the NAND's `/tmp` are not forced onto the disk until `NANDMove` takes them out of it, and
  `tools/release-port.mjs` reads `address_overrides.tsv` with Windows line endings (it silently ignored every row).
- Not ported yet: OPGA's controls page, button icons and controller files.

**SDK behaviour checked against this game's code (2026-12-23).** `OSCreateThread` fills the FP registers of a new thread with -1
(0x100 bytes each, all releases), not 0. `NANDSafeOpenAsync` marks the file with open flag 5 and a safe close always stores 4. PAL
`VIInit` seeds TV format 5 (a PAL Wii at 60 Hz), so `ChooseRenderMode` takes the game's PAL 60 Hz mode instead of the NTSC one. Not
needed here: `NANDMove` (not linked), `VIGetScanMode` from the real mode (asked once, before any `VIConfigure`: interlaced),
the WUD pump (no spin in `KPADInit`), other IPC heap sizes or ISFS flag polarity (same in all releases).

**Fixes and tools shared between the recompilations (2026-12-23).** Async DVD reads complete on a later drain (`DVD_HLE_DrainCompletions`: every VI retrace, `DVDGetDriveStatus`,
  `DVDGetCommandBlockStatus`; `DVDCancel` / `DVDCancelAsync` answer a queued read with -3), so the read's block stays BUSY after the call
  as on the console (`hle/opuc/dvd_opuc.cpp`). aurora joins vertically adjacent texture copies of one frame (stitched EFB copies) and keeps undrawn edge pixels out of copies at
  fractional scales (`map_copy_src_rect`).
  The fatal-error dialog names the run's log folder.
  Also: a presenting thread that went a whole paced frame without sleeping sleeps once (`VI_HLE_NoteThreadSleep`, the
  fix for the black-screen hang of Episode 1's ROUJAF; whether it ends the intermittent RIUJAF stall below is open), `AIStopDMA`
  stops the AI DMA callbacks, a once-per-frame yield in the `GXSetDrawDone` HLE (`OPUC_HLE_FRAME_YIELD=0` turns it off),
  the NAND current-directory address is a function, the AI view reads the boss planner's profile, recover delay and latched
  slot from UtilAi (not UtilAiStage), and YamlDotNet is 18.1.2.
- `tools/build-function-map.mjs` is now one file for all Wii recompilations: finds `stwu` prologues (the old signed compare
  never matched), recognises switch tables by their dispatch code, tells vtables from switch tables, adds runs of `li; b`
  thunks and reads CRLF inputs. RIUPAF went from 18,829 to 18,026 starts: 804 case labels are no longer functions.
- New: `tools/find-functions.mjs`, `tools/dol-match.mjs`, `run.ps1 -FreshSave` / `-ShotOnRequest` with `SHOT=<name>` in
  `OPUC_INPUT_SCRIPT`, `OPUC_AUDIO_DUMP=<path>`, `OPUC_TRACE_TEX=1` lines for texture copies.

**Baseline (2026-12-01, version 0.9.0).** The recompilation targets One Piece Unlimited Cruise Episode 2 (PAL `RIUPAF`,
project `projects/opuc2/`); README.md says where the code base came from. Product names, ids, the launcher
(`Opuc2Recomp.Setup.*`), the CMake target (`opuc2_recomp` → `opuc2-recomp.exe`) and the version
(`launcher/Directory.Build.props`) are set for UC2. Facts dated before 2026-12-01 further down predate the RIUPAF port:
they are leads only until checked on RIUPAF.

**Port (2026-12-01).** The rebind overrides and SDK names in `projects/opuc2/` were carried over by masked-bytes
function matching (each row cites its match), and the guest addresses in `runtime/src/hle/opuc/` were rewritten to
RIUPAF. The metrics block below is the first UC2 measurement.

**Japanese release (2026-12-21).** `projects/opuc2-jp/` translates NTSC-J `RIUJAF` (main.dol 5,762,336 bytes, older RVL
SDK). The runtime keeps naming guest addresses by their RIUPAF address: `tools/release-port.mjs --release opuc2-jp`
writes `address_map.tsv` (RIUPAF → RIUJAF, 14,331 of 14,864 functions paired), the translator applies it to the
registrations and emits it into `generated/RuntimeConfig.h`, and `MKW_GADDR` / the registration macros map at static
init (`runtime/include/guest_abi/guest_region.h`, which also holds the per-release facts). The PC additions
(`pc_game_features`: dev menu, dev pages, AI view, PC fishing, PC pictures) run on RIUJAF too since 2026-12-21
(`runtime.disabled_features: []`): they write the game's text in the release's encoding (`hle/opuc/game_text.h`,
Shift-JIS on RIUJAF, table `sjis_table.inc` from `tools/gen-sjis-table.mjs`), Japanese strings sit next to the five PAL
languages (`opuc_lang.h` Lang::Ja), the RIUJAF menu functions come from `projects/opuc2-jp/address_overrides.tsv`, and
`pc_art.inc` / `fishing_glyphs.inc` carry Japanese entries (both generators now read `data/extract_jp` too). Checked in
a RIUJAF new game: the pause チート / デバッグ pages, the Items count window, Debug > AI with the AI view, and PC fishing
(cast, guides, power bar, messages). Vault `entities/japanese-release.md` "PC game features on RIUJAF". Build and run
one release at a time (both share `generated/` and `build/native`):

```text
powershell -File tools/build.ps1 -Stage translate -Project opuc2-jp   # then -Stage compile -Project opuc2-jp
OPUC_INPUT_SCRIPT="SB@2:A,SB@6:UP,SB@7.5:A,SB@14:A,SB@18:A,SB@22:A,S1@2:A,S1@5:A,S1@8:A,S1@11:A,S1@14:A,S1@17:A,S1@20:A" powershell -File tools/run.ps1 -Seconds 150 -Project opuc2-jp
```

RIUJAF reaches the strap screen, save creation, the title (state 1), a new game (0xE, 3), the digest movie, the opening
event and the first field battle at 60 FPS. `node tools/check-bindings.mjs --project opuc2-jp`: 306 bound, 105 skipped.
Open: the JP PC additions (Shift-JIS text, JP menu code); an intermittent JP stall after "start adventure" (state 0xE,
black screen, 4 of ~14 developer-build runs, 0 of 16 installed-build runs; wiki entities/japanese-release "Open").

**Japanese disc revision 1 (2026-12-21).** A second RIUJAF pressing has disc header version 1 and its own main.dol
(5,763,200 bytes; two game functions changed, addresses +0x380..0x384; 8 files fewer). `projects/opuc2-jp-rev1/`
translates it (`project.disc_revision: 1`; `address_map.tsv` 23,994 rows from `tools/release-port.mjs`, the revision 0
`address_overrides.tsv` rows carried over through `release-port.mjs --canonical opuc2-jp --release opuc2-jp-rev1`).
Releases are keyed by game id + disc revision in the translator (`RuntimeConfig::DISC_REVISION`), the runtime
(`guest_region.h` `kJpRev1`), the setup manifest (`DiscRevision`) and the shell scripts. Extract to
`data/extract_jp_rev1/DATA` and use `-Project opuc2-jp-rev1` with the commands above. The rev1 build boots through save,
title and new game to the opening event (states 9, 0xB, 8, 1, 0xE, 3); `check-bindings --project opuc2-jp-rev1`:
411 ok, 1 skipped. Wiki entities/japanese-release "Revision 1".

**Setup reads discs itself (2026-12-21).** nodtool is no longer bundled: `launcher/Opuc2Recomp.Setup.Common/Disc/` is
a C# port of the parts of nod v2.0.0-alpha.10 the setup ran (`nodtool info` / `extract`): ISO/GCM (split), CISO, GCZ,
WBFS (split), WIA/RVZ (none, bzip2, LZMA, LZMA2, Zstandard via .NET 11), Wii partition decryption, FST names through
the WHATWG Shift-JIS table (`tools/gen-sjis-table.mjs` writes `Disc/SjisTable.g.cs` too) and the same output tree.
Checked byte for byte against `nodtool extract` on the PAL, JP and JP rev 1 ISOs and JP rev 1 in every container
format; self-test "Disc image reading" builds an encrypted disc in memory. The Windows setup is 1.16 MiB smaller
(67,088,865 bytes); the Linux/macOS hosts got `disc-info` / `extract-disc` for `macos/extract-disc.command` (not run
on Linux or macOS yet). `Opuc2Recomp.Setup.Common.Cli` (the nodtool fetcher) is gone. Open: FST names with Shift-JIS
bytes (`sound/msn_ｌｓｔ_100.brstm` …, wiki entities/disc-layout) are matched against UTF-8 host names in
`runtime/src/hle/storage/dvd.cpp`; whether those files open in game is unchecked.

**NKit images (2026-12-21).** The setup also takes legacy Wii NKit images (`.nkit.iso`, `.nkit.gcz` with 16 KiB GCZ
blocks): `Disc/DiscImage.cs` `RestoreNkitLayout` rebuilds the disc's FST offsets from NKit's encoded gap words (as
Nanook/NKit `NKitAsIso.Wii.cs` does), clears the NKit markers, restores the header flags and writes `h3.bin` from the
partition header NKit kept; junk-only files would be regenerated (none on the PAL, JP or JP rev 1 discs). The JP and JP
rev 1 NKit images extract byte for byte like the clean discs (every file, `fst.bin`, `boot.bin`, `h3.bin` included);
self-test "Disc image reading" covers a synthetic NKit image with a junk file.

<!-- metrics:begin (tools/status.mjs) -->
```json
{
  "measured": "2026-12-13T19:04:26.379Z",
  "mapStarts": 18829,
  "mapNamed": 1483,
  "mapSdkNamed": 1111,
  "rebindMappedDistinct": 401,
  "rebindUnbound": 62,
  "rebindTodoDistinct": 1,
  "translatedFunctions": 18993,
  "translateOk": true,
  "compileErrors": 0,
  "compileLastLine": "[18/19] Linking CXX executable opuc2-recomp.exe",
  "executables": [
    "opuc2-recomp.exe"
  ],
  "runMilestones": [
    "M2 guest code ran OSInit",
    "M2 reached main (RIUPAF main 803FE22C)",
    "M3 first GX draw",
    "M3 first GXCopyDisp (not yet a presented frame)",
    "M4 disc file read"
  ],
  "runFatal": null
}
```
<!-- metrics:end -->

## Milestones

Status is `done`, `partial` or `open`. *Date* is the day the status was last confirmed. Details are in the sections
below.

| # | Milestone | Status | Date | Done | Open | Code / evidence |
|---|---|---|---|---|---|---|
| M0 | Whole main.dol translates to C++ with unsupported instructions disallowed | done | 2026-12-03 | 18,993 functions translated, "Translation completed" (18,968 on 2026-12-01, before the 51 tail-call thunk starts) | none | `tools/build-function-map.mjs`, `build/logs/translate.log` |
| M1 | Native build links `build/native/opuc2-recomp.exe` | done | 2026-12-12 | 576 build steps, last "Linking CXX executable opuc2-recomp.exe", 0 compile errors; `check-bindings.mjs` 409/409 (2026-12-13) | none | `tools/build.ps1`, `tools/check-bindings.mjs`, `build/logs/compile.log` |
| M2 | Boots to `main` (RIUPAF `main` 803FE22C, vault main-dol-layout) | done | 2026-12-03 | OSInit runs; `[opuc] milestone main` (first GXInit) | none | `hle/opuc/milestones.cpp`, `build/logs/run.log` |
| M3 | First frame presented (VI/GX init, strap screen draw) | done | 2026-12-03 | `[opuc] milestone frame` and `first-draw`; strap screen, save windows and title at 60 FPS | none | `hle/gx/`, `hle/vi.cpp`, `hle/opuc/vi_opuc.cpp`; `build/logs/title_screen.png`, `build/logs/run.log` |
| M4 | Disc reads from `data/extract/DATA`, AAR packs load | done | 2026-12-03 | `[opuc] milestone disc-read`; HomeButton2, sound archives, startlogo, Menu, event/chara, Title, title BGM streams, `cn2` field packs | none | `build/logs/run.log`, `build/logs/run_newgame_ok.log` |
| M5 | Strap and logo screens look like Dolphin's | done | 2026-12-13 | confirmed by the user | none | `programs/DolphinHarness` |
| M6 | Input: virtual Wii Remote + Nunchuk (KPAD) from keyboard/gamepad | done | 2026-12-13 | confirmed by the user; virtual remote + Nunchuk at the KPAD layer with keyboard / mouse / SDL gamepad bindings; scripted buttons (`OPUC_INPUT_SCRIPT`, state-gated) pass the strap screen and save windows, start a new game and drive the pause menus | none | `hle/opuc/wiimote_opuc.cpp`, `runtime/src/controller_mapping_wizard.cpp`; `build/logs/run_title_ok.log`, `dev_menu_uc2_run.log` |
| M7 | Title menu, NAND save create/load | done | 2026-12-13 | confirmed by the user; save created on an empty NAND (Up + A: `banner.bin`, `system.bin`, `user00..02.bin`) and reloaded on the next boot with no input; new game from the title | none | `hle/storage/`; `build/logs/run_save_create.log`, `run_newgame_ok.log`, `build/uc2_save_fresh` |
| M8 | Audio: AX/AXFX mixing, nw4r snd, BGM streams | done | 2026-12-13 | confirmed by the user; AI / AX-DSP HLE initialized and the mix worker runs; `OPA2.brsar` / `OPA2_BGM.brsar` load; title streams (`titlecall_ep2`, `OPA2_M01EP2`) and field streams open | none | `hle/audio/`, `hle/opuc/sound_opuc.cpp`; `build/logs/run_title_ok.log` |
| M9 | Adventure field loads, player moves, camera follows | done | 2026-12-13 | confirmed by the user; new game reaches the `cn2` field after the opening event at 59 FPS (ProjProcess state 3) and stays there without a fault for about 4.5 minutes (t=57-327 s) | none | `build/logs/run_newgame_ok.log`, `kd_off_run.log` |
| M10 | Battles, events, menus; full playthrough parity with Dolphin | done | 2026-12-13 | confirmed by the user; opening event `snr_sny_004` plays; pause menu with Cheats / Debug entries works in `cn2` | none | `hle/opuc/dev_menu.cpp`; `build/logs/dev_menu_uc2_*.png` |

## Current blocker

None on the way to the title. A run from an empty NAND reaches the title screen ("PRESS" + A, drawn as the PC key E; ProjProcess state 1)
in about 43 s and stays there without a fault (`build/logs/run_title_ok.log`):

```text
OPUC_INPUT_SCRIPT="SB@2:A,SB@5:A,SB@8:A,SB@11:A,SB@14:A" powershell -File tools/run.ps1 -Seconds 60 -Shot
```

ProjProcess states seen: 9 (strap screen) from 1 s, 0xB (save check) from 22 s, 8 from 30 s, 1 (title) from 43 s.
The save check asks "Create save data in Wii System Memory?" with the cursor on **No**, so plain A presses decline it
("Save interrupted.", nothing written). Up + A creates the save ("Save complete."; `build/logs/run_save_create.log`):

```text
OPUC_INPUT_SCRIPT="SB@2:A,SB@6:UP,SB@7.5:A,SB@14:A,SB@18:A,SB@22:A" powershell -File tools/run.ps1 -Seconds 70 -Shot
```

It writes `data/banner.bin` (61,600 bytes), `data/share/system.bin` (800) and `data/share/user00..02.bin` (86,880 each)
under `title/00010000/52495550`. The next boot with that NAND needs no input: state 0xB lasts 2 s and the title shows at
37 s; the files stay unchanged (a copy of the fresh save is in `build/uc2_save_fresh`).

**New game (2026-12-02).** On the existing save, A presses on the title (state-gated, below) start a new game: state 0xE at
about 56 s, then 3. The game loads `st_newgame`, plays the digest movie and event `snr_sny_004`, and puts Luffy in the `cn2`
field at 59 FPS with the tutorial tips (`build/logs/run_newgame_ok.log`, `run.png`). This used to stop with
`missing_target 0x800A4C3C` (indirect call from 8048F920) once `strm_bgs04_lp` opened. The cause was a missing function
start, fixed in `build-function-map.mjs` (Known facts, 2026-12-02).

```text
OPUC_INPUT_SCRIPT="S1@2:A,S1@5:A,S1@8:A,S1@11:A,S1@14:A,S1@17:A,S1@20:A,S1@23:A,S1@26:A,S1@29:A" powershell -File tools/run.ps1 -Seconds 95 -Shot
```

## Next steps (in order)

1. M7/M9: from the new game in `cn2`, play past the tutorial tips (event scripts 25100, 26000), save in game, reload.
   Each new stop names the missing start or MKWii address.
2. `node tools/check-bindings.mjs` passes 409/409 (2026-12-13), but the ported `runtime/src/hle/opuc/` modules beyond boot (AI view,
   fishing, PC pictures, tool swings, mouse camera) are unchecked in game on RIUPAF. The Cheats / Debug pause entries
   are checked (Known facts, 2026-12-03).
3. Low-memory disc byte: `system_bridge.cpp` seeds 0x80000004 = 0x41460100 (disc byte 1) while RIUPAF `boot.bin` has
   `41 46 00 00`; compare with Dolphin before changing it.
4. M5/M8: compare the strap and title screens with Dolphin; check audio (title BGM stream opens).

## Inherited next steps (from before the port; recheck on RIUPAF before acting)

1. Field parity: walk / dash / attack in Fst and compare with a Dolphin harness capture at the same spot (camera, HUD,
   animation). Also check the movie's aspect: the 640×480 THP (bars baked in) fills the 16:9 window; compare with Dolphin.
2. Audit the remaining TEV/GX split bindings the way GXSetTevAlphaOp failed: a translated SDK function that
   read-modify-writes a gxData shadow (tevc +0x180, teva +0x1C0, tevKsel +0x200, cmode0 +0x220, genMode +0x254)
   while its siblings are HLE'd sends stale fields to aurora. List every OPUC GX function that is still translated and
   touches one of those shadows (`OPUC_UNBOUND` rows in rebind_report.md whose OPUC twin exists).
3. Compare the strap screen with Dolphin (programs/DolphinHarness) for M5. The status line now shows ProjProcess
   state 9 (StartLogo1, strap screen) while it waits.
4. Sound init faults (seen 2026-11-22): `SoundSe::OpenArchivesThread` writes 0xFFFFF7FF and 0x881F19C4 (unmapped,
   committed as zero pages by the runtime) and `nw4r::snd::SoundArchivePlayer::GetRequiredMemSize+0x28`
   (LR 0x8031ACE8) reads 0x01800010 during SoundSe::Init: likely a bad NAND/brsar read result; check the
   `/tmp/OPA2.brsar` NAND copy path (vault boot-flow Sound) and the NAND HLE results.
5. Keep walking the boot path past the title (new game, adventure): each stop names the MKWii address or the missing
   function start. Resolve in Ghidra, add a cited override row, rerun.
6. Audit every name-matched binding for Dolphin-signature collisions (the audio batch found `AIRegisterDMACallback`
   on four addresses, one of them `VISetPreRetraceCallback`). `build-function-map.mjs` now drops names matched at
   more than one address; single-address false matches are still possible, so each library batch confirms its
   bindings in Ghidra.
7. Strip what is left of the inherited Mario Kart extras: real Wii Remote support (Bluetooth host, pairing,
   L2CAP/HID/SDP link).

## Known facts and decisions

**Controls can be changed, for every device (2026-12-23).** The keyboard, the mouse and every gamepad are bound to actions
(`runtime/src/op_controls.cpp`), not to Wii buttons. `runtime/src/input_mapping.cpp` holds the bindings (Config.toml `[keyboard]` and
`[gamepad_<kind>]`), `controls_page.cpp` the F10 > Controls page, `button_icons.cpp` the pictures. The keyboard and mouse layout
is the old one; the gamepad layouts are new (left stick moves, right stick turns the camera).
- `pc_pictures.cpp` draws the bound inputs into places that `tools/pcart_gen` records per picture, and redraws the pictures in the
  game's memory when a binding or the device in use changes.
- `tools/button-icons/gen.cs -- unlimited` draws the icon sheet (`runtime/src/button_icons.inc`, a PNG in the program): keys,
  mouse, Xbox, PlayStation, GameCube, Switch, Joy-Con and Steam inputs. The sheet, the action table and the four files above are the same in the three Unlimited recompilations.
- Moving an input takes it from any action that could not use it any more (`Conflict` in `input_mapping.cpp`); an input written into
  Config.toml by hand leaves the first layout's place the same way.
- `[game] button_icons` fixes one kind of picture; `"wii"` keeps the game's own, from their next load on.
- Tests: `RECOMP_VIRTUAL_PADS=<type>,...` plugs in emulated pads with the real USB ids (`virtual_pads.h`); the input script takes
  `PAD<n>_<input>` and `UI_<widget>` for the page (`controls_page.h`). What SDL's drivers do with a real pad is not covered.

- Language support ported from the UC1 recomp (2026-12-13; UC1 `cebf212`, `50c1467`, `4a2b052`). The game takes its
  language from SYSCONF IPL.LNG (see the boot entry below); the setup asks for one when no SYSCONF is given or found
  (`--language <en|de|fr|es|it>` unattended) and reinstalls the SYSCONF on every install / update / repair. Our own
  text follows the game's language through `hle/opuc/opuc_lang.h`: Project* at 0x806977A0 (r13 0x8069D360 - 0x5BC0,
  `Project::GetLanguageIndex` 80103e28; UC1 r13 - 0x5BE0), index 1 en, 2 fr, 3 de, 4 it, 5 es. The pause Cheats /
  Debug buttons and lists, Debug > AI rows, the Items count window, the PC fishing messages and the tutorial rewording
  (`tutorial_text.h`, ctest `opuc_tutorial_text_tests` passes) are translated with the game's own terms, which the
  five RIUPAF packs spell as UC1's (rows moved: item_src Fishing Line Upgrade 171, WinComText Item Bag 63).
  `pc_art.inc` was regenerated by `tools/pcart_gen` from the five RIUPAF Menu packs (55 pictures, 145 entries, every
  picture in all five languages, max replay difference 4); `fishing_glyphs.inc` regenerated byte-identical to UC1's.
  Both generators need `PCART_APPS` pointing at the UC1 workspace's `programs/apps`. The fishing / tool PlayGuide
  captions use the RIUPAF ids 0xA0049A-0xA004A0. Checked in game (`build/logs/port_run_{fr,de,none}.log`,
  `port_title_{fr,de,none}.png`): an fr / de SYSCONF loads `Menu/Fr` / `Menu/De`, `resource/..` and
  `banner_ep2.{fr,de}`, and the title shows "APPUYER SUR [E]" / "DRÜCKE [E]" (the per-language source hash only
  matches when `OpucLang::Game()` returns that language); no SYSCONF still boots in English. Not checked in game: the
  pause Cheats / Debug lists in another language (a scripted fr new game did not reach the pause), the fishing guides.
  `docs/language-inventory.md` is the UC1 survey rewritten with the RIUPAF ids and rows.

- Cheats > General > Instant Level Up (2026-12-13, `dev_pages.cpp`, ported from the UC1 recomp): every skill level needs
  1 XP, so each award of skill XP levels the skill once (the max cap and the skill level limit still apply). Wraps
  `CharaBattleParam::GetCachedExpNeed` 800748a8 (only caller the bl at 8006e464 in `CharaObj::TryLevelSkillFromSlot`
  8006e2d0) and `GetExpNeedBySkillId` 800748d8 (menus: bl at 8019a4fc, 80242920, 80244e04); both byte-identical to UC1's
  80073738 / 80073768. Needed `build.ps1 -Stage translate`. `OPUC_TRACE_SKILLXP=1` logs each `GetCachedExpNeed` call;
  `OPUC_TEST_INFINITE=levelup` switches it on at start. General has 6 rows. Checked from the new game in `cn2` with
  A presses on the enemies: at start (`build/logs/levelup_run.log`, `levelup_uc2_info.png`) slot 0 needs 11/21/25 and
  slot 1 18/28/34 were each answered 1 and levelled ("Gum Punch Lv 4", "Gum Gum Whip Lv 3"); from the menu
  (`levelup_menu_run.log`, `levelup_uc2_general_off.png` / `_on.png`: S3@150 PLUS, UP UP, A, A, DOWN x4, A, B x4) 14
  awards before the toggle stayed at level 1, after it every award levelled (slot 0 to 5, slot 1 calls up to level 5).
  Vault: entities/skill-leveling.

- Cheats > General > No Knockdown (2026-12-03, `dev_pages.cpp`, also in the UC1 recomp): an attack that would knock
  the leader down staggers them instead, so the get-up no longer re-rolls the Break Rush list. `PlayObjParam::ApplyHitWork`
  8012fe28 is wrapped (leader only, non-lethal hit with a knockdown kind: knockback v = (0, 0, -4), flag 0x8000000
  cleared, as the game treats a heavy defender) and `PlayObjDamage::EnterFromHitWork` 8012911c rewrites the kind
  inside that call or the pre-reaction re-entry: 1 on the ground, 0x0B (no reaction) in the air. Lethal hits,
  `CharaForceDown`, the grab release and the KO fallback keep their reaction. Vault: entities/damage-reactions.
  `OPUC_TRACE_KNOCKDOWN=1` logs hits, rewrites, damage-state changes and leader `RollSequence` 8002f0cc calls;
  `OPUC_TEST_KNOCKDOWN=<frames>[,<period>]` queues a launch hit (kind 4, v (0, 15, -5), no damage) in the leader's
  hit work; `OPUC_TEST_INFINITE=noknockdown` switches it on at start. Checked in `cn2` from the new game
  (`build/logs/kd_*_run.log`): off, 14 of 14 test launches ran 3 -> 8/9/10/0xD -> 0xC -> 0xB with a re-roll each; on,
  9 of 9 became kind 1 / state 0 with no launch state, no get-up and no re-roll; with jumps, 6 airborne launches became
  0x0B (no reaction); every launch state while on came after an enemy hit took HP to 0 (KO left alone). The pause menu
  shows the row (General, 5 rows), A switches it ON, and the next 10 test launches staggered (6 before it knocked down).

- RIUPAF check bubbles icon_merry 0xA00497 "(A) Merry" and icon_shark 0xA00498 "(A) Shark" (new in UC2's
  PlayDispContent.aar) carry an A button like icon_base "(A) Sunny", so they now get PC button art too (2026-12-03).
  `tools/pcart_gen/serve.mjs` takes `PCART_APPS` (the Play tab exists only in the UC1 workspace,
  `opuc1/programs/apps`) and adds RIUPAF-only recipes to `pcart.js` while serving it (`UC2_SPECS`: `circle`, interact,
  `xmax` 40); `generate.html` lists the two ids. The regenerated `pc_art.inc` keeps the 53 old pictures byte for byte
  and adds the two (max split diff 4; `build/logs/pcart_gen_bubbles_uc2.jpg`). `pc_pictures.cpp` sends 0xA00490-98
  through the atlas path. Not seen in game yet: no Merry / Shark point is reachable from the new game's `cn2`.
  Regenerate: `PCART_APPS=…/opuc1/programs/apps node tools/pcart_gen/serve.mjs`, then open http://localhost:8791/.

- Cheats / Debug pause entries on RIUPAF (2026-12-03): on again (`[game] dev_menu`, default true; `OPUC_DEV_MENU=0`
  turns them off). Aligned compare with the UC1 code they were written for: the pause top is unchanged apart from a
  PICT node (CreateMenuData stores it at +0x3C, PauseTop::UpdateCoroutine shows it with the pane), and CreateItemList
  keeps its arguments and list store. Two things broke: AquaDesignerMenuItem gained a float at +0x80 and is 0x94 bytes
  (the Items page allocated 0x90: a 4-byte heap overrun), and the menu SE ids moved (open 0x20000F1E, scroll 0x20000F1F,
  back 0x20000F21, buzz 0x200016ED, add 0x200016F3, move 0x200016F8). Both fixed in `dev_menu.cpp`. Checked in a
  scripted run from the new game in `cn2` (`build/logs/dev_menu_uc2_*.png`, `dev_menu_uc2_run.log`): both buttons,
  Cheats > General (4 rows), Items (238 items, 27-row scroll bar, "Add how many?", item 1 granted on close with its
  item-get dialogue), the rod (granted on close as "Got Sea King Fishing Rod"), Debug > AI (11 rows), Back at each level,
  no fault. The sounds are not checked by ear (M8). Vault: entities/menus "Pause menu on RIUPAF".

- UC1 feature port audit (2026-12-03). Every guest address rewritten in `runtime/` was checked against both DOLs
  (masked-bytes function match plus r13 / lis data-reference votes): all correct except one stale comment
  (CmdEnemyStop, fixed). The hooked tool, camera, fishing, picture and sound functions match their UC1 twins
  instruction for instruction apart from globals, the ProjProcess state ids are the same, and the hooks route the same
  way in the generated shards. The breakage was in data the address port could not see: (1) PlayDispContent.aar moved
  the PlayGuide pictures +2 (now 0xA0049A-0xA004A0; 0xA00498 / 99 are the new icon_shark / icon_exit atlases), fixed in
  `pc_pictures.cpp` / `fishing_guide_image.h`; (2) the tool items are renumbered (nets 1-3, pickaxes 4 / 5, rods
  8-10), so `HeldTool()` missed the pickaxe and the RMB-drag swing / mouse-camera split never engaged, fixed in
  `wiimote_opuc.cpp`; (3) the Items cheat's max rod was item 6 (now 10) and its list read past the 240-row
  item_src, fixed in `dev_menu.cpp`. Vault: entities/menus, entities/gathering. Still unchecked in game.

- Tail-call thunk starts (2026-12-02). `build-function-map.mjs` source 6 (lis/addi code constants) used to keep a
  target only after `blr`/`bctr` or at a prologue. Prologue-less handlers laid out back to back each follow the previous
  one's tail-call `b`, so only the first one became a start: 800A4BD0 did, but 800A4C3C / 800A4CA0 / 800A4CAC (all
  registered by address at 800931FC..80093268) did not, and the new game crashed on `bctrl` to 800A4C3C. A target whose
  previous word is a `b` leaving its owner now counts as strong, the same test the data-pointer pass uses. That adds 51
  starts (18,778 → 18,829) and removes none. It also makes the 11 hand-listed `EnemyObj::Cond*` thunk rows in
  `native_entries.tsv` unnecessary, so they were removed (check-bindings 406/406, bad 0). Still rejected: the 7
  targets after `rfi` (SDK exception-vector templates, copy bounds), 800064A4 (.init) and 8008AF90 (its `b` stays
  inside the owner).

Entries dated before 2026-12-01 predate the RIUPAF port. Their addresses and behaviour are leads, not facts, until
rechecked in Ghidra project `opuc2`.

- Ported "r13 - off" constants are wrong on RIUPAF: its sbss globals sit at their own r13 offsets, so map each global
  on its own.
- `OPUC_TRACE_NAND` printed CreateDir / CreateFile paths with stale text in front (`/title/title/...`): those ISFS ioctls
  (3, 5, 9) carry the path at +6 and the SDK leaves owner/group at +0 unset. Fixed in `nand_isfs.cpp` (offset by command).
- NAND `/tmp` (2026-12-01): IOS empties and recreates `/tmp` at boot; the runtime now does the same when it first resolves
  the NAND root (`nand_fs.cpp` GetNandBasePath). Without it UC2 retried ISFS ReadDir `/tmp` (-106) forever right after
  reading `/sound/OPA2_BGM.brsar`, before the strap screen. The game then copies `OPA2.brsar` and the `event/chara/*1p.aar`
  packs into `/tmp`.

- All four library batches (OS/VI/SC, AI/DSP/AX, DVD/NAND/IPC, GX) are merged: 402 MKWii addresses map to OPUC,
  64 TODO addresses remain (`rebind_report.md`), `check-bindings.mjs` passes on 292 bindings. The batches found
  Dolphin-signature collisions (AIRegisterDMACallback on four addresses, NANDRead/NANDWrite swapped); manual names
  in `sdk_names.tsv` override those. Workers renamed ~370 SDK functions in the Ghidra project.
- GXSetTevAlphaOp is OPUC `80296080` (no Dolphin-signature name; twin of GXSetTevColorOp `80296028` on teva
  gd+0x1C0). While it ran translated next to HLE'd SetTevAlphaIn/SetTevSwapMode it re-sent stale alpha inputs from
  the guest shadow, and the title logo / PRESS A drew as white quads. Now bound (override row; check-bindings 297/297).
- `OPUC_INPUT_SCRIPT` items may be state-gated: `S<hex state>@<sec>:<buttons>[:<dur>]` fires `<sec>` after ProjProcess first
  enters that state, and only while it is still in it (`wiimote_opuc.cpp`). Use these instead of launch-relative
  seconds; load times vary between runs. `tools/run.ps1` refuses to start while another opuc2-recomp is running (exit 3).
  Don't pipe it through `Select-Object -First N`: that cuts the child's output and the game outlives the timeout.
- PPCMfhid2 is OPUC `8026a6b4` (`mfspr r3,HID2; blr`). The upstream HLE was registered with REGISTER_TRANSLATED_FUNCTION at
  the raw MKWii address 0x8012e630, which `rebind-runtime.mjs` does not rewrite (it lands mid-function in OPUC). It is now a
  PPC_NATIVE_OVERRIDE plus an override row. Without it THPVideoDecode (804b42e0) failed with 0x1C (HID2.LCE clear: hid2 is 0 on
  the main and coroutine contexts, and LCEnable is a stub), and every movie ended on its first frame (vault menus "Opening movie").
  No other REGISTER_TRANSLATED_FUNCTION site is left in runtime/src.
- `OPUC_TRACE_TEX=1` logs each distinct GXLoadTexObj (tex map, size, format, data address, caller LR) as `[gx] tex-load`.
- Upstream HLE bugs fixed for OPUC: __GXPEInit / GXFinishInterruptHandler wrote GXData+0xA (cpEnable) instead of
  the PE MMIO register; VI IsInitialized / dimming flags are 32-bit in OPUC (upstream wrote 8-bit); SC game-region
  table has 5 entries (upstream assumed 4); NAND title id high is 0x00010000 (upstream 0x00010004).
- Boot needs: IOS53 in low memory 0x80003140/0x80003188 (`system_bridge.cpp`) and maker `AF`. A NAND SYSCONF is optional
  (checked 2026-12-13): without it `NANDOpen /shared2/sys/SYSCONF` fails and the game boots in English. With one, the
  `SCCheckStatus` wrapper (`runtime/src/hle/sc.cpp`, ported from the UC1 recomp) drains the NAND callbacks and runs the
  game's own SCCheckStatus 802ca80c, which parses the file (`ParseConfBuf` 802cadc0), so the system language applies.
  SCCheckStatus is translated again, so a change to it needs `build.ps1 -Stage translate` (a native override had kept it
  out of `generated/`: "no translation registered at 0x802ca80c"). Booting without one, the game now writes a SYSCONF
  with only `BT.DINF` / `BT.CDIF` (no `IPL.LNG`, so the next boot stays English). `run.ps1` and the setup
  (`launcher/`) seed one from the local Dolphin NAND or `OPUC_SYSCONF` / `--sysconf`; the setup otherwise asks for
  the language and writes one (`SysconfFile.CreateDefault`).
- Function starts: Ghidra's list + 3,273 data-pointer seeds (vtables, callback tables; fixpoint over owners) +
  305 code-constant seeds (`lis`/`addi` pairs). `bctr`, `blr`, tail-call `b` and prologues mark entries.
- Engine coroutines: the context switch `803dfc94` is native (`hle/opuc/coroutine.cpp`); each coroutine is a host
  fiber with its own CpuContext, keyed by a marker frame {token, 'OPCO' at +8} that travels with the guest stack
  image the game copies in and out. `fiber_manager` learned `ExchangeCurrentThreadHostFiber`, and
  `SwitchToScheduler` now targets the main thread's current fiber.
- Frame pacing: OPUC waits for a GX draw-done callback (803ee194) that swaps the XFB and releases
  ALEngine::RunFrame. `hle/opuc/gx_opuc.cpp` HLEs GXSetDrawDone (802930e4) to drain GX and run the finish
  interrupt's work synchronously. The runtime's startup cover lifts at the first GXCopyDisp.
- Gorge (vly) at a high internal resolution (2026-11-27): 60 → ~20 FPS at `resolution_multiplier = 8`, 60 FPS at 1;
  Fst and the Sunny held 60 at 8. Cause: every frame on vly the game copies the full 640×480 EFB into the
  screen-copy buffer twice, RGBA8 (fmt 6) and then I8 (fmt 1, the ShaderPRSepia post-effect, vault
  entities/geometry); the Sunny does only the RGBA8 one. Aurora keys
  copy textures by (dest, scaled size, format), so the two copies swap the pinned entry of one destination. Its
  copy cache budget was a fixed 64 MB (`RenderTextureCacheLimits`) and an unpinned entry above the budget is freed
  at once. At 8× the RGBA8 copy is 5120×3840×4 ≈ 79 MB, so it was re-created (Dawn texture allocation on the
  FIFO thread) every frame: `aurora_end_frame_gx` waited ~34 ms in `fifo::drain` while neither the GPU (~35 %)
  nor any CPU thread was saturated. Fix in `third_party/aurora` (`texture::fit_copy_cache_to_render_target`,
  called from `copy_tex`): the copy budget is now max(64 MB, 4 full render-target RGBA8 copies). Measured with the
  same save: 59–60 FPS on vly at 8×, `aurora_end_frame_gx` 0.02 ms. The shipped build links aurora from the
  native prebuilt package, so the package (`launcher/Prepare-NativePrebuilt.ps1`) must be rebuilt for the fix to
  reach an install. `g_offscreenCache` (recording.cpp) still uses the fixed 64 MB limit.
- Diagnostics: `[opuc] status` once per second (copies/s, ProjProcess), `[opuc] dvd read` per file,
  `OPUC_TRACE_NATIVE=1` prints the hottest native call sites (finds polling loops), `run.ps1 -Shot` saves
  `build/logs/run.png`.
- NAND working dir: the runtime now follows the guest's NAND_currentDir (0x805B7760) for native NAND calls and
  NANDGetCurrentDir; NANDInit sets it to the home dir (`hle/storage/nand_fs.cpp`, `nand_api.cpp`). `OPUC_TRACE_NAND=1`
  logs every /dev/fs IOS call with path, command and result. `run.ps1 -ShotAt '10,14'` saves timed screenshots.
- Input: `hle/opuc/wiimote_opuc.cpp` replaces KPADRead (8030454c) and WPADProbe (802c30f0); channel 0 is a remote
  + Nunchuk. Since 2026-11-22 the keyboard and mouse use the Play app's control scheme
  (`programs/apps/shared/web/input/controller.js`, default bindings hardcoded, no remapping): WASD stick (CapsLock walk),
  Space/K jump (B), LMB/J attack (A), RMB/L shake (held 6 Hz swing, |acc| ≥ 3 pulses), Shift tap dodge (A+B) / hold dash
  (C, -, C, C held), Q = C then C+A, R = C then C+shake, MMB/T = Z, wheel = Z double-tap, O = Nunchuk shake, E/Enter = A,
  V = 1, C/X = −, 1-4 = D-pad (items), arrows = D-pad, Esc = + (B in menus), Tab = +, Backspace = B. "ui" (menus and
  windows: ProjProcess state other than 2/3, or an active AdvMain pause record at *(0x8068A120)+0x20, +0x34) switches
  Esc/RMB to B, WASD to D-pad + stick and Shift to C, as in the Play app. Not ported: mouse look (no pad input does
  that), its viewer keys. KPADRead returns 3 or 4 samples a call (10 every 3 frames, the remote's 200 Hz; sample 0 the
  newest, acc_speed filled), because WiiMotion counts samples. Remote/Nunchuk acceleration uses the Play app's values
  in the KPAD frame (Play (x, y, z) → KPAD (x, −z, −y); rest (0, −1, 0)). Keys arrive through SDL_AddEventWatch (taps
  shorter than a frame still count) and are dropped while the runtime overlay blocks input. The overlay no longer opens
  its exit prompt on Esc (F10 top bar / window close instead). The first SDL gamepad still works as before.
  `OPUC_INPUT_SCRIPT` also takes `KEY_<SDL scancode name>` (e.g. `KEY_Left Shift`), `MOUSE_LEFT|MIDDLE|RIGHT` and
  `WHEEL` tokens that go through the scheme, and `MDX=<px>` / `MDY=<px>` mouse movement per frame; `OPUC_TRACE_INPUT=1`
  logs hold-word / ui changes, shake pulses and the held tools' swings.
  - Pickaxe and bug nets (2026-11-27, not in the game; `ToolFrame`): they swing on a WiiMotion gesture, and the held
    6 Hz shake tripped the three detectors at random. With one in the hand, hold RMB (or L) and drag the mouse 40 px:
    down → the 40 ms tip pull (0, +2.6, −1) g → gesture 2 (record 1, overhead); right / left → 15 ms at (±0.8, −1, 1.5) g
    → gesture 8 / 4 (records 3 / 2). One swing per stroke (an upstroke or the other side rearms); a click or the pad's
    right shoulder is the overhead swing. Tool in hand = the owner CharaObj (work +0x13E8) of the last
    `WiiMotion::Update` 8002626c / CanEnter (pickaxe 80031f5c, nets 8002f620) / `CharaDigup::Update` 80030988 call,
    held id 1–3. The vacuum keeps the shake. PlayGuide 0xA00498 reads "[RMB] Hold Button / While Swinging". Checked
    (scripted, Fst): pickaxe and net, down / right / left / click / long downstroke, each published and accepted by the
    CanEnter, the long stroke once. Not checked: which sideways record sweeps which way (frames do not tell).
    Adding a native wrapper on a function the translator already dispatches needs `build.ps1 -Stage translate` (the
    runtime otherwise stops with "Stale generated indirect dispatch winner").
  - Test helpers (dev_menu.cpp, at the first pause close with `OPUC_TEST_WARP`): `OPUC_TEST_ROD=1` the max rod,
    `OPUC_TEST_GIVE="1,3:1"` items silently (`id:extra0` through an ItemRef; 3:1 = the Bug-Catcher Net). Without
    `OPUC_TEST_WARP` the give runs from the first field `UpdateCampPointCheck` instead (the Sunny deck has no pause).
    On the slot-0 Sunny save the first pickaxe plays a talk scene (Usopp, "So this is where the pickaxe was"): tap E
    from S3@5 to S3@21, then KEY_1 at S3@25 puts it in the hand (camtool_go.ps1).
    `OPUC_TEST_SUNNY=1` (2026-11-28): after the first pause close, queue event 11990 (board the Sunny, as A at Fst's
    camp point) from the next `CharaManager::UpdateCampPointCheck` 80042314 under its gate (EventManager **u8** +0x40).
    The first boarding plays scene 10070 (talk windows): tap E every 2 s from S3@49 to S3@155; the deck is free by
    S3@170 and Esc opens the camp hub. A camp test that presses A on the hub's first row (Save) can write slot 0. A
    save writes `share/system.bin` (slot summary) and `share/user00.bin` together, so back up and restore the two as
    a pair. On 2026-11-28 only user00.bin was put back (to the 0xAA placeholder): system.bin still listed slot 0 as
    chapter 2, the title loaded the placeholder, and the game stopped in `ItemBagSet::ReadHistory` (vault save-data,
    "Summary used, slot file still a placeholder"). Slot 0 is now the Sunny-deck save again (=
    `build/native/UserData/sunny_deck_user00.bin`, matching system.bin), so A on the title record book loads it.
    New-game recipes now need a free slot: delete slot 0 in the record book, or start them from a slot that is empty.
- Mouse camera (2026-11-28, the Play tab's mouse look; not in the game; `[game] mouse_camera`,
  `mouse_camera_sensitivity`, `mouse_camera_invert_y`, F10 > Game). On the field the mouse is captured (SDL relative
  mode, `OpucInput_UpdateMouseCapture` from `settings_overlay::Draw`); menus, the overlay and Alt held free it. The
  delta goes into GWCameraManager yaw +0x234 / pitch +0x230 in wrappers on `GWCameraSolo::UpdateRotation` 804bcfc0
  and `GWCameraSubject::Update` 804be8c4 (mask / clamp done there: the game clamps only on a non-zero rate); 1.5 s
  after a movement flag 0x2000 and a zero velocity hold the automatic swing. Pitch is an orbit-camera clamp in
  signed space: 85 deg above (the row limit). Under the horizon the follow camera zooms in instead of sinking into
  the floor (`GroundZoom`, after UpdateRotation: the f32 distance mgr+0x238 is capped so the eye stays 0.6 over the
  floor and at least 1.4 out horizontally), which allows atan2(offY - 0.6, 1.4), at most 30 deg (`SoloLowLimit`).
  Once engaged it sets dist = min(UpdateRotation f1 target, floor-safe distance) each frame, so raising the camera
  zooms straight back out (p14_run.log). Before 2026-11-28, past about 35 deg under, the
  floor / occlusion re-polarise flipped the eye over Luffy (pitch 0x1945 -> 0xE2ED, the "snap to bird's-eye"; vault
  adventure-camera). Checked by script on the Sunny deck (build/logs/p12_run.log, p12_png/): 29.7 deg at dist 1.61,
  orbit and idle stay; the first version left the zoom-out to the game's easing (3.9 in ~2.5 s, 4.0 in ~5 s).
  Fixed 2026-11-28 (the close / overhead camera after a save load): after a load the game holds pitch 0x71C7 (160 deg,
  past the vertical) for a frame; the zoom engaged on it with no mouse input and froze the camera at distance 2.34, and
  the mouse step clamped such a pitch to 90 deg. The zoom now engages only while the mouse turns the camera (hold) and
  drops on a new camera manager; a pitch past the vertical is rewritten as the same eye (180 deg - p, yaw + 180 deg)
  before the mouse step. `OPUC_TRACE_CAMERA=1` logs pitch / yaw / distance / zoom twice a second. Off while the rod is out (the mouse
  drives the remote there). With a pickaxe / net in the hand (fixed 2026-11-28; it used to switch the mouse camera off)
  the mouse keeps turning the camera; only while RMB / L is held does the drag swing the tool, and then the camera
  holds still and the ground zoom keeps its distance. Checked by script on the Sunny deck (build/logs/camtool_run.log,
  camtool_png/, recipe camtool_go.ps1): pickaxe held, MDX alone yaw 0x71C7 -> 0x4298; RMB + MDY swing record 1, RMB +
  MDX record 3, each accepted by the CanEnter, yaw / pitch / dist unchanged through both; MDY alone zoomed to 1.61 at
  pitch 0x1526; RMB + MDY then swung with dist 1.61 kept; MDX alone turned again. `OPUC_MOUSE_CAPTURE=0` never captures (scripted runs keep the
  desktop mouse; MDX / MDY still turn the camera). Checked by script in Fst (yaw / pitch move and hold, nothing in
  the pause or with the pickaxe held) and one focused run (captured on the field, released at the pause). Not checked
  by hand: feel and sensitivity, the first-person (Subject) path, lock-on.
- Wii Remote speaker sounds (2026-11-28, `hle/opuc/sound_opuc.cpp`): 18 sounds flagged 0x08 in `sound/snd_all.atb`
  (pickaxe spark on rock / hard ground 0xFEA, multi-dig 0xFE0, the fishing swing / cast / hook / reel, the camp save's
  "Saving in progress" loop 0x1561 and "Save complete" 0x1562, ...) start only while the remote-0 speaker ready byte
  0x8068A5E0 is set; without it `Se::SpawnVoice` returns -2 and nothing plays, TV included (vault boot-flow, Sound).
  The byte is set by nw4r RemoteSpeaker reaching PLAY, which never happens without a remote. A wrapper on
  `SoundSe::Update` 801a930c now sets it each frame (`OPUC_REMOTE_SPEAKER_READY=0` turns it off); the sounds play on
  the TV's main line (their 0x10 flag). `OPUC_TRACE_SE=1` logs each sound start (id, +remote, caller, slot or -2),
  `OPUC_TRACE_AX=1` each AX voice start with its main / remote mix. Checked: a camp save starts 0xA0001561 and
  0x20001562 with AX voices; the user confirmed in game (2026-11-28) the save sounds and the pickaxe hits on a rock.
- Camp menu right button (2026-11-28): the scheme's "ui" test missed the Sunny's camp menu (CharaManager is in MEM2,
  0x9142A240; the pointer check accepted only MEM1), so RMB was a shake there. `GameUi` now accepts MEM2 and counts
  CharaManager +0x30C ≠ 0 as a menu. Checked by script: hub → Storage → RMB → hub → RMB → deck. Not checked: Sunny
  room-object pages (Kitchen, Fish Tank...) one by one; they open through the same +0x30C.
- Wii Remote battery (2026-11-28, `hle/opuc/wpad_info_opuc.cpp`): `WPADGetInfoAsync` 802c3438 never completed with
  no remote under the translated WPAD, `ALPadWii.aInfo` stayed zeroed (battery 0) and `BatteryWarningWii::Update`
  80252a44 opened the low-battery badge after six 10-s checks (~62.6 s into AdventureMain; vault pad-input). Channel 0
  now answers at once: battery 4, lowBat 0, attach 1, led 1. `OPUC_WPAD_INFO_PASSTHROUGH=1` restores the old path;
  `OPUC_TRACE_INPUT=1` logs each badge open (trace wrapper on `AquaDesignerBatteryIcon::Open` 8019e120, a vtable
  target: a new native there needs `-Stage translate`). A/B by script on the Sunny deck, 200 s: badge at t ≈ 87 s
  without the override, none with it (build/logs/battery-ab/). Not checked: the HOME Menu's battery bars.
- PC button art (2026-11-26, ported from the Play tab's play/ui/pcart.js; not in the game; `[game] pc_button_art`,
  F10 > Game; 2026-11-28 +5: the title's PRESS (A) 0xA10040 (ALTX, patched like the check bubbles), the record book's
  C 0xA1000E beside a cleared record (C restarts it with a difficulty choice), the Gaburi / Franky mission window's
  "(A) Activated!!" / "(A) Can't Use" bars 0xA000C0-C2; seen on screen: PRESS [E] and the Shift key in the record book
  of the installed NAND; the mission bars confirmed in game by the user): the 48 pictures that show a Wii Remote / Nunchuk button (tutorial reminders 0xA00050–56 and the
  `[icon:k]` pictures, the window A prompt 0xA00000 / 01, the check bubbles 0xA00490 / 93 / 94 / 95, the PauseMenu,
  StatusDetail, MakeItemTree, BaseMenu, CostumeChange, DataBase, EndMakeItem, ItemMenu, NextIsland and PictBook help
  strips and small buttons) are drawn again with the bound key. `tools/pcart_gen` (`node tools/pcart_gen/serve.mjs`,
  open http://localhost:8791/) runs the Play tab's own PcArt on the disc pictures and writes `pc_art.inc`: per picture
  the canvas operations that use the game picture (geometry only) and a layer with only the keyglyph.js glyphs (no
  game pixels; the page checks that replaying the operations matches the Play tab's output, max 4/255).
  `hle/opuc/pc_pictures.cpp` replays them on the disc picture in the `ALTexture::LoadById` wrapper: the ALIGs get a
  new GC32 texture (allocated in whole tiles, then given the true size, so nothing shifts), the ALTX check bubbles
  keep the game's atlas texture and frame table and get the new image through SetImage (layer count set to 1 first:
  SetupTexObj only ever sets 2). A picture of another size (another language's pack) keeps the game's art. The
  tutorial window's row is reworded while `AquaDesignerTutorialWindow::LayoutText` 8015bbe0 copies it
  (`wstr::Copy` 802a6068): row 2 "[icon:6] [icon:6] (Hold)" → one held key, row 4 "[icon:7]:" → "(Tap):". Checked
  (scripted runs): the talk window's E prompt, "Tutorials / Shift ↓ / Dashing", the dash tutorial window with one
  Shift icon, "Shift Zoom Map", "X Discard" / "Shift Arrange", "E Sunny" at the Fst camp point (OPUC_TEST_WARP);
  with the switch off the game's pictures and text. Not seen on screen: the other tutorial reminders and icons, the
  other bubbles and strips (built the same way; the generator's replay check covers their geometry). 2026-11-27:
  `com_huri` 0xA00204 (23 px tall) got a bigger key than `com_a` 0xA00202 (20 px), so RMB drew larger than LMB in the
  Status skill cells and the Break Rush rows; pcart.js sizes it as a 20-px picture (`fh: 20`), both are 16 × 21 now
  (seen on the Status page).
- PC fishing (2026-11-26, ported from the Play tab's play/fishing.js, ui/pcguide.js, ui/keyglyph.js; not in the game):
  `hle/opuc/fishing_pc.cpp` (controls, assist HUD, messages), `fishing_motion.h` (throw / jerk / tilt timelines,
  AnalyzeSwing, the fitted flight), `pc_pictures.cpp` + `fishing_guide_image.h` (PC PlayGuide pictures), `gx_texel.h`
  (GX texel codec), `fishing_glyphs.inc` (the key / mouse glyph rows, generated by `tools/fishing_glyphs` from
  keyglyph.js in a browser: `node tools/fishing_glyphs/serve.mjs`, open http://localhost:8790/; no game pixels).
  CharaFishing is found by wrapping `CharaFishing::Update` 80037a60 (state +0x1C, step +0x24, line +0x50).
  - Simple input (default): hold LMB in the wind-up and the power bar swings 0 → 1 → 0 over 2 s; release plays a rod
    throw into the accelerometer (3.4 g for 100–300 ms, harder past that, the top set per rod so a full bar lands
    1.15 × the line) with A held and let go in the follow-through (the predicted distance uses the traced flight:
    the cast speed at 45° from 2.635 up, −10 / −49 u/s² horizontal / vertical; vault gathering §1l. The old Play-tab fit
    fell 6–19 m short on long casts; now 6 casts from 27 to 98 m land within 1.2 m of the bar's number); RMB the 40 ms hook jerk; hold LMB to reel; A / D and
    the mouse sideways lean, W raises; Space / Backspace reels a line in, and in state 0 sends D-pad Right (Unequip).
    Remote input (`[game] fishing_remote_input`): the mouse moves the remote, RMB with LMB held throws.
  - Assist (`[game] fishing_assist`): two PlayStatus GaugeSP layouts and a GaugeHP bound to StatusGauges in low memory
    0x80002600 (refMax 1000), the float 0xA004F8 and the rod gauge's digits as sprites, all under the fishing HUD's
    layout root, built in its screen with the menu scene pushed: the power bar with a red BAK to the line length, a
    float over each bite band's start, the BLK strip pulsed while the bar is in a band, the predicted distance; in the
    fight the lean track, the running fish's zone and the float as the needle (above the track: the gauge pieces draw
    over child sprites). The HP / SP plate gets a transparent texture id 0xA0FFF0 that the LoadById hook serves.
    Released before `DataUpdateReady` rebuilds the HUD layout (flag 0x80) and at `BeginOrEnd(end)`. INFORMATION lines
    through `AquaDesignerInformation::PushLine` 8019bb48: too weak, line snapped, float on the ground, no fish here,
    too early / nothing on the hook, no fish within this line.
  - PC pictures (`[game] fishing_pc_guide`): `ALTexture::LoadById` 803cae2c wrapped for 0xA00498–0xA0049E builds a
    'GC32' (RGBA8) image from the game's 'GACC' picture (title strip, the 0xA00499 panel stretched, captions set from
    letters cut out of the baked caption lines) plus the glyph rows; heights padded to whole 4 × 4 tiles (an unpadded
    90-row picture overran the GC32 buffer and corrupted the heap).
  - Checked (scripted runs, Fst; `OPUC_TEST_WARP` puts Luffy at the point 11995 when the pause closes,
    `OPUC_FISHING_AUTOHOOK` jerks once per real bite, `OPUC_TRACE_FISHING` logs states): rod granted through Dev >
    Items, casts by bar (0.15 → 155 ms, 0.98 → 6.1 g / 300 ms), the lure in the water, bites, hook, fight with LMB
    reeling and A / D lean, the catch scene and result window, a second round; Space put the rod away; the PC Hold,
    Cast, Hooking and Action pictures; the power bar, markers, band blink, digits, lean track, zone, needle; "Nothing on
    the hook yet", "The float landed on the ground" (a flight back to state 0 without the float state 2); Remote input cast; the Wii pictures with fishing_pc_guide off. Not checked: mouse movement in Remote
    input (scripts cannot move the mouse), the tool pictures 0xA00498 / 0xA0049D / 0xA0049E on screen, the other
    messages. The rod is now granted through Cheats > Items (the rods 4/5/6).
- Dev menu (2026-11-25, ported from the Play tab, not in the game; since 2026-11-29 the Dev button is gone and the
  pause top has Cheats and Debug instead, see the next entry): `hle/opuc/dev_menu.cpp` adds a "Dev" button
  (WBC7, two row pitches below WBC6) to the pause top page. The button is built from scratch the way the layout loader
  builds WBC0–6 (ALWidgetButton::Construct, Assemble 0xA00210 through LookupObjectByFileId, SetOwner WPTP, the
  PauseMenuTop clip ids through SetStateMotion, position through the "Position" property; a direct posture write
  leaves a widget drawn at the pane origin). Dev opens the Dev list: the game's text-list page
  (AquaDesignerSlateList::ConstructStele, SlateList.aar 0xA002D0) with its own vtable (rows, detail, decision,
  reactivate are natives at 0x80003FA0–0x80003FD0) and the rows Cheats and Debug (`hle/opuc/dev_pages.cpp`, see
  the next entry). Cheats > Items opens the Items page: the game's
  AquaDesignerMenuItem mode 3 grid (BaseMenuItem 0xA002E1, 9 × 5) over a 45-slot fake ItemBag (low memory
  0x80002000) that windows the 215 valid item ids and scrolls by rows (widget +0x108 override, a native at the
  code-free guest address 0x80003FF0). Right of the grid sits the text lists' scroll bar: SlateList.aar's PanelBase
  layout 0xA002D7 instantiated under the grid's layout root (CreateRootContainer, LookupObjectByFileId, PanelBaseOpen
  clip, AddChild / SetParent, EXPL hidden) and driven by a game MenuListPager at 0x80002560 (BindBarNodes, Reset,
  ScrollUp / ScrollDown, which play the scroll SE). A opens the pause's own count window (TryBeginDrop with the all_item_drop
  debug flag answered, retitled "Add how many?", 1–99, no "Are you sure?"; callback native at 0x80003FE0). Grants
  are queued and run when the pause closes (`OnPauseMenuClosed` → `GrantItemById(cm, id, n, 1, 1)`, the ground
  pickup: INFORMATION line, item-get scripts, picture book); the Items grid counts include the queued ones. The rods
  4/5/6 give the one rod item 6 at rod row 32 / line row 30. All hooks are `REGISTER_NATIVE_WRAPPER_AS` wrappers
  calling the base translation (`GuestFunctions::NextTranslation`); `hle/opuc/guest_call.h` calls guest functions
  with arguments from native code. `[game] dev_menu` (default true, F10 > Game) or `OPUC_DEV_MENU=0` turns it off.
  Pitfalls found on the way (vault `entities/menus` §4c2–§4c5): an earlier version cloned WBC6, and cloning the
  already bound button corrupted the heap a few pauses later; the button's Normal clip carries TableText
  "Information", so `ALText::SetTableText` is hooked for its label; `PrintfW` appends; SlateList's rows and pane
  carry no WidgetOpenMotion (its open clips 0xA002D4 / 0xA002D8 are unassigned), so a list closed under a child page
  came back blank until the port gave the filled rows and the pane those open clips. Checked: 4 pause cycles with grants, B from Items
  to the Dev list and from the list to the top, + from the Items page, the "An Idea!" flash after granting Flame
  Powder, the pause Items page showing the grant.
- Pause menu Cheats / Debug (2026-11-29; first ported 2026-11-26 from the Play tab's pauseext.js as Dev > Debug / Flags /
  Items / Fishing, not in the game; `hle/opuc/dev_pages.cpp` says what each row shows and does, `dev_menu.cpp` draws
  it). The pause top has two buttons built like the old Dev button: Cheats (WBC7, decision kind 8, two row pitches
  below WBC6, y 336) and Debug (WBC8, kind 9, y 362), in the Up / Down ring WBC6 - Cheats - Debug - WBC0. The
  `CreateContent`, `PushTableRow`, `OnReactivate` and `SetTableText` wrappers answer both kinds (the game's
  CreateContent switch returns null past 7). Each opens its own text list (Cheats: General, Fishing, Items; Debug:
  AI); B returns the focus to the button it came from (checked 2026-11-29: both lists, AI, General, the Items page
  and back, Down from Debug to Items, Up from Cheats to Information, B to the field). Nested lists are shown in
  place: A swaps the rows (pager Reset, rows, focus row 0, detail) and pushes the title; `MenuShell::Back` 8017fc78 is wrapped so B goes back a
  level. Pushing them as their own text-list pages failed: a text list with its scroll bar shown, re-opened after a
  child page, never finished its Close on the next B (rows and pane in Close with the looping Normal motion still
  running; binding the Close clip or setting the loop break bit did not help), and the game never re-opens a text
  list. Each row has a value column: an ALText node made in code as CreateCellParts makes its count text (inside the
  list's screen, draw key one step nearer than NAME, AddChild to the layout root, SetParent under NAME, its own
  alpha), coloured through the ALTextGC font colour (ON yellow, OFF grey). The list gets the rows' open clip from
  `CreateListData` only for the rows the first level fills (with the old Dev list: 2), so `OnReactivate` gives it to
  the rows of the level shown when the Items page closes (then Cheats: 3; without it the Items row came back blank). The other
  rows were faded out by the Close as well (ContentClose is on the Invalid close state too) and stay Invalid through
  the re-open, so `RefreshRows` plays the open clip on such a row when a later level fills it (before: Debug > AI after
  Items showed rows 3+ with only their ON/OFF value; checked 2026-11-29, all rows, scrolling and B back to the field). B
  from the Items page comes back on the Items row: an `AquaDesignerTextListMenu::OnOpen` 801dab10 wrapper focuses
  the row that pushed the page once the original has focused row 0 (checked 2026-11-29: cursor and detail on Items,
  A opens Items again).
  Rows:
  - Cheats > General: Infinite HP / Infinite SP (2026-11-28; before: "Invincible" on SetCurrent and a per-frame SP
    refill, which let AddMax take the SP max down on every C+A / C+shake): `PlayStatus::ApplyValue` 804d8bb8, the one
    writer of every HP / SP current and max value, is wrapped (a lower request for the leader's gauge becomes the old
    value, a clamped result is put back), and `PlayStatus::SetMax` 804d8a84 (the HP gauge's direct max store) refuses
    a lower HP max. `OPUC_TEST_STATUS_HIT=<frames>` applies AddCurrent / SetMax / AddMax once on the field,
    `OPUC_TRACE_HP=1` logs every lowering. Checked (Sunny deck): dodge 100 -> 60, dash -2 per tick and the test hits
    refused (HP 170/170, SP 100/100); off, the same left HP 140/85 and SP 10/50. Not checked: an enemy hit, a C+A (not
    learned on the test save). Always Breakrush: `CharaBreakRush::Update` 8002f30c is wrapped; for the leader's
    (CharaManager +0x88, +0x1630) it opens the window as OnSkillHit's completion branch does (msActive = duration,
    blink steps 4, cooldown CharaBaseData +0xA8, `AquaDesignerBreakRush::StartBreak` 801a16d0) and puts msActive, the
    blink steps and the cooldown back every tick; `CheckBreakHit` answers 1 for every hit while msActive > 0 (vault
    `entities/break-rush`). `OPUC_TRACE_BREAKRUSH=1` logs the window every 300 ticks and every leader `CheckBreakHit` 8002f164 with its
    answer. Checked (Sunny deck): the HUD was built, msActive read 4484 of 4500 at every trace through a minute and the
    first-rod scene. Fst, warped to (69, 4.8, 30.3) beside the group centred at (75.3, 4.8, 30.3), Z+A for 40 s: 36 `CheckBreakHit` calls on 7
    targets all answered 1 with msActive 4484, and a marine was launched high (break row 0). Freeze Enemies: EnemyManager +0xE held at 1, what
    EnemyStop(true) writes. Not checked with enemies on screen.
  - Cheats > Fishing (`fishing_pc.cpp`, the `CharaFishing::Update` wrapper): Max Line holds the line length (+0x50) at
    the longest `rod_prm.bin` line (100 m) and writes the rod's own back when switched off; `BeginOrEnd` sets the
    rod's length again, so its wrapper forgets the kept value. Infinite Line Strength puts line HP (+0x40) back after
    each update in states 3 and 4, and in the fight raises the line length for the update when the lure is about to
    pass it. Checked (Fst 11995, a new rod: rod 0 / line 0, 19 m, max HP 1; `OPUC_TEST_INFINITE=maxline,linestrength`):
    "max line 19 -> 100 m", a 0.53 bar cast landed at 39.3 m without the snap, a bite, auto-hook, the fight held for
    about 99 s (frames 12540-18487) with line HP put back each frame and no state 5, reeling brought the fish from
    39 m to 22.5 m; switched off from the menu in the fight, "max line off, line 19 m". A second run with a 90 s reel landed the fish
    (state 4 -> 7, Smiley Jellyfish 36.7 cm, "New Record!") with line HP put back throughout.
  - Cheats > Items: the Items page (entry above).
  - Debug > AI: the Enemy AI view list (entry below).
  `OPUC_TEST_INFINITE=hp,sp,breakrush,maxline,linestrength` switches those cheats on at start. Removed with this
  layout: the game DebugFlag rows, Wii button art (`[game] pc_button_art` stays in F10 > Game), State text, Flags,
  and the Fishing rows Assist overlay / Input / PC guide (still `[game]` switches), Auto-hook (still
  `OPUC_FISHING_AUTOHOOK`), Line never breaks, Fish always bite, Remote graph, Spot table, Give fishing rod.
  Checked (2026-11-29, input scripts with screenshots, still with the Dev list): Dev showed Cheats / Debug, every list
  opened with its rows and ON / OFF values, A switched Infinite HP on, Items opened the Items page and B came back to
  Cheats with all 3 rows, then B stepped back to the pause top and the field. The pause top buttons were checked
  again after the move (see the top of this entry).
- Enemy AI view (2026-11-26, not in the game; `hle/opuc/ai_view.cpp`, names in `ai_view_names.h`, label font in
  `ai_view_font.h`). Debug > AI (pause menu) opens a sub-list: View (master), Mob rings, Group rings, Boss rings,
  Target lines, Labels, Through walls, Inspector, Planner, Decision log, Timeline. `OPUC_AI_VIEW=1` switches it on at
  start (`=marks` without the panels), `OPUC_TRACE_AI=1` writes every decision to the log, `OPUC_AI_TOGGLE_TEST=N` flips
  the view every N frames, `OPUC_AI_DUMP_TRANSITIONS=1` dumps the mob transition lists once, `OPUC_AI_TEST_BOSS_HP=P`
  sets a planner owner's HP to P % once through `PlayStatus::SetCurrent` (to reach HP conds in a test).
  - Mobs (EnemyAction state machine): the 43 transition conds called by `RunTransitions` 801b6d90 are wrapped (the cond
    pointers the lists at 805ECD50 hold, mostly 4-byte thunks): each result, and a `RandMT::NextU32` roll made while a
    cond runs, against the chance from the working EnemyAIData row (EnemyFactory +0x124). The snapshot walks
    EnemyManager +0x30 / +0x38 groups and their members (both in MEM2).
  - Bosses and CPU crew (UtilAi planner): `UtilAi::Tick` 8000d41c, the 12 scorer functions (f1 = score(node, ctx)),
    `SetStage` 800117c4, `EvalAdvCond` 800106b8, attack Enter / Exit 80016384 / 80017e48 and `EmitAttackSlotInput`
    8000edd0 are wrapped. The behaviour list is scored about every third tick (UtilAi +0x68); each node keeps its last
    score.
  - In-game marks: one ALPrim3D (type 0, GX triangles, cap 10000 vertices) created from inside the field update (the
    group range test 801b3998 and the planner tick call the frame hook) while the current screen's camera is the field
    camera, rebuilt every frame (ClearVertices, BeginAdd, AddVertexColorF per vertex, EndAdd), Z write off, Z test on
    unless Through walls, released with KillDeferred when the view turns off and dropped when the field camera changes.
    Mob rings (near, sidestep, attack kinds 0-2, r = EnemyBaseData radius; filled while the perception bit is set), the
    45-degree facing cone, the target line in the state's colour, the home point and the leash line; group encount /
    setup / chase rings (lit by group +0x20); boss mov layers (orbit, approach, speed, evade) in the Character editor's
    colours and the scored slot's range band; labels as camera-facing stroke text (ALCamera +0x104 view rows).
  - Panels (ImGui): the nearest mob's state, perception bits, every transition of its state with this frame's result
    and roll; the planner's stage strip (stages 0..n, the current one filled), the owner's HP %, the scale profile
    (UtilAiStage +0x17C) and every cond row (UtilAiStage +0x560 / +0x564, 0x2C each) as a sentence, HP rows evaluated
    now, rows of another stage or profile dimmed; the behaviour scores with the winner and the ScoreExecute checks of
    each attack slot (target, row, recover, range, facing); a stage change is logged with the SetMoveStage row that
    leads there; the decision log (repeats counted); the timeline (10 s of state bands).
  Checked (2026-11-26, input scripts with screenshots, Fst group at 75.3 / 4.8 / 30.3 and the Kuma fight from the boss
  tree, event 11300): the Dev rows switch; the log reads e.g. "LockOn: NoticeRandom yes, roll 0.20 < 0.70% -> Alert"
  and the snapshot's state ids agree; rings, lines and labels draw at the mobs, hidden behind walls; at Kuma the
  planner's winner is the behaviour that then runs (approach -> slot 0 at 0.50 with every check passing -> "slot 0
  attack starts", "presses A" -> recover wait at 0.90), with the label and the slot's band; 40 on / off cycles reuse
  the prim's memory (the same node / draw state addresses come back); with Freeze enemies on, the group spawned and no
  decision was logged; with `OPUC_AI_TEST_BOSS_HP=40` Kuma's HP went 500 -> 200 and the log read "stage 0 -> 1 by cond
  #1: HP% < 50 (HP now 40%)", the strip moved to 1 and the queued phase motion (0x2000, 1.10) won the next tick; his
  stage-1 rows (profile mask 6) show "not this profile" at profile 0, and he stays in stage 1. Not checked: CPU crew
  planners (none ran on Fst), frame identity with the view off (the wrappers only pass through then).
- `runtime/src/hle/opuc/` holds OPUC-native HLE (`vi_opuc.cpp`: VIGetScanMode; `milestones.cpp`); the rebind tool skips it.
- Offline runtime (2026-11-22): OPUC has no online features, so the inherited network HLE (sockets, SSL, DNS workers,
  IP top, NCD, deferred network IOS waits), Mbed TLS, the CA bundle, the WiiConnect24 NAND seed tree, the `[network]`
  config section and the translator's Mario Kart online-mod (Retro WFC) support are gone. A traced run from boot to
  adventure state 3 showed the game opening only `/dev/net/kd/request` (ioctl 0x01, NWC24 scheduler suspend) and
  `/dev/net/kd/time` (ioctl 0x17, set RTC counter); `hle/wc24/kd_offline.cpp` answers those locally and every other
  `/dev/net` path fails like a missing device.
- Mario Kart-only HLE removed (2026-11-22): `boot_race` and the `--race` / `--race-cpu` options (only `--headless` is
  accepted now), `egg_decomp`, `gx_egg`, `task_thread`, `strap_scene`, the TRK stub, `friend_code_keyboard`, the EGG::Screen
  half of `dynamic_aspect.cpp` (the viewport policy / force_aspect stays), the EGG::Thread start deferral, the THP decoder
  GQR seeding for Mario Kart's decoder threads, the EGG `sSystem` guard on the VI post-retrace callback (the callback is
  now called directly, as the SDK does), the ScnRenderer bloom hook (`ApplyRuntimeCallOptions`, the overlay's "Disable
  bloom" option and `[video] disabled_post_processing_paths`), the Mii library pump (`RFLiIsWorking`) and the
  `RFL_Res.dat` FaceLib seeding with its U8 reader. OPUC links neither EGG nor RFL (vault `entities/main-dol-layout`).
  Every removed hook was `OPUC_UNBOUND` or keyed to an `OPUC_TODO` address, so translation output did not change.
  Unbound generic SDK accessors (SC Bluetooth/WPAD items, SC product/serial) stay until a Ghidra check rebinds or rules
  them out.
- GameCube pad stack removed (2026-11-23): the game reads only KPAD, so the PAD emulation behind PADRead, the
  per-player GameCube mapping, keyboard-to-pad bindings, Dolphin input expressions (GCPadNew.ini import) and motion
  tricks are gone, with their config keys and tests. A traced run showed the game calling PADReset(0xF0000000) once at
  boot and never PADRecalibrate (vault `entities/pad-input`); both stay bound to aurora's PAD layer. The F10
  Controllers page now shows the detected gamepad, the SDL mapping wizard, the Wii Remote section and vibration;
  `input_bindings` is only the overlay's input-blocked flag.
- Crypto++ removed (2026-11-23): an OPUC_TRACE_NAND run from boot to AdventureMain opened no /dev/es and no /dev/sha
  (vault `entities/boot-flow`), and the game's ES library (ESP_InitLib / CloseLib / GetDataDir / GetTitleId) is
  answered in esp.cpp. So the vendored Crypto++, the keys.bin identity, the /dev/sha device and ES device-ID /
  device-certificate / signing are gone; those three ES requests are refused with ES_EINVAL (-1017) and logged as
  "not emulated". /dev/es itself still opens and answers GETTITLEID.
- Steam Input override removed (2026-11-23): the runtime no longer asks a running Steam client to apply another
  app's controller layout (`steam://forceinputappid/480`) while the window has focus, and the `[controller]`
  `steam_input_override` / `steam_input_app_id` keys are gone (old keys in a `Config.toml` are ignored), as is
  the overlay's unused Valve-controller check.
- Layout fast path and development-kit setup removed (2026-11-23):
  - gx_dl.cpp's nw4r::lyt DrawQuad fast path was never registered (both hooks `OPUC_UNBOUND`), so it is gone. If OPUC
    links layout code under another name, the translated code still draws it.
  - The runtime is now a retail console: 64 MiB MEM2 (was 128 MiB, an NDEV size), Hollywood revision 0x11 and
    OSGetConsoleType 0x21 (was 0x10000012). The game's ReportOSInfo prints "Retail 33" and "Memory 88 MB"; the MEM2
    arena is 0x90000800-0x93dc0000.
  - What the dev-kit bit changed: ReportOSInfo's text, UART init and a dev-only OSLaunchTitle branch (vault
    `entities/main-dol-layout`).
  - The one retail-only check, `__DVDCheckDevice`, is HLE'd to return 1, as are __write_console and OSReport.
- Mario Kart test suites and checks removed (2026-11-23):
  - `mkw_fiber_manager_tests`: it drove the scheduler through Mario Kart addresses (`__OSUnlockAllMutex` 801A8088,
    `OSExitThread` 801AA0F0, `EGG::Thread::Run` 8024373C) in a 4 MiB fixture, which no longer holds OPUC's scheduler
    flags at 0x8068A8xx. That is why it failed.
  - `mkw_nand_save_tests` and the probe it tested. The probe treated a blank `rksys.dat` as missing.
  - The RMC disc-ID region check in `dvd.cpp`.
  - The NTSC-U/J region translation: `guest_versions.inc`, the RMCE01/RMCJ01 rows, `GuestRegion::Translate` /
    `FatalUnknownAddress`, `kMkwGuestRegion`, and the translator's `MKW_TRANSLATED_GUEST_REGION`.
    `MKW_GADDR(x)` is now the literal address.
  - `native_cpu_calls.inc`: 38 native-call shortcuts keyed by Mario Kart addresses. None is an OPUC function start.
  - The Mario Kart `initial_pipeline_cache.db` seed and the configure check that required it. Aurora starts without a
    seed and logs that none was found.
- Runtime ctest (`ctest --test-dir build/native`, LLVM-MinGW bin on PATH): all 19 pass. `opuc_system_bridge_tests` used
  to expect Mario Kart constructor tables (DOL + StaticR.rel); it now checks that the runtime runs no constructor itself
  (OPUC's `__init_cpp` does). CI does not run ctest.
- CMake targets renamed from the Mario Kart `mkw_` prefix to `opuc_` (2026-11-27): every library (`opuc_platform`,
  `opuc_runtime_common`, `opuc_base_shared`, `opuc::libco` / `opuc::pugixml` / `opuc::toml11`, the prebuilt
  `opuc_runtime` archive and its `opuc_np::` imports), every test executable and ctest name (`opuc_*_tests`), and the
  CMake project (`opuc2_recomp`). The unused `mkw_release` and `mkw_platform_paths_check` custom targets are gone.
  Unchanged: `MKW_*` cache options and C++ macros, the `mkw_*` CMake helper functions, and the
  `.mkw_recompiled_managed_nand` marker in existing user NAND folders. A native prebuilt package made before the rename
  still works (its own `native_prebuilt.cmake` defines its `mkw_np::` imports and names `libmkw_runtime.a`), but the
  runtime fingerprint covers `runtime/cmake/`, so its runtime archive no longer matches and the runtime compiles from
  source until the package is regenerated.

- Basis: WiiCompiled (translator and runtime, GPL-3.0, with its aurora fork, MIT). See `docs/reference-study.md`.
  That name appears only where the basis is credited: README.md (Credits), docs/reference-study.md, the UPSTREAM.txt
  files, translator/README.md, launcher/README.md (Credits), projects/mkwii-reference/README.md and THIRD-PARTY-NOTICES.md. Nothing else names it. The official name is **One Piece: Unlimited Recompilation Episode 2** (2026-12-01): window
  title, overlay startup / about screens, dialogs, log line, config header, CMake messages, READMEs. The user data folder
  (non-portable mode) is `One Piece Unlimited Recompilation Episode 2` (no colon: not allowed in Windows paths). Its managed NAND is not in it: both episodes share `One Piece Unlimited Recompilation/NAND` beside it (2026-12-03, runtime_config.h kSharedDataDirectoryName), so Episode 2 finds the Episode 1 save; an older per-episode NAND is moved there at the first start and kept as `NAND.migrated`. Technical
  identifiers stay short: exe `opuc2-recomp.exe`, CMake target `opuc2_recomp`, internal id strings (`opuc2-recomp-*`,
  `OPUC2Recomp-DolphinDevice`, `opuc2-runtime-native-index`).
- Icon: the exe / window icon is the game's save icon (TPL image 1 of `memcard/banner_ep2.en.tpl`, 48×48 RGB5A3), built
  from the dump by `tools/make-icon.mjs` in the configure stage into `build/icon/` (ICO 16-256 px, PNG entries) and
  compiled from `build/icon/opuc2_recomp.rc` (`-DOPUC_ICON_DIR`, `mkw_add_product_icon`). The upstream icon files are gone
  from `runtime/resources`; without a generated icon CMake warns and links no icon. Windows Explorer may show the old
  icon until its icon cache refreshes.
  The two MKWii Retro Rewind translator tests that referenced the missing upstream Launcher project were removed.
- OPUC is single-region: `MKW_GADDR` is the main.dol address itself, and `GuestRegion::kFacts` is `RIUPAF`
  (maker `AF`, title id 00010000-52495550, `__ArenaLo` 0x806ADFC0).
- `OPUC_UNBOUND(...)` = upstream HLE with no OPUC counterpart: the translated SDK code runs instead.
  `OPUC_TODO(...)` = upstream address use with no counterpart: evaluates to poison `0xF0xxxxxx`; the first access
  faults with `[opuc] FATAL ... unported MKWii 0x80xxxxxx`. It cannot fault at evaluation because many sites are
  namespace-scope constants initialized at startup.
- Upstream `GX_FATAL_STUB`s are gone (OPUC calls a different GX subset); unbound GX reaches aurora through the
  write-gather-pipe FIFO decoder.
- The runtime does not run DOL constructors itself: OPUC's `__start` → `__init_user` → `__init_cpp` does.
- `dynamic_aspect.cpp` (MKWii EGG::Screen widescreen) is neutralized; `music_attenuation.cpp` is a stub
  (LLVM-MinGW has no C++/WinRT).
- `--headless` runs on its own (upstream required an MKWii boot race).
- Boot milestones are explicit `[opuc] milestone <name>` lines from `runtime/src/hle/opuc/milestones.cpp`.

## Temporary debug edits

None.
