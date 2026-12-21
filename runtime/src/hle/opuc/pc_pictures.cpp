// PC pictures for the keyboard / mouse scheme (ported from the Play tab; not in the game), made when the game first
// loads a picture, through one hook on ALTexture::LoadById:
//  - PC button art (play/ui/pcart.js; [game] pc_button_art): every tutorial reminder and [icon:k] picture, check
//    bubble, window A prompt and menu help strip that shows a Wii Remote / Nunchuk button is drawn again with the key
//    bound to that action (vault entities/menus.md §8f lists them). tools/pcart_gen ran the Play tab's own PcArt on
//    the disc pictures of all five language packs (Menu/{En,Fr,De,It,Es}/) and recorded, per picture and language, the
//    drawing operations that use the game picture (copies, stretches, mirrors, clears: geometry only) and a layer with
//    only the keyglyph.js glyphs (pc_art.inc, one entry per distinct result with a language mask). Here the entry of
//    the game's language (opuc_lang.h) is replayed on the user's disc picture and the glyph layer is laid over it. A
//    picture other than the one recorded (its CMPR layers' hash and size, per language) keeps the game's art. 48 are ALIGs and get a new
//    texture; the check bubbles 0xA00490 / 93 / 94 / 95 / 97 / 98 and the title's "PRESS (A)" 0xA10040 are single-frame
//    ALTX atlases, so the atlas texture the game built keeps its frame table and gets the new image through SetImage.
//    Added 2026-12-03: RIUPAF's icon_merry 0xA00497 "(A) Merry" and icon_shark 0xA00498 "(A) Shark" (recipes added by
//    tools/pcart_gen/serve.mjs UC2_SPECS; icon_exit 0xA00499 and fishing / jump / trap carry no button).
//    Added 2026-11-28: the title's PRESS (A) 0xA10040 and the record book's C 0xA1000E (Title/TitleTop.aar,
//    TitleMenu.aar), the Gaburi / Franky mission window's "(A) Activated!!" / "(A) Can't Use" bars 0xA000C0-C2.
//  - The tutorial texts that name a button twice or by a press the PC key does differently (pcart.js TEXT,
//    WinComText rows 2 and 4) are reworded while the tutorial window copies its row (LayoutText, wstr::Copy).
//
// PC PlayGuide pictures (ported from the Play tab's play/ui/pcguide.js; not in the game). The fishing pictures
// 0xA0049B-0xA0049E and the tool pictures 0xA0049A / 0xA0049F / 0xA004A0 (RIUPAF PlayDispContent.aar) show Wii Remote
// buttons and motions; with [game] fishing_pc_guide on they are rebuilt with keyboard / mouse glyphs and captions in
// the game's language (fishing_guide_image.h, fishing_glyphs.inc) when the game first loads them.
//
// Hook: ALTexture::LoadById(id) 803d8c0c, the cache miss of ALTexture::GetById 803d8d9c (vault entities/menus.md
// §8c1). Its ALIG branch is ALImage::LoadById 80353c78 -> texture factory *(r13-0x4A7C) vtbl+0x10 -> tex vtbl+0x2C
// SetImage (GXInitTexObj) -> img vtbl+0x10 release -> tex vtbl+0x68 SetKey(id) -> ALShareList::Add(8068DDFC, tex).
// For these ids the wrapper does the same with an RGBA8 ('GC32') image made by ALImage::CreateByFourCc 80353a58.
// The PlayGuide's PICT hangs from its top-right corner (SetCenterMode(2, 0)) and draws at the texture's own size
// (+0x2C / +0x2E), so a taller picture grows downward. The source pictures are 'GACC' ALIGs: a CMPR colour layer,
// then a CMPR layer whose grey is the alpha.
#include "hle_stubs.h"
#include "abi_bridge.h"
#include "fishing_guide_image.h"
#include "guest_call.h"
#include "guest_function_imports.h"
#include "game_text.h"
#include "gx_texel.h"
#include "memory.h"
#include "opuc_lang.h"
#include "tutorial_text.h"
#include "runtime_config.h"
#include "runtime_log.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <string_view>

namespace {

#include "fishing_glyphs.inc"
#include "pc_art.inc"

// PC additions that patch the game's own menus, texts or fishing: registered only for releases they were written
// for (recomp.yml runtime.disabled_features: pc_game_features). Restored at the end of the file (unity builds).
#undef OPUC_NATIVE_GATE
#define OPUC_NATIVE_GATE OPUC_RELEASE_FEATURE(pc_game_features)

using OpucGuest::Call;
using OpucFishing::Image;

const uint32_t kLoadById = MKW_GADDR(803D8C0C);
const uint32_t kImageLoadById = MKW_GADDR(80353C78);
const uint32_t kImageCreateByFourCc = MKW_GADDR(80353A58);
const uint32_t kShareListAdd = MKW_GADDR(803C8058);
const uint32_t kTextureShareList = MKW_GADDR(8068DDFC);
const uint32_t kTextureFactorySlot = MKW_GADDR(80698924);  // UC2 r13 - 0x4A3C (matcher 7/7 votes)
constexpr uint32_t kFourCcGacc = 0x43434147, kFourCcGc32 = 0x32334347;

bool GuestPtr(uint32_t p) { return (p >= 0x80000000u && p < 0x81800000u) || (p >= 0x90000000u && p < 0x94000000u); }  // MEM1, MEM2
// Virtual call targets: the texture factory keeps its vtable at +0, ALImage / ALTexture objects at +4 (after a u16
// reference count), as LoadById reads them.
uint32_t VFunc0(uint32_t obj, uint32_t off) { return Memory::Read32(Memory::Read32(obj) + off); }
uint32_t VFunc(uint32_t obj, uint32_t off) { return Memory::Read32(Memory::Read32(obj + 4) + off); }

// RIUPAF PlayDispContent.aar: guide_ami_turuhasi 0xA0049A, guide_turi001-004 0xA0049B-0xA0049E, guide_soujiki
// 0xA0049F, guide_trap 0xA004A0 (AquaDesignerPlayGuide::Open 8019fccc: SetTextureById(PICT, 0xA0049A + i)). UC1 had
// them at 0xA00498-0xA0049E; UC2 put the icon_merry / icon_shark atlases in front (0xA00497 / 0xA00498, icon_exit
// now 0xA00499), so the UC1 range would rebuild two field icons and miss soujiki / trap.
// RIUJAF's AquaDesigner/PlayDispContent.aar has one more atlas, icon_open 0xA00492 (no button), so every picture from
// RIUPAF's 0xA00492 on is one id higher there (the guides 0xA0049B-0xA004A1, icon_exit 0xA0049A); the other packs
// keep RIUPAF's ids (Tutorial, Fishing, PlayStatus, SlateList, PauseMenu, ItemMenu, MissionWindow, Title; compared
// by entry name 2026-12-21). The code names the pictures by their RIUPAF id.
constexpr uint32_t kPlayDispShiftFirst = 0xA00492, kPlayDispLast = 0xA004B4;
uint32_t ReleasePictureId(uint32_t palId) {
    return !OpucText::Utf16() && palId >= kPlayDispShiftFirst && palId <= kPlayDispLast ? palId + 1 : palId;
}
uint32_t CanonicalPictureId(uint32_t id) {
    return !OpucText::Utf16() && id > kPlayDispShiftFirst && id <= kPlayDispLast + 1 ? id - 1 : id;
}
constexpr uint32_t kGuideFirst = 0xA0049A, kGuideLast = 0xA004A0;  // RIUPAF ids
bool IsGuide(uint32_t id) { const uint32_t pal = CanonicalPictureId(id); return pal >= kGuideFirst && pal <= kGuideLast; }
// A transparent 8 x 8 picture for the assist HUD (fishing_pc.cpp: the gauges' HP / SP plate); no file has this id.
constexpr uint32_t kBlankTex = 0xA0FFF0;

// FNV-1a 32 of a picture's two CMPR layers as loaded: the identity pc_art.inc records per language (srcHash).
uint32_t SourceHash(const std::vector<uint8_t>& bytes) {
    uint32_t x = 0x811C9DC5u;
    for (uint8_t b : bytes) x = (x ^ b) * 0x01000193u;
    return x;
}

// The game picture `id` as straight RGBA (cached: the archive is mounted for the whole adventure), and its SourceHash.
std::map<uint32_t, Image> g_raw;
std::map<uint32_t, uint32_t> g_rawHash;
const Image* Raw(const CpuContext& c, uint32_t id) {
    auto it = g_raw.find(id);
    if (it != g_raw.end()) return it->second.Empty() ? nullptr : &it->second;
    Image& out = g_raw[id];
    const uint32_t img = Call(c, kImageLoadById, {id});
    if (!GuestPtr(img)) return nullptr;
    // ALImageGC: vtable +4, u16 width +8 / height +0xA, pixels +0xC.
    const int w = Memory::Read16(img + 8), h = Memory::Read16(img + 0xA);
    const uint32_t px = Memory::Read32(img + 0xC);
    const size_t layer = OpucGx::ByteSize(14, w, h);
    if (GuestPtr(px) && w > 0 && h > 0 && w <= 1024 && h <= 1024) {
        std::vector<uint8_t> bytes(layer * 2);
        for (size_t i = 0; i < bytes.size(); ++i) bytes[i] = Memory::Read8(px + static_cast<uint32_t>(i));
        g_rawHash[id] = SourceHash(bytes);
        const std::vector<uint8_t> color = OpucGx::Decode(14, w, h, bytes.data());
        const std::vector<uint8_t> alpha = OpucGx::Decode(14, w, h, bytes.data() + layer);
        out = Image::Make(w, h);
        for (size_t i = 0; i < static_cast<size_t>(w) * h; ++i) {
            std::copy_n(&color[i * 4], 3, &out.rgba[i * 4]);
            out.rgba[i * 4 + 3] = alpha[i * 4 + 1];
        }
    }
    Call(c, VFunc(img, 0x10), {img});  // release
    return out.Empty() ? nullptr : &out;
}

std::map<std::string, Image> g_glyphs;
OpucFishing::GlyphSprite Glyph(const char* name) {
    for (const GlyphRow& r : kGlyphRows) {
        if (std::string(r.name) != name) continue;
        Image& im = g_glyphs[name];
        if (im.Empty()) {
            im = Image::Make(r.w, r.h);
            std::copy_n(r.rgba, static_cast<size_t>(r.w) * r.h * 4, im.rgba.data());
        }
        return {&im, r.x, r.y};
    }
    return {nullptr, 0, 0};
}

// The caption `key` in the game's language (fishing_glyphs.inc kCaptions, set in Cambria Bold by tools/fishing_glyphs).
std::map<std::string, Image> g_captions;
OpucFishing::CaptionSprite Caption(const char* key) {
    const int lang = static_cast<int>(OpucLang::Game());
    for (const CaptionImg& ci : kCaptions) {
        if (ci.lang != lang || std::string(ci.key) != key) continue;
        Image& im = g_captions[key];
        if (im.Empty()) {
            im = Image::Make(ci.w, ci.h);
            std::copy_n(ci.rgba, static_cast<size_t>(ci.w) * ci.h * 4, im.rgba.data());
        }
        return {&im, ci.y, ci.lines};
    }
    return {nullptr, 0, 1};
}

std::map<uint32_t, Image> g_built;

// The PC picture for `id`, built once from the game's pictures.
const Image* Built(const CpuContext& c, uint32_t id) {
    auto it = g_built.find(id);
    if (it != g_built.end()) return it->second.Empty() ? nullptr : &it->second;
    auto raw = [&](uint32_t pal) { return Raw(c, ReleasePictureId(pal)); };
    Image& img = g_built[id];
    img = OpucFishing::BuildGuide(CanonicalPictureId(id), raw, Glyph, Caption);
    // GX keeps RGBA8 in 4 x 4 tiles and the GC32 image buffer holds w * h texels: pad to whole tiles with
    // transparent rows (the PICT hangs from its top edge, so they add nothing visible).
    if (!img.Empty() && ((img.w | img.h) & 3)) {
        Image padded = Image::Make((img.w + 3) & ~3, (img.h + 3) & ~3);
        OpucFishing::Draw(padded, img, 0, 0, img.w, img.h, 0, 0, img.h, true);
        img = std::move(padded);
    }
    RT_LOG(RT_TAG_HLE) << "[opuc] fishing: PC PlayGuide 0x" << std::hex << id << std::dec << " " << img.w << "x" << img.h
                       << " (language " << static_cast<int>(OpucLang::Game()) << ")" << std::endl;
    return img.Empty() ? nullptr : &img;
}

// ---- PC button art ----

// The entry made from the game language's own picture (pc_art.inc holds one per distinct result, langs = the
// OpucLang::Lang bits it serves).
const PcArtPic* FindArt(uint32_t id) {
    const unsigned bit = 1u << static_cast<int>(OpucLang::Game());
    for (const PcArtPic& p : kPcArtPics) if (p.id == id && (p.langs & bit)) return &p;
    return nullptr;
}

// The under layer (a help strip's generated backdrop: pcart.js draws it before any game-picture call), then the
// recorded canvas operations on the game picture: drawImage(src, sx, sy, sw, sh, dx, dy, dw, dh) and clearRect(dx, dy,
// dw, dh) under the 2D transform m (a, b, c, d, e, f), with the canvas's sampling (bilinear while imageSmoothingEnabled,
// else nearest; sampling stays inside the source rectangle) and source-over compositing. A keyed drawImage copies a
// strip's caption without its backdrop: source texels that are black (every channel below 24) with alpha up to 0xB8
// count as transparent (pcart.js BACKDROP_KEY).
Image ReplayArt(const PcArtPic& p, const Image& src) {
    Image out = Image::Make(p.w, p.h);
    for (int y = 0; y < p.uh; ++y)
        for (int x = 0; x < p.uw; ++x) {
            const int tx = p.ux + x, ty = p.uy + y;
            if (tx >= 0 && ty >= 0 && tx < out.w && ty < out.h) OpucFishing::BlendPixel(out.At(tx, ty), &p.under[(static_cast<size_t>(y) * p.uw + x) * 4]);
        }
    static const uint8_t kClear[4] = {0, 0, 0, 0};
    for (uint32_t k = 0; k < p.opCount; ++k) {
        const PcArtOp& o = p.ops[k];
        if (o.kind == 0 && o.dw == 0 && o.dh == 0) continue;  // the placeholder of a picture without operations
        const float a = o.m[0], b = o.m[1], c = o.m[2], d = o.m[3], e = o.m[4], f = o.m[5];
        const float det = a * d - b * c;
        if (det == 0) continue;
        // Device bounding box of the destination rectangle.
        float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
        for (int i = 0; i < 4; ++i) {
            const float ux = o.dx + ((i & 1) ? o.dw : 0), uy = o.dy + ((i & 2) ? o.dh : 0);
            const float X = a * ux + c * uy + e, Y = b * ux + d * uy + f;
            x0 = std::min(x0, X); x1 = std::max(x1, X); y0 = std::min(y0, Y); y1 = std::max(y1, Y);
        }
        const float rx0 = std::min(o.dx, o.dx + o.dw), rx1 = std::max(o.dx, o.dx + o.dw);
        const float ry0 = std::min(o.dy, o.dy + o.dh), ry1 = std::max(o.dy, o.dy + o.dh);
        for (int py = std::max(0, static_cast<int>(std::floor(y0))); py < std::min(out.h, static_cast<int>(std::ceil(y1))); ++py) {
            for (int px = std::max(0, static_cast<int>(std::floor(x0))); px < std::min(out.w, static_cast<int>(std::ceil(x1))); ++px) {
                const float X = px + 0.5f - e, Y = py + 0.5f - f;
                const float ux = (d * X - c * Y) / det, uy = (-b * X + a * Y) / det;
                if (ux < rx0 || ux >= rx1 || uy < ry0 || uy >= ry1) continue;
                uint8_t* dst = out.At(px, py);
                if (o.kind == 1) { dst[0] = dst[1] = dst[2] = dst[3] = 0; continue; }
                const float sxf = o.sx + (ux - o.dx) * o.sw / o.dw, syf = o.sy + (uy - o.dy) * o.sh / o.dh;
                const int sxl = static_cast<int>(std::floor(std::min(o.sx, o.sx + o.sw))), sxh = static_cast<int>(std::ceil(std::max(o.sx, o.sx + o.sw))) - 1;
                const int syl = static_cast<int>(std::floor(std::min(o.sy, o.sy + o.sh))), syh = static_cast<int>(std::ceil(std::max(o.sy, o.sy + o.sh))) - 1;
                auto texel = [&](int x, int y) -> const uint8_t* {
                    x = std::clamp(x, std::max(0, sxl), std::min(src.w - 1, sxh));
                    y = std::clamp(y, std::max(0, syl), std::min(src.h - 1, syh));
                    const uint8_t* t = src.At(x, y);
                    if (o.keyed && t[0] < 24 && t[1] < 24 && t[2] < 24 && t[3] <= 0xB8) return kClear;
                    return t;
                };
                uint8_t s4[4];
                if (o.smooth) {
                    // Bilinear on premultiplied colour.
                    const float fx = sxf - 0.5f, fy = syf - 0.5f;
                    const int ix = static_cast<int>(std::floor(fx)), iy = static_cast<int>(std::floor(fy));
                    const float tx = fx - ix, ty = fy - iy;
                    float acc[4] = {0, 0, 0, 0};
                    for (int j = 0; j < 4; ++j) {
                        const uint8_t* t = texel(ix + (j & 1), iy + (j >> 1));
                        const float wgt = ((j & 1) ? tx : 1 - tx) * ((j >> 1) ? ty : 1 - ty), al = t[3] / 255.f;
                        acc[0] += t[0] * al * wgt; acc[1] += t[1] * al * wgt; acc[2] += t[2] * al * wgt; acc[3] += al * wgt;
                    }
                    for (int ch = 0; ch < 3; ++ch) s4[ch] = static_cast<uint8_t>(std::clamp(std::lround(acc[3] > 0 ? acc[ch] / acc[3] : 0), 0L, 255L));
                    s4[3] = static_cast<uint8_t>(std::clamp(std::lround(acc[3] * 255), 0L, 255L));
                } else {
                    std::copy_n(texel(static_cast<int>(std::floor(sxf)), static_cast<int>(std::floor(syf))), 4, s4);
                }
                OpucFishing::BlendPixel(dst, s4);
            }
        }
    }
    // The glyph layer over it.
    for (int y = 0; y < p.gh; ++y)
        for (int x = 0; x < p.gw; ++x) {
            const int tx = p.gx + x, ty = p.gy + y;
            if (tx >= 0 && ty >= 0 && tx < out.w && ty < out.h) OpucFishing::BlendPixel(out.At(tx, ty), &p.glyph[(static_cast<size_t>(y) * p.gw + x) * 4]);
        }
    return out;
}

// A 'GACC' image object (CMPR colour layer, then a CMPR layer whose grey is the alpha) as straight RGBA.
bool DecodeGacc(uint32_t img, Image& out, uint32_t& hash) {
    const int w = Memory::Read16(img + 8), h = Memory::Read16(img + 0xA);
    const uint32_t px = Memory::Read32(img + 0xC);
    if (!GuestPtr(px) || w <= 0 || h <= 0 || w > 1024 || h > 1024) return false;
    const size_t layer = OpucGx::ByteSize(14, w, h);
    std::vector<uint8_t> bytes(layer * 2);
    for (size_t i = 0; i < bytes.size(); ++i) bytes[i] = Memory::Read8(px + static_cast<uint32_t>(i));
    hash = SourceHash(bytes);
    const std::vector<uint8_t> color = OpucGx::Decode(14, w, h, bytes.data());
    const std::vector<uint8_t> alpha = OpucGx::Decode(14, w, h, bytes.data() + layer);
    out = Image::Make(w, h);
    for (size_t i = 0; i < static_cast<size_t>(w) * h; ++i) {
        std::copy_n(&color[i * 4], 3, &out.rgba[i * 4]);
        out.rgba[i * 4 + 3] = alpha[i * 4 + 1];
    }
    return true;
}

std::map<uint32_t, Image> g_art;
// The PC picture of entry p, replayed on src only if src is the very picture the entry was made from in the game's
// language (srcHash of its CMPR layers, and its size); any other picture (a modified disc) keeps the game's art.
const Image* BuiltArt(const PcArtPic& p, const Image* src, uint32_t srcHash) {
    auto it = g_art.find(p.id);
    if (it != g_art.end()) return it->second.Empty() ? nullptr : &it->second;
    Image& img = g_art[p.id];
    const uint32_t want = p.srcHash[static_cast<int>(OpucLang::Game())];
    const bool same = src && src->w == p.srcW && src->h == p.srcH && srcHash == want;
    if (same) img = ReplayArt(p, *src);
    RT_LOG(RT_TAG_HLE) << "[opuc] pc art: 0x" << std::hex << p.id << std::dec << " (" << p.file << ") "
                       << (same ? std::to_string(img.w) + "x" + std::to_string(img.h) : "kept the game's picture (not the one recorded)")
                       << std::hex << " source 0x" << srcHash << std::dec << std::endl;
    return img.Empty() ? nullptr : &img;
}

// A GC32 image of pic's size from the texture factory's handler: allocated in whole 4 x 4 tiles, then given the
// picture's true size, so SetImage builds a texture of exactly that size (SetupTexObj takes the image's width and
// height; GX lays the tiles out from the width rounded up to 4).
uint32_t MakeGc32(const CpuContext& c, const Image& pic) {
    const int pw = (pic.w + 3) & ~3, ph = (pic.h + 3) & ~3;
    const uint32_t img = Call(c, kImageCreateByFourCc, {kFourCcGc32, static_cast<uint32_t>(pw), static_cast<uint32_t>(ph)});
    const uint32_t px = GuestPtr(img) ? Memory::Read32(img + 0xC) : 0;
    if (!GuestPtr(px)) {
        if (GuestPtr(img)) Call(c, VFunc(img, 0x10), {img});
        return 0;
    }
    const std::vector<uint8_t> tex = OpucGx::EncodeRgba8(pic.w, pic.h, pic.rgba.data());
    if (tex.size() != static_cast<size_t>(pw) * ph * 4) { Call(c, VFunc(img, 0x10), {img}); return 0; }
    for (size_t i = 0; i < tex.size(); ++i) Memory::Write8(px + static_cast<uint32_t>(i), tex[i]);
    Memory::Write16(img + 8, static_cast<uint16_t>(pic.w));
    Memory::Write16(img + 0xA, static_cast<uint16_t>(pic.h));
    Memory::Write8(img + 0x12, 1);  // has alpha
    return img;
}

const uint32_t kGaccVtable = MKW_GADDR(805E3750);  // ALImageHandlerGC::CreateByFourCc's vtable for 'GACC' images

// An ALTX check bubble: the game built its atlas texture (frame table, centre pivot); give it the PC image.
void PatchAtlas(const CpuContext& c, uint32_t tex, const PcArtPic& p) {
    const uint32_t img = GuestPtr(tex) ? Memory::Read32(tex + 0x20) : 0;
    Image src;
    uint32_t hash = 0;
    if (!GuestPtr(img) || Memory::Read32(img + 4) != kGaccVtable || !DecodeGacc(img, src, hash)) {
        RT_LOG(RT_TAG_HLE) << "[opuc] pc art: 0x" << std::hex << p.id << " atlas texture 0x" << tex << " image 0x" << img
                           << " vtable 0x" << (GuestPtr(img) ? Memory::Read32(img + 4) : 0) << std::dec << ": not a GACC image, kept" << std::endl;
        return;
    }
    const Image* pic = BuiltArt(p, &src, hash);
    if (!pic) return;
    const uint32_t gc = MakeGc32(c, *pic);
    if (!gc) return;
    Memory::Write8(tex + 0x3E, 1);  // one layer (SetupTexObj only ever sets 2, for the two-layer formats)
    Call(c, VFunc(tex, 0x2C), {tex, gc});
    Call(c, VFunc(gc, 0x10), {gc});
}

// ---- Tutorial texts (pcart.js TEXT) ----
bool g_inTutorialLayout = false;

// The row copy reworded for the PC keys (tutorial_text.h), with the game language's tap word. RIUJAF's row is a
// Shift-JIS copy; the reworded row is at most 2 bytes per character longer (the tap word replaces one icon tag), within
// the 0x100-byte row buffer of LayoutText.
void SwapTutorialText(uint32_t at) {
    const std::u16string before = OpucText::Read(at, OpucText::Utf16() ? 255 : 127);
    const std::u16string_view tap = OpucPcArt::kTapWord[static_cast<int>(OpucLang::Game())];
    const std::u16string s = OpucText::Utf16() ? OpucPcArt::RewordTutorial(before, tap) : OpucPcArt::RewordTutorialJa(before, tap);
    if (s == before) return;
    std::u16string out = s.substr(0, 254);
    while (!OpucText::Utf16() && !out.empty() && OpucText::ByteSize(out) > 0xFF) out.pop_back();
    OpucText::Write(at, out);
    RT_LOG(RT_TAG_HLE) << "[opuc] pc art: tutorial text reworded for the PC keys" << std::endl;
}

}  // namespace

// AquaDesignerTutorialWindow::LayoutText 8015d7f8 copies its WinComText row with wstr::Copy 802b3d7c before it
// parses the [icon:k] tags; the copy is reworded while LayoutText runs. RIUJAF has no wide copy: its LayoutText
// 8015c490 copies the Shift-JIS row with the MSL strcpy 802a56a8 (RIUPAF 802ae468) into a 0x100-byte stack buffer, so
// projects/opuc2-jp/address_overrides.tsv maps 802b3d7c there and this wrapper runs on every strcpy of RIUJAF (it acts
// only while LayoutText runs).
extern "C" void OpucPcArt_TutorialLayoutText(CpuContext* ctx) {
    g_inTutorialLayout = RuntimeConfigFile::PcButtonArt(true);
    GuestFunctions::NextTranslation(MKW_GADDR(8015D7F8))(ctx);
    g_inTutorialLayout = false;
}
REGISTER_NATIVE_WRAPPER_AS(0x8015D7F8, OpucPcArt_TutorialLayoutText, "OpucPcArt_TutorialLayoutText");

extern "C" void OpucPcArt_WstrCopy(CpuContext* ctx) {
    const uint32_t dst = ctx->gpr[3];
    GuestFunctions::NextTranslation(MKW_GADDR(802B3D7C))(ctx);
    if (g_inTutorialLayout && GuestPtr(dst)) {
        g_inTutorialLayout = false;  // the row copy is the first one
        try { SwapTutorialText(dst); } catch (...) {}
    }
}
REGISTER_NATIVE_WRAPPER_AS(0x802B3D7C, OpucPcArt_WstrCopy, "OpucPcArt_WstrCopy");

extern "C" void OpucFishing_TextureLoadById(CpuContext* ctx) {
    const uint32_t id = ctx->gpr[3];
    if (const PcArtPic* art = RuntimeConfigFile::PcButtonArt(true) ? FindArt(id) : nullptr) {
        const CpuContext c = *ctx;
        // The ALTX atlases (the check bubbles, the title's "PRESS (A)" font_Abutton@1): the game's texture, a new image.
        const uint32_t pal = CanonicalPictureId(id);
        if ((pal >= 0xA00490 && pal <= 0xA00498) || id == 0xA10040) {
            GuestFunctions::NextTranslation(kLoadById)(ctx);
            try { PatchAtlas(c, ctx->gpr[3], *art); } catch (...) {}
            return;
        }
        const Image* pic = nullptr;
        try {
            const Image* src = Raw(c, id);
            pic = BuiltArt(*art, src, g_rawHash.count(id) ? g_rawHash[id] : 0);
        } catch (...) { pic = nullptr; }
        const uint32_t factory = GuestPtr(Memory::Read32(kTextureFactorySlot)) ? Memory::Read32(kTextureFactorySlot) : 0;
        const uint32_t gc = pic && factory ? MakeGc32(c, *pic) : 0;
        if (!gc) {
            GuestFunctions::NextTranslation(kLoadById)(ctx);
            return;
        }
        const uint32_t texObj = Call(c, VFunc0(factory, 0x10), {factory});
        Call(c, VFunc(texObj, 0x2C), {texObj, gc});
        Call(c, VFunc(gc, 0x10), {gc});
        Call(c, VFunc(texObj, 0x68), {texObj, id});
        Call(c, kShareListAdd, {kTextureShareList, texObj});
        ctx->gpr[3] = texObj;
        return;
    }
    const bool blank = id == kBlankTex;
    if (!blank && (!IsGuide(id) || !RuntimeConfigFile::FishingPcGuide(true))) {
        GuestFunctions::NextTranslation(kLoadById)(ctx);
        return;
    }
    const CpuContext c = *ctx;
    const Image* pic = nullptr;
    static Image blankImage = Image::Make(8, 8);
    try { pic = blank ? &blankImage : Built(c, id); } catch (...) { pic = nullptr; }
    const uint32_t factory = GuestPtr(Memory::Read32(kTextureFactorySlot)) ? Memory::Read32(kTextureFactorySlot) : 0;
    const uint32_t img = pic && factory ? Call(c, kImageCreateByFourCc, {kFourCcGc32, static_cast<uint32_t>(pic->w), static_cast<uint32_t>(pic->h)}) : 0;
    const uint32_t px = GuestPtr(img) ? Memory::Read32(img + 0xC) : 0;
    if (!GuestPtr(px)) {
        if (GuestPtr(img)) Call(c, VFunc(img, 0x10), {img});
        GuestFunctions::NextTranslation(kLoadById)(ctx);
        return;
    }
    const std::vector<uint8_t> tex = OpucGx::EncodeRgba8(pic->w, pic->h, pic->rgba.data());
    if (tex.size() != static_cast<size_t>(pic->w) * pic->h * 4) {  // never write past the w * h * 4 buffer
        Call(c, VFunc(img, 0x10), {img});
        GuestFunctions::NextTranslation(kLoadById)(ctx);
        return;
    }
    for (size_t i = 0; i < tex.size(); ++i) Memory::Write8(px + static_cast<uint32_t>(i), tex[i]);
    Memory::Write8(img + 0x12, 1);  // has alpha
    const uint32_t texObj = Call(c, VFunc0(factory, 0x10), {factory});
    Call(c, VFunc(texObj, 0x2C), {texObj, img});  // SetImage: GXInitTexObj from the image
    Call(c, VFunc(img, 0x10), {img});             // release the image
    Call(c, VFunc(texObj, 0x68), {texObj, id});   // SetKey
    Call(c, kShareListAdd, {kTextureShareList, texObj});
    ctx->gpr[3] = texObj;
}
REGISTER_NATIVE_WRAPPER_AS(0x803D8C0C, OpucFishing_TextureLoadById, "OpucFishing_TextureLoadById");

#undef OPUC_NATIVE_GATE
#define OPUC_NATIVE_GATE true
