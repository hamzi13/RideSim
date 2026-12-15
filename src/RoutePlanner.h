#ifndef RIDESIM_ROUTEPLANNER_H
#define RIDESIM_ROUTEPLANNER_H

#include "raylib.h"
#include "graph/Graph.h"
#include "graph/Dijkstra.h"

struct RouteState {
    int startNode;      // -1 = not picked yet
    int endNode;        // -1 = not picked yet
    bool found;         // true once dijkstra found a path start -> end
    double distance;
    int roadCount;
    int visitedCount;
    double timeMs;
};

void resetRoute(RouteState& route);

int findNearestNode(Vector2* positions, int nodeCount, Vector2 point);

void pickRouteNode(RouteState& route, int node, Graph& graph, Edge* edges, double* dist, int* parentEdge, bool* visited);

void drawRouteInfo(RouteState& route, int x, int y);

#endif //RIDESIM_ROUTEPLANNER_H
