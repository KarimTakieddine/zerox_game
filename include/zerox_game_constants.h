#pragma once

#include <bump_allocator.hpp>

#include <zerox_memory_header.hpp>

namespace ZeroXGame
{
	inline constexpr size_t GAME_MEMORY_ALIGNMENT = 16;
	
	using GameAllocator = BumpAllocator<GAME_MEMORY_ALIGNMENT>;

	using ZeroXBridge::MemoryType;

	enum class GameMemoryType : uint64_t
	{
		UNKNOWN				= MemoryType::UNKNOWN,
		LEVEL				= MemoryType::IMPLEMENTATION_DEFINED_0,
		BACKGROUND			= MemoryType::IMPLEMENTATION_DEFINED_1,
		OBSTACLE			= MemoryType::IMPLEMENTATION_DEFINED_2,
		MOVING_PLATFORM		= MemoryType::IMPLEMENTATION_DEFINED_3,
		PLAYER				= MemoryType::IMPLEMENTATION_DEFINED_4,
		SKULL				= MemoryType::IMPLEMENTATION_DEFINED_5,
		MOUNS				= MemoryType::IMPLEMENTATION_DEFINED_6,
		ANIMATION			= MemoryType::IMPLEMENTATION_DEFINED_7,
		ANIMATION_FRAME		= MemoryType::IMPLEMENTATION_DEFINED_8,
		COLLIDER_ENTITY		= MemoryType::IMPLEMENTATION_DEFINED_9,
		LAST				= COLLIDER_ENTITY
	};
}
