#include "Engine.h"
#include "Render.h"
#include "Textures.h"
#include "Map.h"
#include "Log.h"
#include "Physics.h"

#include <iterator>
#include <algorithm>
#include <cmath>

Map::Map() : Module(), mapLoaded(false)
{
	name = "map";
}

// Destructor
Map::~Map()
{}

// Called before render is available
bool Map::Awake()
{
	LOG("Loading Map Parser");

	return true;
}

bool Map::Start()
{
	return true;
}

bool Map::PostUpdate()
{
	bool ret = true;

	if (mapLoaded) {

		// L07: TODO 5: Draw every tile in every layer
		for (const auto& layer : mapData.layers) {

			// L09: TODO 7: Implement a method to get the value of a custom property and check if the layer is visible before drawing
			const Properties::Property* property = layer.properties.GetProperty("Draw");
			if (property != nullptr && property->value == true) { //We only enter if the Draw property is set to true

				for (int i = 0; i < mapData.width; i++) {
					for (int j = 0; j < mapData.height; j++) {

						// L07: TODO 9: Get the gid, look up its rect in the tileset, convert
						// tile coordinates to world coordinates, then draw
						int gid = layer.Get(i, j);

						// L09: TODO 3: Obtain the tile set using GetTilesetFromTileId
						if (gid != 0) {
							const TileSet* tileSet = GetTilesetFromTileId(gid);

							SDL_Rect tileRect = tileSet->GetRect(gid);
							Vector2D mapCoord = MapToWorld(i, j);
							Engine::GetInstance().render->DrawTexture(tileSet->texture, (int)mapCoord.getX(), (int)mapCoord.getY(), &tileRect);
						}

					}
				}
			}
		}
	}

	return ret;
}

// Called before quitting
bool Map::CleanUp()
{
	LOG("Unloading map");
	return Unload();
}

// Descarga el mapa actual para poder cargar otro (segundo nivel en el A2)
bool Map::Unload()
{
	// Borrar los cuerpos de física de los colliders
	for (PhysBody* body : colliders) {
		Engine::GetInstance().physics->DeletePhysBody(body);
	}
	colliders.clear();

	// L06: TODO 2: Unload every tileset's texture
	for (const auto& tileset : mapData.tilesets) {
		Engine::GetInstance().textures->UnLoad(tileset.texture);
	}
	mapData.tilesets.clear();

	// L07: TODO 2: Clear the layers
	mapData.layers.clear();

	// Datos propios del mapa
	tileTypes.clear();
	tileColliderShapes.clear();
	playerSpawn = Vector2D(0.0f, 0.0f);
	checkpoints.clear();
	mapLoaded = false;
	enemySpawns.clear();

	return true;
}

// Load new map
bool Map::Load(std::string path, std::string fileName)
{
	bool ret = false;
	// Si ya había un mapa cargado, descargarlo antes de cargar el nuevo
	if (mapLoaded) Unload();

	// Assigns the name of the map file and the path
	mapFileName = fileName;
	mapPath = path;
	std::string mapPathName = mapPath + mapFileName;

	pugi::xml_document mapFileXML;
	pugi::xml_parse_result result = mapFileXML.load_file(mapPathName.c_str());

	if (!result)
	{
		LOG("Could not load map xml file %s. pugi error: %s", mapPathName.c_str(), result.description());
		ret = false;
	}
	else {

		// L06: TODO 3: Read the <map> node's attributes into mapData
		pugi::xml_node mapNode = mapFileXML.child("map");
		mapData.width = mapNode.attribute("width").as_int();
		mapData.height = mapNode.attribute("height").as_int();
		mapData.tileWidth = mapNode.attribute("tilewidth").as_int();
		mapData.tileHeight = mapNode.attribute("tileheight").as_int();

		// L06: TODO 4: Load every <tileset>, including its image; a missing
		// image fails the whole load instead of silently drawing nothing later
		ret = true;

		for (pugi::xml_node tilesetNode = mapNode.child("tileset"); tilesetNode; tilesetNode = tilesetNode.next_sibling("tileset"))
		{
			TileSet tileSet;
			tileSet.firstGid = tilesetNode.attribute("firstgid").as_int();
			tileSet.name = tilesetNode.attribute("name").as_string();
			tileSet.tileWidth = tilesetNode.attribute("tilewidth").as_int();
			tileSet.tileHeight = tilesetNode.attribute("tileheight").as_int();
			tileSet.spacing = tilesetNode.attribute("spacing").as_int();
			tileSet.margin = tilesetNode.attribute("margin").as_int();
			tileSet.tileCount = tilesetNode.attribute("tilecount").as_int();
			tileSet.columns = tilesetNode.attribute("columns").as_int();

			std::string imgName = tilesetNode.child("image").attribute("source").as_string();
			tileSet.texture = Engine::GetInstance().textures->Load((mapPath + imgName).c_str());

			if (tileSet.texture == NULL) {
				LOG("Could not load tileset image %s", (mapPath + imgName).c_str());
				ret = false;
			}
			
			// Guardar las propiedades de cada tile que las tenga (tileset de colisiones):
			// "type", y la forma del collider "colliderSize" + "colliderSide"
			for (pugi::xml_node tileNode = tilesetNode.child("tile"); tileNode; tileNode = tileNode.next_sibling("tile"))
			{
				int localId = tileNode.attribute("id").as_int();
				int gid = tileSet.firstGid + localId;

				for (pugi::xml_node prop = tileNode.child("properties").child("property"); prop; prop = prop.next_sibling("property"))
				{
					std::string propName = prop.attribute("name").as_string();

					if (propName == "type")
						tileTypes[gid] = prop.attribute("value").as_string();
					else if (propName == "colliderSize")
						tileColliderShapes[gid].size = prop.attribute("value").as_int();
					else if (propName == "colliderSide")
						tileColliderShapes[gid].side = prop.attribute("value").as_string();
				}
			}

			mapData.tilesets.push_back(tileSet);
		}

		// L07: TODO 3: Load every <layer>
		for (pugi::xml_node layerNode = mapNode.child("layer"); layerNode; layerNode = layerNode.next_sibling("layer"))
		{
			// L07: TODO 4: Read one layer's attributes and its tile data
			MapLayer layer;
			layer.id = layerNode.attribute("id").as_int();
			layer.name = layerNode.attribute("name").as_string();
			layer.width = layerNode.attribute("width").as_int();
			layer.height = layerNode.attribute("height").as_int();

			// L09: TODO 6: Call Load Layer Properties
			LoadLayerProperties(layerNode, layer.properties);

			pugi::xml_node dataNode = layerNode.child("data");
			for (pugi::xml_node tileNode = dataNode.child("tile"); tileNode; tileNode = tileNode.next_sibling("tile"))
			{
				int gid = tileNode.attribute("gid").as_int();
				layer.tiles.push_back(gid);
			}
			mapData.layers.push_back(layer);
		}

		// Leer las capas de objetos: el spawn del player ("Spawn") y los checkpoints ("Checkpoints")
		for (pugi::xml_node objGroup = mapNode.child("objectgroup"); objGroup; objGroup = objGroup.next_sibling("objectgroup"))
		{
			if (std::string(objGroup.attribute("name").as_string()) == "Spawn")
			{
				for (pugi::xml_node obj = objGroup.child("object"); obj; obj = obj.next_sibling("object"))
				{
					if (std::string(obj.attribute("name").as_string()) == "player")
					{
						playerSpawn.setX(obj.attribute("x").as_float());
						playerSpawn.setY(obj.attribute("y").as_float());
						LOG("Player spawn: %.0f, %.0f", playerSpawn.getX(), playerSpawn.getY());
					}
				}
			}
			// Puntos de la capa de objetos "Checkpoints"
			else if (std::string(objGroup.attribute("name").as_string()) == "Checkpoints")
			{
				for (pugi::xml_node obj = objGroup.child("object"); obj; obj = obj.next_sibling("object"))
				{
					checkpoints.push_back(Vector2D(obj.attribute("x").as_float(), obj.attribute("y").as_float()));
				}
				LOG("Checkpoints: %d", (int)checkpoints.size());
			}

			// Enemigos de la capa de objetos "Enemies": el tipo está en la Clase del objeto en Tiled
			else if (std::string(objGroup.attribute("name").as_string()) == "Enemies")
			{
				for (pugi::xml_node obj = objGroup.child("object"); obj; obj = obj.next_sibling("object"))
				{
					EnemySpawn spawn;
					spawn.id = obj.attribute("id").as_int();
					// Tiled guarda la Clase como "type" o como "class" según la versión
					spawn.type = obj.attribute("type").as_string();
					if (spawn.type.empty()) spawn.type = obj.attribute("class").as_string();
					spawn.position = Vector2D(obj.attribute("x").as_float(), obj.attribute("y").as_float());
					enemySpawns.push_back(spawn);
				}
				LOG("Enemies: %d", (int)enemySpawns.size());
			}
		}

		// Tolerancia de los colliders de daño, en píxeles por lado (config)
		int damageMargin = configParameters.child("damageMargin").attribute("value").as_int(0);

		// L09: TODO 8: Create colliders from map metadata
		// Replace L08 TODO 3 with a loop that builds one
		// rectangle collider per collider tile, for any layer whose "Collision"
		// property is true.
		for (const auto& layer : mapData.layers)
		{
			const Properties::Property* collisionLayer = layer.properties.GetProperty("Collision");
			if (collisionLayer != nullptr && collisionLayer->value == true) {
				// Fila a fila (j fuera, i dentro) para poder juntar tiles seguidos en horizontal
				for (int j = 0; j < mapData.height; j++) {
					for (int i = 0; i < mapData.width; i++) {

						int gid = layer.Get(i, j);
						auto typeIt = tileTypes.find(gid);
						if (gid == 0 || typeIt == tileTypes.end()) continue;

						// Tipo de collider según la propiedad "type" del tile en Tiled
						ColliderType ctype = ColliderType::UNKNOWN;
						if (typeIt->second == "platform")    ctype = ColliderType::PLATFORM;
						else if (typeIt->second == "damage") ctype = ColliderType::DAMAGE;
						else if (typeIt->second == "void")   ctype = ColliderType::VOID;

						Vector2D mapCoord = MapToWorld(i, j);
						int tileX = (int)mapCoord.getX();
						int tileY = (int)mapCoord.getY();

						// Por defecto, el collider ocupa el tile entero
						int w = mapData.tileWidth;
						int h = mapData.tileHeight;
						int centerX = tileX + w / 2;
						int centerY = tileY + h / 2;

						auto shapeIt = tileColliderShapes.find(gid);
						bool hasShape = (shapeIt != tileColliderShapes.end() && shapeIt->second.size > 0);
						
						if (hasShape) {
							int size = shapeIt->second.size;
							const std::string& side = shapeIt->second.side;

							if (side == "bottom") { h = size; centerY = tileY + mapData.tileHeight - size / 2; }
							else if (side == "top") { h = size; centerY = tileY + size / 2; }
							else if (side == "left") { w = size; centerX = tileX + size / 2; }
							else if (side == "right") { w = size; centerX = tileX + mapData.tileWidth - size / 2; }
						}
						else{
							int run = 1; 
							while (i + run < mapData.width) {
								int nextGid = layer.Get(i + run, j);
								auto nextType = tileTypes.find(nextGid);
								if (nextGid == 0 || nextType == tileTypes.end() || nextType->second != typeIt->second) break;

								auto nextShape = tileColliderShapes.find(nextGid);
								if (nextShape != tileColliderShapes.end() && nextShape->second.size > 0) break;

								run++;
							}

							w = run * mapData.tileWidth;
							centerX = tileX + w / 2;
							i += run - 1; // saltar los tiles que ya forman parte de este rectángulo

						}

						// Los colliders de daño son un poco más pequeños que su dibujo: solo matan si de verdad tocas el pincho
						if (ctype == ColliderType::DAMAGE)
						{
							w = std::max(1, w - 2 * damageMargin);
							h = std::max(1, h - 2 * damageMargin);
						}

						PhysBody* body = Engine::GetInstance().physics->CreateRectangle(centerX, centerY, w, h, bodyType::STATIC);
						body->ctype = ctype;
						colliders.push_back(body);
					}
				}
			}
		}
		
		// L06: TODO 5: LOG all the data loaded, iterating all tilesets
		if (ret == true)
		{
			LOG("Successfully parsed map XML file: %s", fileName.c_str());
			LOG("width : %d height : %d", mapData.width, mapData.height);
			LOG("tile_width : %d tile_height : %d", mapData.tileWidth, mapData.tileHeight);
			LOG("Tilesets----");

			for (const auto& tileset : mapData.tilesets) {
				LOG("name : %s firstgid : %d", tileset.name.c_str(), tileset.firstGid);
				LOG("tile width : %d tile height : %d", tileset.tileWidth, tileset.tileHeight);
				LOG("spacing : %d margin : %d", tileset.spacing, tileset.margin);
			}

			// L07: TODO 3: LOG every layer too
			LOG("Layers----");
			for (const auto& layer : mapData.layers) {
				LOG("id : %d name : %s", layer.id, layer.name.c_str());
				LOG("Layer width : %d Layer height : %d", layer.width, layer.height);
			}
		}
		else {
			LOG("Error while parsing map file: %s", mapPathName.c_str());
		}

		if (mapFileXML) mapFileXML.reset();
	}

	mapLoaded = ret;
	return ret;
}

// L07: TODO 8: Translate tile coordinates (i, j) into world (pixel) coordinates
Vector2D Map::MapToWorld(int x, int y) const
{
	Vector2D ret;

	ret.setX((float)(x * mapData.tileWidth));
	ret.setY((float)(y * mapData.tileHeight));

	return ret;
}

// L09: TODO 2: Implement function to the Tileset based on a tile id
const TileSet* Map::GetTilesetFromTileId(int gid) const
{
	for (const auto& tileset : mapData.tilesets)
	{
		if (gid >= tileset.firstGid && gid < tileset.firstGid + tileset.tileCount)
			return &tileset;  
	}

	LOG("Map: gid %d does not belong to any tileset", gid);
	return nullptr;
}

// L09: TODO 6: Load a group of properties from a node and fill a list with it
bool Map::LoadLayerProperties(pugi::xml_node& layerNode, Properties& properties)
{
	bool ret = true;
	for (pugi::xml_node propertyNode = layerNode.child("properties").child("property"); propertyNode; propertyNode = propertyNode.next_sibling("property"))
	{
		Properties::Property property;
		property.name = propertyNode.attribute("name").as_string();
		property.value = propertyNode.attribute("value").as_bool(); // we assume the property is a boolean for simplicity; adjust as needed
		properties.propertyList.push_back(property);
	}
	return ret;
}

// L10: TODO 8: Return the map's total size in pixels (width/height in
// tiles times tile size) -- used to clamp the camera to the map's edges
Vector2D Map::GetMapSizeInPixels() {
	Vector2D mapSize;
	mapSize.setX((float)(mapData.width * mapData.tileWidth));
	mapSize.setY((float)(mapData.height * mapData.tileHeight));
	return mapSize;
}

Vector2D Map::GetPlayerSpawn() const
{
	return playerSpawn;
}

const std::vector<Vector2D>& Map::GetCheckpoints() const
{
	return checkpoints;
}

// L11: de píxeles del mundo a casilla del mapa (lo contrario de MapToWorld)
Vector2D Map::WorldToMap(int x, int y) const
{
	return Vector2D((float)std::floor((float)x / mapData.tileWidth),
		(float)std::floor((float)y / mapData.tileHeight));
}

Vector2D Map::GetMapSizeInTiles() const
{
	return Vector2D((float)mapData.width, (float)mapData.height);
}

int Map::GetTileWidth() const
{
	return mapData.tileWidth;
}

int Map::GetTileHeight() const
{
	return mapData.tileHeight;
}

// L11: la capa de patrones que tiene la propiedad Navigation = true
const MapLayer* Map::GetNavigationLayer() const
{
	for (const auto& layer : mapData.layers)
	{
		const Properties::Property* nav = layer.properties.GetProperty("Navigation");
		if (nav != nullptr && nav->value) return &layer;
	}
	return nullptr;
}

const std::vector<EnemySpawn>& Map::GetEnemySpawns() const
{
	return enemySpawns;
}
