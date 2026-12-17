// CoN's hardware-only output instructions: no consumer exists natively, so they are replaced before they reach MMIO.
#include "con_characters.h"
#include "con_cheats.h"
#include "con_guest_call.h"
#include "con_overlay.h"
#include "con_particles.h"
#include "con_shadows.h"
#include "con_widescreen.h"
#include "con_world.h"

#include "bozo/app/frame_pacer.h"
#include "bozo/context.h"
#include "bozo/ee/kernel.h"
#include "bozo/port.h"
#include "bozo/state.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>

namespace con::graphics
{
    namespace
    {
        // bozo:native kHardwareOutput
        constexpr uint32_t kHardwareOutput[] = {
            // drawInit, drawRestoreInterrupts: GS IMR and GIF_MODE.
            0x0015f914u, 0x0015f918u, 0x0015fa30u, 0x0015fa34u,
            // engineInit: T1_MODE (an hblank line counter only movies read).
            0x00190874u,
            // modelDrawShadow after its light loop: the shadows drawn natively, the packet load kept.
            0x0016ab70u,
            // drawWaterPatch once its packet is built: the tile drawn natively, the splash code after it kept.
            0x00179010u,
            // drawTrails once its lightning bolts are moved: the trails drawn natively, the packet load kept.
            0x00185424u,
            // drawWorldPolyset's geometry path, drawn natively (the function then exits, $5 = 0 being no texture cell).
            0x00179c00u,
            // drawWorldObject once its model's entries are found: the model drawn natively, the load kept.
            0x001793b8u,
            // modelDraw once the pose is built: the model skinned and drawn natively, the store kept.
            0x0016b21cu,
            // modelDrawEffect once its matrix is biased: the glow drawn natively with ambient light, the move kept.
            0x0016bc34u,
            // modelDrawAttachment before its setup: the part drawn natively with its parent's pose, the move kept.
            0x0016c0acu,
            // Native presentation owns the display: engineInit's and vblankHandler's PMODE, DISPFB, DISPLAY, SMODE2.
            0x001902d4u, 0x00190480u, 0x0019058cu, 0x00190640u, 0x0019064cu, 0x0019069cu, 0x001906a4u, 0x001906acu,
            0x001906b4u,
            0x0018e4b4u, 0x0018e4c8u, 0x0018e5b4u, 0x0018e604u, 0x0018e608u, 0x0018e60cu, 0x0018e610u, 0x0018e628u,
            0x0018e648u,
            // engineInit, drawInit, drawRestoreInterrupts: the GIF, VIF0 and VIF1 channels' interrupt bit (CHCR TIE).
            0x001907e4u, 0x001907f8u, 0x00190800u, 0x00190810u, 0x00190820u, 0x00190830u,
            0x0015f7a4u, 0x0015f7b4u, 0x0015f7c4u, 0x0015f7d4u, 0x0015f7e4u, 0x0015f7f8u,
            0x0015f940u, 0x0015f958u, 0x0015f968u, 0x0015f978u, 0x0015f988u, 0x0015f99cu,
            // lightVU0StoppedProcessing: the VU1 microcode's light constants (native draws read the game's light state).
            0x0013cebcu, 0x0013ced8u, 0x0013cedcu, 0x0013cee0u, 0x0013cee4u, 0x0013cee8u, 0x0013ceecu, 0x0013cef0u,
            0x0013cf00u,
            // reloadDMA: the frame's VIF1/GIF transfer kick; its two channel polls read an idle channel.
            0x0015eda0u, 0x0015efe4u, 0x0015f068u, 0x0015f244u, 0x0015f25cu, 0x0015f3b8u, 0x0015f3d8u, 0x0015f43cu,
            0x0015f458u, 0x0015f600u, 0x0015f61cu,
            // Loading screens, movies and the engine raster's display registers.
            0x0106c034u, 0x0106c158u, 0x0106c160u, 0x0106c164u, 0x0106c168u, 0x0106c16cu, 0x0106c170u,
            0x010b5c90u, 0x010b5c94u, 0x010b5c98u,
            0x01100770u, 0x01100cc0u, 0x01100d08u, 0x01100d2cu, 0x01100d78u,
            0x0110a580u, 0x0110ab34u, 0x0110ab88u, 0x0110ab8cu, 0x0110abc0u, 0x0110abc4u, 0x0110abc8u, 0x01112e18u,
            // putBlock: the scratchpad address of its decode-cache copy, which no native code reads.
            0x0016f750u, 0x0016f764u,
            // vblankHandler's CSR reads: the field parity comes from the native frame clock.
            0x0018e4e0u, 0x0018e658u,
        };

        constexpr auto kSorted = [] {
            auto sites = std::to_array(kHardwareOutput);
            std::sort(sites.begin(), sites.end());
            return sites;
        }();

        constexpr std::array<uint32_t, 9> kChcrReads = {0x0015f7a4u, 0x0015f7c4u, 0x0015f7e4u, 0x0015f940u, 0x0015f968u,
                                                        0x0015f988u, 0x001907e4u, 0x00190800u, 0x00190820u};

        bool instruction(uint8_t *ram, R5900Context *ctx, Runtime *rt, uint32_t pc)
        {
            if (!std::binary_search(kSorted.begin(), kSorted.end(), pc))
                return false;
            if (pc == 0x0018e4e0u || pc == 0x0018e658u)
                setRegU64(ctx, 3, (bozo::port::vblankCount(rt) & 1u) << 13);
            else if (std::binary_search(kChcrReads.begin(), kChcrReads.end(), pc))
                setRegU64(ctx, 3, 0);
            else if (pc == 0x0015efe4u || pc == 0x0015f068u)
                setRegU64(ctx, 2, 0);
            else if (pc == 0x0016c0acu) {
                con::characters::drawAttachment(ram, ctx);
                setRegU64(ctx, 4, getRegU64(ctx, 29));
            }
            else if (pc == 0x0016bc34u) {
                con::characters::drawEffect(ram, ctx);
                setRegU64(ctx, 2, int64_t(int32_t(getRegU32(ctx, 24) + 4u)));
            }
            else if (pc == 0x0016b21cu) {
                con::characters::draw(ram, ctx);
                const uint32_t value = getRegU32(ctx, 10);
                std::memcpy(ram + ((getRegU32(ctx, 29) + 0x64u) & 0x1ffffffu), &value, 4);
            }
            else if (pc == 0x001793b8u) {
                con::world::drawModel(ram, ctx);
                uint32_t frame;
                std::memcpy(&frame, ram + ((getRegU32(ctx, 28) - 0x3528u) & 0x1ffffffu), 4);
                setRegU64(ctx, 2, int64_t(int32_t(frame)));
            }
            else if (pc == 0x0016ab70u) {
                con::shadows::draw(ram, ctx);
                uint32_t packet;
                std::memcpy(&packet, ram + ((getRegU32(ctx, 29) + 0x90u) & 0x1ffffffu), 4);
                setRegU64(ctx, 3, int64_t(int32_t(packet)));
            }
            else if (pc == 0x00179010u) {
                con::world::drawWater(ram, ctx);
                uint32_t packet;
                std::memcpy(&packet, ram + ((getRegU32(ctx, 28) - 0x3528u) & 0x1ffffffu), 4);
                setRegU64(ctx, 4, int64_t(int32_t(packet)));
            }
            else if (pc == 0x00185424u) {
                con::particles::drawTrails(ram, ctx);
                uint32_t packet;
                std::memcpy(&packet, ram + ((getRegU32(ctx, 28) - 0x3528u) & 0x1ffffffu), 4);
                setRegU64(ctx, 3, int64_t(int32_t(packet)));
            }
            else if (pc == 0x00179c00u) {
                con::world::drawChunk(ram, ctx);
                setRegU64(ctx, 5, 0);
            }
            else if (pc == 0x0016f764u)
                setRegU64(ctx, 5, 0);
            return true;
        }

        constexpr uint32_t kDrawWaitFinished = 0x0015faa0u, kDrawListClear = 0x0015fa40u, kClearColour = 0x1374u;

        // The colour the game's loop (gameLoop, 0x2cf048) starts a frame on: the level's fog, or black while the inventory is
        // open and in the two other modes it has flags for.
        constexpr uint32_t kInventoryOpen = 0x3aabu, kBlackModes[] = {0x1370u, 0x136cu};
        constexpr uint32_t kDisplayBlank = 0x35e4u; // frames the display stays off for

        uint32_t frameColour(const uint8_t *rdram, const R5900Context *ctx)
        {
            const uint32_t gp = getRegU32(ctx, 28);
            const auto word = [&](uint32_t offset) {
                uint32_t value;
                std::memcpy(&value, rdram + ((gp - offset) & 0x1ffffffu), 4);
                return value;
            };
            if (int32_t(word(kDisplayBlank)) > 0 || rdram[(gp - kInventoryOpen) & 0x1ffffffu] || word(kBlackModes[0]) || word(kBlackModes[1]))
                return 0x80000000u;
            return word(kClearColour);
        }

        bozo::app::FramePacer g_pacer;
        uint64_t g_frameEndCycle = 0;
        int64_t g_clockDebt = 0; // the EE clock's lead over real time in cycles (negative: its lag)

        // The field the game's vblank waits last is the one the frames are held to: the display's when it is NTSC's
        // (59.94 Hz), 1/60 s otherwise. NTSC's field with frames of 1/60 s accounted 0.1 % more than every frame took:
        // 48,048 samples a second made for 48,000 played, the surplus squeezed out of some frames and not others.
        void matchField(Runtime *rt)
        {
            const uint32_t displayUs = bozo::app::FramePacer::displayPeriodUs().load(std::memory_order_relaxed);
            const bool ntsc = displayUs >= 16675u && displayUs <= 16700u;
            const uint32_t numerator = ntsc ? 60000u : 60u, denominator = ntsc ? 1001u : 1u;
            auto &kernel = bozo::port::kernel(rt);
            if (kernel.field() != bozo::port::kEeClockHz * denominator / numerator)
                kernel.fieldRate(numerator, denominator);
        }

        // The EE clock held to real time in whole fields: a lag shorter than a field is kept until it is one. Charged
        // as it came, it left every later frame starting that far into its field, and one starting near the end of it
        // missed its vblank and took two. A lead (waits longer than the frame) is repaid out of the next lag.
        void holdToRealTime(R5900Context *ctx, Runtime *rt)
        {
            g_pacer.setCap(60u);
            g_pacer.setPaced(true);
            const auto real = static_cast<int64_t>(g_pacer.frameEnd() * static_cast<double>(bozo::port::kEeClockHz));
            matchField(rt);
            const auto field = static_cast<int64_t>(bozo::port::kernel(rt).field());
            const auto accounted = static_cast<int64_t>(bozo::port::now(rt) - g_frameEndCycle);
            g_clockDebt = std::min(g_clockDebt + accounted - real, 2 * field);
            if (g_clockDebt <= -field)
            {
                const int64_t charge = -g_clockDebt / field * field;
                g_clockDebt += charge;
                bozo::port::accountCycles(rt, ctx, static_cast<uint64_t>(charge));
            }
        }

        void drawWaitFinished(uint8_t *rdram, R5900Context *ctx, Runtime *rt)
        {
            if (bozo::port::realTime(rt))
                holdToRealTime(ctx, rt);
            const uint32_t clearColour = frameColour(rdram, ctx);
            con::cheats::frame(rdram, ctx, rt);
            con::guestcall::frame(rdram, ctx, rt);
            con::widescreen::frame(rdram, ctx, rt);
            con::world::endFrame(rdram, ctx, clearColour);
            bozo::port::frameEnd(rt, ctx);
            g_frameEndCycle = bozo::port::now(rt);
            ctx->pc = getRegU32(ctx, 31);
        }

        // drawListClear: the eight draw lists being built are emptied, so what was drawn this frame is not shown. The game's
        // loop does it for the frames the world's textures are read back in (after the inventory closes, as a level starts).
        void drawListClear(uint8_t *rdram, R5900Context *ctx, Runtime *)
        {
            constexpr uint32_t kRam = 0x1ffffffu, kLists = 0x00604200u, kEnds = 0x00614200u, kCount = 8u;
            const uint32_t gp = getRegU32(ctx, 28);
            const auto store = [&](uint32_t address, uint32_t value) { std::memcpy(rdram + (address & kRam), &value, 4); };
            uint32_t building;
            std::memcpy(&building, rdram + ((gp - 0x3afcu) & kRam), 4);
            for (uint32_t list = 0; list < kCount; ++list) {
                const uint32_t packet = kLists + (((building << 11) + list) << 4);
                store(kEnds + (building << 5) + list * 4u, packet);
                store(packet + 0xcu, 0u);
            }
            store(gp - 0x110cu, kCount);
            con::world::clearFrame();
            con::overlay::clearFrame();
            ctx->pc = getRegU32(ctx, 31);
        }
    }

    void install(bozo::port::Registry &runtime)
    {
        runtime.nativeGraphics(&instruction);
        runtime.registerFunction(kDrawWaitFinished, &drawWaitFinished);
        runtime.registerFunction(kDrawListClear, &drawListClear);
    }

    void state(bozo::state::Archive &a) { bozo::state::fields(a, g_frameEndCycle, g_clockDebt); }
}
