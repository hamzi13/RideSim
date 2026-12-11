//
// Created by 016 on 11/2/2026.
//

#ifndef RIDESIM_MAPLOADER_H
#define RIDESIM_MAPLOADER_H
#include <fstream>
#include <sstream>
#include <string>

#include "MapTypes.h"

int countLines(const char* path);

Node* loadNodes(const char* path, int& count);

int findNodeIndex(Node* nodes, int nodeCount, long long osmId);

Edge* loadEdges(const char* path, int& count, Node* nodes, int nodeCount);

ShapePoint* loadShapes(const char* path, int& count);

void linkShapes(Edge* edges, int edgeCount, ShapePoint* shapes, int shapeCount);

#endif //RIDESIM_MAPLOADER_H
