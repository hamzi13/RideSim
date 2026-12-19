#ifndef RIDESIM_ROUTEPLANNER_H
#define RIDESIM_ROUTEPLANNER_H

#include "raylib.h"
#include "ds/KDTree.h"
#include "graph/Graph.h"
#include "graph/Dijkstra.h"

struct RouteState {
    int startNode;      // -1 = not picked yet
    int endNode;        // -1 = not picked yet
    bool exploring;
    bool searchChanged; // main redraws the search texture when this is true
    bool found;         // true once dijkstra found a path start -> end
    double distance;
    int roadCount;
    int visitedCount;
    double timeMs;
    DijkstraRun run;
    int* pathEdges = nullptr;   // nullptr so the first resetRoute can delete[] it safely
    int pathCount;
    int shownPathEdges;
};

void resetRoute(RouteState& route);

int findNearestNode(Vector2* positions, int nodeCount, Vector2 point);

int snapToNode(KDTree& tree, Vector2* positions, int nodeCount, Vector2 point);

void pickRouteNode(RouteState& route, int node, Graph& graph, Edge* edges, double* dist, int* parentEdge, bool* visited);

void updateRoute(RouteState& route, Graph& graph, Edge* edges);

void drawRouteInfo(RouteState& route, int x, int y);

#endif //RIDESIM_ROUTEPLANNER_H
