#include "raylib.h"
#include "MapLoader.h"
#include "Renderer.h"
#include <iostream>
#include <chrono>

const int SCREEN_WIDTH = 1280;
const int SCREEN_HEIGHT = 720;

const bool LOAD_KARACHI = true;

int main() {
    const char* nodesPath = nullptr;
    const char* edgesPath = nullptr;
    const char* shapesPath = nullptr;
    if (LOAD_KARACHI) {
        nodesPath = "data/karachi/nodes.csv";
        edgesPath = "data/karachi/edges.csv";
        shapesPath = "data/karachi/shapes.csv";
    } else {
        nodesPath = "data/giki/nodes.csv";
        edgesPath = "data/giki/edges.csv";
        shapesPath = "data/giki/shapes.csv";
    }

    // nodes first, edges need them for the id lookup
    int nodeCount = 0;
    std::chrono::high_resolution_clock::time_point nodesStart = std::chrono::high_resolution_clock::now();
    Node* nodes = loadNodes(nodesPath, nodeCount);
    std::chrono::high_resolution_clock::time_point nodesEnd = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> nodesMs = nodesEnd - nodesStart;
    std::cout << "Loaded " << nodeCount << " nodes" << std::endl;
    std::cout << "Loading nodes took " << nodesMs.count() << " ms" << std::endl;

    int edgeCount = 0;
    std::chrono::high_resolution_clock::time_point edgesStart = std::chrono::high_resolution_clock::now();
    Edge* edges = loadEdges(edgesPath, edgeCount, nodes, nodeCount);
    std::chrono::high_resolution_clock::time_point edgesEnd = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> edgesMs = edgesEnd - edgesStart;
    std::cout << "Loaded " << edgeCount << " edges" << std::endl;
    std::cout << "Loading edges took " << edgesMs.count() << " ms (linear search lookup)" << std::endl;

    if (nodeCount < 1 || edgeCount < 1) {
        std::cout << "Map failed to load, check the data folder" << std::endl;
        delete[] edges;
        delete[] nodes;
        return 1;
    }

    int shapeCount = 0;
    ShapePoint* shapes = loadShapes(shapesPath, shapeCount);
    std::cout << "Loaded " << shapeCount << " shape points" << std::endl;

    if (shapeCount > 0) {
        // edge row numbers only match if loadEdges didn't skip any rows
        if (edgeCount == countLines(edgesPath) - 1) {
            linkShapes(edges, edgeCount, shapes, shapeCount);
        } else {
            std::cout << "Some edges were skipped, drawing roads straight" << std::endl;
        }
    }

    Vector2* positions = projectNodes(nodes, nodeCount);
    Vector2* shapePositions = projectShapes(shapes, shapeCount, nodes, nodeCount);

    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "RideSim");
    SetTargetFPS(60);

    Camera2D camera = makeFitCamera(positions, nodeCount, SCREEN_WIDTH, SCREEN_HEIGHT);

    while (!WindowShouldClose()) {
        updateCamera(camera);

        BeginDrawing();
        ClearBackground({15, 15, 20, 255});

        BeginMode2D(camera);
        drawRoads(positions, shapePositions, edges, edgeCount, camera.zoom);
        EndMode2D();

        // drawn after EndMode2D so it stays fixed on screen
        DrawText("Drag to pan, scroll to zoom", 20, 20, 20, RAYWHITE);
        DrawFPS(20, 50);
        EndDrawing();
    }

    CloseWindow();
    delete[] shapePositions;
    delete[] positions;
    delete[] shapes;
    delete[] edges;
    delete[] nodes;
    return 0;
}
