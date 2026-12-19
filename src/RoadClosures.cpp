#include "RoadClosures.h"
#include <chrono>
#include <cmath>
#include <iostream>
#include <sstream>
#include <string>

void printRoadAction(const char* prefix, RoadAction action, bool closedNow) {
    const char* verb = "reopened";
    if (closedNow) {
        verb = "closed";
    }

    if (action.edgeB == -1) {
        std::cout << prefix << verb << " edge " << action.edgeA << " (one-way)" << std::endl;
    } else {
        std::cout << prefix << verb << " edge " << action.edgeA << " + reverse " << action.edgeB << std::endl;
    }
}

void setEdgeClosed(ClosureState& closures, Graph& graph, Edge* edges, int edgeIndex, bool close) {
    if (close) {
        if (graph.removeEdge(edges[edgeIndex].from, edgeIndex)) {
            closures.edgeClosed[edgeIndex] = true;
        } else {
            std::cout << "Warning: edge " << edgeIndex << " was not in the graph" << std::endl;
        }
    } else {
        graph.addEdge(edges[edgeIndex].from, edgeIndex);
        closures.edgeClosed[edgeIndex] = false;
    }
}

void setupClosures(ClosureState& closures, Graph& graph, Edge* edges, int edgeCount) {
    if (edgeCount < 1) {
        return;
    }

    closures.edgeCount = edgeCount;
    closures.closedRoadCount = 0;
    closures.edgeClosed = new bool[edgeCount];   // freed in freeClosures
    for (int i = 0; i < edgeCount; i++) {
        closures.edgeClosed[i] = false;
    }

    // must run before any road is closed so every adjacency list is still complete
    std::chrono::high_resolution_clock::time_point startTime = std::chrono::high_resolution_clock::now();
    closures.reverseEdge = findReverseEdges(graph, edges, edgeCount);   // freed in freeClosures
    std::chrono::high_resolution_clock::time_point endTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> elapsedMs = endTime - startTime;

    int twoWayCount = 0;
    int oneWayCount = 0;
    for (int i = 0; i < edgeCount; i++) {
        if (closures.reverseEdge[i] != -1) {
            twoWayCount++;
        } else {
            oneWayCount++;
        }
    }

    std::cout << "Found reverse roads in " << elapsedMs.count() << " ms: "
              << twoWayCount << " two-way, " << oneWayCount << " one-way" << std::endl;
}

void freeClosures(ClosureState& closures) {
    delete[] closures.edgeClosed;
    closures.edgeClosed = nullptr;
    delete[] closures.reverseEdge;
    closures.reverseEdge = nullptr;
    closures.edgeCount = 0;
    closures.closedRoadCount = 0;
}

void setRoadClosed(ClosureState& closures, Graph& graph, Edge* edges, RoadAction action, bool close) {
    setEdgeClosed(closures, graph, edges, action.edgeA, close);
    if (action.edgeB != -1) {
        setEdgeClosed(closures, graph, edges, action.edgeB, close);
    }

    if (close) {
        closures.closedRoadCount++;
    } else {
        closures.closedRoadCount--;
    }
}

bool toggleRoad(ClosureState& closures, Graph& graph, Edge* edges, int edgeIndex) {
    if (edgeIndex < 0 || edgeIndex >= closures.edgeCount) {
        return false;
    }

    RoadAction action;
    action.closing = !closures.edgeClosed[edgeIndex];
    action.edgeA = edgeIndex;
    action.edgeB = closures.reverseEdge[edgeIndex];
    // twin roads can share a reverse, only touch it if it's in the same state or undo would add it twice
    if (action.edgeB != -1 && closures.edgeClosed[action.edgeB] != closures.edgeClosed[edgeIndex]) {
        action.edgeB = -1;
    }

    setRoadClosed(closures, graph, edges, action, action.closing);
    closures.undoStack.push(action);
    closures.redoStack.clear();   // a new action makes the old redos meaningless
    printRoadAction("Road: ", action, action.closing);
    return true;
}

bool undoRoadAction(ClosureState& closures, Graph& graph, Edge* edges) {
    if (closures.undoStack.isEmpty()) {
        std::cout << "Nothing to undo" << std::endl;
        return false;
    }

    RoadAction action = closures.undoStack.pop();
    bool closedNow = !action.closing;
    setRoadClosed(closures, graph, edges, action, closedNow);
    closures.redoStack.push(action);
    printRoadAction("Undo: ", action, closedNow);
    return true;
}

bool redoRoadAction(ClosureState& closures, Graph& graph, Edge* edges) {
    if (closures.redoStack.isEmpty()) {
        std::cout << "Nothing to redo" << std::endl;
        return false;
    }

    RoadAction action = closures.redoStack.pop();
    bool closedNow = action.closing;
    setRoadClosed(closures, graph, edges, action, closedNow);
    closures.undoStack.push(action);
    printRoadAction("Redo: ", action, closedNow);
    return true;
}

double distanceToSegmentSq(Vector2 point, Vector2 a, Vector2 b) {
    double segmentX = (double) b.x - (double) a.x;
    double segmentY = (double) b.y - (double) a.y;
    double segmentLengthSq = segmentX * segmentX + segmentY * segmentY;

    double toPointX = (double) point.x - (double) a.x;
    double toPointY = (double) point.y - (double) a.y;
    if (segmentLengthSq == 0.0) {
        return toPointX * toPointX + toPointY * toPointY;
    }

    double t = (toPointX * segmentX + toPointY * segmentY) / segmentLengthSq;
    // clamp so the closest point stays on the segment, not the infinite line
    if (t < 0.0) {
        t = 0.0;
    } else if (t > 1.0) {
        t = 1.0;
    }

    double closestX = a.x + t * segmentX;
    double closestY = a.y + t * segmentY;
    double dx = point.x - closestX;
    double dy = point.y - closestY;
    return dx * dx + dy * dy;
}

// the KD-tree finds nearest points, but a road is a line and its nearest node isn't always on it,
// so we check every segment (once per click is fine)
int findNearestEdge(Vector2* positions, Vector2* shapePositions, Edge* edges, int edgeCount, Vector2 point, float maxDistance) {
    if (positions == nullptr || edges == nullptr || edgeCount < 1) {
        return -1;
    }

    std::chrono::high_resolution_clock::time_point startTime = std::chrono::high_resolution_clock::now();

    int bestEdge = -1;
    double bestDistSq = 0.0;
    int segmentsChecked = 0;

    for (int i = 0; i < edgeCount; i++) {
        Vector2 prev = positions[edges[i].from];
        if (shapePositions != nullptr) {
            int first = edges[i].firstShapePoint;
            int count = edges[i].shapePointCount;
            for (int j = 0; j < count; j++) {
                Vector2 next = shapePositions[first + j];
                double distSq = distanceToSegmentSq(point, prev, next);
                segmentsChecked++;
                if (bestEdge == -1 || distSq < bestDistSq) {
                    bestDistSq = distSq;
                    bestEdge = i;
                }
                prev = next;
            }
        }

        double distSq = distanceToSegmentSq(point, prev, positions[edges[i].to]);
        segmentsChecked++;
        if (bestEdge == -1 || distSq < bestDistSq) {
            bestDistSq = distSq;
            bestEdge = i;
        }
    }

    std::chrono::high_resolution_clock::time_point endTime = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> elapsedMs = endTime - startTime;

    double bestDistance = std::sqrt(bestDistSq);
    if (bestEdge != -1 && bestDistance <= maxDistance) {
        std::cout << "Road pick: edge " << bestEdge << ", " << bestDistance << " m away ("
                  << elapsedMs.count() << " ms, " << segmentsChecked << " segments checked)" << std::endl;
        return bestEdge;
    }

    std::cout << "No road near the click (" << elapsedMs.count() << " ms, "
              << segmentsChecked << " segments checked)" << std::endl;
    return -1;
}

void drawClosureInfo(ClosureState& closures, int x, int y) {
    std::stringstream ss;
    ss << "Closed roads: " << closures.closedRoadCount
       << " (undo " << closures.undoStack.getSize()
       << ", redo " << closures.redoStack.getSize()
       << ")   Shift+right-click = close/reopen, Ctrl+Z/Y = undo/redo";
    std::string text = ss.str();
    DrawText(text.c_str(), x, y, 20, RAYWHITE);
}
