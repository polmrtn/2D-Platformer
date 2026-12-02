#pragma once

#include "Entity.h"
#include "Animation.h"
#include "Pathfinding.h"
#include <memory>
#include <string>

struct SDL_Texture;

// PATROL: se mueve por su zona. CHASE: persigue al player por el camino del A*.
// RETURN: vuelve a su zona cuando el player se aleja. DEAD: animación de muerte y desaparece.
enum class EnemyState { PATROL, CHASE, RETURN, DEAD };

// Base común del murciélago y el esqueleto: percepción, estados, pathfinding, animaciones y muerte.
// Lo que cambia entre los dos (cómo se mueven y por dónde pueden ir) lo define cada clase hija.
class Enemy : public Entity
{
public:

	Enemy(EntityType type);
	virtual ~Enemy();

	bool Start() override;
	bool Update(float dt) override;
	bool Draw() override;
	bool CleanUp() override;

	// Lo llaman la bala y el dash hacia abajo. notifyScene = false al cargar partida (no recarga munición)
	void Kill(bool notifyScene = true);
	bool IsDead() const { return state == EnemyState::DEAD; }

	// Al reaparecer el player: volver a la posición inicial del mapa y a patrullar (también los muertos)
	void ResetToSpawn();

	// Al cargar partida (F6): muerto, o vivo en la posición guardada
	void LoadState(bool dead, const Vector2D& pos);

	int mapId = 0;   // id del objeto en Tiled: identifica al enemigo al guardar y cargar

protected:

	// --- Lo que define cada tipo de enemigo ---
	virtual void CreateBody() = 0;                                  // crear pbody en "position"
	virtual NavMode GetNavMode() const = 0;                         // FLYING o WALKING
	virtual void Patrol(float dt) = 0;                              // moverse por su zona
	virtual void MoveTowards(const Vector2D& target, float dt) = 0; // ir hacia un punto (píxeles)
	virtual void StopMoving() = 0;
	virtual bool ReachedTarget(const Vector2D& target) const = 0;   // ¿ha llegado a esa casilla?

	// --- Común ---
	void UpdateState();
	void UpdatePath(float dt);
	void FollowPath(float dt);
	Vector2D GetMyTile() const;
	Vector2D TileCenter(const Vector2D& tile) const;
	void Revive();                          // cuerpo nuevo en su punto de Tiled, visible y patrullando
	void SetCollisionFilter();   // los enemigos no chocan entre ellos
	void PlaceAt(const Vector2D& pos);      // colocar el cuerpo en pos, parado y patrullando

	// Valores del config
	float speed = 1.0f;          // m/s, como el player
	float perception = 0.0f;     // radio de percepción, en píxeles
	float patrolRange = 0.0f;    // cuánto se aleja de su punto al patrullar, en píxeles
	float repathTime = 0.25f;    // cada cuánto se recalcula el camino, en segundos

	SDL_Texture* texture = nullptr;
	int texW = 16, texH = 16;
	AnimationSet anims;
	std::string moveAnim;        // "fly" o "walk"
	PhysBody* pbody = nullptr;

	std::unique_ptr<Pathfinding> pathfinding;
	EnemyState state = EnemyState::PATROL;
	Vector2D spawnPos;           // centro de su zona de patrulla
	Vector2D homePos;            // posición inicial del mapa (spawnPos puede cambiar si no puede volver a su zona)
	Vector2D mapPos;             // el punto tal cual viene de Tiled (para volver a crear el cuerpo al revivir)
	float repathTimer = 0.0f;
	size_t pathIndex = 1;        // siguiente casilla del camino (la 0 es donde está)
	bool facingLeft = false;
};