// The game's own text encoding, per release (GuestRegion::ReleaseHasUtf16Text): PAL RIUPAF keeps its text as
// big-endian UTF-16 (wchar_t, five languages), NTSC-J RIUJAF as Shift-JIS byte strings (one language; it copies its
// texts with strcpy 802a56a8 where RIUPAF calls the wide copy 802b3d7c, and its text printing takes a char* format).
// The runtime's own in-game texts (the pause Cheats / Debug pages, the Items count window, the PC fishing messages)
// are written here in the running release's encoding, and game texts it reads (item names, tutorial rows) come back as
// UTF-16. Vault entities/japanese-release.md "Text".
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace OpucText {

// Whether the running release keeps its text as UTF-16 (else Shift-JIS bytes).
bool Utf16();

// Shift-JIS (Windows-31J) bytes of `s`; a character Shift-JIS has no code for becomes '?'.
std::string ToSjis(std::u16string_view s);
// UTF-16 of Shift-JIS bytes; an unknown code becomes U+FFFD.
std::u16string FromSjis(std::string_view s);

// Writes `text` at guest address `at` in the release's encoding with its terminator; returns the bytes written.
uint32_t Write(uint32_t at, std::u16string_view text);
// The bytes Write needs for `text` (terminator included).
uint32_t ByteSize(std::u16string_view text);
// Reads a terminated game text at `at`: at most maxChars UTF-16 units, or maxChars * 2 Shift-JIS bytes.
std::u16string Read(uint32_t at, uint32_t maxChars = 256);
// Reads a Shift-JIS / UTF-16 field of fixed size `bytes` (no terminator needed).
std::u16string ReadField(uint32_t at, uint32_t bytes);

// `text` with every '%' doubled, for the game's printf-style text calls.
std::u16string EscapePercent(std::u16string_view text);

}  // namespace OpucText
