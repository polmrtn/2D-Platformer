#include "Player.h"
#include "Engine.h"
#include "Textures.h"
#include "Input.h"
#include "Render.h"
#include "Log.h"
#include "Physics.h"
#include "Audio.h"
#include "Map.h"

Player::Player() : Entity(EntityType::PLAYER)
{
	name = "Player";
}

Player::~Player()
{}

bool Player::Awake()
{
	// L10: initial position stays in code (see the L10: TODO 4 config note) -- it's map data,
	// not player config, and L15 loads it from the map instead. Away from
	// the left wall (L09's Collisions layer).
	// L04: TODO 2: Initialize the player's position
	position = Vector2D(0.0f, 0.0f);
	return true;
}

bool Player::Start()
{
	// L10: TODO 5: Read texture, frame size and tuning from config.xml
	// instead of hardcoding them. GetSize() is not the fix for texW/texH --
	// the real texture (a spritesheet) would return the whole sheet's size,
	// not one frame's.
	Load();
	

	// Initialize audio effect
	pickCoinFxId = Engine::GetInstance().audio->LoadFx(parameters.child("audiofx").attribute("path").as_string());

	// L08: TODO 5: Add physics to the player - create the physics body: a CAPSULE (CreateCapsule) with fixed rotation, so the player does not roll
	pbody = Engine::GetInstance().physics->CreateCapsule((int)position.getX()  + texW / 2, (int)position.getY() + texH , texW /1.5, texH / 3, bodyType::DYNAMIC);

	
	// L08: TODO 6: Assign player class (using "this") to the listener of the pbody. This makes the Physics module to call the OnCollision method
	pbody->listener = this;

	// L08: TODO 7: Assign collider type
	pbody->ctype = ColliderType::PLAYER;

	b2Body_SetGravityScale(pbody->body, gravityScale);

	//setea feetsensor y crea un sensor, el sensor se guarda en la variable feetsensor para usos recreativos mas adelante
	feetSensor = Engine::GetInstance().physics->AddSensorShape(pbody, (int)position.getX() , (int)position.getY() + texW/2 , texW / 4, texH / 3);
	return true;
}

bool Player::Update(float dt)
{
	// L08: TODO 5: Add physics to the player - updated player position using physics

	velocity = Engine::GetInstance().physics->GetLinearVelocity(pbody);
	velocity.x = 0; // Reset horizontal velocity by default, this way the player stops when no key is pressed

	if (isDead) {
		Death(dt);
		return true;
	}

	HandleInput();

	if (godMode) GodModeMove();
	else {
		Move();
		Jump();
		ApplyGravity();
		LimitFallSpeed();
	}

	UpdateAnimation();

	// Apply velocity via helper
	Engine::GetInstance().physics->SetLinearVelocity(pbody, velocity);

	int x, y;
	pbody->GetPosition(x, y);
	position.setX((float)x);
	position.setY((float)y);


	// L10: TODO 6: Advance the animation clock -- logic, so it belongs in Update(), not Draw()
	anims.Update(dt);

	return true;
}

bool Player::Draw()
{
	// L08: TODO 5: Add physics to the player - updated player position using physics
	// L04: TODO 4: Render the player texture at its current position

	// L10: TODO 6: Draw the current animation frame instead of the whole spritesheet
	SDL_Rect currentFrame = anims.GetCurrentFrame();
	Engine::GetInstance().render->DrawTexture(texture, (int)position.getX() - texW / 2, (int)position.getY() - texH / 2,&currentFrame, isReversed);


	return true;
}
void Player::Load() {
	pugi::xml_node movement = parameters.child("movement");
	speed = movement.attribute("speed").as_float(speed);         
	jumpSpeed = movement.attribute("jumpSpeed").as_float(jumpSpeed);
	doubleJumpSpeed = movement.attribute("doubleJumpSpeed").as_float(doubleJumpSpeed);
	maxJumps = movement.attribute("maxJumps").as_int(maxJumps);
	godSpeed = movement.attribute("godSpeed").as_float(godSpeed);
	maxFallSpeed = movement.attribute("maxFallSpeed").as_float(maxFallSpeed);
	gravityScale = movement.attribute("gravityScale").as_float(gravityScale);
	riseGravityScale = movement.attribute("riseGravityScale").as_float(riseGravityScale);

	texture = Engine::GetInstance().textures->Load(parameters.child("texture").attribute("path").as_string());
	texW = parameters.child("frame").attribute("width").as_int();
	texH = parameters.child("frame").attribute("height").as_int();

	// L10: TODO 5: Load this entity's animations from a TSX and set the current animation to "idle".
	anims.LoadFromTSX(parameters.child("animations").attribute("tsx").as_string());
	anims.SetLoop("death", false);
	anims.SetCurrent("idle");

	// Efectos de sonido, rutas desde config.xml
	jumpFxId = Engine::GetInstance().audio->LoadFx(parameters.child("sounds").attribute("jump").as_string());
	deathFxId = Engine::GetInstance().audio->LoadFx(parameters.child("sounds").attribute("death").as_string());
	doubleJumpFxId = Engine::GetInstance().audio->LoadFx(parameters.child("sounds").attribute("doubleJump").as_string());

}
bool Player::CleanUp()
{
	LOG("Cleanup player");
	// Release the physics body first, then the texture
	if (pbody != nullptr)
	{
		pbody->listener = nullptr;
		Engine::GetInstance().physics->DeletePhysBody(pbody);
		pbody = nullptr;
	}

	if (texture != nullptr)
	{
		Engine::GetInstance().textures->UnLoad(texture);
		texture = nullptr;
	}
	return true;
}
void Player::Death(float dt) {
	
	Engine::GetInstance().physics->SetLinearVelocity(pbody, 0, 0);
	UpdateAnimation();
	anims.Update(dt);

	if (anims.HasFinished("death")) {
		isDead = false;
		Respawn();
	}
}

// L08: TODO 6: Define OnCollision function for the player.
void Player::OnCollision(PhysBody* physA, PhysBody* physB)
{
	// Handle collision with other physics bodies
	// For example, if the player collides with an item, you can implement logic here
	switch (physB->ctype)
	{ 
	case ColliderType::PLATFORM:
		LOG("Collision PLATFORM %d", isGrounded);
		
		
		
		break;
	case ColliderType::ITEM:
		
		//Play the coin pickup sound effect 
		Engine::GetInstance().audio->PlayFx(pickCoinFxId);

		// Destroy the item. 
		physB->listener->Destroy(); 

		LOG("Collision ITEM");

		break;

	case ColliderType::VOID:
	case ColliderType::DAMAGE:
		LOG("Collision DAMAGE/VOID");
		if (!godMode && !isDead) {
			isDead = true;
			Engine::GetInstance().audio->PlayFx(deathFxId);
		}
		break;

	case ColliderType::UNKNOWN:
		LOG("Collision UNKNOWN");
		break;
	default:
		
		break;
	}
}
void Player::OnSensorBegin(b2ShapeId sensor, PhysBody* other)
{
	if (other->ctype == ColliderType::PLATFORM) {
		groundContacts++;
		isGrounded = true;
		jumpsLeft = maxJumps - 1;
	}
	
	
}
void Player::OnSensorEnd(b2ShapeId sensor, PhysBody* other)
{
	
		if (other->ctype == ColliderType::PLATFORM) {
			groundContacts--;
			if (groundContacts <= 0) {
				groundContacts = 0;
				isGrounded = false;
			}
			
				
		}
}

// Solo lee el teclado y guarda la intenciï¿½n del jugador
void Player::HandleInput()
{
	// F10: activar / desactivar god mode
	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_F10) == KEY_DOWN) {
		ToggleGodMode();
	}

	moveDir = 0;
	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_A) == KEY_REPEAT) moveDir -= 1;
	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_D) == KEY_REPEAT) moveDir += 1;

	jumpRequested = (Engine::GetInstance().input->GetKey(SDL_SCANCODE_SPACE) == KEY_DOWN);
}

// Velocidad horizontal segï¿½n la direcciï¿½n pedida
void Player::Move()
{
	velocity.x = moveDir * speed;
	isMoving = (moveDir != 0);

	// El sprite mira hacia donde anda; si estï¿½ quieto, mantiene la ï¿½ltima direcciï¿½n
	if (moveDir < 0) isReversed = true;
	else if (moveDir > 0) isReversed = false;
}

// Salta solo si se ha pedido y estï¿½ tocando el suelo
void Player::Jump()
{
	if (!jumpRequested) return; 

	if (isGrounded) {
		velocity.y = -jumpSpeed;
		isGrounded = false;
		jumpsLeft = maxJumps - 1;
		Engine::GetInstance().audio->PlayFx(jumpFxId);

	}
	else if(jumpsLeft > 0){
		velocity.y = -doubleJumpSpeed;
		jumpsLeft--;
		Engine::GetInstance().audio->PlayFx(doubleJumpFxId);
	}
}

void Player::LimitFallSpeed()
{
	if (maxFallSpeed <= 0.0f) return;

	if (velocity.y > maxFallSpeed)
		velocity.y = maxFallSpeed;
}

void Player::ApplyGravity()
{
	// Subiendo (velocity.y negativa): gravedad de subida; cayendo o en el suelo: gravedad de caída
	float scale = (velocity.y < 0.0f) ? riseGravityScale : gravityScale;
	b2Body_SetGravityScale(pbody->body, scale);
}

void Player::UpdateAnimation() {
	if (isDead) {
		
		anims.SetCurrent("death");   
		return;                    
	}
	if (!isGrounded && !godMode) {
		anims.SetCurrent("jump");
		return;
	}
	if (velocity.x == 0) {
		anims.SetCurrent("idle");
	}
	else if (velocity.x != 0 && isMoving) {
		
		anims.SetCurrent("move");
	}
}

void Player::Respawn() {
	
	// Cortar el sonido de muerte al reaparecer
	Engine::GetInstance().audio->StopFx();

	Vector2D spawn = Engine::GetInstance().map->GetPlayerSpawn();
	pbody->SetPosition((int)spawn.getX(), (int)spawn.getY() - texH / 2);
	Engine::GetInstance().physics->SetLinearVelocity(pbody, 0, 0);
	b2Body_SetAwake(pbody->body, true);
	isReversed = false;
	jumpsLeft = 0;
	anims.SetCurrent("idle");
}

// F10: activa / desactiva el god mode
void Player::ToggleGodMode()
{
	godMode = !godMode;

	// Sin gravedad en god mode; gravedad normal al salir
	b2Body_SetGravityScale(pbody->body, godMode ? 0.0f : gravityScale);

	// Parar al player para que no siga con la velocidad que llevaba
	Engine::GetInstance().physics->SetLinearVelocity(pbody, 0, 0);
	b2Body_SetAwake(pbody->body, true);

	LOG("God mode: %s", godMode ? "on" : "off");
}

// Movimiento libre en god mode: W/A/S/D en las cuatro direcciones
void Player::GodModeMove()
{
	velocity = { 0.0f, 0.0f };

	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_A) == KEY_REPEAT) { velocity.x = -godSpeed; isReversed = true; }
	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_D) == KEY_REPEAT) { velocity.x = godSpeed;  isReversed = false; }
	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_W) == KEY_REPEAT) velocity.y = -godSpeed;
	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_S) == KEY_REPEAT) velocity.y = godSpeed;
}