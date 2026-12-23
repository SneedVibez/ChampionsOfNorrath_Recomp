// The game's 2D drawn natively: what _textureDrawColor builds as GS packets goes to the renderer's overlay.
#include "con_overlay.h"

#include "con_functions.h"
#include "con_textures.h"
#include "con_widescreen.h"

#include "bozo/context.h"
#include "bozo/render/renderer.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <memory>
#include <unordered_map>
#include <vector>

namespace con::overlay
{
    namespace
    {
        constexpr uint32_t kTextureDrawColor = 0x0016e658u;
        constexpr uint32_t kFontPrint = 0x00173958u, kFontScissor = 0x00172e88u;
        constexpr uint32_t kTextureDrawSuperColor = 0x0016e860u, kTextureDrawFloat = 0x0016d978u;
        constexpr uint32_t kRectangleDraw = 0x0016ec08u;
        constexpr uint32_t kFontStart = 0x00172bc8u, kFontEnd = 0x00172f88u;
        constexpr int32_t kFontsSkipped = -0x1324;
        constexpr int32_t kScreenRed = -0x35c4, kScreenGreen = -0x35c0, kScreenBlue = -0x35bc;
        constexpr int32_t kFontLayer = -0x1048, kScissorScroll = -0x35e0, kDisplayBlank = -0x35e4;
        constexpr int32_t kCurrentFont = -0x1064, kFontColour = -0x1068, kFontAlpha = -0x38d8;
        constexpr int32_t kNoGlyph = 0x7ff;
        constexpr uint16_t kStoredAsFields = 0x0040;
        constexpr int32_t kFieldMode = -0x3544, kFullHeightMode = -0x357c;
        constexpr float kOriginX = 2048.0f - 320.0f, kOriginY = 2048.0f - 224.0f;
        constexpr size_t kMaxCached = 4096;
        // coreStartLoadingScreen's copies of its six pictures' headers, drawn by the loading thread.
        constexpr uint32_t kLoadingHeaders = 0x008dd280u, kLoadingHeadersEnd = 0x008dd400u;
        constexpr uint16_t kRelocated = 0xa7fb;

        std::unordered_map<uint64_t, std::shared_ptr<const bozo::render::Texture>> g_textures;

        uint32_t gpWord(const uint8_t *rdram, const R5900Context *ctx, int32_t offset)
        {
            uint32_t value;
            std::memcpy(&value, rdram + ((getRegU32(ctx, 28) + uint32_t(offset)) & 0x1ffffffu), 4);
            return value;
        }

        template <typename T>
        T guest(const uint8_t *rdram, uint32_t address)
        {
            T value;
            std::memcpy(&value, rdram + (address & 0x1ffffffu), sizeof(T));
            return value;
        }

        void interleaveFields(bozo::render::Texture &texture)
        {
            const std::vector<uint32_t> stacked = texture.rgba;
            const uint32_t field = texture.height / 2;
            for (uint32_t y = 0; y < field * 2; ++y)
                std::memcpy(&texture.rgba[size_t(y) * texture.width],
                            &stacked[size_t(y / 2 + (y & 1) * field) * texture.width], texture.width * 4u);
        }

        // The loading screen draws its pictures once from their lump, with the display blank, and frees it: the GS keeps them.
        // So are they kept here, by where their packets were. Read again, they would be whatever is loaded over them; and their
        // copied headers stay where they are, so one loading screen's pictures would be taken for the next one's.
        std::unordered_map<uint32_t, std::shared_ptr<const bozo::render::Texture>> g_kept;

        uint32_t packetOf(const uint8_t *rdram, uint32_t address)
        {
            const uint32_t packet = guest<uint32_t>(rdram, address + 0x10);
            return (guest<uint16_t>(rdram, address + 0xa) == kRelocated ? packet : address + packet) & 0x1ffffffu;
        }

        std::shared_ptr<const bozo::render::Texture> lookUp(const uint8_t *rdram, const R5900Context *ctx, uint32_t address,
                                                           bool byField = true)
        {
            address &= 0x1ffffffu;
            const bool loading = address >= kLoadingHeaders && address < kLoadingHeadersEnd;
            uint16_t flags;
            std::memcpy(&flags, rdram + address + 8, 2);
            const bool interleave = byField && (flags & kStoredAsFields) &&
                                    ((gpWord(rdram, ctx, kFieldMode) & 0xff) || gpWord(rdram, ctx, kFullHeightMode));
            const uint32_t kept = packetOf(rdram, address) ^ uint32_t(interleave);
            uint64_t key = con::textures::lumpKey(rdram, address) ^ uint64_t(interleave);
            if (loading) {
                if (const auto found = g_kept.find(kept); found != g_kept.end() && found->second->width == guest<uint16_t>(rdram, address) &&
                                                          found->second->height == guest<uint16_t>(rdram, address + 2))
                    return found->second;
                // A state saved on a loading screen: no more than its memory is left. Told from the next one's by size.
                key ^= (uint64_t(guest<uint32_t>(rdram, address)) << 32 | kept) * 0x9e3779b97f4a7c15ull;
            }
            const auto keep = [&](const std::shared_ptr<const bozo::render::Texture> &texture) {
                if (loading || int32_t(gpWord(rdram, ctx, kDisplayBlank)) <= 0)
                    return;
                if (g_kept.size() >= 64)
                    g_kept.clear();
                g_kept[kept] = texture;
                // The thread draws some of them whole, whatever their flags say.
                if (interleave)
                    lookUp(rdram, ctx, address, false);
            };
            if (const auto found = g_textures.find(key); found != g_textures.end()) {
                keep(found->second);
                return found->second;
            }
            auto texture = std::make_shared<bozo::render::Texture>();
            if (!con::textures::decodeLump(rdram, address, *texture))
                return nullptr;
            if (interleave)
                interleaveFields(*texture);
            texture->key = key;
            texture->version = 1;
            if (g_textures.size() >= kMaxCached)
                g_textures.clear();
            g_textures[key] = texture;
            keep(texture);
            return texture;
        }

        struct Pending
        {
            std::shared_ptr<const bozo::render::Texture> texture;
            int32_t layer = 0;
            std::vector<bozo::render::Vertex> vertices;
        };

        std::vector<Pending> g_pending, g_fontPending;
        Clip g_fontClip;

        void drawQuad(std::vector<Pending> &queue, const std::shared_ptr<const bozo::render::Texture> &texture, int32_t layer,
                      const Clip &clip, float x0, float y0, float x1, float y1, float u0, float v0, float u1, float v1, uint32_t colour)
        {
            const float left = std::max(x0, clip.x0), top = std::max(y0, clip.y0);
            const float right = std::min(x1, clip.x1), bottom = std::min(y1, clip.y1);
            if (left >= right || top >= bottom || x1 <= x0 || y1 <= y0)
                return;
            const float du = (u1 - u0) / (x1 - x0), dv = (v1 - v0) / (y1 - y0);
            const float ul = u0 + (left - x0) * du, ur = u0 + (right - x0) * du;
            const float vt = v0 + (top - y0) * dv, vb = v0 + (bottom - y0) * dv;
            const auto corner = [&](float x, float y, float u, float v) {
                bozo::render::Vertex vertex;
                vertex.x = kOriginX + x;
                vertex.y = kOriginY + y;
                vertex.u = u;
                vertex.v = v;
                vertex.rgba = colour;
                return vertex;
            };
            queue.push_back({texture, layer,
                             {corner(left, top, ul, vt), corner(right, top, ur, vt), corner(left, bottom, ul, vb),
                              corner(right, top, ur, vt), corner(right, bottom, ur, vb), corner(left, bottom, ul, vb)}});
        }

        void textureDrawColor(uint8_t *rdram, R5900Context *ctx, Runtime *)
        {
            if (const auto texture = lookUp(rdram, ctx, getRegU32(ctx, 4))) {
                const float x = float(int32_t(getRegU32(ctx, 5))), y = float(int32_t(getRegU32(ctx, 6))) + 1.0f;
                drawQuad(g_pending, texture, int32_t(getRegU32(ctx, 7)), Clip{}, x, y, x + float(texture->width),
                         y + float(texture->height), 0, 0, 1, 1, getRegU32(ctx, 8));
            }
            ctx->pc = getRegU32(ctx, 31);
        }

        void textureDrawSuperColor(uint8_t *rdram, R5900Context *ctx, Runtime *)
        {
            if (const auto texture = lookUp(rdram, ctx, getRegU32(ctx, 4))) {
                const uint32_t stack = getRegU32(ctx, 29);
                const int32_t scroll = int32_t(gpWord(rdram, ctx, kScissorScroll));
                Clip clip;
                clip.x0 = float(std::max(int32_t(getRegU32(ctx, 9)), 0));
                clip.y0 = float(std::max(int32_t(getRegU32(ctx, 10)) - scroll, 0));
                const int32_t right = std::min(int32_t(getRegU32(ctx, 11)), 640);
                const int32_t bottom = std::min(int32_t(guest<uint32_t>(rdram, stack)) - scroll, 447);
                // The game's scissor stops short of the right and bottom edges it is given in the field mode (right * 2 - 1 of
                // 1280) and holds them in the other: taken in as well, the pieces of a menu's bar overlapped in dark lines.
                const bool edges = !(gpWord(rdram, ctx, kFieldMode) & 0xff);
                clip.x1 = float(right + edges);
                clip.y1 = float(bottom + (edges || bottom == 447));
                const bool flipU = guest<int8_t>(rdram, stack + 8) != 0, flipV = guest<int8_t>(rdram, stack + 0x10) != 0;
                const float x = float(int32_t(getRegU32(ctx, 5))), y = float(int32_t(getRegU32(ctx, 6)));
                drawQuad(g_pending, texture, int32_t(getRegU32(ctx, 7)), clip, x, y, x + float(texture->width), y + float(texture->height),
                         flipU ? 1.0f : 0.0f, flipV ? 1.0f : 0.0f, flipU ? 0.0f : 1.0f, flipV ? 0.0f : 1.0f, getRegU32(ctx, 8));
            }
            ctx->pc = getRegU32(ctx, 31);
        }

        void textureDrawFloat(uint8_t *rdram, R5900Context *ctx, Runtime *)
        {
            // The game draws the whole picture here, whatever its flags say (the inventory's pointer).
            if (const auto texture = lookUp(rdram, ctx, getRegU32(ctx, 4), false)) {
                const float x = ctx->f[12], y = ctx->f[13];
                drawQuad(g_pending, texture, int32_t(getRegU32(ctx, 5)), Clip{}, x, y, x + float(texture->width) * ctx->f[14],
                         y + float(texture->height) * ctx->f[15], 0, 0, 1, 1, getRegU32(ctx, 6));
            }
            ctx->pc = getRegU32(ctx, 31);
        }

        void rectangleDraw(uint8_t *, R5900Context *ctx, Runtime *)
        {
            const float x0 = float(int32_t(getRegU32(ctx, 4))), y0 = float(int32_t(getRegU32(ctx, 5)));
            const float x1 = float(int32_t(getRegU32(ctx, 6))), y1 = float(int32_t(getRegU32(ctx, 7)));
            // Untextured: the GS takes the colour as it is, while drawOverlay doubles one (0x80 its neutral), as for a texture.
            const uint32_t given = getRegU32(ctx, 9), colour = (given & 0xff000000u) | ((given >> 1) & 0x007f7f7fu);
            drawQuad(g_pending, nullptr, int32_t(getRegU32(ctx, 8)), Clip{}, x0, y0, x1, y1, 0, 0, 0, 0, colour);
            ctx->pc = getRegU32(ctx, 31);
        }

        // fontStart opens a new packet where the last one began: text printed since a fontEnd without a fontStart of its own is
        // never drawn (the save menu's title, which its list's frame would cut).
        void fontStart(uint8_t *rdram, R5900Context *ctx, Runtime *runtime)
        {
            g_fontPending.clear();
            g_fontClip = Clip{};
            fontStart__FP4FontiUii_0x172bc8(rdram, ctx, runtime);
        }

        void fontEnd(uint8_t *rdram, R5900Context *ctx, Runtime *)
        {
            if (!(gpWord(rdram, ctx, kFontsSkipped) & 0xff))
                g_pending.insert(g_pending.end(), g_fontPending.begin(), g_fontPending.end());
            g_fontPending.clear();
            g_fontClip = Clip{};
            ctx->pc = getRegU32(ctx, 31);
        }

        void fontScissor(uint8_t *, R5900Context *ctx, Runtime *)
        {
            g_fontClip.x0 = float(int32_t(getRegU32(ctx, 4)));
            g_fontClip.y0 = float(int32_t(getRegU32(ctx, 5)));
            g_fontClip.x1 = float(int32_t(getRegU32(ctx, 6))) + 1.0f;
            g_fontClip.y1 = float(int32_t(getRegU32(ctx, 7))) + 1.0f;
            ctx->pc = getRegU32(ctx, 31);
        }

        int32_t glyphOf(const uint8_t *rdram, uint32_t font, uint16_t character)
        {
            if (character < 0x100) {
                const int16_t mapped = guest<int16_t>(rdram, font + 0x14 + character * 2u);
                return mapped >= 0 ? mapped : guest<uint16_t>(rdram, font + 0x6e);
            }
            const int32_t count = guest<int16_t>(rdram, font);
            const uint32_t table = guest<uint32_t>(rdram, font + 8);
            for (int32_t i = 0; i < count; ++i)
                if (guest<uint16_t>(rdram, table + uint32_t(i) * 16u) == character)
                    return i;
            return 0;
        }

        float kerning(const uint8_t *rdram, uint32_t font, int32_t first, int32_t previous, int32_t glyph)
        {
            const uint32_t table = guest<uint32_t>(rdram, font + 0xc);
            for (uint32_t record = table + uint32_t(first) * 6u; guest<uint16_t>(rdram, record + 2) == uint16_t(glyph); record += 6u)
                if (guest<uint16_t>(rdram, record) == uint16_t(previous))
                    return float(guest<int16_t>(rdram, record + 4)) * 0.5f;
            return 0.0f;
        }

        // A font's letters are side by side in its texture. The GS draws them a texel to a pixel; drawn larger and filtered, each
        // took in an edge of the letters beside it and its outline ended in a straight cut. Here each has a clear margin.
        struct SpacedFont
        {
            std::shared_ptr<const bozo::render::Texture> texture;
            std::vector<std::array<int32_t, 2>> places; // where each letter's own texels start
        };
        constexpr int32_t kMargin = 2, kDrawnMargin = 1, kSpacedWidth = 512;

        const SpacedFont &spaced(const uint8_t *rdram, uint32_t font, const bozo::render::Texture &stored)
        {
            static std::unordered_map<uint64_t, SpacedFont> fonts;
            const uint64_t key = stored.key ^ (uint64_t(font & 0x1ffffffu) + 1u) * 0x9e3779b97f4a7c15ull;
            if (const auto found = fonts.find(key); found != fonts.end())
                return found->second;
            const int32_t count = std::max<int32_t>(guest<int16_t>(rdram, font), 0);
            const uint32_t table = guest<uint32_t>(rdram, font + 8);
            struct Box
            {
                int32_t u, v, width, height;
            };
            std::vector<Box> boxes;
            SpacedFont made;
            int32_t x = 0, y = 0, row = 0;
            for (int32_t i = 0; i < count; ++i) {
                const uint32_t record = table + uint32_t(i) * 16u;
                const int32_t u = guest<int16_t>(rdram, record + 2), v = guest<int16_t>(rdram, record + 6);
                Box box{u, v, guest<int16_t>(rdram, record + 4) - u, guest<int16_t>(rdram, record + 8) - v};
                if (u < 0 || v < 0 || box.width <= 0 || box.height <= 0 || u + box.width > int32_t(stored.width) ||
                    v + box.height > int32_t(stored.height) || box.width + 2 * kMargin > kSpacedWidth)
                    box = {0, 0, 0, 0};
                if (x + box.width + 2 * kMargin > kSpacedWidth) {
                    x = 0;
                    y += row;
                    row = 0;
                }
                boxes.push_back(box);
                made.places.push_back(box.width ? std::array<int32_t, 2>{x + kMargin, y + kMargin} : std::array<int32_t, 2>{-1, -1});
                if (box.width) {
                    x += box.width + 2 * kMargin;
                    row = std::max(row, box.height + 2 * kMargin);
                }
            }
            auto texture = std::make_shared<bozo::render::Texture>();
            texture->width = uint32_t(kSpacedWidth);
            texture->height = uint32_t(std::max(y + row, 1));
            texture->rgba.assign(size_t(texture->width) * texture->height, 0);
            for (size_t i = 0; i < boxes.size(); ++i) {
                const Box &box = boxes[i];
                for (int32_t v = -kMargin; box.width && v < box.height + kMargin; ++v)
                    for (int32_t u = -kMargin; u < box.width + kMargin; ++u) {
                        const int32_t nearU = std::clamp(u, 0, box.width - 1), nearV = std::clamp(v, 0, box.height - 1);
                        uint32_t texel = stored.rgba[size_t(box.v + nearV) * stored.width + size_t(box.u + nearU)];
                        if (u != nearU || v != nearV)
                            texel &= 0x00ffffffu;
                        texture->rgba[size_t(made.places[i][1] + v) * texture->width + size_t(made.places[i][0] + u)] = texel;
                    }
            }
            texture->key = key;
            texture->version = 1;
            made.texture = std::move(texture);
            if (fonts.size() >= 64)
                fonts.clear();
            return fonts[key] = std::move(made);
        }

        void fontPrint(uint8_t *rdram, R5900Context *ctx, Runtime *)
        {
            ctx->pc = getRegU32(ctx, 31);
            const int32_t top = int32_t(getRegU32(ctx, 5));
            uint32_t text = getRegU32(ctx, 6);
            uint32_t left = getRegU32(ctx, 7);
            if (uint32_t(top + 0x64) >= 0x385u || !left)
                return;
            const uint32_t font = gpWord(rdram, ctx, kCurrentFont);
            const auto texture = lookUp(rdram, ctx, guest<uint32_t>(rdram, font + 0x10));
            if (!texture)
                return;
            const int32_t layer = int32_t(gpWord(rdram, ctx, kFontLayer));
            const uint32_t table = guest<uint32_t>(rdram, font + 8);
            const uint32_t colour = gpWord(rdram, ctx, kFontColour);
            const SpacedFont &letters = spaced(rdram, font, *texture);
            const float width = float(letters.texture->width), height = float(letters.texture->height);
            float x = float(int32_t(getRegU32(ctx, 4)));
            int32_t previous = -1;
            for (uint16_t c; left && (c = guest<uint16_t>(rdram, text)) != 0; --left, text += 2) {
                if (c == '\n') {
                    previous = kNoGlyph;
                    continue;
                }
                const int32_t glyph = glyphOf(rdram, font, c);
                if (glyph <= 0) {
                    x += float(guest<int16_t>(rdram, table + 0xc));
                    previous = glyph;
                    continue;
                }
                const uint32_t record = table + uint32_t(glyph) * 16u;
                const int32_t u0 = guest<int16_t>(rdram, record + 2), v0 = guest<int16_t>(rdram, record + 6);
                const int32_t u1 = guest<int16_t>(rdram, record + 4), v1 = guest<int16_t>(rdram, record + 8);
                const int32_t first = guest<int16_t>(rdram, record + 0xe);
                if (first >= 0)
                    x += kerning(rdram, font, first, previous, glyph);
                const float y = float(top + guest<int16_t>(rdram, record + 0xa));
                uint32_t tint = colour;
                if (uint32_t(glyph - 0x5b) < 0xeu) {
                    const uint32_t alpha = gpWord(rdram, ctx, kFontAlpha);
                    tint = (alpha == 0xffffffffu ? colour >> 24 : alpha) << 24 | 0x606060u;
                }
                if (size_t(glyph) < letters.places.size() && letters.places[size_t(glyph)][0] >= 0) {
                    const float edge = float(kDrawnMargin), w = float(u1 - u0) + edge, h = float(v1 - v0) + edge;
                    const float u = float(letters.places[size_t(glyph)][0]), v = float(letters.places[size_t(glyph)][1]);
                    drawQuad(g_fontPending, letters.texture, layer, g_fontClip, x - edge, y - edge, x + w, y + h, (u - edge) / width,
                             (v - edge) / height, (u + w) / width, (v + h) / height, tint);
                }
                x += float(guest<int16_t>(rdram, record + 0xc));
                previous = glyph;
            }
        }
    }

    namespace
    {
        // The present pass multiplies the frame by the screen colour (0x80 is unchanged): fades to black and flashes.
        // Into the open 3D frame (inFrame) or over the overlay.
        void fade(const uint8_t *rdram, const R5900Context *ctx, bool inFrame)
        {
            float level = 0.0f;
            for (const int32_t offset : {kScreenRed, kScreenGreen, kScreenBlue})
                level += float(int32_t(gpWord(rdram, ctx, offset))) / (3.0f * 128.0f);
            if (std::fabs(level - 1.0f) < 0.005f)
                return;
            bozo::render::Material material;
            material.textured = false;
            material.depthTest = false;
            material.depthWrite = false;
            uint32_t colour;
            if (level < 1.0f) {
                material.blend = bozo::render::Material::Blend::DestinationBySource;
                colour = uint32_t(std::clamp(level, 0.0f, 1.0f) * 128.0f) << 24;
            } else {
                material.blend = bozo::render::Material::Blend::Additive;
                colour = uint32_t(std::clamp(level - 1.0f, 0.0f, 1.0f) * 128.0f) << 24 | 0x808080u;
            }
            const auto corner = [&](float x, float y) {
                bozo::render::Vertex vertex;
                vertex.x = kOriginX + x;
                vertex.y = kOriginY + y;
                vertex.rgba = colour;
                return vertex;
            };
            const float margin = 320.0f * (con::widescreen::extent() - 1.0f), left = -margin, right = 640.0f + margin;
            const bozo::render::Vertex quad[6] = {corner(left, 0), corner(right, 0), corner(left, 448),
                                                  corner(right, 0), corner(right, 448), corner(left, 448)};
            if (!inFrame) {
                bozo::render::Renderer::instance().drawOverlay(material, quad, 6u, nullptr);
                return;
            }
            static constexpr float kIdentity[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
            bozo::render::Vertex framed[6];
            for (size_t n = 0; n < 6; ++n) {
                framed[n] = quad[n];
                framed[n].x = (quad[n].x - kOriginX - 320.0f) * 2.0f;
                framed[n].y = quad[n].y - kOriginY - 224.0f;
            }
            bozo::render::Renderer::instance().draw(material, kIdentity, framed, 6u);
        }
        bool g_faded = false; // the screen's tint is in this frame's 3D already
        std::vector<Pending> g_shown; // the last frame's 2D outside its 3D, in drawing order
        uint32_t g_shownTint = 128;
    }

    namespace
    {
        bozo::render::Material materialOf(const Pending &pending)
        {
            bozo::render::Material material;
            material.blend = bozo::render::Material::Blend::Alpha;
            if (pending.texture) {
                material.tex0 = pending.texture->key;
                material.alphaTest = true;
                material.alphaRef = 1;
            } else {
                material.textured = false;
                material.directColour = true;
            }
            material.depthTest = false;
            material.depthWrite = false;
            material.clampU = material.clampV = true;
            return material;
        }

        // The GS multiplies a texel by colour / 0x80, so a colour past 0x80 brightens it (the mana bar's 0xac), where the
        // renderer takes none past 1.0: what is past it, to be added over the same triangles. Empty where nothing is.
        std::vector<bozo::render::Vertex> beyondWhole(const Pending &pending)
        {
            std::vector<bozo::render::Vertex> out;
            if (!pending.texture)
                return out;
            bool any = false;
            out = pending.vertices;
            for (auto &vertex : out) {
                uint32_t colour = vertex.rgba & 0xff000000u;
                for (uint32_t shift = 0; shift < 24; shift += 8) {
                    const uint32_t value = vertex.rgba >> shift & 0xffu;
                    colour |= (value > 0x80u ? value - 0x80u : 0u) << shift;
                }
                vertex.rgba = colour;
                any = any || (colour & 0x00ffffffu);
            }
            if (!any)
                out.clear();
            return out;
        }

        bozo::render::Material addedTo(bozo::render::Material material)
        {
            material.blend = bozo::render::Material::Blend::Additive;
            return material;
        }
    }

    namespace
    {
        void submitFramed(Pending &pending, uint32_t tint = 128)
        {
            static constexpr float kIdentity[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
            std::vector<bozo::render::Vertex> added = beyondWhole(pending);
            const auto place = [&](bozo::render::Vertex &vertex) {
                // The 3D frame's screen: 1280 x 448 around its middle.
                vertex.x = (vertex.x - kOriginX - 320.0f) * 2.0f;
                vertex.y = vertex.y - kOriginY - 224.0f;
                // As drawOverlay shows it, colour and opacity past 0x80 no stronger. directColour is read here and not there: a plain
                // triangle's colour whole.
                uint32_t colour = std::min(vertex.rgba >> 24, 0x80u) << 24;
                for (uint32_t shift = 0; shift < 24; shift += 8) {
                    const uint32_t value = std::min(vertex.rgba >> shift & 0xffu, 0x80u) * tint / 128u;
                    colour |= (pending.texture ? value : std::min(value * 2u, 0xffu)) << shift;
                }
                vertex.rgba = colour;
            };
            std::for_each(pending.vertices.begin(), pending.vertices.end(), place);
            std::for_each(added.begin(), added.end(), place);
            auto &renderer = bozo::render::Renderer::instance();
            renderer.draw(materialOf(pending), kIdentity, pending.vertices.data(), uint32_t(pending.vertices.size()), pending.texture);
            if (!added.empty())
                renderer.draw(addedTo(materialOf(pending)), kIdentity, added.data(), uint32_t(added.size()), pending.texture);
        }

        void submitLayers(const uint8_t *rdram, const R5900Context *ctx, bool background)
        {
            if (int32_t(gpWord(rdram, ctx, kDisplayBlank)) > 0)
                return;
            // Last queued, first drawn, and by layer, as in endFrame.
            std::vector<Pending *> order;
            for (auto pending = g_pending.rbegin(); pending != g_pending.rend(); ++pending)
                if (!background || pending->layer <= 0)
                    order.push_back(&*pending);
            if (!background)
                std::stable_sort(order.begin(), order.end(), [](const Pending *a, const Pending *b) { return a->layer < b->layer; });
            for (Pending *pending : order)
                submitFramed(*pending);
            std::erase_if(g_pending, [background](const Pending &pending) { return !background || pending.layer <= 0; });
        }
    }

    void submitBackground(const uint8_t *rdram, const R5900Context *ctx) { submitLayers(rdram, ctx, true); }
    void submitForeground(const uint8_t *rdram, const R5900Context *ctx)
    {
        submitLayers(rdram, ctx, false);
        fade(rdram, ctx, true);
        g_faded = true;
    }

    void submitShown(uint32_t weight)
    {
        for (Pending &pending : g_shown) {
            for (auto &vertex : pending.vertices)
                vertex.rgba = (vertex.rgba & 0x00ffffffu) | std::min(vertex.rgba >> 24, 0x80u) * weight / 128u << 24;
            submitFramed(pending, g_shownTint);
        }
        g_shown.clear();
    }

    uint32_t shownTint() { return g_shownTint; }

    void clearFrame() { g_pending.clear(); }

    void endFrame(const uint8_t *rdram, const R5900Context *ctx)
    {
        auto &renderer = bozo::render::Renderer::instance();
        g_shown.clear();
        g_shownTint = 128;
        if (!g_faded) {
            int32_t tint = 0;
            for (const int32_t offset : {kScreenRed, kScreenGreen, kScreenBlue})
                tint += int32_t(gpWord(rdram, ctx, offset));
            g_shownTint = uint32_t(std::clamp(tint / 3, 0, 128));
        }
        if (int32_t(gpWord(rdram, ctx, kDisplayBlank)) <= 0) {
            // drawAddToList puts a 2D packet at the front of its layer's list: last queued, first drawn.
            std::reverse(g_pending.begin(), g_pending.end());
            std::stable_sort(g_pending.begin(), g_pending.end(), [](const Pending &a, const Pending &b) { return a.layer < b.layer; });
            for (const Pending &pending : g_pending) {
                const bozo::render::Material material = materialOf(pending);
                renderer.drawOverlay(material, pending.vertices.data(), uint32_t(pending.vertices.size()), pending.texture);
                if (const auto added = beyondWhole(pending); !added.empty())
                    renderer.drawOverlay(addedTo(material), added.data(), uint32_t(added.size()), pending.texture);
            }
            g_shown = std::move(g_pending);
        }
        g_pending.clear();
        if (!g_faded)
            fade(rdram, ctx, false);
        g_faded = false;
        bozo::render::Screen screen;
        const float extent = con::widescreen::extent();
        screen.originX = kOriginX - 320.0f * (extent - 1.0f);
        screen.originY = kOriginY;
        screen.width = 640.0f * extent;
        screen.height = 448.0f;
        renderer.publishOverlay(screen);
    }

    std::shared_ptr<const bozo::render::Texture> texture(const uint8_t *rdram, const R5900Context *ctx, uint32_t address)
    {
        return lookUp(rdram, ctx, address);
    }

    void queue(int32_t layer, std::shared_ptr<const bozo::render::Texture> texture, std::vector<bozo::render::Vertex> triangles,
               const Clip &clip)
    {
        using bozo::render::Vertex;
        const auto mix = [](const Vertex &a, const Vertex &b, float t) {
            Vertex out = a;
            out.x = a.x + (b.x - a.x) * t;
            out.y = a.y + (b.y - a.y) * t;
            out.u = a.u + (b.u - a.u) * t;
            out.v = a.v + (b.v - a.v) * t;
            out.rgba = 0;
            for (uint32_t k = 0; k < 32; k += 8) {
                const float ca = float((a.rgba >> k) & 0xffu), cb = float((b.rgba >> k) & 0xffu);
                out.rgba |= uint32_t(std::lround(ca + (cb - ca) * t)) << k;
            }
            return out;
        };
        const auto cut = [&](std::vector<Vertex> &polygon, auto inside, auto crossing) {
            std::vector<Vertex> out;
            for (size_t i = 0; i < polygon.size(); ++i) {
                const Vertex &a = polygon[i], &b = polygon[(i + 1) % polygon.size()];
                if (inside(a))
                    out.push_back(a);
                if (inside(a) != inside(b))
                    out.push_back(mix(a, b, crossing(a, b)));
            }
            polygon = std::move(out);
        };
        std::vector<Vertex> kept;
        for (size_t t = 0; t + 2 < triangles.size(); t += 3) {
            std::vector<Vertex> polygon(triangles.begin() + std::ptrdiff_t(t), triangles.begin() + std::ptrdiff_t(t + 3));
            cut(polygon, [&](const Vertex &v) { return v.x >= clip.x0; }, [&](const Vertex &a, const Vertex &b) { return (clip.x0 - a.x) / (b.x - a.x); });
            cut(polygon, [&](const Vertex &v) { return v.x <= clip.x1; }, [&](const Vertex &a, const Vertex &b) { return (clip.x1 - a.x) / (b.x - a.x); });
            cut(polygon, [&](const Vertex &v) { return v.y >= clip.y0; }, [&](const Vertex &a, const Vertex &b) { return (clip.y0 - a.y) / (b.y - a.y); });
            cut(polygon, [&](const Vertex &v) { return v.y <= clip.y1; }, [&](const Vertex &a, const Vertex &b) { return (clip.y1 - a.y) / (b.y - a.y); });
            for (size_t i = 1; i + 1 < polygon.size(); ++i)
                for (const Vertex *v : {&polygon[0], &polygon[i], &polygon[i + 1]}) {
                    kept.push_back(*v);
                    kept.back().x += kOriginX;
                    kept.back().y += kOriginY;
                }
        }
        if (!kept.empty())
            g_pending.push_back({std::move(texture), layer, std::move(kept)});
    }

    void install(bozo::port::Registry &runtime)
    {
        runtime.registerFunction(kTextureDrawColor, &textureDrawColor);
        runtime.registerFunction(kFontPrint, &fontPrint);
        runtime.registerFunction(kFontScissor, &fontScissor);
        runtime.registerFunction(kFontStart, &fontStart);
        runtime.registerFunction(kFontEnd, &fontEnd);
        runtime.registerFunction(kTextureDrawSuperColor, &textureDrawSuperColor);
        runtime.registerFunction(kTextureDrawFloat, &textureDrawFloat);
        runtime.registerFunction(kRectangleDraw, &rectangleDraw);
    }

    void stateLoaded()
    {
        g_pending.clear();
        g_shown.clear();
        g_fontPending.clear();
        g_textures.clear();
        g_kept.clear();
    }
}
