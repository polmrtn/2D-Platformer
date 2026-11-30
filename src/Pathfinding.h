#pragma once

#include <vector>
#include "Vector2D.h"

struct MapLayer;
class Map;

// Qué casillas puede usar cada tipo de enemigo
enum class NavMode
{
	FLYING,   // murciélago: cualquier casilla libre, en las 4 direcciones
	WALKING   // esqueleto: anda por el suelo y cae a las plataformas de abajo, nunca sube
};

// A* sobre la capa "Navigation" del mapa (basado en el Pathfinding de L11-L13).
// Cada enemigo tiene el suyo: así cada uno guarda su propio camino.
class Pathfinding
{
public:

	Pathfinding();

	// Busca un camino de start a goal (en casillas). Si lo encuentra, devuelve true
	// y lo deja en GetPath(), ordenado de start a goal.
	// maxNodes limita cuántas casillas puede explorar, para que una búsqueda imposible no se coma el frame.
	bool FindPath(const Vector2D& start, const Vector2D& goal, NavMode mode, int maxNodes = 3000);

	// Dentro del mapa y sin ningún tile pintado en la capa "Navigation"
	bool IsWalkable(int x, int y) const;

	const std::vector<Vector2D>& GetPath() const { return path; }
	void ClearPath() { path.clear(); }

	// Dibuja el camino actual (para el modo debug, F9)
	void DrawPath() const;

private:

	// Casilla con algo sólido justo debajo (para el esqueleto)
	bool HasGround(int x, int y) const;

	// Casillas a las que se puede pasar desde "tile", según el tipo de enemigo
	void GetNeighbors(const Vector2D& tile, NavMode mode, std::vector<Vector2D>& out) const;

	Map* map = nullptr;
	const MapLayer* layerNav = nullptr;
	int width = 0;
	int height = 0;

	// Rejillas del tamaño del mapa (en casillas), creadas una vez y reutilizadas en cada búsqueda
	std::vector<std::vector<bool>> visited;
	std::vector<std::vector<int>> costSoFar;
	std::vector<std::vector<Vector2D>> breadcrumbs;   // de qué casilla venimos

	std::vector<Vector2D> path;                        // resultado: de start a goal
};