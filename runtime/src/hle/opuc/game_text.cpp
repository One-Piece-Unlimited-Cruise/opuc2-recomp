// The game's text encoding per release (game_text.h).
#include "game_text.h"

#include "guest_abi/guest_region.h"
#include "memory.h"

#include <unordered_map>

namespace OpucText {
namespace {

#include "sjis_table.inc"

constexpr uint32_t kColumns = 188;

int LeadRow(uint8_t b) {
    if (b >= 0x81 && b <= 0x9F) return b - 0x81;
    if (b >= 0xE0 && b <= 0xFC) return b - 0xE0 + 31;
    return -1;
}
int TrailColumn(uint8_t b) {
    if (b >= 0x40 && b <= 0x7E) return b - 0x40;
    if (b >= 0x80 && b <= 0xFC) return b - 0x80 + 63;
    return -1;
}

// Unicode -> Shift-JIS double-byte code, the first (lowest) code of a character that has several (the NEC / IBM
// duplicates of Windows-31J); the user-defined rows 0xF040-0xF9FC (private use) are left out.
const std::unordered_map<char16_t, uint16_t>& Encoder() {
    static const std::unordered_map<char16_t, uint16_t> map = [] {
        std::unordered_map<char16_t, uint16_t> m;
        for (uint32_t i = 0; i < sizeof(kSjisToUnicode) / sizeof(kSjisToUnicode[0]); ++i) {
            const char16_t u = static_cast<char16_t>(kSjisToUnicode[i]);
            if (!u || (u >= 0xE000 && u <= 0xF8FF)) continue;
            const uint32_t row = i / kColumns, col = i % kColumns;
            const uint8_t lead = static_cast<uint8_t>(row < 31 ? 0x81 + row : 0xE0 + row - 31);
            const uint8_t trail = static_cast<uint8_t>(col < 63 ? 0x40 + col : 0x80 + col - 63);
            m.emplace(u, static_cast<uint16_t>(lead << 8 | trail));
        }
        return m;
    }();
    return map;
}

}  // namespace

bool Utf16() { return ::GuestRegion::ReleaseHasUtf16Text(); }

std::string ToSjis(std::u16string_view s) {
    std::string out;
    out.reserve(s.size() * 2);
    for (char16_t ch : s) {
        if (ch < 0x80) {
            out.push_back(static_cast<char>(ch));
        } else if (ch >= 0xFF61 && ch <= 0xFF9F) {
            out.push_back(static_cast<char>(ch - 0xFF61 + 0xA1));
        } else if (const auto it = Encoder().find(ch); it != Encoder().end()) {
            out.push_back(static_cast<char>(it->second >> 8));
            out.push_back(static_cast<char>(it->second & 0xFF));
        } else {
            out.push_back('?');
        }
    }
    return out;
}

std::u16string FromSjis(std::string_view s) {
    std::u16string out;
    for (size_t i = 0; i < s.size(); ++i) {
        const uint8_t b = static_cast<uint8_t>(s[i]);
        if (b < 0x80) {
            out.push_back(static_cast<char16_t>(b));
        } else if (b >= 0xA1 && b <= 0xDF) {
            out.push_back(static_cast<char16_t>(0xFF61 + b - 0xA1));
        } else if (const int row = LeadRow(b); row >= 0 && i + 1 < s.size()) {
            const int col = TrailColumn(static_cast<uint8_t>(s[i + 1]));
            const uint16_t u = col >= 0 ? kSjisToUnicode[row * kColumns + col] : 0;
            out.push_back(u ? static_cast<char16_t>(u) : u'\uFFFD');
            ++i;
        } else {
            out.push_back(u'\uFFFD');
        }
    }
    return out;
}

uint32_t Write(uint32_t at, std::u16string_view text) {
    uint32_t o = 0;
    if (Utf16()) {
        for (char16_t ch : text) { Memory::Write16(at + o, static_cast<uint16_t>(ch)); o += 2; }
        Memory::Write16(at + o, 0);
        return o + 2;
    }
    for (char b : ToSjis(text)) Memory::Write8(at + o++, static_cast<uint8_t>(b));
    Memory::Write8(at + o, 0);
    return o + 1;
}

uint32_t ByteSize(std::u16string_view text) {
    return Utf16() ? static_cast<uint32_t>(text.size() * 2 + 2) : static_cast<uint32_t>(ToSjis(text).size() + 1);
}

namespace {
std::u16string ReadSjisBytes(uint32_t at, uint32_t maxBytes) {
    std::string b;
    for (uint32_t i = 0; i < maxBytes; ++i) {
        const uint8_t ch = Memory::Read8(at + i);
        if (!ch) break;
        b.push_back(static_cast<char>(ch));
    }
    return FromSjis(b);
}
}  // namespace

std::u16string Read(uint32_t at, uint32_t maxChars) {
    if (!Utf16()) return ReadSjisBytes(at, maxChars * 2);
    std::u16string s;
    for (uint32_t i = 0; i < maxChars; ++i) {
        const uint16_t ch = Memory::Read16(at + 2 * i);
        if (!ch) break;
        s.push_back(static_cast<char16_t>(ch));
    }
    return s;
}

std::u16string ReadField(uint32_t at, uint32_t bytes) { return Utf16() ? Read(at, bytes / 2) : ReadSjisBytes(at, bytes); }

std::u16string EscapePercent(std::u16string_view text) {
    std::u16string out;
    for (char16_t ch : text) {
        if (ch == u'%') out.push_back(u'%');
        out.push_back(ch);
    }
    return out;
}

}  // namespace OpucText
