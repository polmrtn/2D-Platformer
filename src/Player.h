#pragma once

#include "Entity.h"
#include <SDL3/SDL.h>
#include <box2d/box2d.h>
#include "Animation.h"

struct SDL_Texture;

class Player : public Entity
{
public:

	Player();

	virtual ~Player();

	bool Awake();

	bool Start();

	bool Update(float dt);

	bool Draw();

	bool CleanUp();

	void PlayerInput();

	void PlayerAnimation();
	

	// L08: TODO 6: Define OnCollision function for the player.
	void OnCollision(PhysBody* physA, PhysBody* physB);
	void OnSensorBegin(b2ShapeId sensor, PhysBody* other) override;
	void OnSensorEnd(b2ShapeId sensor, PhysBody* other) override;

public:

	// Declare player parameters
	float speed = 2.0f;
	float jumpSpeed = 3.0f;

	SDL_Texture* texture;
	int texW, texH;
	bool isGrounded;
	bool isMoving;
	// L08: TODO 5: Add physics to the player - declare a Physics body
	PhysBody* pbody = nullptr;
	b2ShapeId feetSensor;
	


private:
	b2Vec2 velocity;
	// Audio fx
	int pickCoinFxId;
	bool isReversed;
	// L10: TODO 5: Player's animation clips, loaded from a TSX in Start()
	AnimationSet anims;
};
