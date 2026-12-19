#ifndef RIDESIM_ROUTEDRAW_H
#define RIDESIM_ROUTEDRAW_H

#include "raylib.h"
#include "MapTypes.h"
#include "Renderer.h"
#include "graph/Dijkstra.h"

int drawSearch(Vector2* positions, Vector2* shapePositions, Edge* edges, int nodeCount, const DrawIndex& drawIndex, double* dist, int* parentEdge, bool* visited, Camera2D camera, int screenWidth, int screenHeight);

void drawRoute(Vector2* positions, Vector2* shapePositions, Edge* edges, int* pathEdges, int shownCount, Camera2D camera);

void drawRouteMarkers(Vector2* positions, int startNode, int endNode, Camera2D camera);

#endif //RIDESIM_ROUTEDRAW_H
