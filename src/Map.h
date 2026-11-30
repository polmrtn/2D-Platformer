#pragma once

#include "Module.h"
#include "Vector2D.h"
#include <SDL3/SDL_rect.h>
#include <string>
#include <vector>
#include <unordered_map>

struct SDL_Texture;

class PhysBody;

// L09: TODO 5: Define properties struct
struct Properties
{
	struct Property
	{
		std::string name;
		bool value;
	};

	std::vector<Property> propertyList;

	// L09: TODO 7: Implement a method to get the value of a custom property
	const Property* GetProperty(const std::string& name) const
	{
		for (const auto& property : propertyList) {
			if (property.name == name) return &property;
		}
		return nullptr;
	}
};

// L07: TODO 1: Create a struct to hold information for a single map layer
struct MapLayer
{
	int id;
	std::string name;
	int width;
	int height;
	std::vector<int> tiles;

	// L09: TODO 5: Define properties 
	Properties properties;

	// L07: TODO 6: Return the gid at tile (i, j)
	unsigned int Get(int i, int j) const
	{
		return tiles[(j * width) + i];
	}
};

// L06: TODO 2: Create a struct to hold information for a TileSet
// Ignore Terrain Types and Tile Types for now, but we want the image!
struct TileSet
{
	int firstGid;
	std::string name;
	int tileWidth;
	int tileHeight;
	int spacing;
	int margin;
	int tileCount;
	int columns;
	SDL_Texture* texture;

	// L07: TODO 7: Return the source rect for this gid within the tileset image
	SDL_Rect GetRect(unsigned int gid) const
	{
		SDL_Rect rect = { 0 };

		int relativeIndex = gid - firstGid;
		rect.w = tileWidth;
		rect.h = tileHeight;
		rect.x = margin + (tileWidth + spacing) * (relativeIndex % columns);
		rect.y = margin + (tileHeight + spacing) * (relativeIndex / columns);

		return rect;
	}
};

// L06: TODO 1: Create a struct needed to hold the information of the <map> node
struct MapData
{
	int width;
	int height;
	int tileWidth;
	int tileHeight;
	std::vector<TileSet> tilesets;

	// L07: TODO 2: Add a vector of MapLayer to MapData
	std::vector<MapLayer> layers;
};

// Collider más pequeño que el tile, pegado a uno de sus lados (p. ej. pinchos de medio tile)
struct ColliderShape
{
	int size = 0;          // grosor en píxeles
	std::string side;      // "bottom", "top", "left" o "right"
};

// Un enemigo colocado en la capa de objetos "Enemies" de Tiled
struct EnemySpawn
{
	int id = 0;              // id del objeto en Tiled
	std::string type;        // "bat" o "skeleton"
	Vector2D position;
};

class Map : public Module
{
public:

	Map();

	// Destructor
	virtual ~Map();

	// Called before render is available
	bool Awake();

	// Called before the first frame
	bool Start();

	// Called before rendering, after all Updates
	bool PostUpdate();

	// Called before quitting
	bool CleanUp();

	// Load new map
	bool Load(std::string path, std::string mapFileName);

	// Descarga el mapa actual: colliders, texturas, capas y datos
	bool Unload();

	// L07: TODO 8: Translate tile coordinates (i, j) into world (pixel) coordinates
	Vector2D MapToWorld(int i, int j) const;

	// L09: TODO 2: Implement function to the Tileset based on a tile id
	const TileSet* GetTilesetFromTileId(int gid) const;

	// L09: TODO 6: Load a group of properties 
	bool LoadLayerProperties(pugi::xml_node& layerNode, Properties& properties);

	// L10: TODO 8: Return the map's total size in pixels (width/height in
	// tiles times tile size) -- used to clamp the camera to the map's edges
	Vector2D GetMapSizeInPixels();

	// Posición del punto "player" de la capa de objetos "Spawn" del mapa
	Vector2D GetPlayerSpawn() const;

	// L11: ayudas para el pathfinding
	Vector2D WorldToMap(int x, int y) const;       // píxeles -> casilla
	Vector2D GetMapSizeInTiles() const;
	int GetTileWidth() const;
	int GetTileHeight() const;
	const MapLayer* GetNavigationLayer() const;    // la capa con Navigation = true

	const std::vector<Vector2D>& GetCheckpoints() const;
	const std::vector<EnemySpawn>& GetEnemySpawns() const;

public:
	std::string mapFileName;
	std::string mapPath;

private:
	bool mapLoaded;

	// L06: TODO 1: Declare a MapData member to hold the parsed map
	MapData mapData;

	// gid del tile -> valor de su propiedad "type" en Tiled ("platform", "damage", "void")
	std::unordered_map<int, std::string> tileTypes;

	// gid del tile -> forma de su collider (propiedades "colliderSize" y "colliderSide" en Tiled)
	std::unordered_map<int, ColliderShape> tileColliderShapes;

	// Posición de spawn del player leída del mapa
	Vector2D playerSpawn;

	std::vector<Vector2D> checkpoints;   // posiciones de la capa de objetos "Checkpoints"
	std::vector<EnemySpawn> enemySpawns;

	// Cuerpos de física creados para este mapa, para poder borrarlos al descargarlo
	std::vector<PhysBody*> colliders;
};
