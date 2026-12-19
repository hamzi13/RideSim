#ifndef RIDESIM_DIJKSTRA_H
#define RIDESIM_DIJKSTRA_H

#include "raylib.h"
#include "Graph.h"
#include "../MapTypes.h"
#include "../ds/MinHeap.h"

const double NO_DISTANCE = 1e18;   // "infinity", node not reached yet
// our flat map can make distances ~0.14% too long, so shrink the guess so A* never overestimates
const double HEURISTIC_SCALE = 0.99;

struct DijkstraRun {
    MinHeap heap;
    double* dist;
    int* parentEdge;
    bool* visited;
    int start;
    int end;
    int visitedCount;
    bool finished;
    bool useAStar;
    Vector2* positions;
};

void startDijkstra(DijkstraRun& run, Graph& graph, int start, int end, double* dist, int* parentEdge, bool* visited, bool useAStar, Vector2* positions);
double heuristic(DijkstraRun& run, int node);
void stepDijkstra(DijkstraRun& run, Graph& graph, Edge* edges);

int dijkstra(Graph& graph, Edge* edges, int start, int end, double* dist, int* parentEdge, bool* visited, bool useAStar, Vector2* positions);

int countPathEdges(Edge* edges, int* parentEdge, int start, int end);
int* buildPath(Edge* edges, int* parentEdge, int start, int end, int& pathCount);

void runDijkstraTest(Graph& graph, Edge* edges, int nodeCount, int start, int end, Vector2* positions);

#endif //RIDESIM_DIJKSTRA_H
