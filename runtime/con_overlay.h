#pragma once

#include "bozo/port.h"
#include "bozo/render/renderer.h"

#include <cstdint>
#include <memory>
#include <vector>

namespace con::overlay
{
    // Screen pixels of the 640x448 2D screen, as the game's 2D calls give them.
    struct Clip
    {
        float x0 = 0.0f, y0 = 0.0f, x1 = 640.0f, y1 = 448.0f;
    };

    void install(bozo::port::Registry &runtime);
    // Layer 0's 2D, drawn into the open 3D frame: the game draws it before its models (the inventory's arch behind the
    // character). Without a 3D frame it stays in the overlay.
    void submitBackground(const uint8_t *rdram, const R5900Context *ctx);
    // The rest of the 2D drawn into the open 3D frame, over it: for a frame the next ones blend with.
    void submitForeground(const uint8_t *rdram, const R5900Context *ctx);
    // The 2D the last frame had over its 3D, drawn into the open 3D frame over that picture at this weight of 128.
    void submitShown(uint32_t weight);
    // The screen's tint over the last frame, of 128, where it was not in its 3D (128 there, and for a flash).
    uint32_t shownTint();
    // Just before the 3D frame it goes over is published: the window then never shows one without the other.
    void endFrame(const uint8_t *rdram, const R5900Context *ctx);
    // What was queued for this frame is not shown (drawListClear).
    void clearFrame();
    // A game texture (its in-memory lump) decoded for the renderer, cached by its contents.
    std::shared_ptr<const bozo::render::Texture> texture(const uint8_t *rdram, const R5900Context *ctx, uint32_t address);
    // Triangles in screen pixels, drawn in the 2D list's layer order, clipped to the rectangle.
    void queue(int32_t layer, std::shared_ptr<const bozo::render::Texture> texture, std::vector<bozo::render::Vertex> triangles,
               const Clip &clip);
    void stateLoaded();
}
