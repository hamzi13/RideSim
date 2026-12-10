//
// Created by 016 on 11/2/2026.
//

#include "Renderer.h"
#include <cmath>

const double METRES_PER_DEGREE = 111320.0;

// lat/lon -> x/y in metres from the map centre. done once, not every frame
Vector2 *projectNodes(Node *nodes, int nodeCount) {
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
    double centerLat = (minLat + maxLat) / 2.0;
    double centerLon = (minLon + maxLon) / 2.0;

    // longitude lines get closer away from the equator, without this the map looks stretched
    double lonScale = std::cos(centerLat * PI / 180.0);

    Vector2 *positions = new Vector2[nodeCount];
    for (int i = 0; i < nodeCount; i++) {
        double x = (nodes[i].lon - centerLon) * METRES_PER_DEGREE * lonScale;
        double y = -(nodes[i].lat - centerLat) * METRES_PER_DEGREE;   // minus bc screen y goes down
        positions[i].x = (float) x;
        positions[i].y = (float) y;
    }

    return positions;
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

void drawRoads(Vector2 *positions, Edge *edges, int edgeCount) {
    Color roadColor = {120, 130, 150, 255};
    for (int i = 0; i < edgeCount; i++) {
        DrawLineV(positions[edges[i].from], positions[edges[i].to], roadColor);
    }
}
