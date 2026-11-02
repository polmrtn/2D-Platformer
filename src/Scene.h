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

private:

	void UpdateCamera();

	// H: menú de ayuda con las teclas
	SDL_Texture* helpTexture = nullptr;
	bool showHelp = false;

	// L04: TODO 3a: Declare a player as a member of Scene.h
	std::shared_ptr<Player> player;
};