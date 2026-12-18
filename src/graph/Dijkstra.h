#ifndef RIDESIM_DIJKSTRA_H
#define RIDESIM_DIJKSTRA_H

#include "Graph.h"
#include "../MapTypes.h"
#include "../ds/MinHeap.h"

const double NO_DISTANCE = 1e18;   // "infinity", node not reached yet

struct DijkstraRun {
    MinHeap heap;
    double* dist;
    int* parentEdge;
    bool* visited;
    int start;
    int end;
    int visitedCount;
    bool finished;
};

void startDijkstra(DijkstraRun& run, Graph& graph, int start, int end, double* dist, int* parentEdge, bool* visited);
void stepDijkstra(DijkstraRun& run, Graph& graph, Edge* edges);

int dijkstra(Graph& graph, Edge* edges, int start, int end, double* dist, int* parentEdge, bool* visited);

int countPathEdges(Edge* edges, int* parentEdge, int start, int end);
int* buildPath(Edge* edges, int* parentEdge, int start, int end, int& pathCount);

void runDijkstraTest(Graph& graph, Edge* edges, int nodeCount, int start, int end);

#endif //RIDESIM_DIJKSTRA_H
