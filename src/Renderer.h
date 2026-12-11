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

Camera2D makeFitCamera(Vector2* positions, int nodeCount, int screenWidth, int screenHeight);

void updateCamera(Camera2D& camera);

void drawRoads(Vector2* positions, Vector2* shapePositions, Edge* edges, int edgeCount, float zoom);

#endif //RIDESIM_RENDERER_H
