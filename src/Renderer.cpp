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
const Color CLOSED_COLOR = {255, 40, 40, 255};
const float CLOSED_WIDTH = 4.0f;

void drawRoadSegment(Vector2 start, Vector2 end, int roadClass, float worldWidth, Color color) {
    if (roadClass == 4) {
        DrawLineV(start, end, color);
    } else {
        DrawLineEx(start, end, worldWidth, color);
    }
}

void buildDrawIndex(DrawIndex& drawIndex, Vector2* positions, Vector2* shapePositions, Edge* edges, int edgeCount) {
    drawIndex.edgeBoxes = nullptr;
    drawIndex.edgesByClass = nullptr;
    for (int c = 0; c <= ROAD_CLASS_COUNT; c++) {
        drawIndex.classStart[c] = 0;
    }
    if (edgeCount < 1) {
        return;
    }

    drawIndex.edgeBoxes = new EdgeBox[edgeCount];   // freed by freeDrawIndex
    drawIndex.edgesByClass = new int[edgeCount];    // freed by freeDrawIndex

    int counts[ROAD_CLASS_COUNT] = {0, 0, 0, 0, 0};

    for (int i = 0; i < edgeCount; i++) {
        Vector2 start = positions[edges[i].from];
        float boxMinX = start.x;
        float boxMaxX = start.x;
        float boxMinY = start.y;
        float boxMaxY = start.y;

        // include bend points too so a long curvy road bulging into view still gets drawn
        if (shapePositions != nullptr) {
            int first = edges[i].firstShapePoint;
            int count = edges[i].shapePointCount;
            for (int j = 0; j < count; j++) {
                Vector2 point = shapePositions[first + j];
                if (point.x < boxMinX) boxMinX = point.x;
                if (point.x > boxMaxX) boxMaxX = point.x;
                if (point.y < boxMinY) boxMinY = point.y;
                if (point.y > boxMaxY) boxMaxY = point.y;
            }
        }

        Vector2 end = positions[edges[i].to];
        if (end.x < boxMinX) boxMinX = end.x;
        if (end.x > boxMaxX) boxMaxX = end.x;
        if (end.y < boxMinY) boxMinY = end.y;
        if (end.y > boxMaxY) boxMaxY = end.y;

        drawIndex.edgeBoxes[i].minX = boxMinX;
        drawIndex.edgeBoxes[i].minY = boxMinY;
        drawIndex.edgeBoxes[i].maxX = boxMaxX;
        drawIndex.edgeBoxes[i].maxY = boxMaxY;

        int edgeClass = edges[i].roadClass;
        if (edgeClass < 0 || edgeClass >= ROAD_CLASS_COUNT) {
            edgeClass = 4;
        }
        counts[edgeClass]++;
    }

    drawIndex.classStart[0] = 0;
    for (int c = 0; c < ROAD_CLASS_COUNT; c++) {
        drawIndex.classStart[c + 1] = drawIndex.classStart[c] + counts[c];
    }

    int writePos[ROAD_CLASS_COUNT];
    for (int c = 0; c < ROAD_CLASS_COUNT; c++) {
        writePos[c] = drawIndex.classStart[c];
    }

    for (int i = 0; i < edgeCount; i++) {
        int edgeClass = edges[i].roadClass;
        if (edgeClass < 0 || edgeClass >= ROAD_CLASS_COUNT) {
            edgeClass = 4;
        }
        drawIndex.edgesByClass[writePos[edgeClass]] = i;
        writePos[edgeClass]++;
    }
}

void freeDrawIndex(DrawIndex& drawIndex) {
    delete[] drawIndex.edgeBoxes;
    delete[] drawIndex.edgesByClass;
    drawIndex.edgeBoxes = nullptr;
    drawIndex.edgesByClass = nullptr;
    for (int c = 0; c <= ROAD_CLASS_COUNT; c++) {
        drawIndex.classStart[c] = 0;
    }
}

bool edgeIsVisible(const EdgeBox& box, float minX, float minY, float maxX, float maxY) {
    if (box.maxX < minX) return false;
    if (box.minX > maxX) return false;
    if (box.maxY < minY) return false;
    if (box.minY > maxY) return false;
    return true;
}

int drawRoads(Vector2* positions, Vector2* shapePositions, Edge* edges, int edgeCount, const DrawIndex& drawIndex, Camera2D camera, int screenWidth, int screenHeight, bool* edgeClosed) {
    Vector2 topLeft = GetScreenToWorld2D({0.0f, 0.0f}, camera);
    Vector2 bottomRight = GetScreenToWorld2D({(float) screenWidth, (float) screenHeight}, camera);
    float minX = topLeft.x;
    float minY = topLeft.y;
    float maxX = bottomRight.x;
    float maxY = bottomRight.y;
    int segmentCount = 0;

    // draw small roads first so bigger roads sit on top
    for (int roadClass = ROAD_CLASS_COUNT - 1; roadClass >= 0; roadClass--) {
        // at city zoom a street is smaller than a pixel anyway
        if (roadClass == 4 && camera.zoom < MIN_ZOOM_SMALL_ROADS) {
            continue;
        }

        Color color = ROAD_COLORS[roadClass];
        // widths are in screen pixels, divide by zoom to convert to world metres inside BeginMode2D
        float worldWidth = ROAD_WIDTHS[roadClass] / camera.zoom;

        int classBegin = drawIndex.classStart[roadClass];
        int classEnd = drawIndex.classStart[roadClass + 1];
        for (int k = classBegin; k < classEnd; k++) {
            int i = drawIndex.edgesByClass[k];
            if (!edgeIsVisible(drawIndex.edgeBoxes[i], minX, minY, maxX, maxY)) {
                continue;
            }

            Vector2 prev = positions[edges[i].from];
            if (shapePositions != nullptr) {
                int first = edges[i].firstShapePoint;
                int count = edges[i].shapePointCount;
                for (int j = 0; j < count; j++) {
                    Vector2 next = shapePositions[first + j];
                    drawRoadSegment(prev, next, roadClass, worldWidth, color);
                    segmentCount++;
                    prev = next;
                }
            }
            drawRoadSegment(prev, positions[edges[i].to], roadClass, worldWidth, color);
            segmentCount++;
        }
    }

    // drawn last so closed roads sit on top
    if (edgeClosed != nullptr) {
        float closedWorldWidth = CLOSED_WIDTH / camera.zoom;
        for (int i = 0; i < edgeCount; i++) {
            if (!edgeClosed[i]) {
                continue;
            }
            if (!edgeIsVisible(drawIndex.edgeBoxes[i], minX, minY, maxX, maxY)) {
                continue;
            }

            Vector2 prev = positions[edges[i].from];
            if (shapePositions != nullptr) {
                int first = edges[i].firstShapePoint;
                int count = edges[i].shapePointCount;
                for (int j = 0; j < count; j++) {
                    Vector2 next = shapePositions[first + j];
                    DrawLineEx(prev, next, closedWorldWidth, CLOSED_COLOR);
                    segmentCount++;
                    prev = next;
                }
            }
            DrawLineEx(prev, positions[edges[i].to], closedWorldWidth, CLOSED_COLOR);
            segmentCount++;
        }
    }

    return segmentCount;
}
