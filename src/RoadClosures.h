#ifndef RIDESIM_ROADCLOSURES_H
#define RIDESIM_ROADCLOSURES_H

#include "raylib.h"
#include "MapTypes.h"
#include "ds/LinkedStack.h"
#include "graph/Graph.h"

struct ClosureState {
    bool* edgeClosed = nullptr;
    int* reverseEdge = nullptr;
    int edgeCount = 0;
    int closedRoadCount = 0;
    LinkedStack undoStack;
    LinkedStack redoStack;
};

void setupClosures(ClosureState& closures, Graph& graph, Edge* edges, int edgeCount);
void freeClosures(ClosureState& closures);

void setRoadClosed(ClosureState& closures, Graph& graph, Edge* edges, RoadAction action, bool close);
bool toggleRoad(ClosureState& closures, Graph& graph, Edge* edges, int edgeIndex);
bool undoRoadAction(ClosureState& closures, Graph& graph, Edge* edges);
bool redoRoadAction(ClosureState& closures, Graph& graph, Edge* edges);

int findNearestEdge(Vector2* positions, Vector2* shapePositions, Edge* edges, int edgeCount, Vector2 point, float maxDistance);
void drawClosureInfo(ClosureState& closures, int x, int y);

#endif //RIDESIM_ROADCLOSURES_H
