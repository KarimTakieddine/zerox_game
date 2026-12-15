#pragma once

#include <glm/vec2.hpp>

#include <zerox_render_entity.h>

namespace ZeroXGame
{
    struct alignas(16) PhysicsState
    {
        glm::vec2 lastPosition      { 0.0f, 0.0f };
        glm::vec2 currentPosition   { 0.0f, 0.0f };
    };

    struct alignas(16) GameEntity
    {
        ZeroXBridge::RenderEntity2D renderEntity;
        PhysicsState physicsState;
    };
}
