#include "Engine.h"
#include "Input.h"
#include "Audio.h"
#include "Render.h"
#include "Scene.h"
#include "Log.h"
#include "EntityManager.h"
#include "Player.h"
#include "Entity.h"
#include "Item.h"
#include "Map.h"
#include "Physics.h"
#include "Window.h"
#include <algorithm>
#include "Textures.h"
#include "Enemy.h"

Scene::Scene() : Module()
{
	name = "scene";
}

// Destructor
Scene::~Scene()
{}

// Called before render is available
bool Scene::Awake()
{
	LOG("Loading Scene");
	bool ret = true;

	// L04: TODO 3a: Instantiate the player through the entity manager
	player = std::dynamic_pointer_cast<Player>(Engine::GetInstance().entityManager->CreateEntity(EntityType::PLAYER));

	// L10: TODO 4: Hand the player its <player> config.xml section
	player->SetParameters(Engine::GetInstance().entityManager->configParameters.child("player"));

	return ret;
}

// Called before the first frame
bool Scene::Start()
{
	// Música del nivel, ruta desde config.xml
	Engine::GetInstance().audio->PlayMusic(configParameters.child("music").attribute("path").as_string());

	// Ruta y nombre del mapa leídos de config.xml (<scene><map .../></scene>)
	std::string mapPath = configParameters.child("map").attribute("path").as_string();
	std::string mapName = configParameters.child("map").attribute("name").as_string();
	Engine::GetInstance().map->Load(mapPath, mapName);

	// Colocar al player en el punto de spawn del mapa.
	// El punto marca los pies, así que el centro del cuerpo va medio sprite más arriba.
	Vector2D spawn = Engine::GetInstance().map->GetPlayerSpawn();
	player->pbody->SetPosition((int)spawn.getX(), (int)spawn.getY() - player->texH / 2);

	// Crear un checkpoint por cada punto de la capa "Checkpoints" del mapa
	for (const Vector2D& pos : Engine::GetInstance().map->GetCheckpoints())
	{
		auto checkpoint = Engine::GetInstance().entityManager->CreateEntity(EntityType::CHECKPOINT);
		checkpoint->SetParameters(Engine::GetInstance().entityManager->configParameters.child("checkpoint"));
		checkpoint->position = pos;
	}
	// Crear los enemigos de la capa "Enemies" del mapa, con la sección del config de su tipo
	for (const EnemySpawn& spawn : Engine::GetInstance().map->GetEnemySpawns())
	{
		EntityType type;
		if (spawn.type == "bat") type = EntityType::BAT;
		else if (spawn.type == "skeleton") type = EntityType::SKELETON;
		else
		{
			LOG("Unknown enemy type '%s' (id %d)", spawn.type.c_str(), spawn.id);
			continue;
		}

		auto enemy = std::dynamic_pointer_cast<Enemy>(Engine::GetInstance().entityManager->CreateEntity(type));
		enemy->SetParameters(Engine::GetInstance().entityManager->configParameters.child(spawn.type.c_str()));
		enemy->position = spawn.position;
		enemy->mapId = spawn.id;
	}

	// Imagen del menú de ayuda (H), ruta desde config.xml
	helpTexture = Engine::GetInstance().textures->Load(configParameters.child("help").attribute("path").as_string());

	return true;
}

// Called each loop iteration
bool Scene::PreUpdate()
{
	return true;
}

// Called each loop iteration
bool Scene::Update(float dt)
{
	// H: mostrar / ocultar el menú de ayuda
	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_H) == KEY_DOWN) {
		showHelp = !showHelp;
	}

	UpdateCamera();
	return true;
}

// Called each loop iteration
bool Scene::PostUpdate()
{
	bool ret = true;

	if(Engine::GetInstance().input->GetKey(SDL_SCANCODE_ESCAPE) == KEY_DOWN)
		ret = false;

	// Dibujar el menú de ayuda fijo en pantalla (speed 0 = no se mueve con la cámara)
	if (showHelp && helpTexture != nullptr) {
		Engine::GetInstance().render->DrawTexture(helpTexture, 10, 10, nullptr, false, 0.0f);
	}

	return ret;
}

// Called before quitting
bool Scene::CleanUp()
{
	LOG("Freeing scene");

	if (helpTexture != nullptr) {
		Engine::GetInstance().textures->UnLoad(helpTexture);
		helpTexture = nullptr;
	}

	return true;
}

void Scene::UpdateCamera()
{
	// Tamaño de la ventana en píxeles de pantalla y escala del config
	int screenW, screenH;
	Engine::GetInstance().window->GetWindowSize(screenW, screenH);
	float scale = Engine::GetInstance().window->GetScale();

	// Tamaño del mapa en píxeles del mapa
	Vector2D mapSize = Engine::GetInstance().map->GetMapSizeInPixels();

	// Cámara que deja al player en el centro de la pantalla
	float camX = screenW / 2.0f - player->position.getX() * scale;
	// Vertical con zona muerta: la cámara solo se mueve si el player
    // sale de una franja alrededor del centro de la pantalla
	float deadZoneY = configParameters.child("camera").attribute("deadZoneY").as_float();
	float camY = Engine::GetInstance().render->camera.y;

	float playerScreenY = camY + player->position.getY() * scale;   // dónde está el player en la pantalla
	
	float lookDown = configParameters.child("camera").attribute("lookDown").as_float();
	float zoneCenter = screenH / 2.0f - lookDown; 
	float zoneTop = zoneCenter - deadZoneY;
	float zoneBottom = zoneCenter + deadZoneY;

	if (playerScreenY < zoneTop)         camY += zoneTop - playerScreenY;       // se sale por arriba: la cámara sube
	else if (playerScreenY > zoneBottom) camY -= playerScreenY - zoneBottom;    // se sale por abajo: la cámara baja

	// Límites: no enseñar nada fuera del mapa.
	// Si el mapa es más pequeño que la pantalla, la cámara se queda en 0.
	float minX = std::min(screenW - mapSize.getX() * scale, 0.0f);
	// La cámara no baja hasta el final: las últimas filas (fondo de los pozos) quedan fuera de pantalla
	float hiddenBottom = configParameters.child("camera").attribute("hiddenBottom").as_float();
	float minY = std::min(screenH - (mapSize.getY() - hiddenBottom) * scale, 0.0f);

	Engine::GetInstance().render->camera.x = std::clamp(camX, minX, 0.0f);
	Engine::GetInstance().render->camera.y = std::clamp(camY, minY, 0.0f);
}

Vector2D Scene::GetPlayerPosition() const
{
	return player->position;
}

void Scene::ResetEnemies()
{
	for (const auto& entity : Engine::GetInstance().entityManager->entities)
	{
		// dynamic_pointer_cast devuelve nullptr si la entidad no es un enemigo (el player, un checkpoint…)
		auto enemy = std::dynamic_pointer_cast<Enemy>(entity);
		if (enemy != nullptr) enemy->ResetToSpawn();
	}
}

void Scene::OnEnemyKilled()
{
	player->RefillAmmo();
}