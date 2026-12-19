#include "Dijkstra.h"
#include "../ds/ArrayStack.h"
#include <iostream>
#include <chrono>
#include <cmath>

const int MAX_PATH_EDGES = 1000000;

void startDijkstra(DijkstraRun& run, Graph& graph, int start, int end, double* dist, int* parentEdge, bool* visited, bool useAStar, Vector2* positions) {
    run.dist = dist;
    run.parentEdge = parentEdge;
    run.visited = visited;
    run.start = start;
    run.end = end;
    run.visitedCount = 0;
    run.finished = false;
    run.useAStar = useAStar;
    run.positions = positions;

    int nodeCount = graph.getNodeCount();
    for (int i = 0; i < nodeCount; i++) {
        run.dist[i] = NO_DISTANCE;
        run.parentEdge[i] = -1;
        run.visited[i] = false;
    }

    run.heap.clear();

    if (start < 0 || start >= nodeCount) {
        run.finished = true;
        return;
    }

    run.dist[start] = 0.0;
    run.heap.push(start, 0.0 + heuristic(run, start));
}

double heuristic(DijkstraRun& run, int node) {
    if (!run.useAStar || run.positions == nullptr || run.end < 0) {
        return 0.0;
    }

    double dx = (double) run.positions[node].x - (double) run.positions[run.end].x;
    double dy = (double) run.positions[node].y - (double) run.positions[run.end].y;
    return HEURISTIC_SCALE * std::sqrt(dx * dx + dy * dy);
}

void stepDijkstra(DijkstraRun& run, Graph& graph, Edge* edges) {
    if (run.finished) {
        return;
    }
    if (run.heap.isEmpty()) {
        run.finished = true;
        return;
    }

    HeapItem top = run.heap.pop();
    int current = top.id;

    // lazy dijkstra: skip stale copies of nodes we already settled
    if (run.visited[current]) {
        return;
    }

    run.visited[current] = true;
    run.visitedCount++;

    // distance to end is final once popped; end == -1 runs the whole map
    if (current == run.end) {
        run.finished = true;
        return;
    }

    AdjNode* adjNode = graph.getAdjList(current);
    while (adjNode != nullptr) {
        int edgeIndex = adjNode->edgeIndex;
        int neighbor = edges[edgeIndex].to;
        double edgeLength = edges[edgeIndex].length;

        if (!run.visited[neighbor]) {
            double newDistance = run.dist[current] + edgeLength;
            if (newDistance < run.dist[neighbor]) {
                run.dist[neighbor] = newDistance;
                run.parentEdge[neighbor] = edgeIndex;
                // A* = dijkstra + a guess of the distance left
                double priority = newDistance + heuristic(run, neighbor);
                run.heap.push(neighbor, priority);
            }
        }

        adjNode = adjNode->next;
    }
}

int dijkstra(Graph& graph, Edge* edges, int start, int end, double* dist, int* parentEdge, bool* visited, bool useAStar, Vector2* positions) {
    DijkstraRun run;   // its heap frees itself when dijkstra returns
    startDijkstra(run, graph, start, end, dist, parentEdge, visited, useAStar, positions);

    while (!run.finished) {
        stepDijkstra(run, graph, edges);
    }

    return run.visitedCount;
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

int* buildPath(Edge* edges, int* parentEdge, int start, int end, int& pathCount) {
    pathCount = 0;

    if (start < 0 || end < 0 || start == end || parentEdge[end] == -1) {
        return nullptr;
    }

    // parentEdge gives the path backwards, popping flips it to start -> end
    ArrayStack stack;
    int current = end;
    while (current != start) {
        int edgeIndex = parentEdge[current];
        if (edgeIndex == -1) {
            return nullptr;
        }

        int previous = edges[edgeIndex].from;
        if (previous == current) {
            return nullptr;
        }

        stack.push(edgeIndex);
        current = previous;
        if (stack.getSize() > MAX_PATH_EDGES) {
            return nullptr;
        }
    }

    pathCount = stack.getSize();
    int* path = new int[pathCount];   // freed by whoever calls buildPath
    for (int i = 0; i < pathCount; i++) {
        path[i] = stack.pop();
    }

    return path;
}

void runDijkstraTest(Graph& graph, Edge* edges, int nodeCount, int start, int end, Vector2* positions) {
    std::cout << "Dijkstra " << start << " -> " << end << ":" << std::endl;
    if (start < 0 || start >= nodeCount || end < 0 || end >= nodeCount) {
        std::cout << "  No route" << std::endl;
        return;
    }

    double* dist = new double[nodeCount];     // freed at end of runDijkstraTest
    int* parentEdge = new int[nodeCount];     // freed at end of runDijkstraTest
    bool* visited = new bool[nodeCount];      // freed at end of runDijkstraTest

    std::chrono::high_resolution_clock::time_point startTime = std::chrono::high_resolution_clock::now();
    int visitedCount = dijkstra(graph, edges, start, end, dist, parentEdge, visited, false, positions);
    std::chrono::high_resolution_clock::time_point endTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> elapsedMs = endTime - startTime;

    double dijkstraDistance = dist[end];
    if (dijkstraDistance >= NO_DISTANCE) {
        std::cout << "  No route" << std::endl;
    } else {
        int roadCount = countPathEdges(edges, parentEdge, start, end);
        std::cout << "  Distance: " << dijkstraDistance << " m" << std::endl;
        std::cout << "  Roads in path: " << roadCount << std::endl;
        std::cout << "  Nodes visited: " << visitedCount << std::endl;
        std::cout << "  Time: " << elapsedMs.count() << " ms" << std::endl;

        int pathCount = 0;
        int* path = buildPath(edges, parentEdge, start, end, pathCount);
        if (pathCount > 0) {
            std::cout << "  Path from stack: " << pathCount << " roads, node "
                      << edges[path[0]].from << " -> node " << edges[path[pathCount - 1]].to
                      << std::endl;
        }
        delete[] path;
    }

    std::chrono::high_resolution_clock::time_point aStarStart = std::chrono::high_resolution_clock::now();
    int aStarVisited = dijkstra(graph, edges, start, end, dist, parentEdge, visited, true, positions);
    std::chrono::high_resolution_clock::time_point aStarEnd = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> aStarMs = aStarEnd - aStarStart;

    double aStarDistance = dist[end];
    if (aStarDistance >= NO_DISTANCE) {
        std::cout << "  A*: No route" << std::endl;
    } else {
        int aStarRoads = countPathEdges(edges, parentEdge, start, end);
        std::cout << "  A*: " << aStarDistance << " m, " << aStarRoads << " roads, "
                  << aStarVisited << " nodes visited, " << aStarMs.count() << " ms" << std::endl;
    }

    if (std::fabs(dijkstraDistance - aStarDistance) < 0.01) {
        std::cout << "  Same distance: yes" << std::endl;
    } else {
        std::cout << "  Same distance: no" << std::endl;
    }

    delete[] visited;
    delete[] parentEdge;
    delete[] dist;
}
