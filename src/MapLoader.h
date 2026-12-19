//
// Created by 016 on 11/2/2026.
//

#ifndef RIDESIM_MAPLOADER_H
#define RIDESIM_MAPLOADER_H
#include <fstream>
#include <sstream>
#include <string>
#include <unordered_map>   // BASELINE

#include "MapTypes.h"
#include "ds/HashTable.h"

const int LOOKUP_LINEAR = 0;
const int LOOKUP_OUR_HASH = 1;
const int LOOKUP_STD_MAP = 2;   // BASELINE

int countLines(const char* path);

Node* loadNodes(const char* path, int& count);

int findNodeIndex(Node* nodes, int nodeCount, long long osmId);

void buildNodeIndex(HashTable& nodeIndex, Node* nodes, int nodeCount);

void buildStdIndex(std::unordered_map<long long, int>& stdIndex, Node* nodes, int nodeCount);   // BASELINE

int findInStdMap(std::unordered_map<long long, int>& stdIndex, long long osmId);   // BASELINE

int lookupNode(long long osmId, int lookupMode, Node* nodes, int nodeCount, HashTable& nodeIndex, std::unordered_map<long long, int>& stdIndex);   // BASELINE

const char* lookupModeName(int lookupMode);

Edge* loadEdges(const char* path, int& count, int& rowCount, Node* nodes, int nodeCount, HashTable& nodeIndex, std::unordered_map<long long, int>& stdIndex, int lookupMode);   // BASELINE

ShapePoint* loadShapes(const char* path, int& count);

void linkShapes(Edge* edges, int edgeCount, ShapePoint* shapes, int shapeCount);

#endif //RIDESIM_MAPLOADER_H
