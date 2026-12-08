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

	void Dash(float dt);

	void DownDash(float dt);

	void Shoot();

	void RefillAmmo();

	void ApplyGravity();
	
	void UpdateAnimation();
	
	void Respawn();

	void ToggleGodMode();

	void GodModeMove();

	// Lo llama un checkpoint al activarse: a partir de ahora, reaparecer ahí
	void SetCheckpoint(const Vector2D& pos);

	// Guardar y cargar partida
	bool HasCheckpoint() const { return hasCheckpoint; }
	Vector2D GetCheckpoint() const { return checkpointPos; }
	int GetAmmo() const { return ammo; }
	int GetMaxAmmo() const { return maxAmmo; }
	void LoadState(const Vector2D& pos, bool savedHasCheckpoint, const Vector2D& savedCheckpoint, int savedAmmo);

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
	int dashFxId = 0;
	int downDashFxId = 0;
	int shootFxId = 0;
	bool isReversed = false;
	bool isDead = false;
	Vector2D checkpointPos;        // último checkpoint activado
	bool hasCheckpoint = false;    // false hasta activar el primero: se reaparece en el spawn
	// L10: TODO 5: Player's animation clips, loaded from a TSX in Start()
	AnimationSet anims;

	int moveDir = 0; 
	bool jumpRequested = false; 

	// Disparo
	int maxAmmo = 0;     // balas al recargar (config)
	int ammo = 0;        // balas que quedan
	int shootX = 0;   // -1 izquierda, 1 derecha, 0 nada
	int shootY = 0;   // -1 arriba, 0 nada
	float shootAnimTime = 0.0f;    // cuánto dura la pose de disparo (config)
	float shootAnimTimer = 0.0f;   // tiempo que le queda a la pose actual

	// Dash lateral
	float dashSpeed = 0.0f;         // velocidad durante el dash (config)
	float dashDuration = 0.0f;      // cuánto dura, en segundos (config)
	float dashTimer = 0.0f;         // tiempo que le queda al dash actual
	int dashDir = 1;                // -1 izquierda, 1 derecha
	bool isDashing = false;
	bool airDashAvailable = true;   // en el aire solo se puede hacer uno hasta tocar suelo
	bool dashRequested = false;

	// Dash hacia abajo (ataque)
	float downDashSpeed = 0.0f;
	float downDashDuration = 0.0f;
	float downDashCooldown = 0.0f;       // segundos de recarga (config)
	float downDashTimer = 0.0f;          // tiempo que le queda al dash actual
	float downDashCooldownTimer = 0.0f;  // tiempo que falta para poder usarlo otra vez
	bool isDownDashing = false;
	bool downDashRequested = false;
	bool downDashFalling = false;   // sigue cayendo tras un dash hacia abajo, hasta tocar suelo
	float landTime = 0.0f;          // cuánto dura el sprite de aterrizaje (config)
	float landTimer = 0.0f;         // tiempo que le queda al sprite de aterrizaje
	float readyFlashTime = 0.0f;    // cuánto dura el brillo de "dash listo" (config)
	float readyFlashTimer = 0.0f;   // tiempo que le queda al brillo actual
};
