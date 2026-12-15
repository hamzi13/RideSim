//
// Created by 016 on 11/2/2026.
//

#include "Renderer.h"
#include <cmath>

const double METRES_PER_DEGREE = 111320.0;

void findMapCenter(Node *nodes, int nodeCount, double &centerLat, double &centerLon) {
    double minLat = nodes[0].lat;
    double maxLat = nodes[0].lat;
    double minLon = nodes[0].lon;
    double maxLon = nodes[0].lon;
    for (int i = 1; i < nodeCount; i++) {
        if (nodes[i].lat < minLat) minLat = nodes[i].lat;
        if (nodes[i].lat > maxLat) maxLat = nodes[i].lat;
        if (nodes[i].lon < minLon) minLon = nodes[i].lon;
        if (nodes[i].lon > maxLon) maxLon = nodes[i].lon;
    }
    centerLat = (minLat + maxLat) / 2.0;
    centerLon = (minLon + maxLon) / 2.0;
}

Vector2 projectPoint(double lat, double lon, double centerLat, double centerLon) {
    // longitude lines get closer away from the equator, without this the map looks stretched
    double lonScale = std::cos(centerLat * PI / 180.0);
    double x = (lon - centerLon) * METRES_PER_DEGREE * lonScale;
    double y = -(lat - centerLat) * METRES_PER_DEGREE;   // minus bc screen y goes down

    Vector2 point;
    point.x = (float) x;
    point.y = (float) y;
    return point;
}

// lat/lon -> x/y in metres from the map centre. done once, not every frame
Vector2 *projectNodes(Node *nodes, int nodeCount) {
    double centerLat = 0.0;
    double centerLon = 0.0;
    findMapCenter(nodes, nodeCount, centerLat, centerLon);

    Vector2 *positions = new Vector2[nodeCount];   // freed in main
    for (int i = 0; i < nodeCount; i++) {
        positions[i] = projectPoint(nodes[i].lat, nodes[i].lon, centerLat, centerLon);
    }

    return positions;
}

Vector2 *projectShapes(ShapePoint *shapes, int shapeCount, Node *nodes, int nodeCount) {
    if (shapes == nullptr || shapeCount < 1) {
        return nullptr;
    }

    double centerLat = 0.0;
    double centerLon = 0.0;
    findMapCenter(nodes, nodeCount, centerLat, centerLon);

    Vector2 *shapePositions = new Vector2[shapeCount];   // freed in main
    for (int i = 0; i < shapeCount; i++) {
        shapePositions[i] = projectPoint(shapes[i].lat, shapes[i].lon, centerLat, centerLon);
    }

    return shapePositions;
}

const Color ROAD_COLORS[5] = {
    {255, 160, 60, 255},   // 0: motorway / trunk
    {240, 210, 90, 255},   // 1: primary
    {190, 195, 210, 255},  // 2: secondary
    {140, 150, 170, 255},  // 3: tertiary
    {70, 75, 90, 255}      // 4: other
};
const float ROAD_WIDTHS[5] = {4.0f, 3.0f, 2.0f, 1.5f, 1.0f};
const float MIN_ZOOM_SMALL_ROADS = 0.05f;

void drawRoadSegment(Vector2 start, Vector2 end, int roadClass, float worldWidth, Color color) {
    if (roadClass == 4) {
        DrawLineV(start, end, color);
    } else {
        DrawLineEx(start, end, worldWidth, color);
    }
}

bool edgeIsVisible(Vector2* positions, Vector2* shapePositions, const Edge& edge, float minX, float minY, float maxX, float maxY) {
    Vector2 start = positions[edge.from];
    float edgeMinX = start.x;
    float edgeMaxX = start.x;
    float edgeMinY = start.y;
    float edgeMaxY = start.y;

    // include bend points too so a long curvy road bulging into view still gets drawn
    if (shapePositions != nullptr) {
        int first = edge.firstShapePoint;
        int count = edge.shapePointCount;
        for (int j = 0; j < count; j++) {
            Vector2 point = shapePositions[first + j];
            if (point.x < edgeMinX) edgeMinX = point.x;
            if (point.x > edgeMaxX) edgeMaxX = point.x;
            if (point.y < edgeMinY) edgeMinY = point.y;
            if (point.y > edgeMaxY) edgeMaxY = point.y;
        }
    }

    Vector2 end = positions[edge.to];
    if (end.x < edgeMinX) edgeMinX = end.x;
    if (end.x > edgeMaxX) edgeMaxX = end.x;
    if (end.y < edgeMinY) edgeMinY = end.y;
    if (end.y > edgeMaxY) edgeMaxY = end.y;

    if (edgeMaxX < minX) return false;
    if (edgeMinX > maxX) return false;
    if (edgeMaxY < minY) return false;
    if (edgeMinY > maxY) return false;
    return true;
}

void drawRoads(Vector2* positions, Vector2* shapePositions, Edge* edges, int edgeCount, Camera2D camera, int screenWidth, int screenHeight) {
    Vector2 topLeft = GetScreenToWorld2D({0.0f, 0.0f}, camera);
    Vector2 bottomRight = GetScreenToWorld2D({(float) screenWidth, (float) screenHeight}, camera);
    float minX = topLeft.x;
    float minY = topLeft.y;
    float maxX = bottomRight.x;
    float maxY = bottomRight.y;

    // draw small roads first so bigger roads sit on top
    for (int roadClass = 4; roadClass >= 0; roadClass--) {
        // at city zoom a street is smaller than a pixel anyway
        if (roadClass == 4 && camera.zoom < MIN_ZOOM_SMALL_ROADS) {
            continue;
        }

        Color color = ROAD_COLORS[roadClass];
        // widths are in screen pixels, divide by zoom to convert to world metres inside BeginMode2D
        float worldWidth = ROAD_WIDTHS[roadClass] / camera.zoom;

        for (int i = 0; i < edgeCount; i++) {
            int edgeClass = edges[i].roadClass;
            if (edgeClass < 0 || edgeClass > 4) {
                edgeClass = 4;
            }
            if (edgeClass != roadClass) {
                continue;
            }
            if (!edgeIsVisible(positions, shapePositions, edges[i], minX, minY, maxX, maxY)) {
                continue;
            }

            Vector2 prev = positions[edges[i].from];
            if (shapePositions != nullptr) {
                int first = edges[i].firstShapePoint;
                int count = edges[i].shapePointCount;
                for (int j = 0; j < count; j++) {
                    Vector2 next = shapePositions[first + j];
                    drawRoadSegment(prev, next, roadClass, worldWidth, color);
                    prev = next;
                }
            }
            drawRoadSegment(prev, positions[edges[i].to], roadClass, worldWidth, color);
        }
    }
}

const Color ROUTE_COLOR = {0, 220, 255, 255};
const Color START_COLOR = {60, 220, 90, 255};
const Color END_COLOR = {240, 70, 70, 255};
// screen pixels, divided by camera.zoom like ROAD_WIDTHS
const float ROUTE_WIDTH = 5.0f;
const float MARKER_RADIUS = 7.0f;

void drawRoute(Vector2* positions, Vector2* shapePositions, Edge* edges, int edgeCount, int* parentEdge, int startNode, int endNode, Camera2D camera) {
    if (startNode == -1 || endNode == -1) {
        return;
    }

    float worldWidth = ROUTE_WIDTH / camera.zoom;
    int current = endNode;
    int steps = 0;

    while (current != startNode && steps < edgeCount) {
        int edgeIndex = parentEdge[current];
        if (edgeIndex < 0 || edgeIndex >= edgeCount) {
            break;
        }

        Edge edge = edges[edgeIndex];
        Vector2 prev = positions[edge.from];
        if (shapePositions != nullptr) {
            int first = edge.firstShapePoint;
            int count = edge.shapePointCount;
            for (int j = 0; j < count; j++) {
                Vector2 next = shapePositions[first + j];
                DrawLineEx(prev, next, worldWidth, ROUTE_COLOR);
                prev = next;
            }
        }
        DrawLineEx(prev, positions[edge.to], worldWidth, ROUTE_COLOR);

        current = edge.from;
        steps++;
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
