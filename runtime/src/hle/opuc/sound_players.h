// Where this game keeps its nw4r sound players, for music_attenuation.cpp. Read in main.dol: the set-up of the player
// array and the running sound that reads the volume.
#pragma once

#include "guest_abi/guest_region.h"
#include "guest_function_imports.h"

#include <cstdint>
#include <vector>

namespace SoundPlayers {
struct Layout {
    uint32_t playerCount, playerArray; // in nw4r::snd::SoundArchivePlayer
    uint32_t playerSize, playerVolume; // nw4r::snd::SoundPlayer, float mVolume
};

// The Japanese releases link an older sound library.
inline Layout CurrentLayout() {
    if (GuestRegion::IsCanonicalRelease()) return {0x3C, 0x40, 0x64, 0x2C}; // 80328F64, 8031A71C
    return {0x38, 0x3C, 0x5C, 0x2C}; // RIUJAF: 8031ACFC, 8030CA44
}

// The SoundArchivePlayer objects.
inline std::vector<uint32_t> ArchivePlayers() { return {MKW_GADDR(805F9A08 /*opuc*/), MKW_GADDR(805F9DD4 /*opuc*/)}; }
inline constexpr const char* kArchives[] = {"/sound/OPA2.brsar", "/sound/OPA2_BGM.brsar"};
} // namespace SoundPlayers
