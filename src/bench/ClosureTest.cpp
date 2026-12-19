#include "ClosureTest.h"
#include "../graph/Dijkstra.h"
#include <cmath>
#include <iostream>

double runAndPrint(const char* label, ClosureState& closures, Graph& graph, Edge* edges, int start, int end, double* dist, int* parentEdge, bool* visited, Vector2* positions) {
    int dijkstraVisited = dijkstra(graph, edges, start, end, dist, parentEdge, visited, false, positions);
    double dijkstraDistance = dist[end];
    int aStarVisited = dijkstra(graph, edges, start, end, dist, parentEdge, visited, true, positions);

    if (dijkstraDistance >= NO_DISTANCE) {
        std::cout << "  " << label << " no route (undo "
                  << closures.undoStack.getSize() << ", redo "
                  << closures.redoStack.getSize() << ")" << std::endl;
        return NO_DISTANCE;
    }

    std::cout << "  " << label << " " << dijkstraDistance << " m, Dijkstra "
              << dijkstraVisited << " visited, A* " << aStarVisited << " visited (undo "
              << closures.undoStack.getSize() << ", redo "
              << closures.redoStack.getSize() << ")" << std::endl;
    return dijkstraDistance;
}

void runClosureTest(ClosureState& closures, Graph& graph, Edge* edges, int nodeCount, int start, int end, Vector2* positions) {
    if (nodeCount < 1 || start < 0 || start >= nodeCount || end < 0 || end >= nodeCount) {
        std::cout << "Closure test: no route, skipped" << std::endl;
        return;
    }

    double* dist = new double[nodeCount];     // freed at the end of runClosureTest
    int* parentEdge = new int[nodeCount];     // freed at the end of runClosureTest
    bool* visited = new bool[nodeCount];      // freed at the end of runClosureTest

    dijkstra(graph, edges, start, end, dist, parentEdge, visited, false, positions);
    double originalDistance = dist[end];
    if (originalDistance >= NO_DISTANCE) {
        std::cout << "Closure test: no route, skipped" << std::endl;
        delete[] visited;
        delete[] parentEdge;
        delete[] dist;
        return;
    }

    int pathCount = 0;
    int* path = buildPath(edges, parentEdge, start, end, pathCount);
    if (pathCount == 0) {
        delete[] path;
        std::cout << "Closure test: no route, skipped" << std::endl;
        delete[] visited;
        delete[] parentEdge;
        delete[] dist;
        return;
    }

    int middle = path[pathCount / 2];
    delete[] path;

    std::cout << "Closure test " << start << " -> " << end << ": route "
              << originalDistance << " m, " << pathCount << " roads, closing its middle road (edge "
              << middle << ", " << edges[middle].length << " m)" << std::endl;

    toggleRoad(closures, graph, edges, middle);
    double closed1 = runAndPrint("closed:", closures, graph, edges, start, end, dist, parentEdge, visited, positions);

    undoRoadAction(closures, graph, edges);
    double open1 = runAndPrint("undo:  ", closures, graph, edges, start, end, dist, parentEdge, visited, positions);

    redoRoadAction(closures, graph, edges);
    double closed2 = runAndPrint("redo:  ", closures, graph, edges, start, end, dist, parentEdge, visited, positions);

    undoRoadAction(closures, graph, edges);
    double open2 = runAndPrint("undo:  ", closures, graph, edges, start, end, dist, parentEdge, visited, positions);

    bool passed = closed1 > originalDistance &&
                  std::fabs(closed2 - closed1) < 0.01 &&
                  std::fabs(open1 - originalDistance) < 0.01 &&
                  std::fabs(open2 - originalDistance) < 0.01 &&
                  closures.closedRoadCount == 0;
    if (passed) {
        std::cout << "  Closure test: pass" << std::endl;
    } else {
        std::cout << "  Closure test: FAIL" << std::endl;
    }

    // so a later Ctrl+Y can't redo the test road
    closures.undoStack.clear();
    closures.redoStack.clear();

    delete[] visited;
    delete[] parentEdge;
    delete[] dist;
}
