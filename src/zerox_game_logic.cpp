#include <algorithm>

#include "zerox_game_animation.h"
#include "zerox_game_logic.h"
#include "zerox_game_obstacle.h"
#include "zerox_game_player.h"
#include "zerox_game_transform.h"

namespace
{
	void savePhysicsState(ZeroXGame::PhysicsState& state)
	{
		state.lastPosition = state.currentPosition;
	}

	void lerpPhysicsState(ZeroXGame::PhysicsState& state, ZeroXBridge::Transform2D& transform, float alpha)
	{
		const glm::vec2 lerpPosition =
			state.lastPosition * (1.0f - alpha) +
			state.currentPosition * alpha;

		transform.translation = state.lastPosition * (1.0f - alpha) + state.currentPosition * alpha;
	}

	struct AABB
	{
		glm::vec2 topLeft		{ 0.0f, 0.0f };
		glm::vec2 topRight		{ 0.0f, 0.0f };
		glm::vec2 bottomRight	{ 0.0f, 0.0f };
		glm::vec2 bottomLeft	{ 0.0f, 0.0f };
	};

	constexpr AABB getAABB(ZeroXGame::PhysicsState& state, const ZeroXGame::Collider2D& collider)
	{
		const glm::vec2& colliderSize = collider.size;

		const float halfWidth	= colliderSize.x * 0.5f;
		const float halfHeight	= colliderSize.y * 0.5f;

		const glm::vec2& center = state.currentPosition + collider.offset;

		return {
			.topLeft		= center + glm::vec2{ -halfWidth, halfHeight },
			.topRight		= center + glm::vec2{ halfWidth, halfHeight },
			.bottomRight	= center + glm::vec2{ halfWidth, -halfHeight },
			.bottomLeft		= center + glm::vec2{ -halfWidth, -halfHeight }
		};
	}

	struct AxisProjections
	{
		float topLeft		{ 0.0f };
		float topRight		{ 0.0f };
		float bottomRight	{ 0.0f };
		float bottomLeft	{ 0.0f };
	};

	constexpr AxisProjections getAxisProjections(const AABB& aabb, const glm::vec2& axis)
	{
		return {
			.topLeft		= glm::dot(aabb.topLeft, axis),
			.topRight		= glm::dot(aabb.topRight, axis),
			.bottomRight	= glm::dot(aabb.bottomLeft, axis),
			.bottomLeft		= glm::dot(aabb.bottomRight, axis)
		};
	}

	struct AxisShadow
	{
		float min;
		float max;
	};

	constexpr AxisShadow getAxisShadow(const AxisProjections& projections)
	{
		const float projectionList[4] = {
			projections.topLeft,
			projections.topRight,
			projections.bottomRight,
			projections.bottomLeft
		};

		auto beginIt	= std::begin(projectionList);
		auto endIt		= std::end(projectionList);

		return {
			*std::min_element(beginIt, endIt),
			*std::max_element(beginIt, endIt)
		};
	}

	constexpr bool resolveCollisions(ZeroXGame::PhysicsState& lhsState, ZeroXGame::PhysicsState& rhsState, const ZeroXGame::Collider2D& lhs, const ZeroXGame::Collider2D& rhs)
	{
		AABB lhsAABB = getAABB(lhsState, lhs);
		AABB rhsAABB = getAABB(rhsState, rhs);

		constexpr size_t axisCount{ 2 };

		const glm::vec2 axes[axisCount] = {
			{ 1.0f, 0.0f },
			{ 0.0f, 1.0f }
		};

		bool colliding{ true };

		float overlaps[axisCount << 1](0.0f);
		size_t overlapIndex{ 0 };

		for (size_t i = 0; i < axisCount; ++i)
		{
			const glm::vec2 axis = axes[i];

			const AxisProjections lhsProjections = getAxisProjections(lhsAABB, axis);
			const AxisProjections rhsProjections = getAxisProjections(rhsAABB, axis);

			const AxisShadow lhsShadow = getAxisShadow(lhsProjections);
			const AxisShadow rhsShadow = getAxisShadow(rhsProjections);

			if (lhsShadow.min > rhsShadow.max || lhsShadow.max < rhsShadow.min)
			{
				colliding = false;
				break;
			}

			overlaps[overlapIndex++] = glm::abs(lhsShadow.max - rhsShadow.min);
			overlaps[overlapIndex++] = glm::abs(rhsShadow.max - lhsShadow.min);
		}

		if (colliding)
		{
			lhsState.currentPosition +=
				*std::min_element(std::begin(overlaps), std::end(overlaps)) * rhs.normal;
		}

		return colliding;
	}
}

namespace ZeroXGame
{
	void update(const LevelView* level, double deltaTime, const ZeroXBridge::Input* input, const Animation* animations)
	{
		const auto& backgrounds		= level->backgrounds;
		const auto& movingPlatforms = level->movingPlatforms;
		const auto& skulls			= level->skulls;
		const auto& mounsList		= level->mounsList;
		const auto& players			= level->players;
		
		for (size_t i = 0; i < backgrounds.size(); ++i)
		{
			updateBackground(backgrounds.data() + i, deltaTime);
		}

		for (size_t i = 0; i < movingPlatforms.size(); ++i)
		{
			updateMovingPlatform(movingPlatforms.data() + i, deltaTime);
		}

		// TODO(Karim): Update more stuff

		for (size_t i = 0; i < players.size(); ++i)
		{
			updatePlayer(players.data() + i, deltaTime, input, animations);
		}
	}

	void fixedUpdate(const LevelView* level, double deltaTime, const ZeroXBridge::Input* input)
	{
		const auto& obstacles		= level->obstacles;
		const auto& movingPlatforms = level->movingPlatforms;
		const auto& skulls			= level->skulls;
		const auto& mounsList		= level->mounsList;
		const auto& players			= level->players;

		for (size_t i = 0; i < obstacles.size(); ++i)
		{
			auto* obstacle = obstacles.data() + i;

			::savePhysicsState(obstacle->gameEntity.physicsState);
			/*fixedUpdateObstacle(obstacle, deltaTime);*/
		}

		for (size_t i = 0; i < skulls.size(); ++i)
		{
			auto* skull = skulls.data() + i;

			::savePhysicsState(skull->gameEntity.physicsState);
			/*fixedUpdateEnemy(enemy, deltaTime);*/
		}

		for (size_t i = 0; i < mounsList.size(); ++i)
		{
			auto* mouns = mounsList.data() + i;

			::savePhysicsState(mouns->gameEntity.physicsState);
			/*fixedUpdateEnemy(enemy, deltaTime);*/
		}

		for (size_t i = 0; i < players.size(); ++i)
		{
			auto* player = players.data() + i;

			::savePhysicsState(player->gameEntity.physicsState);
			fixedUpdatePlayer(player, deltaTime, input);

			for (size_t i = 0; i < movingPlatforms.size(); ++i)
			{
				auto* movingPlatform = movingPlatforms.data() + i;

				::savePhysicsState(movingPlatform->obstacle.gameEntity.physicsState);
				fixedUpdateMovingPlatform(movingPlatform, &player->gameEntity.physicsState, deltaTime);
			}

			const Collider2D& playerCollider = player->collider;

			// TODO(Karim): Also moving platforms

			for (size_t j = 0; j < obstacles.size(); ++j)
			{
				auto* obstacle = obstacles.data() + j;

				const Collider2D& obstacleCollider = obstacle->collider;

				if (::resolveCollisions(
					player->gameEntity.physicsState,
					obstacle->gameEntity.physicsState,
					playerCollider,
					obstacleCollider))
				{
					onCollisionEnter(player, obstacleCollider);
				}
				else
				{
					onCollisionExit(player, obstacleCollider);
				}
			}

			for (size_t j = 0; j < movingPlatforms.size(); ++j)
			{
				auto* movingPlaform = movingPlatforms.data() + j;

				const Collider2D& movingPlatformCollider = movingPlaform->obstacle.collider;

				if (::resolveCollisions(
					player->gameEntity.physicsState,
					movingPlaform->obstacle.gameEntity.physicsState,
					playerCollider,
					movingPlatformCollider))
				{
					onCollisionEnter(player, movingPlatformCollider);
				}
				else
				{
					onCollisionExit(player, movingPlatformCollider);
				}
			}
		}
	}

	void lerpPhysics(const LevelView* level, float alpha)
	{
		const auto& obstacles		= level->obstacles;
		const auto& movingPlatforms = level->movingPlatforms;
		const auto& skulls			= level->skulls;
		const auto& mounsList		= level->mounsList;
		const auto& players			= level->players;

		for (size_t i = 0; i < obstacles.size(); ++i)
		{
			auto* obstacle = obstacles.data() + i;

			lerpPhysicsState(
				obstacle->gameEntity.physicsState,
				obstacle->gameEntity.renderEntity.transform,
				alpha);
		}

		for (size_t i = 0; i < movingPlatforms.size(); ++i)
		{
			auto* movingPlatform = movingPlatforms.data() + i;

			lerpPhysicsState(
				movingPlatform->obstacle.gameEntity.physicsState,
				movingPlatform->obstacle.gameEntity.renderEntity.transform,
				alpha);
		}

		for (size_t i = 0; i < skulls.size(); ++i)
		{
			auto* skull = skulls.data() + i;

			lerpPhysicsState(
				skull->gameEntity.physicsState,
				skull->gameEntity.renderEntity.transform,
				alpha);
		}

		for (size_t i = 0; i < mounsList.size(); ++i)
		{
			auto* mouns = mounsList.data() + i;

			lerpPhysicsState(
				mouns->gameEntity.physicsState,
				mouns->gameEntity.renderEntity.transform,
				alpha);
		}

		for (size_t i = 0; i < players.size(); ++i)
		{
			auto* player = players.data() + i;

			lerpPhysicsState(
				player->gameEntity.physicsState,
				player->gameEntity.renderEntity.transform,
				alpha);
		}
	}

	void step(const LiveMemoryView& memory, const ZeroXBridge::Input* input, const Animation* animations, double deltaTime, double fixedDeltaTime, double* physicsAccumulator)
	{
		assert(fixedDeltaTime != 0.0);

		const LevelView* liveLevel = memory.level.data();

		*physicsAccumulator += deltaTime;

		auto& accumulator = *physicsAccumulator;
		while (accumulator >= fixedDeltaTime)
		{
			fixedUpdate(liveLevel, fixedDeltaTime, input);

			accumulator -= fixedDeltaTime;
		}

		lerpPhysics(liveLevel, static_cast<float>(accumulator / fixedDeltaTime));

		const auto& colliderEntities = memory.colliderEntities;
		for (size_t i = 0; i < colliderEntities.size(); ++i)
		{
			Collider2DEntity* collider = colliderEntities.data() + i;

			collider->gameEntity.renderEntity.transform = *collider->target;
		}

		update(liveLevel, deltaTime, input, animations);
	}
}