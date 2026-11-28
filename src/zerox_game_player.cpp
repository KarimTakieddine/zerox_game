#include <zerox_input.h>

#include "zerox_game_animation.h"
#include "zerox_game_collider.h"
#include "zerox_game_globals.h"
#include "zerox_game_player.h"

namespace ZeroXGame
{
	void updatePlayer(Player* player, double deltaTime, const ZeroXBridge::Input* input, const Animation* animations)
	{
		if ((player->currentMovementState & MovementState::JUMPING) == MovementState::JUMPING)
		{
			if ((player->previousMovementState & MovementState::JUMPING) != MovementState::JUMPING)
			{
				globalEngineFunctions->playAudio(globalEngineFunctions->handle, 0);

				player->animationPlayer.timeBetweenFrames = 0.0625;
				player->animationPlayer.flags &= ~AnimationFlags::LOOP;
				playAnimation(player->gameEntity.renderEntity.material, player->animationPlayer, animations, true);
			}
		}
		else if ((player->currentMovementState & MovementState::LEFT) == MovementState::LEFT)
		{
			player->animationPlayer.flags &= ~AnimationFlags::FLIP_X;

			player->animationPlayer.timeBetweenFrames = 0.0625;
			playAnimation(player->gameEntity.renderEntity.material, player->animationPlayer, animations + 2, false);
		}
		else if ((player->currentMovementState & MovementState::RIGHT) == MovementState::RIGHT)
		{
			player->animationPlayer.flags |= AnimationFlags::FLIP_X;

			player->animationPlayer.timeBetweenFrames = 0.0625;
			playAnimation(player->gameEntity.renderEntity.material, player->animationPlayer, animations + 2, false);
		}
		else if ((player->currentMovementState & MovementState::NEUTRAL) == MovementState::NEUTRAL)
		{
			if ((player->previousMovementState & MovementState::NEUTRAL) != MovementState::NEUTRAL)
			{
				playAnimation(player->gameEntity.renderEntity.material, player->animationPlayer, animations + 3, true);
			}
			else
			{
				playAnimation(player->gameEntity.renderEntity.material, player->animationPlayer, animations + 4, false);
			}
		}

		if ((player->currentMovementState & MovementState::FALLING) == MovementState::FALLING)
		{
			if ((player->previousMovementState & MovementState::FALLING) != MovementState::FALLING)
			{
				player->animationPlayer.timeBetweenFrames = 0.0625;
				player->animationPlayer.flags &= ~AnimationFlags::LOOP;
				playAnimation(player->gameEntity.renderEntity.material, player->animationPlayer, animations + 1, false);
			}
		}

		updateAnimationPlayer(player->gameEntity.renderEntity.material, player->animationPlayer, deltaTime);

		player->previousMovementState = player->currentMovementState;
	}

	void fixedUpdatePlayer(Player* player, double deltaTime, const ZeroXBridge::Input* input)
	{
		// Horizontal velocity

		const float inputX = input->gamePad1.leftStickInput.x;

		if (inputX != 0.0f)
		{
			if ((player->currentMovementState & MovementState::JUMPING) == MovementState::JUMPING)
			{
				player->airLerpFactor += inputX * player->airAcceleration * static_cast<float>(deltaTime);
			}
			else
			{
				player->groundLerpFactor += inputX * player->groundAcceleration * static_cast<float>(deltaTime);
			}

			player->groundLerpFactor	= glm::clamp(player->groundLerpFactor, 0.0f, 1.0f);
			player->airLerpFactor		= glm::clamp(player->airLerpFactor, 0.0f, 1.0f);
		}
		else if ((player->currentMovementState & MovementState::JUMPING) != MovementState::JUMPING)
		{
			if (player->groundLerpFactor > 0.5f)
			{
				player->groundLerpFactor -= player->groundDecceleration * static_cast<float>(deltaTime);
				player->groundLerpFactor = glm::clamp(player->groundLerpFactor, 0.5f, 1.0f);
			}
			else
			{
				player->groundLerpFactor += player->groundDecceleration * static_cast<float>(deltaTime);
				player->groundLerpFactor = glm::clamp(player->groundLerpFactor, 0.0f, 0.5f);
			}
		}

		if ((player->currentMovementState & MovementState::JUMPING) == MovementState::JUMPING)
		{
			player->velocityX = -player->maxAirVelocityX * (1.0f - player->airLerpFactor) + player->maxAirVelocityX * player->airLerpFactor;
		}
		else
		{
			player->velocityX = -player->maxGroundVelocityX * (1.0f - player->groundLerpFactor) + player->maxGroundVelocityX * player->groundLerpFactor;
		}

		if (player->velocityX < 0.0f)
		{
			player->currentMovementState &= ~(MovementState::RIGHT | MovementState::NEUTRAL);
			player->currentMovementState |= MovementState::LEFT;
		}
		else if (player->velocityX > 0.0f)
		{
			player->currentMovementState &= ~(MovementState::LEFT | MovementState::NEUTRAL);
			player->currentMovementState |= MovementState::RIGHT;
		}
		else
		{
			player->currentMovementState &= ~(MovementState::LEFT | MovementState::RIGHT);
			player->currentMovementState |= MovementState::NEUTRAL;
		}

		// Vertical velocity

		constexpr float gravity{ -9.84f };

		float velocityY = 0.0f;

		if (ZeroXBridge::isButtonPressedThisFrame(input->gamePad1, ZeroXBridge::Button::BUTTON_A))
		{
			if ((player->currentMovementState & MovementState::JUMPING) != MovementState::JUMPING)
			{
				player->initialJumpVelocity		= 20.0f;
				player->jumpTimer				= 0.0f;
				player->currentMovementState	&= ~MovementState::FALLING;
				player->previousMovementState	&= ~MovementState::FALLING;
				player->currentMovementState	|= MovementState::JUMPING;
				player->airLerpFactor			= player->groundLerpFactor;
			}
		}

		if ((player->currentMovementState & MovementState::JUMPING) == MovementState::JUMPING)
		{
			player->jumpTimer			+= 8.0f * static_cast<float>(deltaTime);
			player->fallGravityFactor	= 1.0f;
		}

		velocityY = gravity * player->fallGravityFactor * player->jumpTimer + player->initialJumpVelocity;

		if (velocityY < 0.0f)
		{
			player->currentMovementState |= MovementState::FALLING;

			player->fallGravityFactor += glm::abs(gravity) * static_cast<float>(deltaTime);
		}

		velocityY = gravity * player->fallGravityFactor * player->jumpTimer + player->initialJumpVelocity;

		player->gameEntity.physicsState.currentPosition.x += player->velocityX * static_cast<float>(deltaTime);
		player->gameEntity.physicsState.currentPosition.y += velocityY * static_cast<float>(deltaTime);
	}

	void onCollisionEnter(Player* player, const Collider2D& collider)
	{
		if (collider.normal.y > 0.0f)
		{
			if ((player->currentMovementState & MovementState::JUMPING) == MovementState::JUMPING)
			{
				player->groundLerpFactor = player->airLerpFactor;
			}

			player->currentMovementState	&= ~(MovementState::FALLING|MovementState::JUMPING);
			player->initialJumpVelocity		= 0.0f;
			player->jumpTimer				= 0.0f;
		}
	}

	void onCollisionExit(Player* player, const Collider2D& collider)
	{
		
	}
}