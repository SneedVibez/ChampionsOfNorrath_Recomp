#pragma once

#include "bozo/port.h"
#include "bozo/render/texture.h"

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace con::world
{
    void setDiscImage(const std::string &path);
    // Whether a piece of the level has been drawn this frame.
    bool levelQueued();
    // How far along the way from one point to another a floor or ceiling of the level drawn this frame is first met, as a
    // part of it: 1 and up is not at all. Those met before `skip` do not count, nor do walls.
    float firstFloor(const std::array<float, 3> &from, const std::array<float, 3> &to, float skip);
    // A part of the view: a rectangle on the screen (GS pixels from its middle), between two distances from the camera.
    struct Part
    {
        float left = 0.0f, top = 0.0f, right = 0.0f, bottom = 0.0f, nearest = 0.0f, farthest = 0.0f;
    };
    // The level's own solid surfaces drawn this frame that may reach into a part of the view, projected.
    struct Projected
    {
        std::array<std::array<float, 3>, 3> corners;
        Part bounds;
    };
    std::vector<Projected> surfacesNear(const std::array<float, 16> &viewProjection, const Part &part);
    // Whether any of them stands in that part of the view and before a point (projected: x and y by its distance, and the
    // distance): one that has the point on its far side. The floor a fire stands on does not.
    bool anyReaches(const std::vector<Projected> &surfaces, const Part &part, const std::array<float, 3> &point);
    void drawChunk(const uint8_t *rdram, const R5900Context *ctx);
    void drawModel(const uint8_t *rdram, const R5900Context *ctx);
    void drawWater(const uint8_t *rdram, const R5900Context *ctx);
    void endFrame(const uint8_t *rdram, const R5900Context *ctx, uint32_t clearColour);
    // What was queued for this frame is not shown (drawListClear).
    void clearFrame();
    std::shared_ptr<const bozo::render::Texture> environment(const uint8_t *rdram, uint32_t gp);
    void stateLoaded();
}
