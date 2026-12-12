#include "raylib.h"
#include "MapLoader.h"
#include "Renderer.h"
#include "CameraControl.h"
#include "bench/LookupBenchmark.h"
#include <iostream>
#include <chrono>
#include <unordered_map>   // BASELINE

const int SCREEN_WIDTH = 1280;
const int SCREEN_HEIGHT = 720;

const bool LOAD_KARACHI = false;
const int LOOKUP_MODE = LOOKUP_OUR_HASH;   // LOOKUP_LINEAR / LOOKUP_OUR_HASH / LOOKUP_STD_MAP, for the benchmark
const bool RUN_ALL_BENCHMARKS = false;   // true = time all 3 lookup methods at startup (linear takes ~1 min on karachi)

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

    HashTable nodeIndex;   // destructor frees all nodes and buckets when main ends
    std::unordered_map<long long, int> stdIndex;   // BASELINE
    if (LOOKUP_MODE == LOOKUP_OUR_HASH || RUN_ALL_BENCHMARKS) {
        std::chrono::high_resolution_clock::time_point indexStart = std::chrono::high_resolution_clock::now();
        buildNodeIndex(nodeIndex, nodes, nodeCount);
        std::chrono::high_resolution_clock::time_point indexEnd = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> indexMs = indexEnd - indexStart;
        std::cout << "Built hash table in " << indexMs.count() << " ms" << std::endl;
        nodeIndex.printStats();
    }
    if (LOOKUP_MODE == LOOKUP_STD_MAP || RUN_ALL_BENCHMARKS) {
        std::chrono::high_resolution_clock::time_point indexStart = std::chrono::high_resolution_clock::now();
        buildStdIndex(stdIndex, nodes, nodeCount);   // BASELINE
        std::chrono::high_resolution_clock::time_point indexEnd = std::chrono::high_resolution_clock::now();
        std::chrono::duration<double, std::milli> indexMs = indexEnd - indexStart;
        std::cout << "Built std::unordered_map in " << indexMs.count() << " ms (BASELINE)" << std::endl;   // BASELINE
    }

    int edgeCount = 0;
    std::chrono::high_resolution_clock::time_point edgesStart = std::chrono::high_resolution_clock::now();
    Edge* edges = loadEdges(edgesPath, edgeCount, nodes, nodeCount, nodeIndex, stdIndex, LOOKUP_MODE);   // BASELINE
    std::chrono::high_resolution_clock::time_point edgesEnd = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> edgesMs = edgesEnd - edgesStart;
    std::cout << "Loaded " << edgeCount << " edges" << std::endl;
    std::cout << "Loading edges took " << edgesMs.count() << " ms (" << lookupModeName(LOOKUP_MODE) << ")" << std::endl;

    if (nodeCount < 1 || edgeCount < 1) {
        std::cout << "Map failed to load, check the data folder" << std::endl;
        delete[] edges;
        delete[] nodes;
        return 1;
    }

    if (RUN_ALL_BENCHMARKS) {
        benchmarkLookups(edges, edgeCount, nodes, nodeCount, nodeIndex, stdIndex, LOOKUP_OUR_HASH);
        benchmarkLookups(edges, edgeCount, nodes, nodeCount, nodeIndex, stdIndex, LOOKUP_STD_MAP);   // BASELINE
        benchmarkLookups(edges, edgeCount, nodes, nodeCount, nodeIndex, stdIndex, LOOKUP_LINEAR);
    } else {
        benchmarkLookups(edges, edgeCount, nodes, nodeCount, nodeIndex, stdIndex, LOOKUP_MODE);   // BASELINE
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

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "RideSim");
    SetWindowMinSize(640, 360);
    SetTargetFPS(60);

    Camera2D camera = makeFitCamera(positions, nodeCount, GetScreenWidth(), GetScreenHeight());
    RenderTexture2D mapTexture = LoadRenderTexture(GetScreenWidth(), GetScreenHeight());   // unloaded on resize and before CloseWindow
    bool mapNeedsRedraw = true;
    Camera2D lastCamera = camera;

    while (!WindowShouldClose()) {
        // smoother on Windows than ToggleFullscreen, which switches the monitor resolution
        if (IsKeyPressed(KEY_F11)) {
            ToggleBorderlessWindowed();
        }

        updateCamera(camera);

        int screenWidth = GetScreenWidth();
        int screenHeight = GetScreenHeight();

        // skip texture work when minimized, 0x0 makes an invalid texture
        if (screenWidth > 0 && screenHeight > 0) {
            if (mapTexture.texture.width != screenWidth || mapTexture.texture.height != screenHeight) {
                UnloadRenderTexture(mapTexture);
                mapTexture = LoadRenderTexture(screenWidth, screenHeight);   // unloaded on resize and before CloseWindow
                mapNeedsRedraw = true;
            }

            if (cameraChanged(camera, lastCamera)) {
                mapNeedsRedraw = true;
            }

            if (mapNeedsRedraw) {
                BeginTextureMode(mapTexture);
                ClearBackground({15, 15, 20, 255});
                BeginMode2D(camera);
                drawRoads(positions, shapePositions, edges, edgeCount, camera, screenWidth, screenHeight);
                EndMode2D();
                EndTextureMode();
                lastCamera = camera;
                mapNeedsRedraw = false;
            }
        }

        BeginDrawing();
        ClearBackground({15, 15, 20, 255});
        // render textures come out upside down, the minus height flips it
        Rectangle source = {0.0f, 0.0f, (float) mapTexture.texture.width, -(float) mapTexture.texture.height};
        DrawTextureRec(mapTexture.texture, source, {0.0f, 0.0f}, WHITE);

        DrawText("Drag to pan, scroll to zoom, F11 fullscreen", 20, 20, 20, RAYWHITE);
        DrawFPS(20, 50);
        EndDrawing();
    }

    UnloadRenderTexture(mapTexture);
    CloseWindow();
    delete[] shapePositions;
    delete[] positions;
    delete[] shapes;
    delete[] edges;
    delete[] nodes;
    return 0;
}
