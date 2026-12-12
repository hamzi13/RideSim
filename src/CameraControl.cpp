#include "CameraControl.h"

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

bool cameraChanged(Camera2D a, Camera2D b) {
    if (a.target.x != b.target.x) return true;
    if (a.target.y != b.target.y) return true;
    if (a.offset.x != b.offset.x) return true;
    if (a.offset.y != b.offset.y) return true;
    if (a.zoom != b.zoom) return true;
    return false;
}
