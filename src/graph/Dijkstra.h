#ifndef RIDESIM_DIJKSTRA_H
#define RIDESIM_DIJKSTRA_H

#include "Graph.h"
#include "../MapTypes.h"

const double NO_DISTANCE = 1e18;   // "infinity", node not reached yet

int dijkstra(Graph& graph, Edge* edges, int start, int end, double* dist, int* parentEdge, bool* visited);

int countPathEdges(Edge* edges, int* parentEdge, int start, int end);

void runDijkstraTest(Graph& graph, Edge* edges, int nodeCount, int start, int end);

#endif //RIDESIM_DIJKSTRA_H
