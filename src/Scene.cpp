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
#include "Checkpoint.h"

#include <cmath>

// Ruta relativa: se guarda junto al .exe (y al config.xml), nunca dentro de Assets/
static const char* SAVE_FILE = "savegame.xml";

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
	enemyDeathFxId = Engine::GetInstance().audio->LoadFx(configParameters.child("sounds").attribute("enemyDeath").as_string());
	checkpointFxId = Engine::GetInstance().audio->LoadFx(configParameters.child("sounds").attribute("checkpoint").as_string());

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
	// Icono del contador de shurikens (HUD)
	hudShuriken = Engine::GetInstance().textures->Load(configParameters.child("hud").attribute("shuriken").as_string());
	hudIconSize = configParameters.child("hud").attribute("iconSize").as_int(hudIconSize);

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
	// F5 guarda y F6 carga
	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_F5) == KEY_DOWN) SaveGame();
	if (Engine::GetInstance().input->GetKey(SDL_SCANCODE_F6) == KEY_DOWN) LoadGame();

	UpdateCamera();
	return true;
}

// Called each loop iteration
bool Scene::PostUpdate()
{
	bool ret = true;

	if(Engine::GetInstance().input->GetKey(SDL_SCANCODE_ESCAPE) == KEY_DOWN)
		ret = false;
	
	DrawHUD();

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
	if (hudShuriken != nullptr)
	{
		Engine::GetInstance().textures->UnLoad(hudShuriken);
		hudShuriken = nullptr;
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
	Engine::GetInstance().audio->PlayFx(enemyDeathFxId);
	player->RefillAmmo();
}
void Scene::SaveGame()
{
	pugi::xml_document doc;
	pugi::xml_node root = doc.append_child("savegame");

	// Player
	pugi::xml_node playerNode = root.append_child("player");
	playerNode.append_attribute("x") = player->position.getX();
	playerNode.append_attribute("y") = player->position.getY();
	playerNode.append_attribute("ammo") = player->GetAmmo();
	playerNode.append_attribute("hasCheckpoint") = player->HasCheckpoint();
	playerNode.append_attribute("checkpointX") = player->GetCheckpoint().getX();
	playerNode.append_attribute("checkpointY") = player->GetCheckpoint().getY();

	// Checkpoints y enemigos: se recorren todas las entidades y se mira de qué tipo es cada una
	pugi::xml_node checkpointsNode = root.append_child("checkpoints");
	pugi::xml_node enemiesNode = root.append_child("enemies");

	for (const auto& entity : Engine::GetInstance().entityManager->entities)
	{
		if (auto checkpoint = std::dynamic_pointer_cast<Checkpoint>(entity))
		{
			pugi::xml_node node = checkpointsNode.append_child("checkpoint");
			node.append_attribute("x") = checkpoint->position.getX();
			node.append_attribute("y") = checkpoint->position.getY();
			node.append_attribute("activated") = checkpoint->IsActivated();
		}
		else if (auto enemy = std::dynamic_pointer_cast<Enemy>(entity))
		{
			pugi::xml_node node = enemiesNode.append_child("enemy");
			node.append_attribute("id") = enemy->mapId;
			node.append_attribute("x") = enemy->position.getX();
			node.append_attribute("y") = enemy->position.getY();
			node.append_attribute("dead") = enemy->IsDead();
		}
	}

	if (doc.save_file(SAVE_FILE)) LOG("Game saved to %s", SAVE_FILE);
	else LOG("Could not save the game to %s", SAVE_FILE);
}

void Scene::LoadGame()
{
	pugi::xml_document doc;
	if (!doc.load_file(SAVE_FILE))
	{
		LOG("No save file (%s): nothing to load", SAVE_FILE);
		return;
	}
	pugi::xml_node root = doc.child("savegame");

	// Player
	pugi::xml_node playerNode = root.child("player");
	player->LoadState(
		Vector2D(playerNode.attribute("x").as_float(), playerNode.attribute("y").as_float()),
		playerNode.attribute("hasCheckpoint").as_bool(),
		Vector2D(playerNode.attribute("checkpointX").as_float(), playerNode.attribute("checkpointY").as_float()),
		playerNode.attribute("ammo").as_int());

	// Cada checkpoint busca su línea por posición, y cada enemigo por su id de Tiled
	for (const auto& entity : Engine::GetInstance().entityManager->entities)
	{
		if (auto checkpoint = std::dynamic_pointer_cast<Checkpoint>(entity))
		{
			for (pugi::xml_node node : root.child("checkpoints").children("checkpoint"))
			{
				if (std::abs(node.attribute("x").as_float() - checkpoint->position.getX()) < 1.0f &&
					std::abs(node.attribute("y").as_float() - checkpoint->position.getY()) < 1.0f)
				{
					checkpoint->SetActivated(node.attribute("activated").as_bool());
					break;
				}
			}
		}
		else if (auto enemy = std::dynamic_pointer_cast<Enemy>(entity))
		{
			for (pugi::xml_node node : root.child("enemies").children("enemy"))
			{
				if (node.attribute("id").as_int() == enemy->mapId)
				{
					enemy->LoadState(node.attribute("dead").as_bool(),
						Vector2D(node.attribute("x").as_float(), node.attribute("y").as_float()));
					break;
				}
			}
		}
	}

	LOG("Game loaded from %s", SAVE_FILE);
}

// Contador de shurikens arriba a la derecha: los que quedan, enteros; los gastados, casi transparentes
void Scene::DrawHUD()
{
	if (hudShuriken == nullptr) return;

	int screenW, screenH;
	Engine::GetInstance().window->GetWindowSize(screenW, screenH);
	float scale = Engine::GetInstance().window->GetScale();

	int maxAmmo = player->GetMaxAmmo();
	int ammo = player->GetAmmo();
	int step = hudIconSize + 2;   // icono + 2 px de separación
	int margin = 6;

	// Coordenadas de pantalla divididas por la escala: DrawTexture con speed 0 las multiplica por la escala
	int startX = (int)(screenW / scale) - margin - maxAmmo * step;
	SDL_Rect frame = { 0, 0, hudIconSize, hudIconSize };   // primer fotograma del shuriken

	for (int i = 0; i < maxAmmo; i++)
	{
		SDL_SetTextureAlphaMod(hudShuriken, (i < ammo) ? 255 : 60);
		Engine::GetInstance().render->DrawTexture(hudShuriken, startX + i * step, margin, &frame, false, 0.0f);
	}
	SDL_SetTextureAlphaMod(hudShuriken, 255);
}

void Scene::OnCheckpointActivated()
{
	Engine::GetInstance().audio->PlayFx(checkpointFxId);
	SaveGame();
}