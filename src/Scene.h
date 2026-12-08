#pragma once

#include "Module.h"
#include <memory>

struct SDL_Texture;

class Player;

class Scene : public Module
{
public:

	Scene();

	// Destructor
	virtual ~Scene();

	// Called before render is available
	bool Awake();

	// Called before the first frame
	bool Start();

	// Called before all Updates
	bool PreUpdate();

	// Called each loop iteration
	bool Update(float dt);

	// Called before all Updates
	bool PostUpdate();

	// Called before quitting
	bool CleanUp();

	// Todos los enemigos vivos vuelven a su posición inicial
	void ResetEnemies();

	// Lo llama un enemigo al morir: recargar munición (y más adelante, el sonido)
	void OnEnemyKilled();

	// Lo llama un checkpoint al activarse: sonido y autoguardado
	void OnCheckpointActivated();

	// Lo usan los enemigos para saber dónde está el player
	Vector2D GetPlayerPosition() const;

	// F5 / F6 y autoguardado de los checkpoints
	void SaveGame();
	void LoadGame();

private:

	void UpdateCamera();

	// H: menú de ayuda con las teclas
	SDL_Texture* helpTexture = nullptr;
	bool showHelp = false;

	// icono del contador de shurikens
	SDL_Texture* hudShuriken = nullptr;   
	int hudIconSize = 8;
	void DrawHUD();

	// L04: TODO 3a: Declare a player as a member of Scene.h
	std::shared_ptr<Player> player;

	int enemyDeathFxId = 0;
	int checkpointFxId = 0;
};