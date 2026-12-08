#include "Skeleton.h"
#include "Engine.h"
#include "Physics.h"
#include "Map.h"
#include <cmath>

Skeleton::Skeleton() : Enemy(EntityType::SKELETON)
{
	name = "skeleton";
	moveAnim = "walk";
}

Skeleton::~Skeleton() {}

void Skeleton::CreateBody()
{
	// El punto de Tiled marca los pies (como el spawn del player): el centro del cuerpo va medio sprite más arriba.
	// Cápsula de pie, algo más estrecha que el sprite, con gravedad normal
	pbody = Engine::GetInstance().physics->CreateCapsule((int)position.getX(), (int)position.getY() - texH / 2, texW - 6, texH, bodyType::DYNAMIC);
}

bool Skeleton::IsOnGround() const
{
	// Apoyado = sin velocidad vertical. Mirar la casilla de debajo del centro fallaba cuando la cápsula
	// se apoya en el borde de una plataforma con el centro ya fuera: se quedaba quieto "cayendo"
	return std::abs(Engine::GetInstance().physics->GetYVelocity(pbody)) < 0.05f;
}

bool Skeleton::CanWalk(int dir) const
{
	Map* map = Engine::GetInstance().map.get();
	Vector2D ahead = map->WorldToMap((int)position.getX() + dir * (texW / 2 + 1), (int)position.getY());
	bool wall = !pathfinding->IsWalkable((int)ahead.getX(), (int)ahead.getY());
	bool edge = pathfinding->IsWalkable((int)ahead.getX(), (int)ahead.getY() + 1);   // delante no hay suelo
	return !wall && !edge;
}

// Anda de lado a lado alrededor de su punto. Solo da la vuelta si por el otro lado puede andar;
// si no puede por ningún lado (plataforma muy pequeña), se queda quieto en vez de girar cada frame
void Skeleton::Patrol(float dt)
{
	// Cayendo: no se mueve en horizontal hasta tocar suelo
	if (!IsOnGround())
	{
		SetHorizontalSpeed(0.0f);
		return;
	}

	bool outRight = position.getX() > spawnPos.getX() + patrolRange;
	bool outLeft = position.getX() < spawnPos.getX() - patrolRange;

	// Fuera de su zona: volver hacia el centro
	int dir = patrolDir;
	if (outRight) dir = -1;
	else if (outLeft) dir = 1;

	if (!CanWalk(dir))
	{
		// Dentro de la zona: dar la vuelta, pero solo si por el otro lado se puede
		if (!outRight && !outLeft && CanWalk(-dir)) dir = -dir;
		else
		{
			StopMoving();
			return;
		}
	}

	patrolDir = dir;
	SetHorizontalSpeed(patrolDir * speed);
}

// Solo se mueve en horizontal hacia la casilla siguiente del camino; si esa casilla está más abajo, cae solo
void Skeleton::MoveTowards(const Vector2D& target, float dt)
{
	// Mismo margen (2 px) que ReachedTarget: así no se pasa de largo y vuelve, temblando adelante y atrás
	float dx = target.getX() - position.getX();
	if (dx > 2.0f) SetHorizontalSpeed(speed);
	else if (dx < -2.0f) SetHorizontalSpeed(-speed);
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