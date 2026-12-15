#pragma once

#include "zerox_obstacle_types.h"

namespace ZeroXGame
{
	struct PhysicsState;

	void updateObstacle(Obstacle* obstacle, double deltaTime);
	void updateMovingPlatform(MovingPlatform* movingPlatform, double deltaTime);

	void fixedUpdateObstacle(Obstacle* obstacle, double deltaTime);
	void fixedUpdateMovingPlatform(MovingPlatform* movingPlatform, const PhysicsState* playerState, double deltaTime);
}
