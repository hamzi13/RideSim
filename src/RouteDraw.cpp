#include "RouteDraw.h"

const Color ROUTE_COLOR = {0, 220, 255, 255};
const Color START_COLOR = {60, 220, 90, 255};
const Color END_COLOR = {240, 70, 70, 255};
const Color VISITED_COLOR = {90, 70, 190, 255};
const Color FRONTIER_COLOR = {255, 60, 200, 255};

// screen pixels, divided by camera.zoom like ROAD_WIDTHS
const float ROUTE_WIDTH = 5.0f;
const float FRONTIER_WIDTH = 2.0f;
const float MARKER_RADIUS = 7.0f;

int drawEdgeShape(Vector2* positions, Vector2* shapePositions, const Edge& edge, bool thin, float worldWidth, Color color) {
    int segmentCount = 0;
    Vector2 prev = positions[edge.from];
    if (shapePositions != nullptr) {
        int first = edge.firstShapePoint;
        int count = edge.shapePointCount;
        for (int j = 0; j < count; j++) {
            Vector2 next = shapePositions[first + j];
            if (thin) {
                DrawLineV(prev, next, color);
            } else {
                DrawLineEx(prev, next, worldWidth, color);
            }
            segmentCount++;
            prev = next;
        }
    }
    if (thin) {
        DrawLineV(prev, positions[edge.to], color);
    } else {
        DrawLineEx(prev, positions[edge.to], worldWidth, color);
    }
    segmentCount++;
    return segmentCount;
}

int drawSearch(Vector2* positions, Vector2* shapePositions, Edge* edges, int nodeCount, const DrawIndex& drawIndex, double* dist, int* parentEdge, bool* visited, Camera2D camera, int screenWidth, int screenHeight) {
    Vector2 topLeft = GetScreenToWorld2D({0.0f, 0.0f}, camera);
    Vector2 bottomRight = GetScreenToWorld2D({(float) screenWidth, (float) screenHeight}, camera);
    float minX = topLeft.x;
    float minY = topLeft.y;
    float maxX = bottomRight.x;
    float maxY = bottomRight.y;

    float frontierWorldWidth = FRONTIER_WIDTH / camera.zoom;
    int segmentCount = 0;

    // visited = the shortest-path tree, frontier = nodes still in the heap
    for (int i = 0; i < nodeCount; i++) {
        int edgeIndex = parentEdge[i];
        if (edgeIndex == -1) {
            continue;
        }
        if (!edgeIsVisible(drawIndex.edgeBoxes[edgeIndex], minX, minY, maxX, maxY)) {
            continue;
        }

        if (visited[i]) {
            segmentCount += drawEdgeShape(positions, shapePositions, edges[edgeIndex], true, 0.0f, VISITED_COLOR);
        } else if (dist[i] < NO_DISTANCE) {
            segmentCount += drawEdgeShape(positions, shapePositions, edges[edgeIndex], false, frontierWorldWidth, FRONTIER_COLOR);
        }
    }

    return segmentCount;
}

void drawRoute(Vector2* positions, Vector2* shapePositions, Edge* edges, int* pathEdges, int shownCount, Camera2D camera) {
    if (pathEdges == nullptr) {
        return;
    }

    float worldWidth = ROUTE_WIDTH / camera.zoom;
    for (int i = 0; i < shownCount; i++) {
        drawEdgeShape(positions, shapePositions, edges[pathEdges[i]], false, worldWidth, ROUTE_COLOR);
    }
}

void drawRouteMarkers(Vector2* positions, int startNode, int endNode, Camera2D camera) {
    float worldRadius = MARKER_RADIUS / camera.zoom;
    if (startNode != -1) {
        DrawCircleV(positions[startNode], worldRadius, START_COLOR);
    }
    if (endNode != -1) {
        DrawCircleV(positions[endNode], worldRadius, END_COLOR);
    }
}
