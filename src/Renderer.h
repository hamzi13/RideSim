//
// Created by 016 on 11/2/2026.
//

#ifndef RIDESIM_RENDERER_H
#define RIDESIM_RENDERER_H

#include "raylib.h"
#include "MapTypes.h"

Vector2* projectNodes(Node* nodes, int nodeCount);

Camera2D makeFitCamera(Vector2* positions, int nodeCount, int screenWidth, int screenHeight);

void updateCamera(Camera2D& camera);

void drawRoads(Vector2* positions, Edge* edges, int edgeCount);

#endif //RIDESIM_RENDERER_H
