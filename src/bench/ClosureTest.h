#ifndef RIDESIM_CLOSURETEST_H
#define RIDESIM_CLOSURETEST_H

#include "raylib.h"
#include "../MapTypes.h"
#include "../RoadClosures.h"
#include "../graph/Graph.h"

void runClosureTest(ClosureState& closures, Graph& graph, Edge* edges, int nodeCount, int start, int end, Vector2* positions);

void runSaveLoadTest(ClosureState& closures, Graph& graph, Edge* edges, int nodeCount, int start, int end, Vector2* positions, const char* mapName);

#endif //RIDESIM_CLOSURETEST_H
