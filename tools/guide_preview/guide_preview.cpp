// Host preview of the PC PlayGuide pictures (runtime/src/hle/opuc/fishing_guide_image.h) for every game language:
// reads the game pictures that preview.mjs dumped (<dir>/<lang>_<id>.rgba: u32 w, u32 h, straight RGBA), builds each
// guide with the runtime's own BuildGuide, glyph rows and captions (fishing_glyphs.inc), and writes
// <dir>/out_<lang>_<id>.rgba. Built and run by preview.mjs.
#include "fishing_guide_image.h"

#include <cstdio>
#include <map>
#include <string>

namespace {
#include "fishing_glyphs.inc"
}

using OpucFishing::Image;

static Image Load(const std::string& path) {
    Image im;
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) return im;
    uint32_t wh[2] = {0, 0};
    if (std::fread(wh, 4, 2, f) == 2) {
        im = Image::Make(static_cast<int>(wh[0]), static_cast<int>(wh[1]));
        if (std::fread(im.rgba.data(), 1, im.rgba.size(), f) != im.rgba.size()) im = Image{};
    }
    std::fclose(f);
    return im;
}

static void Save(const std::string& path, const Image& im) {
    FILE* f = std::fopen(path.c_str(), "wb");
    if (!f) return;
    const uint32_t wh[2] = {static_cast<uint32_t>(im.w), static_cast<uint32_t>(im.h)};
    std::fwrite(wh, 4, 2, f);
    std::fwrite(im.rgba.data(), 1, im.rgba.size(), f);
    std::fclose(f);
}

int main(int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: guide_preview <dir>\n"); return 2; }
    const std::string dir = argv[1];
    static const char* kLangs[5] = {"en", "fr", "de", "it", "es"};
    int built = 0;
    for (int lang = 0; lang < 5; ++lang) {
        std::map<uint32_t, Image> raw;
        std::map<std::string, Image> glyphs, captions;
        auto Raw = [&](uint32_t id) -> const Image* {
            auto it = raw.find(id);
            if (it == raw.end()) {
                char name[64];
                std::snprintf(name, sizeof(name), "/%s_%06X.rgba", kLangs[lang], id);
                it = raw.emplace(id, Load(dir + name)).first;
            }
            return it->second.Empty() ? nullptr : &it->second;
        };
        auto Glyph = [&](const char* n) -> OpucFishing::GlyphSprite {
            for (const GlyphRow& r : kGlyphRows) {
                if (std::string(r.name) != n) continue;
                Image& im = glyphs[n];
                if (im.Empty()) { im = Image::Make(r.w, r.h); std::copy_n(r.rgba, static_cast<size_t>(r.w) * r.h * 4, im.rgba.data()); }
                return {&im, r.x, r.y};
            }
            return {nullptr, 0, 0};
        };
        auto Caption = [&](const char* key) -> OpucFishing::CaptionSprite {
            for (const CaptionImg& c : kCaptions) {
                if (c.lang != lang || std::string(c.key) != key) continue;
                Image& im = captions[key];
                if (im.Empty()) { im = Image::Make(c.w, c.h); std::copy_n(c.rgba, static_cast<size_t>(c.w) * c.h * 4, im.rgba.data()); }
                return {&im, c.y, c.lines};
            }
            return {nullptr, 0, 1};
        };
        for (uint32_t id = 0xA00498; id <= 0xA0049E; ++id) {
            const Image g = OpucFishing::BuildGuide(id, Raw, Glyph, Caption);
            char name[64];
            std::snprintf(name, sizeof(name), "/out_%s_%06X.rgba", kLangs[lang], id);
            if (!g.Empty()) { Save(dir + name, g); ++built; }
        }
    }
    std::printf("%d guides built\n", built);
    return built ? 0 : 1;
}
