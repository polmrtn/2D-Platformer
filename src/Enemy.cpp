#include "Enemy.h"
#include "Engine.h"
#include "Textures.h"
#include "Render.h"
#include "Physics.h"
#include "Map.h"
#include "Scene.h"
#include "Window.h"
#include "Log.h"

Enemy::Enemy(EntityType type) : Entity(type) {}

Enemy::~Enemy() {}

bool Enemy::Start()
{
	// Valores del nodo del config (<bat> o <skeleton>). Las distancias van en casillas y se pasan a píxeles
	int tile = Engine::GetInstance().map->GetTileWidth();
	pugi::xml_node movement = parameters.child("movement");
	speed = movement.attribute("speed").as_float(speed);
	perception = movement.attribute("perception").as_float(6.0f) * tile;
	patrolRange = movement.attribute("patrolRange").as_float(3.0f) * tile;
	repathTime = movement.attribute("repathTime").as_float(repathTime);

	texture = Engine::GetInstance().textures->Load(parameters.child("texture").attribute("path").as_string());
	texW = parameters.child("frame").attribute("width").as_int(texW);
	texH = parameters.child("frame").attribute("height").as_int(texH);

	anims.LoadFromTSX(parameters.child("animations").attribute("tsx").as_string());
	anims.SetLoop("death", false);
	anims.SetCurrent(moveAnim);

	// El cuerpo lo crea cada tipo de enemigo; después, lo común
	mapPos = position;
	CreateBody();
	pbody->listener = this;
	pbody->ctype = ColliderType::ENEMY;
	SetCollisionFilter();

	int x, y;
	pbody->GetPosition(x, y);
	spawnPos = Vector2D((float)x, (float)y);
	homePos = spawnPos;

	pathfinding = std::make_unique<Pathfinding>();
	return true;
}

bool Enemy::Update(float dt)
{
	// Muerto: solo termina la animación de muerte y deja de dibujarse
	if (state == EnemyState::DEAD)
	{
		anims.Update(dt);
		if (anims.HasFinished("death")) renderable = false;
		return true;
	}

	int x, y;
	pbody->GetPosition(x, y);
	position.setX((float)x);
	position.setY((float)y);

	UpdateState();

	if (state == EnemyState::PATROL) Patrol(dt);
	else
	{
		UpdatePath(dt);

		// Persiguiendo pero sin camino posible (por ejemplo, el player está en una plataforma más alta
		// y el esqueleto no puede subir): sigue patrullando en vez de quedarse quieto
		if (state == EnemyState::CHASE && pathfinding->GetPath().empty()) Patrol(dt);
		else FollowPath(dt);
	}

	anims.Update(dt);
	return true;
}

// Percepción: persigue si el player está dentro del radio; si se aleja, vuelve a su zona
void Enemy::UpdateState()
{
	Vector2D playerPos = Engine::GetInstance().scene->GetPlayerPosition();
	float distance = (playerPos - position).magnitude();

	if (distance <= perception)
	{
		if (state != EnemyState::CHASE)
		{
			state = EnemyState::CHASE;
			repathTimer = 0.0f;   // calcular el camino ya, sin esperar
		}
	}
	// Para dejar de perseguir hay que alejarse un 25 % más que el radio (histéresis): rondar el borde no lo hace dudar
	else if (state == EnemyState::CHASE && distance > perception * 1.25f)
	{
		// Sin camino ya estaba patrullando (el player era inalcanzable): sigue patrullando, sin volver
		if (pathfinding->GetPath().empty()) state = EnemyState::PATROL;
		else
		{
			state = EnemyState::RETURN;
			repathTimer = 0.0f;
		}
	}
	else if (state == EnemyState::RETURN && (spawnPos - position).magnitude() < 4.0f)
	{
		state = EnemyState::PATROL;
		pathfinding->ClearPath();
	}
}

// Recalcula el camino cada repathTime segundos: así sigue al player mientras se mueve
void Enemy::UpdatePath(float dt)
{
	repathTimer -= dt;
	if (repathTimer > 0.0f) return;
	repathTimer = repathTime;

	Map* map = Engine::GetInstance().map.get();
	Vector2D goalWorld = (state == EnemyState::CHASE) ? Engine::GetInstance().scene->GetPlayerPosition() : spawnPos;
	Vector2D goal = map->WorldToMap((int)goalWorld.getX(), (int)goalWorld.getY());

	// Un enemigo que anda no puede llegar a una casilla en el aire: se busca el suelo que hay debajo
	if (GetNavMode() == NavMode::WALKING)
	{
		int gx = (int)goal.getX(), gy = (int)goal.getY();
		while (pathfinding->IsWalkable(gx, gy + 1)) gy++;
		goal = Vector2D((float)gx, (float)gy);
	}

	bool found = pathfinding->FindPath(GetMyTile(), goal, GetNavMode());
	pathIndex = 1;

	// Si no puede volver a su zona (por ejemplo, el esqueleto ha caído y no puede subir), patrulla donde está
	if (!found && state == EnemyState::RETURN)
	{
		state = EnemyState::PATROL;
		spawnPos = position;
	}
}

void Enemy::FollowPath(float dt)
{
	const std::vector<Vector2D>& path = pathfinding->GetPath();

	// Saltar las casillas a las que ya ha llegado
	while (pathIndex < path.size() && ReachedTarget(TileCenter(path[pathIndex]))) pathIndex++;

	if (pathIndex >= path.size())
	{
		StopMoving();
		return;
	}

	MoveTowards(TileCenter(path[pathIndex]), dt);
}

Vector2D Enemy::GetMyTile() const
{
	return Engine::GetInstance().map->WorldToMap((int)position.getX(), (int)position.getY());
}

Vector2D Enemy::TileCenter(const Vector2D& tile) const
{
	Map* map = Engine::GetInstance().map.get();
	Vector2D world = map->MapToWorld((int)tile.getX(), (int)tile.getY());
	return Vector2D(world.getX() + map->GetTileWidth() / 2.0f, world.getY() + map->GetTileHeight() / 2.0f);
}

void Enemy::Kill(bool notifyScene)
{
	if (state == EnemyState::DEAD) return;

	state = EnemyState::DEAD;
	anims.SetCurrent("death");
	pathfinding->ClearPath();

	// Sin cuerpo: ya no choca ni hace daño. Physics lo borra al final del frame
	if (pbody != nullptr)
	{
		pbody->listener = nullptr;
		Engine::GetInstance().physics->DeletePhysBody(pbody);
		pbody = nullptr;
	}

	// Avisar a la escena: así la bala y el dash recargan la munición por el mismo sitio
	if (notifyScene) Engine::GetInstance().scene->OnEnemyKilled();

	LOG("%s %d killed", name.c_str(), mapId);
}

void Enemy::Revive()
{
	position = mapPos;
	CreateBody();
	pbody->listener = this;
	pbody->ctype = ColliderType::ENEMY;
	SetCollisionFilter();
	renderable = true;
	state = EnemyState::PATROL;
	anims.SetCurrent(moveAnim);
}

void Enemy::PlaceAt(const Vector2D& pos)
{
	pbody->SetPosition((int)pos.getX(), (int)pos.getY());
	Engine::GetInstance().physics->SetLinearVelocity(pbody, 0.0f, 0.0f);
	b2Body_SetAwake(pbody->body, true);   // como con el player: que Box2D no lo deje "dormido"

	position = pos;
	spawnPos = homePos;
	state = EnemyState::PATROL;
	pathfinding->ClearPath();
	repathTimer = 0.0f;
}

void Enemy::ResetToSpawn()
{
	if (state == EnemyState::DEAD) Revive();
	PlaceAt(homePos);
}

void Enemy::LoadState(bool dead, const Vector2D& pos)
{
	// Muerto en la partida guardada: sigue muerto, sin animación (ya estaba muerto) y sin recargar munición
	if (dead)
	{
		Kill(false);
		renderable = false;
		return;
	}

	// Vivo: si ahora está muerto, revivirlo; después, a la posición guardada
	if (state == EnemyState::DEAD) Revive();
	PlaceAt(pos);
}

bool Enemy::Draw()
{
	if (!renderable) return true;

	SDL_Rect frame = anims.GetCurrentFrame();
	Engine::GetInstance().render->DrawTexture(texture, (int)position.getX() - texW / 2, (int)position.getY() - texH / 2, &frame, facingLeft);

	// F9: camino actual y radio de percepción
	if (state != EnemyState::DEAD && Engine::GetInstance().physics->IsDebug())
	{
		pathfinding->DrawPath();
		float scale = Engine::GetInstance().window->GetScale();
		Uint8 red = (state == EnemyState::CHASE) ? 255 : 120;
		Engine::GetInstance().render->DrawCircle((int)position.getX(), (int)position.getY(), (int)(perception * scale), red, 60, 60, 200);
	}

	return true;
}

bool Enemy::CleanUp()
{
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

// Filtro de colisión: los enemigos son el grupo 2 y chocan con todo excepto con el grupo 2 (otros enemigos)
void Enemy::SetCollisionFilter()
{
	const uint64_t ENEMY_CATEGORY = 0x0002;

	b2ShapeId shapes[4];
	int count = b2Body_GetShapes(pbody->body, shapes, 4);
	for (int i = 0; i < count; i++)
	{
		b2Filter filter = b2Shape_GetFilter(shapes[i]);
		filter.categoryBits = ENEMY_CATEGORY;
		filter.maskBits = ~ENEMY_CATEGORY;   // ~ invierte los bits: "todos los grupos menos el 2"
		b2Shape_SetFilter(shapes[i], filter);
	}
}