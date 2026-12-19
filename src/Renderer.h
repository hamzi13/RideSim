//
// Created by 016 on 11/2/2026.
//

#ifndef RIDESIM_RENDERER_H
#define RIDESIM_RENDERER_H

#include "raylib.h"
#include "MapTypes.h"

void findMapCenter(Node* nodes, int nodeCount, double& centerLat, double& centerLon);

Vector2 projectPoint(double lat, double lon, double centerLat, double centerLon);

Vector2* projectNodes(Node* nodes, int nodeCount);

Vector2* projectShapes(ShapePoint* shapes, int shapeCount, Node* nodes, int nodeCount);

bool edgeIsVisible(Vector2* positions, Vector2* shapePositions, const Edge& edge, float minX, float minY, float maxX, float maxY);

void drawRoads(Vector2* positions, Vector2* shapePositions, Edge* edges, int edgeCount, Camera2D camera, int screenWidth, int screenHeight, bool* edgeClosed);

#endif //RIDESIM_RENDERER_H
