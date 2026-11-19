#include "raylib.h"
#include "MapLoader.h"
#include <iostream>

int main() {
    int nodeCount = 0;
    Node* nodes = loadNodes("data/nodes.csv", nodeCount);
    std::cout << "nodeCount: " << nodeCount << std::endl;

    InitWindow(1280, 720, "RideSim");   // open a window: width, height, title
    SetTargetFPS(60);                   // aim for 60 frames per second (don't spin the CPU at 100%)

    while (!WindowShouldClose()) {      // keep looping until the user hits X or Esc
        BeginDrawing();                 // "starting a new flipbook page"
        ClearBackground({15,15,20,255}); // wipe the page with a dark color (R, G, B, opacity)
        DrawText("RideSim is alive", 40, 40, 30, RAYWHITE); // text, x, y, font size, color
        DrawCircle(640, 360, 8, ORANGE);                     // circle at (x, y), radius, color
        EndDrawing();                   // "page done, show it on screen"
    }

    CloseWindow();                      // clean up when the loop ends
    delete[] nodes;
    return 0;
}