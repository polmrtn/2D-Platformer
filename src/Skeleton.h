#pragma once

#include "Enemy.h"

// Enemigo caminante: anda por el suelo y cae a las plataformas de abajo para llegar al player
class Skeleton : public Enemy
{
public:

	Skeleton();
	virtual ~Skeleton();

protected:

	void CreateBody() override;
	NavMode GetNavMode() const override { return NavMode::WALKING; }
	void Patrol(float dt) override;
	void MoveTowards(const Vector2D& target, float dt) override;
	void StopMoving() override;
	bool ReachedTarget(const Vector2D& target) const override;

private:

	// Velocidad horizontal sin tocar la vertical: la gravedad se encarga de las caídas
	void SetHorizontalSpeed(float vx);
	bool IsOnGround() const;
	bool CanWalk(int dir) const;   // delante (dir = 1 derecha, -1 izquierda) no hay pared ni borde

	int patrolDir = 1;   // 1 derecha, -1 izquierda
};