#include "RoutePlanner.h"
#include <iostream>
#include <sstream>
#include <string>
#include <chrono>

void resetRoute(RouteState& route) {
    route.startNode = -1;
    route.endNode = -1;
    route.found = false;
    route.distance = 0.0;
    route.roadCount = 0;
    route.visitedCount = 0;
    route.timeMs = 0.0;
}

// brute force over all nodes; the KD-tree replaces this later and this becomes its baseline
int findNearestNode(Vector2* positions, int nodeCount, Vector2 point) {
    if (positions == nullptr || nodeCount < 1) {
        return -1;
    }

    int bestIndex = 0;
    double dx = positions[0].x - point.x;
    double dy = positions[0].y - point.y;
    // compare squared distances since sqrt doesn't change which one is smallest
    double bestDistSq = dx * dx + dy * dy;

    for (int i = 1; i < nodeCount; i++) {
        dx = positions[i].x - point.x;
        dy = positions[i].y - point.y;
        double distSq = dx * dx + dy * dy;
        if (distSq < bestDistSq) {
            bestDistSq = distSq;
            bestIndex = i;
        }
    }

    return bestIndex;
}

void pickRouteNode(RouteState& route, int node, Graph& graph, Edge* edges, double* dist, int* parentEdge, bool* visited) {
    if (node == -1) {
        return;
    }

    if (route.startNode == -1 || route.endNode != -1) {
        resetRoute(route);
        route.startNode = node;
        std::cout << "Start: node " << node << std::endl;
        return;
    }

    route.endNode = node;

    std::chrono::high_resolution_clock::time_point startTime = std::chrono::high_resolution_clock::now();
    int visitedCount = dijkstra(graph, edges, route.startNode, route.endNode, dist, parentEdge, visited);
    std::chrono::high_resolution_clock::time_point endTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> elapsedMs = endTime - startTime;

    if (dist[route.endNode] < NO_DISTANCE) {
        route.found = true;
        route.distance = dist[route.endNode];
        route.roadCount = countPathEdges(edges, parentEdge, route.startNode, route.endNode);
        route.visitedCount = visitedCount;
        route.timeMs = elapsedMs.count();
        std::cout << "Route " << route.startNode << " -> " << route.endNode << ": "
                  << route.distance << " m, " << route.roadCount << " roads, "
                  << route.visitedCount << " nodes visited, " << route.timeMs << " ms" << std::endl;
    } else {
        route.found = false;
        std::cout << "Route " << route.startNode << " -> " << route.endNode << ": no route" << std::endl;
    }
}

void drawRouteInfo(RouteState& route, int x, int y) {
    std::stringstream ss;
    if (route.startNode == -1) {
        ss << "Right-click a road to pick the start";
    } else if (route.endNode == -1) {
        ss << "Right-click a road to pick the end";
    } else if (route.found) {
        int metres = (int) (route.distance + 0.5);
        ss << "Route: " << metres << " m, " << route.roadCount << " roads, "
           << route.visitedCount << " nodes visited, " << route.timeMs
           << " ms  (right-click for a new start)";
    } else {
        ss << "No route between these two points  (right-click for a new start)";
    }

    std::string text = ss.str();
    // DrawText only takes a C string
    DrawText(text.c_str(), x, y, 20, RAYWHITE);
}
