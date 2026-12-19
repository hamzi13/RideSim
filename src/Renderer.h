//
// Created by 016 on 11/2/2026.
//

#ifndef RIDESIM_RENDERER_H
#define RIDESIM_RENDERER_H

#include "raylib.h"
#include "MapTypes.h"

const int ROAD_CLASS_COUNT = 5;

struct EdgeBox {
    float minX;
    float minY;
    float maxX;
    float maxY;
};

struct DrawIndex {
    EdgeBox* edgeBoxes;     // freed by freeDrawIndex
    int* edgesByClass;      // freed by freeDrawIndex
    int classStart[ROAD_CLASS_COUNT + 1];
};

void findMapCenter(Node* nodes, int nodeCount, double& centerLat, double& centerLon);

Vector2 projectPoint(double lat, double lon, double centerLat, double centerLon);

Vector2* projectNodes(Node* nodes, int nodeCount);

Vector2* projectShapes(ShapePoint* shapes, int shapeCount, Node* nodes, int nodeCount);

void buildDrawIndex(DrawIndex& drawIndex, Vector2* positions, Vector2* shapePositions, Edge* edges, int edgeCount);

void freeDrawIndex(DrawIndex& drawIndex);

bool edgeIsVisible(const EdgeBox& box, float minX, float minY, float maxX, float maxY);

int drawRoads(Vector2* positions, Vector2* shapePositions, Edge* edges, int edgeCount, const DrawIndex& drawIndex, Camera2D camera, int screenWidth, int screenHeight, bool* edgeClosed);

#endif //RIDESIM_RENDERER_H
