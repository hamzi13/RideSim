#include "RouteBenchmark.h"
#include "Timing.h"
#include "../graph/Dijkstra.h"
#include <chrono>
#include <cmath>
#include <fstream>
#include <functional>   // BASELINE
#include <iostream>
#include <queue>        // BASELINE
#include <sstream>
#include <string>
#include <utility>      // BASELINE
#include <vector>       // BASELINE

const unsigned long long BENCHMARK_SEED = 12345ULL;
const int LINEAR_SCAN_NODE_LIMIT = 20000;
const int LINEAR_SCAN_BIG_MAP_PAIRS = 2;

unsigned long long nextRandom(unsigned long long& state) {
    state = state * 6364136223846793005ULL + 1442695040888963407ULL;
    return state >> 33;
}

int dijkstraLinearScan(Graph& graph, Edge* edges, int nodeCount, int start, int end, double* dist, bool* visited) {
    for (int i = 0; i < nodeCount; i++) {
        dist[i] = NO_DISTANCE;
        visited[i] = false;
    }
    if (start < 0 || start >= nodeCount) {
        return 0;
    }

    dist[start] = 0.0;
    int visitedCount = 0;

    for (int step = 0; step < nodeCount; step++) {
        int current = -1;
        double bestDist = NO_DISTANCE;
        for (int i = 0; i < nodeCount; i++) {
            if (!visited[i] && dist[i] < bestDist) {
                bestDist = dist[i];
                current = i;
            }
        }

        if (current == -1) {
            break;
        }

        visited[current] = true;
        visitedCount++;
        if (current == end) {
            break;
        }

        AdjNode* adjNode = graph.getAdjList(current);
        while (adjNode != nullptr) {
            int edgeIndex = adjNode->edgeIndex;
            int neighbor = edges[edgeIndex].to;
            if (!visited[neighbor]) {
                double newDistance = dist[current] + edges[edgeIndex].length;
                if (newDistance < dist[neighbor]) {
                    dist[neighbor] = newDistance;
                }
            }
            adjNode = adjNode->next;
        }
    }

    return visitedCount;
}

int dijkstraStdHeap(Graph& graph, Edge* edges, int nodeCount, int start, int end, double* dist, bool* visited) {   // BASELINE
    for (int i = 0; i < nodeCount; i++) {
        dist[i] = NO_DISTANCE;
        visited[i] = false;
    }
    if (start < 0 || start >= nodeCount) {
        return 0;
    }

    std::priority_queue<std::pair<double, int>, std::vector<std::pair<double, int>>, std::greater<std::pair<double, int>>> heap;   // BASELINE
    dist[start] = 0.0;
    heap.push(std::make_pair(0.0, start));   // BASELINE

    int visitedCount = 0;
    while (!heap.empty()) {   // BASELINE
        std::pair<double, int> top = heap.top();   // BASELINE
        heap.pop();   // BASELINE
        int current = top.second;   // BASELINE

        if (visited[current]) {
            continue;
        }

        visited[current] = true;
        visitedCount++;
        if (current == end) {
            break;
        }

        AdjNode* adjNode = graph.getAdjList(current);
        while (adjNode != nullptr) {
            int edgeIndex = adjNode->edgeIndex;
            int neighbor = edges[edgeIndex].to;
            if (!visited[neighbor]) {
                double newDistance = dist[current] + edges[edgeIndex].length;
                if (newDistance < dist[neighbor]) {
                    dist[neighbor] = newDistance;
                    heap.push(std::make_pair(newDistance, neighbor));   // BASELINE
                }
            }
            adjNode = adjNode->next;
        }
    }

    return visitedCount;
}

BenchmarkSummary runRouteBenchmark(Graph& graph, Edge* edges, int nodeCount, Vector2* positions, int pairCount, const char* mapName, int closedRoads) {
    BenchmarkSummary summary;
    summary.has = false;
    summary.pairs = pairCount;
    summary.noRoutePairs = 0;
    summary.mismatches = 0;
    summary.linearPairs = 0;
    for (int a = 0; a < 4; a++) {
        summary.avgMs[a] = 0.0;
        summary.avgVisited[a] = 0.0;
    }

    if (nodeCount < 2 || pairCount < 1) {
        return summary;
    }

    std::chrono::high_resolution_clock::time_point benchmarkStart = timeNow();

    bool isBigMap = nodeCount > LINEAR_SCAN_NODE_LIMIT;
    int linearLimit = pairCount;
    if (isBigMap && linearLimit > LINEAR_SCAN_BIG_MAP_PAIRS) {
        linearLimit = LINEAR_SCAN_BIG_MAP_PAIRS;
    }

    const char* csvNames[4] = {"dijkstra_heap", "astar_heap", "dijkstra_linear", "dijkstra_std_heap"};
    const char* displayNames[4] = {
        "Dijkstra (our heap)",
        "A* (our heap)",
        "Dijkstra (linear scan)",
        "Dijkstra (std::priority_queue)"
    };

    std::cout << "Route benchmark: " << pairCount << " pairs on " << mapName
              << ", closed roads " << closedRoads << std::endl;
    if (isBigMap) {
        std::cout << "Linear scan only on the first " << LINEAR_SCAN_BIG_MAP_PAIRS
                  << " pairs (takes about a minute)" << std::endl;
    }

    MakeDirectory("benchmarks");
    std::stringstream pathSs;
    pathSs << "benchmarks/routes_" << mapName << ".csv";
    std::string csvPath = pathSs.str();
    std::ofstream csvFile(csvPath.c_str());
    bool csvOpen = csvFile.is_open();
    if (csvOpen) {
        csvFile << "pair,start,end,algorithm,distance_m,visited,time_ms\n";
    } else {
        std::cout << "Could not open benchmark csv: " << csvPath << std::endl;
    }

    // own arrays so the route currently drawn on screen isn't overwritten
    double* dist = new double[nodeCount];       // freed at the end of runRouteBenchmark
    int* parentEdge = new int[nodeCount];       // freed at the end of runRouteBenchmark
    bool* visited = new bool[nodeCount];        // freed at the end of runRouteBenchmark

    double totalMs[4] = {0.0, 0.0, 0.0, 0.0};
    long long totalVisited[4] = {0, 0, 0, 0};
    int routedPairs = 0;
    int linearRoutedPairs = 0;
    double heapOnLinearMs = 0.0;

    int progressStep = pairCount / 10;
    if (progressStep < 1) {
        progressStep = 1;
    }

    unsigned long long rngState = BENCHMARK_SEED;
    for (int i = 0; i < pairCount; i++) {
        int start = (int) (nextRandom(rngState) % (unsigned long long) nodeCount);
        int end = (int) (nextRandom(rngState) % (unsigned long long) nodeCount);
        if (end == start) {
            end = (end + 1) % nodeCount;
        }

        double distances[4] = {NO_DISTANCE, NO_DISTANCE, NO_DISTANCE, NO_DISTANCE};
        int visitedCounts[4] = {0, 0, 0, 0};
        double timesMs[4] = {0.0, 0.0, 0.0, 0.0};
        bool runLinear = (i < linearLimit);

        std::chrono::high_resolution_clock::time_point t0 = timeNow();
        visitedCounts[0] = dijkstra(graph, edges, start, end, dist, parentEdge, visited, false, positions);
        timesMs[0] = msSince(t0);
        distances[0] = dist[end];

        t0 = timeNow();
        visitedCounts[1] = dijkstra(graph, edges, start, end, dist, parentEdge, visited, true, positions);
        timesMs[1] = msSince(t0);
        distances[1] = dist[end];

        if (runLinear) {
            t0 = timeNow();
            visitedCounts[2] = dijkstraLinearScan(graph, edges, nodeCount, start, end, dist, visited);
            timesMs[2] = msSince(t0);
            distances[2] = dist[end];
            summary.linearPairs++;
        }

        t0 = timeNow();
        visitedCounts[3] = dijkstraStdHeap(graph, edges, nodeCount, start, end, dist, visited);   // BASELINE
        timesMs[3] = msSince(t0);
        distances[3] = dist[end];

        bool baseHasRoute = distances[0] < NO_DISTANCE;
        bool pairMismatch = false;
        for (int a = 1; a < 4; a++) {
            if (a == 2 && !runLinear) {
                continue;
            }
            bool hasRoute = distances[a] < NO_DISTANCE;
            if (hasRoute != baseHasRoute) {
                pairMismatch = true;
            } else if (baseHasRoute && std::fabs(distances[a] - distances[0]) >= 0.01) {
                pairMismatch = true;
            }
        }

        if (pairMismatch) {
            summary.mismatches++;
            std::cout << "  Mismatch on pair " << i << " (" << start << " -> " << end << ")" << std::endl;
        }

        if (!baseHasRoute) {
            summary.noRoutePairs++;
        } else {
            routedPairs++;
            for (int a = 0; a < 4; a++) {
                if (a == 2 && !runLinear) {
                    continue;
                }
                totalMs[a] += timesMs[a];
                totalVisited[a] += visitedCounts[a];
            }
            if (runLinear) {
                linearRoutedPairs++;
                heapOnLinearMs += timesMs[0];
            }
        }

        if (csvOpen) {
            for (int a = 0; a < 4; a++) {
                if (a == 2 && !runLinear) {
                    continue;
                }
                double csvDist = distances[a];
                if (csvDist >= NO_DISTANCE) {
                    csvDist = -1.0;
                }
                csvFile << i << "," << start << "," << end << ","
                        << csvNames[a] << "," << csvDist << ","
                        << visitedCounts[a] << "," << timesMs[a] << "\n";
            }
        }

        if ((i + 1) % progressStep == 0 || i + 1 == pairCount) {
            int percent = ((i + 1) * 100) / pairCount;
            std::cout << "  Progress: " << (i + 1) << " / " << pairCount << " (" << percent << "%)" << std::endl;
        }
    }

    if (routedPairs > 0) {
        for (int a = 0; a < 4; a++) {
            if (a == 2) {
                continue;
            }
            summary.avgMs[a] = totalMs[a] / routedPairs;
            summary.avgVisited[a] = (double) totalVisited[a] / routedPairs;
        }
    }
    if (linearRoutedPairs > 0) {
        summary.avgMs[2] = totalMs[2] / linearRoutedPairs;
        summary.avgVisited[2] = (double) totalVisited[2] / linearRoutedPairs;
    }

    for (int a = 0; a < 4; a++) {
        if (a == 2 && summary.linearPairs == 0) {
            std::cout << "  " << displayNames[a] << ": skipped" << std::endl;
        } else if (a == 2 && summary.linearPairs < pairCount) {
            std::cout << "  " << displayNames[a] << ": avg " << summary.avgMs[a]
                      << " ms, avg " << summary.avgVisited[a] << " visited (first "
                      << summary.linearPairs << " pairs)" << std::endl;
        } else {
            std::cout << "  " << displayNames[a] << ": avg " << summary.avgMs[a]
                      << " ms, avg " << summary.avgVisited[a] << " visited" << std::endl;
        }
    }
    if (linearRoutedPairs > 0) {
        double heapLinearAvg = heapOnLinearMs / linearRoutedPairs;
        double linearAvg = summary.avgMs[2];
        double speedup = 0.0;
        if (heapLinearAvg > 0.0) {
            speedup = linearAvg / heapLinearAvg;
        }
        std::cout << "Same pairs: heap " << heapLinearAvg << " ms vs linear " << linearAvg
                  << " ms (" << speedup << " times faster)" << std::endl;
    }
    std::cout << "Distance mismatches: " << summary.mismatches << std::endl;
    std::cout << "No route pairs: " << summary.noRoutePairs << std::endl;
    std::cout << "Benchmark took " << (msSince(benchmarkStart) / 1000.0) << " s" << std::endl;

    delete[] visited;
    delete[] parentEdge;
    delete[] dist;

    summary.has = true;
    return summary;
}
