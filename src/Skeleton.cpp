#include "Skeleton.h"
#include "Engine.h"
#include "Physics.h"
#include "Map.h"

Skeleton::Skeleton() : Enemy(EntityType::SKELETON)
{
	name = "skeleton";
	moveAnim = "walk";
}

Skeleton::~Skeleton() {}

void Skeleton::CreateBody()
{
	// El punto de Tiled marca los pies (como el spawn del player): el centro del cuerpo va medio sprite más arriba.
	// Cápsula de pie, algo más estrecha que el sprite, con rotación fija y con gravedad normal
	pbody = Engine::GetInstance().physics->CreateCapsule((int)position.getX(), (int)position.getY() - texH / 2, texW - 6, texH, bodyType::DYNAMIC);
}

bool Skeleton::IsOnGround() const
{
	Map* map = Engine::GetInstance().map.get();
	Vector2D tile = map->WorldToMap((int)position.getX(), (int)position.getY());
	return !pathfinding->IsWalkable((int)tile.getX(), (int)tile.getY() + 1);
}

// Anda de lado a lado alrededor de su punto; da la vuelta en el límite, contra una pared o al borde de una plataforma
void Skeleton::Patrol(float dt)
{
	// Cayendo: no se mueve en horizontal hasta tocar suelo
	if (!IsOnGround())
	{
		SetHorizontalSpeed(0.0f);
		return;
	}

	if (position.getX() > spawnPos.getX() + patrolRange) patrolDir = -1;
	else if (position.getX() < spawnPos.getX() - patrolRange) patrolDir = 1;

	Map* map = Engine::GetInstance().map.get();
	Vector2D ahead = map->WorldToMap((int)position.getX() + patrolDir * (texW / 2 + 1), (int)position.getY());
	bool wall = !pathfinding->IsWalkable((int)ahead.getX(), (int)ahead.getY());
	bool edge = pathfinding->IsWalkable((int)ahead.getX(), (int)ahead.getY() + 1);   // delante no hay suelo
	if (wall || edge) patrolDir = -patrolDir;

	SetHorizontalSpeed(patrolDir * speed);
}

// Solo se mueve en horizontal hacia la casilla siguiente del camino; si esa casilla está más abajo, cae solo
void Skeleton::MoveTowards(const Vector2D& target, float dt)
{
	float dx = target.getX() - position.getX();
	if (dx > 1.0f) SetHorizontalSpeed(speed);
	else if (dx < -1.0f) SetHorizontalSpeed(-speed);
	else SetHorizontalSpeed(0.0f);
}

void Skeleton::StopMoving()
{
	SetHorizontalSpeed(0.0f);
}

// Ha llegado si está alineado en horizontal y ya ha bajado (o está) a la altura de esa casilla
bool Skeleton::ReachedTarget(const Vector2D& target) const
{
	return std::abs(target.getX() - position.getX()) < 2.0f && position.getY() > target.getY() - 4.0f;
}

void Skeleton::SetHorizontalSpeed(float vx)
{
	float vy = Engine::GetInstance().physics->GetYVelocity(pbody);
	Engine::GetInstance().physics->SetLinearVelocity(pbody, vx, vy);

	if (vx < 0.0f) facingLeft = true;
	else if (vx > 0.0f) facingLeft = false;
}
