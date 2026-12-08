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

bool Bat::CanFly(int dir) const
{
	Map* map = Engine::GetInstance().map.get();
	Vector2D ahead = map->WorldToMap((int)position.getX() + dir * texW, (int)position.getY());
	return pathfinding->IsWalkable((int)ahead.getX(), (int)ahead.getY());
}

// Vuela de lado a lado alrededor de su punto, a su altura. Solo da la vuelta si por el otro lado puede volar;
// si está encerrado por los dos lados, se queda quieto en vez de girar cada frame
void Bat::Patrol(float dt)
{
	bool outRight = position.getX() > spawnPos.getX() + patrolRange;
	bool outLeft = position.getX() < spawnPos.getX() - patrolRange;

	int dir = patrolDir;
	if (outRight) dir = -1;
	else if (outLeft) dir = 1;

	if (!CanFly(dir))
	{
		if (!outRight && !outLeft && CanFly(-dir)) dir = -dir;
		else
		{
			StopMoving();
			return;
		}
	}

	patrolDir = dir;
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

	// Solo gira el sprite con un movimiento horizontal claro: si sube o baja casi en vertical, no tiembla
	if (velocity.getX() < -0.3f) facingLeft = true;
	else if (velocity.getX() > 0.3f) facingLeft = false;
}

void Bat::StopMoving()
{
	Engine::GetInstance().physics->SetLinearVelocity(pbody, 0.0f, 0.0f);
}

bool Bat::ReachedTarget(const Vector2D& target) const
{
	// 3 px: a 30 fps (F11) el murciélago avanza unos 2,5 px por frame y con 2 px podía pasarse y volver
	return (target - position).magnitude() < 3.0f;
}