#pragma once

#include <cstddef>
#include <cstdint>

#include <zerox_game_context.h>

#include "zerox_game_api.h"
#include "zerox_game_constants.h"

namespace ZeroXBridge { struct EngineFunctions; }

namespace ZeroXGame
{
    using namespace ZeroXBridge;

    extern "C" ZEROX_GAME_API void setEngineFunctions(const ZeroXBridge::EngineFunctions* engineFunctions);
    extern "C" ZEROX_GAME_API ZeroXBridge::GameContext initializeGame(GameAllocator* allocator, const ZeroXBridge::EngineFunctions* engineFunctions);
    extern "C" ZEROX_GAME_API bool loadLevel(const ZeroXBridge::GameContext* context, GameAllocator* allocator, usize index);
	extern "C" ZEROX_GAME_API void updateGame(GameAllocator* allocator, double deltaTime);
}
