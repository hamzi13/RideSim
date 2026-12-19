#include "RoutePlanner.h"
#include <iostream>
#include <sstream>
#include <string>
#include <chrono>

// the bigger the explored area, the faster it goes; bigger number = slower animation
const int SPEED_DIVISOR = 60;
const int PATH_GROW_FRAMES = 60;   // about 1 second

void resetRoute(RouteState& route) {
    delete[] route.pathEdges;
    route.pathEdges = nullptr;
    route.startNode = -1;
    route.endNode = -1;
    route.exploring = false;
    route.searchChanged = true;
    route.found = false;
    route.distance = 0.0;
    route.roadCount = 0;
    route.visitedCount = 0;
    route.timeMs = 0.0;
    route.dijkstraStats.has = false;
    route.aStarStats.has = false;
    route.pathCount = 0;
    route.shownPathEdges = 0;
}

// brute force over all nodes, now kept as the KD-tree's baseline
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

int snapToNode(KDTree& tree, Vector2* positions, int nodeCount, Vector2 point) {
    if (positions == nullptr || nodeCount < 1) {
        return -1;
    }

    std::chrono::high_resolution_clock::time_point kdStart = std::chrono::high_resolution_clock::now();
    int kdNode = tree.findNearest(point);
    std::chrono::high_resolution_clock::time_point kdEnd = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::micro> kdUs = kdEnd - kdStart;
    int checkedCount = tree.getLastCheckedCount();

    std::chrono::high_resolution_clock::time_point bruteStart = std::chrono::high_resolution_clock::now();
    int bruteNode = findNearestNode(positions, nodeCount, point);
    std::chrono::high_resolution_clock::time_point bruteEnd = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::micro> bruteUs = bruteEnd - bruteStart;

    std::cout << "Snap: node " << kdNode
              << " (KD-tree " << kdUs.count() << " us, " << checkedCount << " nodes checked"
              << " | brute force " << bruteUs.count() << " us)" << std::endl;

    if (kdNode < 0 || bruteNode < 0) {
        if (kdNode != bruteNode) {
            std::cout << "Warning: KD-tree picked node " << kdNode
                      << " but brute force picked node " << bruteNode << std::endl;
        }
        return kdNode;
    }

    double kdDx = positions[kdNode].x - point.x;
    double kdDy = positions[kdNode].y - point.y;
    double kdDistSq = kdDx * kdDx + kdDy * kdDy;

    double bruteDx = positions[bruteNode].x - point.x;
    double bruteDy = positions[bruteNode].y - point.y;
    double bruteDistSq = bruteDx * bruteDx + bruteDy * bruteDy;

    if (kdDistSq != bruteDistSq) {
        std::cout << "Warning: KD-tree node " << kdNode << " (distSq " << kdDistSq
                  << ") does not match brute-force node " << bruteNode << " (distSq " << bruteDistSq << ")"
                  << std::endl;
    }

    return kdNode;
}

void restartSearch(RouteState& route, Graph& graph, Vector2* positions, double* dist, int* parentEdge, bool* visited) {
    delete[] route.pathEdges;
    route.pathEdges = nullptr;
    route.pathCount = 0;
    route.shownPathEdges = 0;
    route.found = false;
    route.distance = 0.0;
    route.roadCount = 0;
    route.visitedCount = 0;
    route.timeMs = 0.0;

    startDijkstra(route.run, graph, route.startNode, route.endNode, dist, parentEdge, visited, route.useAStar, positions);
    route.searchChanged = true;
    route.exploring = true;
}

void pickRouteNode(RouteState& route, int node, Graph& graph, Vector2* positions, double* dist, int* parentEdge, bool* visited) {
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
    restartSearch(route, graph, positions, dist, parentEdge, visited);
}

void toggleAlgorithm(RouteState& route, Graph& graph, Vector2* positions, double* dist, int* parentEdge, bool* visited) {
    route.useAStar = !route.useAStar;
    if (route.useAStar) {
        std::cout << "Algorithm: A*" << std::endl;
    } else {
        std::cout << "Algorithm: Dijkstra" << std::endl;
    }

    if (route.startNode != -1 && route.endNode != -1) {
        restartSearch(route, graph, positions, dist, parentEdge, visited);
    }
}

void recalculateRoute(RouteState& route, Graph& graph, Vector2* positions, double* dist, int* parentEdge, bool* visited) {
    // old stats were on a different graph
    route.dijkstraStats.has = false;
    route.aStarStats.has = false;

    if (route.startNode != -1 && route.endNode != -1) {
        restartSearch(route, graph, positions, dist, parentEdge, visited);
    }
}

void updateRoute(RouteState& route, Graph& graph, Edge* edges) {
    if (route.exploring) {
        int popsThisFrame = 1 + route.run.visitedCount / SPEED_DIVISOR;

        // only the pops are timed, not the drawing
        std::chrono::high_resolution_clock::time_point startTime = std::chrono::high_resolution_clock::now();
        for (int i = 0; i < popsThisFrame && !route.run.finished; i++) {
            stepDijkstra(route.run, graph, edges);
        }
        std::chrono::high_resolution_clock::time_point endTime = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> elapsedMs = endTime - startTime;
        route.timeMs += elapsedMs.count();

        route.visitedCount = route.run.visitedCount;
        route.searchChanged = true;

        if (route.run.finished) {
            route.exploring = false;
            const char* algorithmName = "Dijkstra";
            if (route.run.useAStar) {
                algorithmName = "A*";
            }

            if (route.run.dist[route.endNode] < NO_DISTANCE) {
                route.found = true;
                route.distance = route.run.dist[route.endNode];
                route.pathEdges = buildPath(edges, route.run.parentEdge, route.startNode, route.endNode, route.pathCount);
                route.roadCount = route.pathCount;
                route.shownPathEdges = 0;

                RunStats stats;
                stats.has = true;
                stats.distance = route.distance;
                stats.roadCount = route.roadCount;
                stats.visitedCount = route.visitedCount;
                stats.timeMs = route.timeMs;
                if (route.run.useAStar) {
                    route.aStarStats = stats;
                } else {
                    route.dijkstraStats = stats;
                }

                std::cout << algorithmName << " route " << route.startNode << " -> " << route.endNode << ": "
                          << route.distance << " m, " << route.roadCount << " roads, "
                          << route.visitedCount << " nodes visited, " << route.timeMs << " ms" << std::endl;
            } else {
                route.found = false;
                std::cout << algorithmName << " route " << route.startNode << " -> " << route.endNode << ": no route" << std::endl;
            }
        }
    }

    if (route.found && route.shownPathEdges < route.pathCount) {
        route.shownPathEdges += 1 + route.pathCount / PATH_GROW_FRAMES;
        if (route.shownPathEdges > route.pathCount) {
            route.shownPathEdges = route.pathCount;
        }
    }
}

void drawStatsLine(const char* label, RunStats& stats, int x, int y) {
    int metres = (int) (stats.distance + 0.5);
    std::stringstream ss;
    ss << label << metres << " m, " << stats.roadCount << " roads, "
       << stats.visitedCount << " nodes visited, " << stats.timeMs << " ms";
    std::string text = ss.str();
    DrawText(text.c_str(), x, y, 20, RAYWHITE);
}

void drawRouteInfo(RouteState& route, int x, int y) {
    int lineY = y;

    const char* modeText = "Algorithm: Dijkstra  (TAB to switch)";
    if (route.useAStar) {
        modeText = "Algorithm: A*  (TAB to switch)";
    }
    DrawText(modeText, x, lineY, 20, RAYWHITE);
    lineY += 25;

    std::stringstream ss;
    if (route.startNode == -1) {
        ss << "Right-click a road to pick the start";
    } else if (route.endNode == -1) {
        ss << "Right-click a road to pick the end";
    } else if (route.exploring) {
        ss << "Exploring... " << route.visitedCount << " nodes visited, " << route.timeMs << " ms";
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
    DrawText(text.c_str(), x, lineY, 20, RAYWHITE);
    lineY += 25;

    if (route.dijkstraStats.has) {
        drawStatsLine("Dijkstra: ", route.dijkstraStats, x, lineY);
        lineY += 25;
    }
    if (route.aStarStats.has) {
        drawStatsLine("A*:       ", route.aStarStats, x, lineY);
    }
}
