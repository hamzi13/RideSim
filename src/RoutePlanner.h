#ifndef RIDESIM_ROUTEPLANNER_H
#define RIDESIM_ROUTEPLANNER_H

#include "raylib.h"
#include "ds/KDTree.h"
#include "graph/Graph.h"
#include "graph/Dijkstra.h"

struct RunStats {
    bool has;
    double distance;
    int roadCount;
    int visitedCount;
    double timeMs;
};

struct RouteState {
    int startNode;      // -1 = not picked yet
    int endNode;        // -1 = not picked yet
    bool exploring;
    bool searchChanged; // main redraws the search texture when this is true
    bool found;         // true once the search found a path start -> end
    bool useAStar = false;   // kept across resetRoute so the mode stays for the next pair
    int speedDivisor = 60;
    bool instantMode = false;
    bool stepMode = false;
    bool stepRequested = false;
    double distance;
    int roadCount;
    int visitedCount;
    double timeMs;
    RunStats dijkstraStats;
    RunStats aStarStats;
    DijkstraRun run;
    int* pathEdges = nullptr;   // nullptr so the first resetRoute can delete[] it safely
    int pathCount;
    int shownPathEdges;
};

void resetRoute(RouteState& route);

int findNearestNode(Vector2* positions, int nodeCount, Vector2 point);

int snapToNode(KDTree& tree, Vector2* positions, int nodeCount, Vector2 point);

void restartSearch(RouteState& route, Graph& graph, Vector2* positions, double* dist, int* parentEdge, bool* visited);

void pickRouteNode(RouteState& route, int node, Graph& graph, Vector2* positions, double* dist, int* parentEdge, bool* visited);

void toggleAlgorithm(RouteState& route, Graph& graph, Vector2* positions, double* dist, int* parentEdge, bool* visited);

void recalculateRoute(RouteState& route, Graph& graph, Vector2* positions, double* dist, int* parentEdge, bool* visited);

void updateRoute(RouteState& route, Graph& graph, Edge* edges);

#endif //RIDESIM_ROUTEPLANNER_H
