#include "raylib.h"
#include "MapLoader.h"
#include "Renderer.h"
#include <iostream>

const int SCREEN_WIDTH = 1280;
const int SCREEN_HEIGHT = 720;

int main() {
    // nodes first, edges need them for the id lookup
    int nodeCount = 0;
    Node* nodes = loadNodes("data/nodes.csv", nodeCount);
    std::cout << "Loaded " << nodeCount << " nodes" << std::endl;

    int edgeCount = 0;
    Edge* edges = loadEdges("data/edges.csv", edgeCount, nodes, nodeCount);
    std::cout << "Loaded " << edgeCount << " edges" << std::endl;

    if (nodeCount < 1 || edgeCount < 1) {
        std::cout << "Map failed to load, check the data folder" << std::endl;
        delete[] edges;
        delete[] nodes;
        return 1;
    }

    Vector2* positions = projectNodes(nodes, nodeCount);

    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "RideSim");
    SetTargetFPS(60);

    Camera2D camera = makeFitCamera(positions, nodeCount, SCREEN_WIDTH, SCREEN_HEIGHT);

    while (!WindowShouldClose()) {
        updateCamera(camera);

        BeginDrawing();
        ClearBackground({15, 15, 20, 255});

        BeginMode2D(camera);
        drawRoads(positions, edges, edgeCount);
        EndMode2D();

        // drawn after EndMode2D so it stays fixed on screen
        DrawText("Drag to pan, scroll to zoom", 20, 20, 20, RAYWHITE);
        DrawFPS(20, 50);
        EndDrawing();
    }

    CloseWindow();
    delete[] positions;
    delete[] edges;
    delete[] nodes;
    return 0;
}
