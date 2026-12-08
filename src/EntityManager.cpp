#include "EntityManager.h"
#include "Player.h"
#include "Item.h"
#include "Engine.h"
#include "Textures.h"
#include "Scene.h"
#include "Log.h"
#include "Projectile.h"
#include "Checkpoint.h"
#include "Bat.h"
#include "Skeleton.h"

EntityManager::EntityManager() : Module()
{
	name = "entitymanager";
}

// Destructor
EntityManager::~EntityManager()
{}

// Called before render is available
bool EntityManager::Awake()
{
	LOG("Loading Entity Manager");
	return true;
}

bool EntityManager::Start()
{
	// Entities created during Awake() (e.g. Scene::Awake() creating the
	// player) are still pending -- initialise them before the first Update().
	InitialisePending();
	return true;
}

// Called before quitting
bool EntityManager::CleanUp()
{
	bool ret = true;

	for (const auto& entity : entities)
	{
		ret = ret && entity->CleanUp();
	}

	entities.clear();
	pending.clear();

	return ret;
}

std::shared_ptr<Entity> EntityManager::CreateEntity(EntityType type)
{
	std::shared_ptr<Entity> entity = nullptr;

	// L04: TODO 3a: Instantiate the entity for this type, add it to the
	// pending queue, and return it -- or return nullptr for an unknown type
	switch (type)
	{
	case EntityType::PLAYER:
		entity = std::make_shared<Player>();
		break;
	case EntityType::ITEM:
		entity = std::make_shared<Item>();
		break;
	case EntityType::CHECKPOINT:
		entity = std::make_shared<Checkpoint>();
		break;
	case EntityType::PROJECTILE:
		entity = std::make_shared<Projectile>();
		break;
	case EntityType::BAT:
		entity = std::make_shared<Bat>();
		break;
	case EntityType::SKELETON:
		entity = std::make_shared<Skeleton>();
		break;
	default:
		LOG("Error in EntityManager::CreateEntity: Unknown entity type");
		return nullptr;
	}

	pending.push_back(entity);

	return entity;
}

void EntityManager::DestroyEntity(std::shared_ptr<Entity> entity)
{
	entity->CleanUp();
	entities.remove(entity);
}

void EntityManager::AddEntity(std::shared_ptr<Entity> entity)
{
	if (entity != nullptr) pending.push_back(entity);
}

void EntityManager::InitialisePending()
{
	if (pending.empty()) return;

	std::list<std::shared_ptr<Entity>> batch;
	batch.swap(pending); // anything created during Start() lands in the next batch

	for (const auto& entity : batch) entity->Awake(); // all Awake first...
	for (const auto& entity : batch) entity->Start(); // ...then all Start

	entities.splice(entities.end(), batch);
}

bool EntityManager::Update(float dt)
{
	InitialisePending();

	bool ret = true;

	// List to store entities pending deletion
	std::list<std::shared_ptr<Entity>> pendingDelete;

	// Iterates over the entities and calls Update -- logic only
	for (const auto& entity : entities)
	{
		// If the entity is marked for deletion, add it to the pendingDelete list
		if (entity->pendingToDelete)
		{
			pendingDelete.push_back(entity);
		}
		// If the entity is not active, skip it
		if (entity->active == false) continue;
		ret = ret && entity->Update(dt);
	}

	// Now iterates over the pendingDelete list and destroys the entities
	for (const auto& entity : pendingDelete)
	{
		DestroyEntity(entity);
	}

	return ret;
}

bool EntityManager::PostUpdate()
{
	bool ret = true;

	// Primero todo lo demás (checkpoints, enemigos, balas…) y el player el último, para que quede por delante
	for (const auto& entity : entities)
	{
		if (!entity->active || !entity->renderable || entity->type == EntityType::PLAYER) continue;
		ret = ret && entity->Draw();
	}
	for (const auto& entity : entities)
	{
		if (!entity->active || !entity->renderable || entity->type != EntityType::PLAYER) continue;
		ret = ret && entity->Draw();
	}

	return ret;
}
