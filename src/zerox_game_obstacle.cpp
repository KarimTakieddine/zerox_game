#include <algorithm>

#include "zerox_game_entity.h"
#include "zerox_game_obstacle.h"
#include "zerox_game_transform.h"

namespace ZeroXGame
{
	void updateObstacle(Obstacle* obstacle, double deltaTime)
	{

	}

	void updateMovingPlatform(MovingPlatform* movingPlatform, double deltaTime)
	{
		movingPlatform->timer += static_cast<float>(deltaTime);
	}

	void fixedUpdateObstacle(Obstacle* obstacle, double deltaTime)
	{

	}

	void fixedUpdateMovingPlatform(MovingPlatform* movingPlatform, const PhysicsState* playerState, double deltaTime)
	{
		if (movingPlatform->switchTime > 0.0f && movingPlatform->timer >= movingPlatform->switchTime)
		{
			movingPlatform->velocity	= -movingPlatform->velocity;
			movingPlatform->timer		= 0;
		}

		glm::vec2& currentPosition = movingPlatform->obstacle.gameEntity.physicsState.currentPosition;
		
		currentPosition += movingPlatform->velocity * static_cast<float>(deltaTime);

		const glm::vec2 directionToPlayer = glm::normalize(playerState->currentPosition - currentPosition);

		const glm::vec2 normals[4] = {
			{ -1.0f, 0.0f },
			{ 1.0f, 0.0f },
			{ 0.0f, 1.0f },
			{ 0.0f, -1.0f }
		};

		const float projections[4] = {
			glm::dot(directionToPlayer, normals[0]),
			glm::dot(directionToPlayer, normals[1]),
			glm::dot(directionToPlayer, normals[2]),
			glm::dot(directionToPlayer, normals[3])
		};

		const float maxProjection = *std::max_element(std::begin(projections), std::end(projections));

		if (maxProjection == projections[0])
		{
			movingPlatform->obstacle.collider.normal = normals[0];
		}
		else if (maxProjection == projections[1])
		{
			movingPlatform->obstacle.collider.normal = normals[1];
		}
		else if (maxProjection == projections[2])
		{
			movingPlatform->obstacle.collider.normal = normals[2];
		}
		else if (maxProjection == projections[3])
		{
			movingPlatform->obstacle.collider.normal = normals[3];
		}
	}
}