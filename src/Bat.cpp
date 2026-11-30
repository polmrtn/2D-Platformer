#include "Bat.h"
#include "Engine.h"
#include "Physics.h"
#include "Map.h"

Bat::Bat() : Enemy(EntityType::BAT)
{
	name = "bat";
	moveAnim = "fly";
}

Bat::~Bat() {}

void Bat::CreateBody()
{
	// El punto de Tiled es el centro del murciélago. Círculo algo más pequeño que el sprite y sin gravedad
	pbody = Engine::GetInstance().physics->CreateCircle((int)position.getX(), (int)position.getY(), texW / 2 - 2, bodyType::DYNAMIC);
	b2Body_SetGravityScale(pbody->body, 0.0f);
}

// Vuela de lado a lado alrededor de su punto, a su altura; da la vuelta al llegar al límite o a una pared
void Bat::Patrol(float dt)
{
	if (position.getX() > spawnPos.getX() + patrolRange) patrolDir = -1;
	else if (position.getX() < spawnPos.getX() - patrolRange) patrolDir = 1;

	Map* map = Engine::GetInstance().map.get();
	Vector2D ahead = map->WorldToMap((int)position.getX() + patrolDir * texW, (int)position.getY());
	if (!pathfinding->IsWalkable((int)ahead.getX(), (int)ahead.getY())) patrolDir = -patrolDir;

	MoveTowards(Vector2D(position.getX() + patrolDir * texW, spawnPos.getY()), dt);
}

void Bat::MoveTowards(const Vector2D& target, float dt)
{
	Vector2D dir = target - position;
	if (dir.magnitude() < 0.5f)
	{
		StopMoving();
		return;
	}

	// Misma velocidad en cualquier dirección: dirección normalizada * velocidad
	Vector2D velocity = dir.normalized() * speed;
	Engine::GetInstance().physics->SetLinearVelocity(pbody, velocity.getX(), velocity.getY());

	if (velocity.getX() < -0.05f) facingLeft = true;
	else if (velocity.getX() > 0.05f) facingLeft = false;
}

void Bat::StopMoving()
{
	Engine::GetInstance().physics->SetLinearVelocity(pbody, 0.0f, 0.0f);
}

bool Bat::ReachedTarget(const Vector2D& target) const
{
	return (target - position).magnitude() < 2.0f;
}
