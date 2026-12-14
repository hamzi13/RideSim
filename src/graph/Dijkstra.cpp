#include "Dijkstra.h"
#include "../ds/MinHeap.h"
#include <iostream>
#include <chrono>

const int MAX_PATH_EDGES = 1000000;

int dijkstra(Graph& graph, Edge* edges, int start, int end, double* dist, int* parentEdge, bool* visited) {
    int nodeCount = graph.getNodeCount();
    for (int i = 0; i < nodeCount; i++) {
        dist[i] = NO_DISTANCE;
        parentEdge[i] = -1;
        visited[i] = false;
    }

    if (start < 0 || start >= nodeCount) {
        return 0;
    }

    dist[start] = 0.0;

    MinHeap heap;   // destructor frees the heap array when dijkstra returns
    heap.push(start, 0.0);

    int visitedCount = 0;

    while (!heap.isEmpty()) {
        HeapItem top = heap.pop();
        int current = top.id;

        // lazy dijkstra: skip stale copies of nodes we already settled
        if (visited[current]) {
            continue;
        }

        visited[current] = true;
        visitedCount++;

        // distance to end is final once popped; end == -1 runs the whole map
        if (current == end) {
            break;
        }

        AdjNode* adjNode = graph.getAdjList(current);
        while (adjNode != nullptr) {
            int edgeIndex = adjNode->edgeIndex;
            int neighbor = edges[edgeIndex].to;
            double edgeLength = edges[edgeIndex].length;

            if (!visited[neighbor]) {
                double newDistance = dist[current] + edgeLength;
                if (newDistance < dist[neighbor]) {
                    dist[neighbor] = newDistance;
                    parentEdge[neighbor] = edgeIndex;
                    heap.push(neighbor, newDistance);
                }
            }

            adjNode = adjNode->next;
        }
    }

    return visitedCount;
}

int countPathEdges(Edge* edges, int* parentEdge, int start, int end) {
    if (start < 0 || end < 0) {
        return -1;
    }
    if (end == start) {
        return 0;
    }
    if (parentEdge[end] == -1) {
        return -1;
    }

    int count = 0;
    int current = end;
    while (current != start) {
        int edgeIndex = parentEdge[current];
        if (edgeIndex == -1) {
            return -1;
        }

        int previous = edges[edgeIndex].from;
        if (previous == current) {
            return -1;
        }

        current = previous;
        count++;
        // safety cap so a broken parent chain can't loop forever
        if (count > MAX_PATH_EDGES) {
            return -1;
        }
    }

    return count;
}

void runDijkstraTest(Graph& graph, Edge* edges, int nodeCount, int start, int end) {
    std::cout << "Dijkstra " << start << " -> " << end << ":" << std::endl;
    if (start < 0 || start >= nodeCount || end < 0 || end >= nodeCount) {
        std::cout << "  No route" << std::endl;
        return;
    }

    double* dist = new double[nodeCount];     // freed at end of runDijkstraTest
    int* parentEdge = new int[nodeCount];     // freed at end of runDijkstraTest
    bool* visited = new bool[nodeCount];      // freed at end of runDijkstraTest

    std::chrono::high_resolution_clock::time_point startTime = std::chrono::high_resolution_clock::now();
    int visitedCount = dijkstra(graph, edges, start, end, dist, parentEdge, visited);
    std::chrono::high_resolution_clock::time_point endTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> elapsedMs = endTime - startTime;

    if (dist[end] >= NO_DISTANCE) {
        std::cout << "  No route" << std::endl;
    } else {
        int roadCount = countPathEdges(edges, parentEdge, start, end);
        std::cout << "  Distance: " << dist[end] << " m" << std::endl;
        std::cout << "  Roads in path: " << roadCount << std::endl;
        std::cout << "  Nodes visited: " << visitedCount << std::endl;
        std::cout << "  Time: " << elapsedMs.count() << " ms" << std::endl;
    }

    delete[] visited;
    delete[] parentEdge;
    delete[] dist;
}
