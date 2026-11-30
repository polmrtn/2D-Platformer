#include "Pathfinding.h"
#include "Engine.h"
#include "Map.h"
#include "Render.h"
#include "Log.h"
#include <queue>
#include <algorithm>

Pathfinding::Pathfinding()
{
	map = Engine::GetInstance().map.get();

	// La capa de patrones con la propiedad Navigation = true
	layerNav = map->GetNavigationLayer();
	if (layerNav == nullptr) LOG("Pathfinding: the map has no layer with Navigation = true");

	Vector2D size = map->GetMapSizeInTiles();
	width = (int)size.getX();
	height = (int)size.getY();

	// Igual que en L12: las rejillas se crean una sola vez y en cada búsqueda solo se limpian
	visited.assign(width, std::vector<bool>(height, false));
	costSoFar.assign(width, std::vector<int>(height, 0));
	breadcrumbs.assign(width, std::vector<Vector2D>(height, Vector2D(-1, -1)));
}

// L11: transitable = dentro del mapa y sin ningún tile en la capa Navigation
bool Pathfinding::IsWalkable(int x, int y) const
{
	if (layerNav == nullptr) return false;
	if (x < 0 || y < 0 || x >= width || y >= height) return false;
	return layerNav->Get(x, y) == 0;
}

bool Pathfinding::HasGround(int x, int y) const
{
	// Hay suelo si la casilla de debajo no es transitable (o es el borde del mapa)
	return !IsWalkable(x, y + 1);
}

void Pathfinding::GetNeighbors(const Vector2D& tile, NavMode mode, std::vector<Vector2D>& out) const
{
	out.clear();
	int x = (int)tile.getX();
	int y = (int)tile.getY();

	if (mode == NavMode::FLYING)
	{
		// 4 direcciones, como en L11
		if (IsWalkable(x + 1, y)) out.push_back(Vector2D((float)x + 1, (float)y));
		if (IsWalkable(x - 1, y)) out.push_back(Vector2D((float)x - 1, (float)y));
		if (IsWalkable(x, y + 1)) out.push_back(Vector2D((float)x, (float)y + 1));
		if (IsWalkable(x, y - 1)) out.push_back(Vector2D((float)x, (float)y - 1));
	}
	else // WALKING
	{
		// En el aire solo se puede caer
		if (!HasGround(x, y))
		{
			if (IsWalkable(x, y + 1)) out.push_back(Vector2D((float)x, (float)y + 1));
			return;
		}

		// Sobre el suelo: andar a izquierda o derecha (si esa casilla no tiene suelo, desde ahí caerá)
		if (IsWalkable(x + 1, y)) out.push_back(Vector2D((float)x + 1, (float)y));
		if (IsWalkable(x - 1, y)) out.push_back(Vector2D((float)x - 1, (float)y));
	}
}

// L13: A* con heurística Manhattan, recorriendo la frontera hasta llegar al destino
bool Pathfinding::FindPath(const Vector2D& start, const Vector2D& goal, NavMode mode, int maxNodes)
{
	path.clear();

	int sx = (int)start.getX(), sy = (int)start.getY();
	int gx = (int)goal.getX(), gy = (int)goal.getY();
	if (!IsWalkable(sx, sy) || !IsWalkable(gx, gy)) return false;

	// Limpiar las rejillas de la búsqueda anterior
	for (int i = 0; i < width; i++)
		for (int j = 0; j < height; j++)
		{
			visited[i][j] = false;
			breadcrumbs[i][j] = Vector2D(-1, -1);
		}

	// Frontera ordenada por f = g + h (la más barata primero)
	std::priority_queue<std::pair<int, Vector2D>,
		std::vector<std::pair<int, Vector2D>>,
		std::greater<std::pair<int, Vector2D>>> frontier;

	visited[sx][sy] = true;
	costSoFar[sx][sy] = 0;
	breadcrumbs[sx][sy] = start;   // la casilla inicial apunta a sí misma: ahí se para la reconstrucción
	frontier.push(std::make_pair(0, start));

	std::vector<Vector2D> neighbors;
	int expanded = 0;

	while (!frontier.empty() && expanded < maxNodes)
	{
		Vector2D current = frontier.top().second;
		frontier.pop();
		expanded++;

		int cx = (int)current.getX(), cy = (int)current.getY();

		// L12: destino alcanzado -> seguir las migas hacia atrás
		if (cx == gx && cy == gy)
		{
			Vector2D tile = current;
			path.push_back(tile);
			while (!(breadcrumbs[(int)tile.getX()][(int)tile.getY()] == tile))
			{
				tile = breadcrumbs[(int)tile.getX()][(int)tile.getY()];
				path.push_back(tile);
			}
			std::reverse(path.begin(), path.end());   // de start a goal
			return true;
		}

		GetNeighbors(current, mode, neighbors);
		for (const Vector2D& n : neighbors)
		{
			int nx = (int)n.getX(), ny = (int)n.getY();
			int g = costSoFar[cx][cy] + 1;

			if (!visited[nx][ny] || g < costSoFar[nx][ny])
			{
				visited[nx][ny] = true;
				costSoFar[nx][ny] = g;
				breadcrumbs[nx][ny] = current;
				int h = (int)n.distanceManhattan(goal);
				frontier.push(std::make_pair(g + h, n));
			}
		}
	}

	return false;   // no hay camino (o se ha superado maxNodes)
}

void Pathfinding::DrawPath() const
{
	int tw = map->GetTileWidth();
	int th = map->GetTileHeight();

	// Un cuadrado amarillo semitransparente en el centro de cada casilla del camino
	for (const Vector2D& tile : path)
	{
		Vector2D world = map->MapToWorld((int)tile.getX(), (int)tile.getY());
		SDL_Rect rect = { (int)world.getX() + tw / 4, (int)world.getY() + th / 4, tw / 2, th / 2 };
		Engine::GetInstance().render->DrawRectangle(rect, 255, 220, 0, 170);
	}
}