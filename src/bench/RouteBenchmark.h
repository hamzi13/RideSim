#ifndef RIDESIM_ROUTEBENCHMARK_H
#define RIDESIM_ROUTEBENCHMARK_H

#include "raylib.h"
#include "../MapTypes.h"
#include "../graph/Graph.h"

struct BenchmarkSummary {
    bool has;
    int pairs;
    int noRoutePairs;
    int mismatches;
    bool linearSkipped;
    double avgMs[4];
    double avgVisited[4];
};

unsigned long long nextRandom(unsigned long long& state);

int dijkstraLinearScan(Graph& graph, Edge* edges, int nodeCount, int start, int end, double* dist, bool* visited);

int dijkstraStdHeap(Graph& graph, Edge* edges, int nodeCount, int start, int end, double* dist, bool* visited);   // BASELINE

BenchmarkSummary runRouteBenchmark(Graph& graph, Edge* edges, int nodeCount, Vector2* positions, int pairCount, const char* mapName, int closedRoads);

#endif //RIDESIM_ROUTEBENCHMARK_H
