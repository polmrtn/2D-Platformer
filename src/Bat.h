#pragma once

#include "Enemy.h"

// Enemigo volador: va directo hacia el player por cualquier casilla libre, sin gravedad
class Bat : public Enemy
{
public:

	Bat();
	virtual ~Bat();

protected:

	void CreateBody() override;
	NavMode GetNavMode() const override { return NavMode::FLYING; }
	void Patrol(float dt) override;
	void MoveTowards(const Vector2D& target, float dt) override;
	void StopMoving() override;
	bool ReachedTarget(const Vector2D& target) const override;

private:

	bool CanFly(int dir) const;   // delante (dir = 1 derecha, -1 izquierda) no hay pared

	int patrolDir = 1;   // 1 derecha, -1 izquierda
};