#pragma once

// OPUC2 supports several releases of the game (one projects/<id>/recomp.yml each). The runtime sources name every
// guest address by its address in the CANONICAL release, PAL RIUPAF (projects/opuc2). A build for another release
// translates that release's main.dol and maps each canonical address to the release's own address through the
// release's address map (projects/<id>/address_map.tsv, emitted by the translator into generated/RuntimeConfig.h and
// published by runtime/game/runtime_config_values.cpp). The PAL build has no map: every address is itself.
//
//   MKW_GADDR(80282A80 /*mkw:801A9E84*/)       guest function or data address used by HLE code (canonical PAL)
//   MKW_GADDR_CT(80282A80 /*mkw:801A9E84*/)    the canonical PAL address as a constant expression. Only for tables
//                                              that are mapped later with GuestRegion::Map; never dereference it.
//
// Registrations (PPC_NATIVE_OVERRIDE, REGISTER_NATIVE_*) take canonical addresses too; AbiTrampoline maps them, and a
// native whose function has no counterpart in the running release is not registered (the translated code runs).
// The /*mkw:...*/ comment records the upstream address tools/rebind-runtime.mjs mapped it from.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Per installation (runtime/game/runtime_config_values.cpp, from generated/RuntimeConfig.h). Constant-initialized,
// so they are valid while static registrations run.
namespace GuestRelease {
extern const char* const kGameId;                 // boot.bin game id of the translated release, e.g. "RIUPAF"
extern const uint32_t kDiscRevision;              // disc header revision byte (recomp.yml project.disc_revision)
extern const uint32_t kAddressCount;              // rows of the canonical -> release map (0 for the canonical release)
extern const uint32_t* const kCanonicalAddresses; // ascending canonical (PAL) addresses
extern const uint32_t* const kReleaseAddresses;   // the release address of each row
// recomp.yml runtime.disabled_features: runtime features this release does not have (OPUC_RELEASE_FEATURE). The
// translator drops the registrations of a file gated on one of them, so both sides agree on every native.
extern const uint32_t kDisabledFeatureCount;
extern const char* const* const kDisabledFeatures;
} // namespace GuestRelease

namespace GuestRegion {

struct Facts {
    const char* gameId;
    uint32_t discRevision;  // disc header byte 7 (the disc revision); releases sharing a game id differ by it
    uint32_t gameCode;
    uint32_t viTvFormat;
    uint32_t mem1ArenaLo;
    // setting.txt defaults for a new NAND
    const char* area;
    const char* model;
    const char* productCode;
    const char* video;
    const char* gameRegion;
    // DOL layout the runtime needs besides mapped addresses
    uint32_t ctorsStart;   // .ctors section (__init_cpp walks it; the runtime must not construct the DOL's statics again)
    uint32_t bssEnd;       // end of main.dol's bss (DOL header 0xD8 + 0xDC)
    uint32_t discMakerId;  // low-memory 0x80000004: boot.bin bytes 4..7 as the apploader leaves them (maker "AF", disc 1)
    // SDK and game differences the HLE follows
    uint32_t kpadStatusSize;  // sizeof(KPADStatus) of the linked KPAD: KPADRead fills `length` records of this size
    bool utf16Text;           // the game keeps its text as UTF-16 (PAL, five languages); NTSC-J keeps Shift-JIS bytes
    uint32_t titleIosVersion; // low memory 0x80003140 / 0x80003188: the IOS the disc TMD names (major << 16 | revision)
};

// The canonical release, PAL RIUPAF: game code 'RIUP' (title id 00010000-52495550), MEM1 arena lo 0x806ADFC0 (OSInit
// 80278ED8 BI2 branch ALIGN32(0x806ADFA8), the value the retail boot reports; the static __ArenaLo constant is
// 0x806AFFC0), .ctors 0x8050DC00, bss 0x805F5400 + 0xA8BA8.
// Source: vault entities/disc-layout (game id) and entities/main-dol-layout (OSInit section, MEM1 arena).
// VI tv format 5 (VI_EURGB60): a PAL Wii set to 60 Hz, which is also what SCGetEuRgb60Mode answers (hle/sc.cpp). The game's
// ChooseRenderMode 804F6638 then takes its own PAL 60 Hz mode; with 0 (the old VIInit seed) it took the NTSC one.
inline constexpr Facts kPal = {"RIUPAF", 0u, 0x52495550u, 5u, 0x806ADFC0u, "EUR", "RVL-001(EUR)", "LEH", "PAL", "EU",
                               0x8050DC00u, 0x8069DFA8u, 0x41460100u, 0xB0u, true, 0x0035161Fu};
// NTSC-J RIUJAF: game code 'RIUJ' (title id 00010000-5249554A), title IOS33 (TMD 0x184 = 0x0000000100000021; v3091
// assumed, OSInit compares only the major), VI tv format 0 (NTSC), .ctors 0x804FBA00 (DOL data
// section 2), bss 0x8057BAC0 + 0xA7C08, MEM1 arena lo 0x806376E0: OSInit 802706C0 BI2 branch ALIGN32(0x806376C8) (lis 0x8063 /
// addi 0x76C8 at 80270820; bss end + 0x14000, PAL uses + 0x10000); the static __ArenaLo constant is 0x806396E0 (802707D0).
// Source: vault entities/main-dol-layout "Japanese release (RIUJAF)".
inline constexpr Facts kJp = {"RIUJAF", 0u, 0x5249554Au, 0u, 0x806376E0u, "JPN", "RVL-001(JPN)", "LJH", "NTSC", "JP",
                              0x804FBA00u, 0x806236C8u, 0x41460100u, 0x84u, false, 0x00210C13u};
// NTSC-J RIUJAF revision 1 (disc header byte 7 = 1; the DATA partition's boot.bin still says 0): the same title, IOS33
// and SDK build as revision 0; main.dol 5,763,200 bytes. .ctors 0x804FBD80, bss 0x8057BE40 + 0xA7C08, MEM1 arena lo
// 0x80637A60: OSInit 80270A44 BI2 branch ALIGN32(0x80637A48) (lis 0x8063 / addi 0x7A48 at 80270BA4; bss end + 0x14000);
// the static __ArenaLo constant is 0x80639A60 (80270B54).
// Source: vault entities/japanese-release "Revision 1".
inline constexpr Facts kJpRev1 = {"RIUJAF", 1u, 0x5249554Au, 0u, 0x80637A60u, "JPN", "RVL-001(JPN)", "LJH", "NTSC", "JP",
                                  0x804FBD80u, 0x80623A48u, 0x41460100u, 0x84u, false, 0x00210C13u};
inline constexpr const Facts* kReleases[] = {&kPal, &kJp, &kJpRev1};

// The canonical layout: the range of main.dol (code, data, bss) whose addresses differ between releases. Low memory
// (0x80000000-0x80003FFF), the arenas, MEM2 and hardware registers are the same in every release.
inline constexpr uint32_t kCanonicalDolStart = 0x80004000u;
inline constexpr uint32_t kCanonicalDolEnd = kPal.bssEnd;

[[noreturn]] inline void FatalUnknownRelease() noexcept {
    std::fprintf(stderr, "[opuc] FATAL: this build was translated for release '%s' revision %u, which the runtime does not know\n",
                 GuestRelease::kGameId ? GuestRelease::kGameId : "(null)", static_cast<unsigned>(GuestRelease::kDiscRevision));
    std::fflush(stderr);
    std::abort();
}

inline const Facts& CurrentFacts() noexcept {
    static const Facts* const facts = [] {
        for (const Facts* candidate : kReleases) {
            if (GuestRelease::kGameId && std::strcmp(candidate->gameId, GuestRelease::kGameId) == 0 &&
                candidate->discRevision == GuestRelease::kDiscRevision) {
                return candidate;
            }
        }
        FatalUnknownRelease();
    }();
    return *facts;
}

inline bool IsCanonicalRelease() noexcept { return GuestRelease::kAddressCount == 0; }

// The poison returned for a canonical address with no counterpart in this release: 0xF1xxxxxx (low 24 bits of the
// canonical address) in an unmapped region, so the first access through it faults and names the address.
inline constexpr uint32_t kUnmappedPoisonBase = 0xF1000000u;
inline bool IsUnmappedPoison(uint32_t address) noexcept { return (address & 0xFF000000u) == kUnmappedPoisonBase; }

// The release's address for canonical address `pal`, or 0 when the release has no counterpart.
inline uint32_t TryMap(uint32_t pal) noexcept {
    if (IsCanonicalRelease() || pal < kCanonicalDolStart || pal >= kCanonicalDolEnd) return pal;
    const uint32_t* first = GuestRelease::kCanonicalAddresses;
    size_t count = GuestRelease::kAddressCount;
    while (count > 0) {  // lower_bound
        const size_t half = count / 2;
        if (first[half] < pal) {
            first += half + 1;
            count -= half + 1;
        } else {
            count = half;
        }
    }
    const size_t index = static_cast<size_t>(first - GuestRelease::kCanonicalAddresses);
    if (index < GuestRelease::kAddressCount && *first == pal) return GuestRelease::kReleaseAddresses[index];
    return 0;
}

// The release's address for canonical address `pal`; the poison 0xF1xxxxxx (reported once) when there is none.
inline uint32_t Map(uint32_t pal) noexcept {
    if (const uint32_t mapped = TryMap(pal)) return mapped;
    std::fprintf(stderr, "[opuc] release %s has no counterpart of canonical (PAL) address 0x%08X; see address_map.tsv\n",
                 CurrentFacts().gameId, pal);
    return kUnmappedPoisonBase | (pal & 0x00FFFFFFu);
}

// The canonical (PAL) address of release address `address`, or 0. For diagnostics and tables keyed by PAL address.
inline uint32_t TryUnmap(uint32_t address) noexcept {
    if (IsCanonicalRelease()) return address;
    for (uint32_t i = 0; i < GuestRelease::kAddressCount; ++i) {
        if (GuestRelease::kReleaseAddresses[i] == address) return GuestRelease::kCanonicalAddresses[i];
    }
    return 0;
}

// The release address to register a native at, given its canonical address: 0 (do not register; the release's
// translated code runs) when the release has no counterpart or `enabled` (the registering file's OPUC_NATIVE_GATE) is
// false. Only wrappers and _AS registrations may be gated: a PPC_NATIVE_OVERRIDE excludes the base translation in
// the translator, so gating one off would leave its address without code.
inline uint32_t NativeAddress(uint32_t pal, bool enabled) noexcept { return enabled ? TryMap(pal) : 0u; }

// Releases whose game text is UTF-16 (the runtime's own in-game texts and the PC key rewording write UTF-16).
inline bool ReleaseHasUtf16Text() noexcept { return CurrentFacts().utf16Text; }

// Whether the running release has the runtime feature `name` (not listed in recomp.yml runtime.disabled_features).
// Features:
//   pc_game_features  the PC additions that patch the game's own menus, texts and fishing (pause Cheats / Debug pages,
//                     AI view, PC key art in tutorials, PC fishing). Written against PAL RIUPAF; NTSC-J RIUJAF has them
//                     too (Shift-JIS texts through hle/opuc/game_text.h, its menu functions through address_overrides).
//                     A release that lists it in disabled_features keeps input, camera, sound and the F10 bar.
inline bool ReleaseHasFeature(const char* name) noexcept {
    for (uint32_t i = 0; i < GuestRelease::kDisabledFeatureCount; ++i) {
        if (std::strcmp(GuestRelease::kDisabledFeatures[i], name) == 0) return false;
    }
    return true;
}

// Mapped once per address and process.
template <uint32_t Pal>
inline uint32_t MappedAddress() noexcept {
    static const uint32_t mapped = Map(Pal);
    return mapped;
}

} // namespace GuestRegion

#define MKW_GADDR(pal) (::GuestRegion::MappedAddress<0x##pal##u>())

// A runtime feature of the release (GuestRegion::ReleaseHasFeature). A file gated on one writes
//   #define OPUC_NATIVE_GATE OPUC_RELEASE_FEATURE(name)
// in exactly this spelling: the translator reads it to drop the file's registrations for a release without `name`.
#define OPUC_RELEASE_FEATURE(name) (::GuestRegion::ReleaseHasFeature(#name))
#define MKW_GADDR_CT(pal) (0x##pal##u)

// OPUC port markers written by tools/rebind-runtime.mjs.
// OPUC_UNBOUND: an upstream MKWii HLE registration with no OPUC counterpart yet. Compiles to nothing, so the
// translated SDK code at the OPUC address runs instead. The translator's registration regex does not match it.
#ifndef OPUC_UNBOUND
#define OPUC_UNBOUND(...)
#endif
// OPUC_TODO: an upstream MKWii guest address with no OPUC counterpart yet. Many sites are namespace-scope
// constants that are evaluated during static initialization, so the marker cannot be fatal on evaluation. It
// yields a poison guest address 0xF0xxxxxx (low 24 bits of the MKWii address) in an unmapped region: the first
// load/store/call through it faults, and a crash naming 0xF0xxxxxx means "unported MKWii 0x80xxxxxx".
namespace OpucTodo {
[[noreturn]] inline void Fatal(const char* what, uint32_t mkwAddress) noexcept {
    std::fprintf(stderr, "[opuc] FATAL: runtime reached an unported MKWii %s 0x%08X (see projects/opuc2/rebind_report.md)\n",
                 what, mkwAddress);
    std::fflush(stderr);
    std::abort();
}
inline constexpr uint32_t kPoisonBase = 0xF0000000u;
template <uint32_t Mkw> constexpr uint32_t Address() noexcept { return kPoisonBase | (Mkw & 0x00FFFFFFu); }
inline bool IsPoison(uint32_t address) noexcept { return (address & 0xFF000000u) == kPoisonBase; }
}
#define OPUC_TODO(kind, mkw) OPUC_TODO_##kind(mkw)
#define OPUC_TODO_MKW_GADDR(mkw) (::OpucTodo::Address<0x##mkw##u>())
#define OPUC_TODO_MKW_GADDR_CT(mkw) (::OpucTodo::Address<0x##mkw##u>())

