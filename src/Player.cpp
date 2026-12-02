#include "Player.h"
#include "Engine.h"
#include "Textures.h"
#include "Input.h"
#include "Render.h"
#include "Log.h"
#include "Physics.h"
#include "Audio.h"
#include "Map.h"
#include "EntityManager.h"
#include "Projectile.h"
#include "Scene.h"
#include "Enemy.h"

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
		Dash(dt);
		DownDash(dt);
		ApplyGravity();
		LimitFallSpeed();
		Shoot();
	}

	if (shootAnimTimer > 0.0f) shootAnimTimer -= dt;
	if (readyFlashTimer > 0.0f) readyFlashTimer -= dt;
	if (landTimer > 0.0f) landTimer -= dt;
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
	SDL_Rect currentFrame = anims.GetCurrentFrame();
	Engine::GetInstance().render->DrawTexture(texture, (int)position.getX() - texW / 2, (int)position.getY() - texH / 2,&currentFrame, isReversed);

	// Brillo de "dash hacia abajo listo": el mismo fotograma otra vez, en modo aditivo, que se va apagando
	if (readyFlashTimer > 0.0f && readyFlashTime > 0.0f)
	{
		Uint8 alpha = (Uint8)(255.0f * readyFlashTimer / readyFlashTime);
		SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_ADD);
		SDL_SetTextureAlphaMod(texture, alpha);
		Engine::GetInstance().render->DrawTexture(texture, (int)position.getX() - texW / 2, (int)position.getY() - texH / 2, &currentFrame, isReversed);
		// Dejar la textura como estaba para el siguiente frame
		SDL_SetTextureAlphaMod(texture, 255);
		SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
	}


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

	pugi::xml_node dash = parameters.child("dash");
	dashSpeed = dash.attribute("speed").as_float(dashSpeed);
	dashDuration = dash.attribute("duration").as_float(dashDuration);
	downDashSpeed = dash.attribute("downSpeed").as_float(downDashSpeed);
	downDashDuration = dash.attribute("downDuration").as_float(downDashDuration);
	downDashCooldown = dash.attribute("downCooldown").as_float(downDashCooldown);
	landTime = dash.attribute("landTime").as_float(landTime);
	readyFlashTime = dash.attribute("readyFlash").as_float(readyFlashTime);

	maxAmmo = parameters.child("shoot").attribute("ammo").as_int(maxAmmo);
	shootAnimTime = parameters.child("shoot").attribute("animTime").as_float(shootAnimTime);
	ammo = maxAmmo;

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
	dashFxId = Engine::GetInstance().audio->LoadFx(parameters.child("sounds").attribute("dash").as_string());
	downDashFxId = Engine::GetInstance().audio->LoadFx(parameters.child("sounds").attribute("downDash").as_string());
	shootFxId = Engine::GetInstance().audio->LoadFx(parameters.child("sounds").attribute("shoot").as_string());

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

	case ColliderType::ENEMY:
		if (godMode || isDead) break;

		// Bajando en picado (dash hacia abajo): el enemigo muere y el player rebota hacia arriba
		if (isDownDashing || downDashFalling)
		{
			Enemy* enemy = dynamic_cast<Enemy*>(physB->listener);
			if (enemy != nullptr) enemy->Kill();

			isDownDashing = false;
			downDashFalling = false;
			downDashCooldownTimer = 0.0f;   // matar recarga el dash hacia abajo: se pueden encadenar enemigos
			readyFlashTimer = readyFlashTime;   // matar recarga el dash: también brilla
			airDashAvailable = true;   // recupera también el dash lateral
			Engine::GetInstance().physics->SetLinearVelocity(pbody, 0.0f, -jumpSpeed);
			b2Body_SetAwake(pbody->body, true);
		}
		// Cualquier otro contacto con un enemigo mata al player
		else
		{
			isDead = true;
			Engine::GetInstance().audio->PlayFx(deathFxId);
		}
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
		// Si venía de un dash hacia abajo, mostrar el sprite de aterrizaje
		if (isDownDashing || downDashFalling) landTimer = landTime;
		downDashFalling = false;
		groundContacts++;
		isGrounded = true;
		jumpsLeft = maxJumps - 1;
		airDashAvailable = true;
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
	// Shift = dash; con S pulsada, dash hacia abajo; si no, dash lateral
	dashRequested = (Engine::GetInstance().input->GetKey(SDL_SCANCODE_LSHIFT) == KEY_DOWN);
	downDashRequested = (Engine::GetInstance().input->GetKey(SDL_SCANCODE_DOWN) == KEY_DOWN);

	// Flechas: disparo hacia arriba, izquierda o derecha (hacia abajo se ataca con el dash)
	shootX = 0;
	shootY = 0;
	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_UP) == KEY_DOWN)         shootY = -1;
	else if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_LEFT) == KEY_DOWN)  shootX = -1;
	else if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_RIGHT) == KEY_DOWN) shootX = 1;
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
		downDashFalling = false;
	}
	else if(jumpsLeft > 0){
		velocity.y = -doubleJumpSpeed;
		jumpsLeft--;
		downDashFalling = false;
		Engine::GetInstance().audio->PlayFx(doubleJumpFxId);
	}
}

void Player::LimitFallSpeed()
{
	if (isDownDashing) return;   // el dash hacia abajo puede superar la velocidad máxima de caída

	if (maxFallSpeed <= 0.0f) return;

	if (velocity.y > maxFallSpeed)
		velocity.y = maxFallSpeed;
}

void Player::ApplyGravity()
{
	// Subiendo (velocity.y negativa): gravedad de subida; cayendo o en el suelo: gravedad de caída
	float scale = (isDashing || isDownDashing) ? 0.0f : ((velocity.y < 0.0f) ? riseGravityScale : gravityScale);
	b2Body_SetGravityScale(pbody->body, scale);
}

void Player::Dash(float dt)
{
	// Empezar un dash: en el suelo siempre; en el aire, solo si aún no se ha gastado
	if (dashRequested && !isDashing && !isDownDashing && (isGrounded || airDashAvailable))
	{
		isDashing = true;
		Engine::GetInstance().audio->PlayFx(dashFxId);
		downDashFalling = false;
		dashTimer = dashDuration;
		dashDir = isReversed ? -1 : 1;              // hacia donde mira el player
		if (!isGrounded) airDashAvailable = false;  // gastado hasta tocar suelo
	}

	if (!isDashing) return;

	// Durante el dash: velocidad horizontal fija y sin caer
	velocity.x = dashDir * dashSpeed;
	velocity.y = 0.0f;

	// Descontar el tiempo; dt va en segundos, así que dura lo mismo a cualquier FPS
	dashTimer -= dt;
	if (dashTimer <= 0.0f) isDashing = false;
}

void Player::DownDash(float dt)
{
	// La recarga se descuenta siempre; en el frame en que termina, el ninja brilla
	if (downDashCooldownTimer > 0.0f)
	{
		downDashCooldownTimer -= dt;
		if (downDashCooldownTimer <= 0.0f) readyFlashTimer = readyFlashTime;
	}

	// Empezar: solo en el aire y con la recarga terminada (también en pleno dash lateral)
	if (downDashRequested && !isGrounded && !isDownDashing && downDashCooldownTimer <= 0.0f)
	{
		isDashing = false;   // si venía de un dash lateral, se corta y pasa al de abajo
		isDownDashing = true;
		Engine::GetInstance().audio->PlayFx(downDashFxId);
		downDashFalling = true;
		downDashTimer = downDashDuration;
		downDashCooldownTimer = downDashCooldown;
	}

	if (!isDownDashing) return;

	// Durante el dash: recto hacia abajo y muy rápido
	velocity.x = 0.0f;
	velocity.y = downDashSpeed;

	// Termina al acabarse el tiempo o al tocar suelo
	downDashTimer -= dt;
	if (downDashTimer <= 0.0f || isGrounded) isDownDashing = false;
}

void Player::Shoot()
{
	if ((shootX == 0 && shootY == 0) || ammo <= 0) return;

	auto bullet = std::dynamic_pointer_cast<Projectile>(
		Engine::GetInstance().entityManager->CreateEntity(EntityType::PROJECTILE));
	bullet->SetParameters(parameters.child("shoot"));
	bullet->position = position;
	bullet->direction = Vector2D((float)shootX, (float)shootY);

	// Al disparar hacia un lado, el player se gira hacia ese lado
	if (shootX < 0) isReversed = true;
	else if (shootX > 0) isReversed = false;

	shootAnimTimer = shootAnimTime;   // mostrar la pose de disparo un momento
	ammo--;
	Engine::GetInstance().audio->PlayFx(shootFxId);
	LOG("Shoot: ammo %d/%d", ammo, maxAmmo);
}

void Player::RefillAmmo()
{
	ammo = maxAmmo;   // se llamará al matar un enemigo
}

void Player::UpdateAnimation() {
	if (isDead) {
		anims.SetCurrent("death");
		return;
	}
	if (landTimer > 0.0f) {
		anims.SetCurrent("downDashLand");
		return;
	}
	if (isDownDashing || downDashFalling) {
		anims.SetCurrent("downDash");
		return;
	}
	if (isDashing) {
		anims.SetCurrent("dash");
		return;
	}
	if (shootAnimTimer > 0.0f) {
		anims.SetCurrent("shoot");
		return;
	}
	if (!isGrounded && !godMode) {
		anims.SetCurrent("jump");
		return;
	}
	if (velocity.x == 0) {
		anims.SetCurrent("idle");
	}
	else if (isMoving) {
		anims.SetCurrent("move");
	}
}

void Player::Respawn() {
	
	// Cortar el sonido de muerte al reaparecer
	Engine::GetInstance().audio->StopFx();

	// Reaparecer en el último checkpoint; si aún no se ha activado ninguno, en el spawn del mapa
	Vector2D spawn = hasCheckpoint ? checkpointPos : Engine::GetInstance().map->GetPlayerSpawn();
	pbody->SetPosition((int)spawn.getX(), (int)spawn.getY() - texH / 2);
	Engine::GetInstance().physics->SetLinearVelocity(pbody, 0, 0);
	b2Body_SetAwake(pbody->body, true);
	isReversed = false;
	jumpsLeft = 0;
	anims.SetCurrent("idle");
	isDashing = false;
	airDashAvailable = true;
	isDownDashing = false;
	landTimer = 0.0f;
	downDashCooldownTimer = 0.0f;
	readyFlashTimer = 0.0f;
	RefillAmmo();
	// Los enemigos vivos vuelven a su sitio
	Engine::GetInstance().scene->ResetEnemies();
}

void Player::SetCheckpoint(const Vector2D& pos)
{
	checkpointPos = pos;
	hasCheckpoint = true;
}

void Player::LoadState(const Vector2D& pos, bool savedHasCheckpoint, const Vector2D& savedCheckpoint, int savedAmmo)
{
	hasCheckpoint = savedHasCheckpoint;
	checkpointPos = savedCheckpoint;
	ammo = savedAmmo;

	// Cortar cualquier acción en marcha (morir, dashes, aterrizaje)
	isDead = false;
	isDashing = false;
	isDownDashing = false;
	downDashFalling = false;
	airDashAvailable = true;
	downDashCooldownTimer = 0.0f;
	landTimer = 0.0f;
	readyFlashTimer = 0.0f;

	// Colocar el cuerpo en la posición guardada (es el centro, igual que "position")
	pbody->SetPosition((int)pos.getX(), (int)pos.getY());
	Engine::GetInstance().physics->SetLinearVelocity(pbody, 0, 0);
	b2Body_SetAwake(pbody->body, true);
	position = pos;
	anims.SetCurrent("idle");
}

// F10: activa / desactiva el god mode
void Player::ToggleGodMode()
{
	godMode = !godMode;
	isDashing = false;
	airDashAvailable = true;
	isDownDashing = false;
	landTimer = 0.0f;
	downDashCooldownTimer = 0.0f;
	readyFlashTimer = 0.0f;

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