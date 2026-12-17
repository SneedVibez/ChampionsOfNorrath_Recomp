#pragma once

#include "bozo/port.h"
#include "bozo/render/texture.h"

#include <cstdint>
#include <memory>
#include <string>

namespace con::world
{
    void setDiscImage(const std::string &path);
    // Whether a piece of the level has been drawn this frame.
    bool levelQueued();
    void drawChunk(const uint8_t *rdram, const R5900Context *ctx);
    void drawModel(const uint8_t *rdram, const R5900Context *ctx);
    void drawWater(const uint8_t *rdram, const R5900Context *ctx);
    void endFrame(const uint8_t *rdram, const R5900Context *ctx, uint32_t clearColour);
    // What was queued for this frame is not shown (drawListClear).
    void clearFrame();
    std::shared_ptr<const bozo::render::Texture> environment(const uint8_t *rdram, uint32_t gp);
    void stateLoaded();
}
