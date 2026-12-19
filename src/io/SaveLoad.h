#ifndef RIDESIM_SAVELOAD_H
#define RIDESIM_SAVELOAD_H

#include "../MapTypes.h"
#include "../RoadClosures.h"
#include "../graph/Graph.h"

bool saveState(const char* path, const char* mapName, ClosureState& closures, int routeStart, int routeEnd, bool useAStar);

bool loadState(const char* path, const char* mapName, ClosureState& closures, Graph& graph, Edge* edges, int& routeStart, int& routeEnd, bool& useAStar);

#endif //RIDESIM_SAVELOAD_H
