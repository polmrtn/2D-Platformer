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

	void Load();

	bool Awake();

	bool Start();

	bool Update(float dt);

	bool Draw();

	bool CleanUp();

	void Death(float dt);

	void HandleInput();
	
	void Move();
	
	void Jump();

	void LimitFallSpeed();

	void ApplyGravity();
	
	void UpdateAnimation();
	
	void Respawn();

	void ToggleGodMode();

	void GodModeMove();

	// L08: TODO 6: Define OnCollision function for the player.
	void OnCollision(PhysBody* physA, PhysBody* physB);
	void OnSensorBegin(b2ShapeId sensor, PhysBody* other) override;
	void OnSensorEnd(b2ShapeId sensor, PhysBody* other) override;

public:

	// Declare player parameters
	float speed = 0.0f;
	float jumpSpeed = 0.0;
	float doubleJumpSpeed = 0.0f;
	int maxJumps = 1;
	float godSpeed = 0.0f;
	bool godMode = false;
	float maxFallSpeed = 0.0f;
	float gravityScale = 1.0f;
	float riseGravityScale = 1.0f;

	SDL_Texture* texture;
	int texW, texH;
	bool isGrounded = false;
	int groundContacts = 0;
	bool isMoving = false;
	// L08: TODO 5: Add physics to the player - declare a Physics body
	PhysBody* pbody = nullptr;
	b2ShapeId feetSensor;

private:
	b2Vec2 velocity;
	// Audio fx
	int pickCoinFxId;
	int jumpFxId = 0;
	int doubleJumpFxId = 0;
	int jumpsLeft = 0;      
	int deathFxId = 0;
	bool isReversed = false;
	bool isDead = false;
	// L10: TODO 5: Player's animation clips, loaded from a TSX in Start()
	AnimationSet anims;

	int moveDir = 0; 
	bool jumpRequested = false; 
};
