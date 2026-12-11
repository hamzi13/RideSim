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

Camera2D makeFitCamera(Vector2 *positions, int nodeCount, int screenWidth, int screenHeight) {
    float minX = positions[0].x;
    float maxX = positions[0].x;
    float minY = positions[0].y;
    float maxY = positions[0].y;
    for (int i = 1; i < nodeCount; i++) {
        if (positions[i].x < minX) minX = positions[i].x;
        if (positions[i].x > maxX) maxX = positions[i].x;
        if (positions[i].y < minY) minY = positions[i].y;
        if (positions[i].y > maxY) maxY = positions[i].y;
    }
    float mapWidth = maxX - minX;
    float mapHeight = maxY - minY;

    // pick the smaller zoom so the whole map fits, 0.9 leaves some margin
    float zoom = (screenWidth * 0.9f) / mapWidth;
    float zoomForHeight = (screenHeight * 0.9f) / mapHeight;
    if (zoomForHeight < zoom) {
        zoom = zoomForHeight;
    }

    Camera2D camera = {0};
    camera.offset.x = screenWidth / 2.0f;
    camera.offset.y = screenHeight / 2.0f;
    camera.target.x = (minX + maxX) / 2.0f;
    camera.target.y = (minY + maxY) / 2.0f;
    camera.rotation = 0.0f;
    camera.zoom = zoom;
    return camera;
}

void updateCamera(Camera2D &camera) {
    // drag to pan
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        Vector2 delta = GetMouseDelta();
        camera.target.x -= delta.x / camera.zoom;
        camera.target.y -= delta.y / camera.zoom;
    }

    // scroll to zoom, towards wherever the mouse is
    float wheel = GetMouseWheelMove();
    if (wheel != 0) {
        Vector2 mouseScreen = GetMousePosition();
        Vector2 mouseWorld = GetScreenToWorld2D(mouseScreen, camera);
        camera.offset = mouseScreen;
        camera.target = mouseWorld;

        if (wheel > 0) {
            camera.zoom = camera.zoom * 1.15f;
        } else {
            camera.zoom = camera.zoom / 1.15f;
        }

        if (camera.zoom < 0.0005f) camera.zoom = 0.0005f;
        if (camera.zoom > 50.0f) camera.zoom = 50.0f;
    }
}

const Color ROAD_COLORS[5] = {
    {255, 160, 60, 255},   // 0: motorway / trunk
    {240, 210, 90, 255},   // 1: primary
    {190, 195, 210, 255},  // 2: secondary
    {140, 150, 170, 255},  // 3: tertiary
    {70, 75, 90, 255}      // 4: other
};
const float ROAD_WIDTHS[5] = {4.0f, 3.0f, 2.0f, 1.5f, 1.0f};

void drawRoadSegment(Vector2 start, Vector2 end, int roadClass, float worldWidth, Color color) {
    if (roadClass == 4) {
        DrawLineV(start, end, color);
    } else {
        DrawLineEx(start, end, worldWidth, color);
    }
}

void drawRoads(Vector2 *positions, Vector2 *shapePositions, Edge *edges, int edgeCount, float zoom) {
    // draw small roads first so bigger roads sit on top
    for (int roadClass = 4; roadClass >= 0; roadClass--) {
        Color color = ROAD_COLORS[roadClass];
        // widths are in screen pixels, divide by zoom to convert to world metres inside BeginMode2D
        float worldWidth = ROAD_WIDTHS[roadClass] / zoom;

        for (int i = 0; i < edgeCount; i++) {
            int edgeClass = edges[i].roadClass;
            if (edgeClass < 0 || edgeClass > 4) {
                edgeClass = 4;
            }
            if (edgeClass != roadClass) {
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
