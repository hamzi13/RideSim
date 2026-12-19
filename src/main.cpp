#include "raylib.h"
#include "rlImGui.h"
#include "imgui.h"
#include "MapLoader.h"
#include "Renderer.h"
#include "CameraControl.h"
#include "ds/KDTree.h"
#include "bench/LookupBenchmark.h"
#include "bench/NearestBenchmark.h"
#include "bench/ClosureTest.h"
#include "bench/RouteBenchmark.h"
#include "graph/Graph.h"
#include "graph/Dijkstra.h"
#include "RoadClosures.h"
#include "RoutePlanner.h"
#include "RouteDraw.h"
#include "ui/Panels.h"
#include "io/SaveLoad.h"
#include <iostream>
#include <chrono>
#include <string>
#include <unordered_map>   // BASELINE

const int SCREEN_WIDTH = 1280;
const int SCREEN_HEIGHT = 720;

const bool LOAD_KARACHI = false;
const int LOOKUP_MODE = LOOKUP_OUR_HASH;   // LOOKUP_LINEAR / LOOKUP_OUR_HASH / LOOKUP_STD_MAP, for the benchmark
const bool RUN_ALL_BENCHMARKS = false;   // true = time all 3 lookup methods at startup (linear takes ~1 min on karachi)
const bool RUN_ROUTE_BENCHMARK = false;   // true = run 100 pairs at startup
const int NEAREST_TEST_QUERIES = 1000;
const float PICK_DISTANCE_PIXELS = 12.0f;

// GIKI test pairs, answers checked with a python dijkstra on the csvs
const long long TEST_START_ID = 2279796208;
const long long TEST_FAR_ID = 2279796553;
const long long TEST_MID_ID = 10963802891;

int main() {
    const char* mapName = nullptr;
    const char* savePath = nullptr;
    const char* nodesPath = nullptr;
    const char* edgesPath = nullptr;
    const char* shapesPath = nullptr;
    if (LOAD_KARACHI) {
        mapName = "karachi";
        savePath = "saves/closures_karachi.txt";
        nodesPath = "data/karachi/nodes.csv";
        edgesPath = "data/karachi/edges.csv";
        shapesPath = "data/karachi/shapes.csv";
    } else {
        mapName = "giki";
        savePath = "saves/closures_giki.txt";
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

    Graph graph(nodeCount);   // destructor frees all adjacency nodes when main ends
    std::chrono::high_resolution_clock::time_point graphStart = std::chrono::high_resolution_clock::now();
    buildGraph(graph, edges, edgeCount);
    std::chrono::high_resolution_clock::time_point graphEnd = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> graphMs = graphEnd - graphStart;
    std::cout << "Built graph in " << graphMs.count() << " ms" << std::endl;

    ClosureState closures;
    setupClosures(closures, graph, edges, edgeCount);

    Vector2* positions = projectNodes(nodes, nodeCount);
    KDTree kdTree;   // destructor frees all nodes when main ends
    std::chrono::high_resolution_clock::time_point kdStart = std::chrono::high_resolution_clock::now();
    kdTree.build(positions, nodeCount);
    std::chrono::high_resolution_clock::time_point kdEnd = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> kdMs = kdEnd - kdStart;
    std::cout << "Built KD-tree in " << kdMs.count() << " ms (" << kdTree.getSize() << " nodes)" << std::endl;
    benchmarkNearest(kdTree, positions, nodeCount, NEAREST_TEST_QUERIES);

    int testStart = lookupNode(TEST_START_ID, LOOKUP_MODE, nodes, nodeCount, nodeIndex, stdIndex);
    int testFar = lookupNode(TEST_FAR_ID, LOOKUP_MODE, nodes, nodeCount, nodeIndex, stdIndex);
    int testMid = lookupNode(TEST_MID_ID, LOOKUP_MODE, nodes, nodeCount, nodeIndex, stdIndex);
    if (testStart == -1 || testFar == -1 || testMid == -1) {
        std::cout << "Test nodes aren't in this map, skipping Dijkstra test" << std::endl;
    } else {
        runDijkstraTest(graph, edges, nodeCount, testStart, testFar, positions);
        runDijkstraTest(graph, edges, nodeCount, testStart, testMid, positions);
        runClosureTest(closures, graph, edges, nodeCount, testStart, testMid, positions);
        runSaveLoadTest(closures, graph, edges, nodeCount, testStart, testMid, positions, mapName);
    }

    BenchmarkSummary benchmarkSummary;
    benchmarkSummary.has = false;
    int benchmarkPairs = 100;
    if (RUN_ROUTE_BENCHMARK) {
        benchmarkSummary = runRouteBenchmark(graph, edges, nodeCount, positions, 100, mapName, closures.closedRoadCount);
    }

    double* routeDist = new double[nodeCount];       // freed at the end of main
    int* routeParentEdge = new int[nodeCount];       // freed at the end of main
    bool* routeVisited = new bool[nodeCount];        // freed at the end of main
    RouteState route;
    resetRoute(route);

    Vector2* shapePositions = projectShapes(shapes, shapeCount, nodes, nodeCount);

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "RideSim");
    SetWindowMinSize(640, 360);
    SetTargetFPS(60);
    rlImGuiSetup(true);
    // rlImGui loads a DPI-scaled bitmap font, switch to imgui's scalable font at 18 px
    ImGui::GetIO().FontDefault = ImGui::GetIO().Fonts->AddFontDefaultVector();
    ImGui::GetStyle().FontSizeBase = 18.0f;

    Camera2D camera = makeFitCamera(positions, nodeCount, GetScreenWidth(), GetScreenHeight());
    RenderTexture2D mapTexture = LoadRenderTexture(GetScreenWidth(), GetScreenHeight());   // unloaded on resize and before CloseWindow
    RenderTexture2D searchTexture = LoadRenderTexture(GetScreenWidth(), GetScreenHeight());   // unloaded on resize and before CloseWindow
    bool mapNeedsRedraw = true;
    Camera2D lastCamera = camera;
    PanelRequests requests = {false, false, false, false, false, false, false};
    std::string fileStatus = "";

    while (!WindowShouldClose()) {
        // smoother on Windows than ToggleFullscreen, which switches the monitor resolution
        if (IsKeyPressed(KEY_F11)) {
            ToggleBorderlessWindowed();
        }

        bool mouseOnPanel = ImGui::GetIO().WantCaptureMouse;
        bool roadsChanged = false;
        if (!mouseOnPanel) {
            updateCamera(camera);

            if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
                Vector2 mouseWorld = GetScreenToWorld2D(GetMousePosition(), camera);
                bool shiftDown = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
                if (shiftDown) {
                    // pixels -> world metres, same idea as the road widths
                    int edgeIndex = findNearestEdge(positions, shapePositions, edges, edgeCount, mouseWorld, PICK_DISTANCE_PIXELS / camera.zoom);
                    if (edgeIndex != -1 && toggleRoad(closures, graph, edges, edgeIndex)) {
                        roadsChanged = true;
                    }
                } else {
                    int clickedNode = snapToNode(kdTree, positions, nodeCount, mouseWorld);
                    pickRouteNode(route, clickedNode, graph, positions, routeDist, routeParentEdge, routeVisited);
                }
            }
        }

        if (IsKeyPressed(KEY_TAB) || requests.switchAlgorithm) {
            toggleAlgorithm(route, graph, positions, routeDist, routeParentEdge, routeVisited);
        }

        bool ctrlDown = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
        if ((ctrlDown && IsKeyPressed(KEY_Z)) || requests.undo) {
            if (undoRoadAction(closures, graph, edges)) {
                roadsChanged = true;
            }
        }
        if ((ctrlDown && IsKeyPressed(KEY_Y)) || requests.redo) {
            if (redoRoadAction(closures, graph, edges)) {
                roadsChanged = true;
            }
        }
        if ((IsKeyPressed(KEY_N) || requests.nextStep) && route.stepMode) {
            route.stepRequested = true;
        }
        if (roadsChanged) {
            mapNeedsRedraw = true;   // closed roads live in the map texture
            recalculateRoute(route, graph, positions, routeDist, routeParentEdge, routeVisited);
        }

        if ((ctrlDown && IsKeyPressed(KEY_S)) || requests.save) {
            if (saveState(savePath, mapName, closures, route.startNode, route.endNode, route.useAStar)) {
                fileStatus = "Saved";
            } else {
                fileStatus = "Save failed";
            }
        }
        if ((ctrlDown && IsKeyPressed(KEY_L)) || requests.load) {
            int savedStart = -1;
            int savedEnd = -1;
            bool savedUseAStar = false;
            if (loadState(savePath, mapName, closures, graph, edges, savedStart, savedEnd, savedUseAStar)) {
                mapNeedsRedraw = true;
                route.useAStar = savedUseAStar;
                resetRoute(route);
                if (savedStart >= 0 && savedStart < nodeCount) {
                    pickRouteNode(route, savedStart, graph, positions, routeDist, routeParentEdge, routeVisited);
                    if (savedEnd >= 0 && savedEnd < nodeCount) {
                        pickRouteNode(route, savedEnd, graph, positions, routeDist, routeParentEdge, routeVisited);
                    }
                }
                fileStatus = "Loaded";
            } else {
                fileStatus = "Load failed (see console)";
            }
        }
        if (requests.runBenchmark) {
            benchmarkSummary = runRouteBenchmark(graph, edges, nodeCount, positions, benchmarkPairs, mapName, closures.closedRoadCount);
        }

        updateRoute(route, graph, edges);

        int screenWidth = GetScreenWidth();
        int screenHeight = GetScreenHeight();

        // skip texture work when minimized, 0x0 makes an invalid texture
        if (screenWidth > 0 && screenHeight > 0) {
            if (mapTexture.texture.width != screenWidth || mapTexture.texture.height != screenHeight) {
                UnloadRenderTexture(mapTexture);
                mapTexture = LoadRenderTexture(screenWidth, screenHeight);   // unloaded on resize and before CloseWindow
                UnloadRenderTexture(searchTexture);
                searchTexture = LoadRenderTexture(screenWidth, screenHeight);   // unloaded on resize and before CloseWindow
                mapNeedsRedraw = true;
            }

            if (cameraChanged(camera, lastCamera)) {
                mapNeedsRedraw = true;
            }

            bool mapWasRedrawn = false;
            if (mapNeedsRedraw) {
                BeginTextureMode(mapTexture);
                ClearBackground({15, 15, 20, 255});
                BeginMode2D(camera);
                drawRoads(positions, shapePositions, edges, edgeCount, camera, screenWidth, screenHeight, closures.edgeClosed);
                EndMode2D();
                EndTextureMode();
                lastCamera = camera;
                mapNeedsRedraw = false;
                mapWasRedrawn = true;
            }

            if (route.searchChanged || mapWasRedrawn) {
                BeginTextureMode(searchTexture);
                ClearBackground(BLANK);   // transparent, so the map shows through
                // the arrays only hold real data once a run has started
                if (route.endNode != -1) {
                    BeginMode2D(camera);
                    drawSearch(positions, shapePositions, edges, nodeCount, routeDist, routeParentEdge, routeVisited, camera, screenWidth, screenHeight);
                    EndMode2D();
                }
                EndTextureMode();
                route.searchChanged = false;
            }
        }

        BeginDrawing();
        ClearBackground({15, 15, 20, 255});
        // render textures come out upside down, the minus height flips it
        Rectangle source = {0.0f, 0.0f, (float) mapTexture.texture.width, -(float) mapTexture.texture.height};
        DrawTextureRec(mapTexture.texture, source, {0.0f, 0.0f}, WHITE);
        DrawTextureRec(searchTexture.texture, source, {0.0f, 0.0f}, WHITE);

        // the route goes on top of the cached map texture every frame, so the map itself doesn't need a redraw
        BeginMode2D(camera);
        if (route.found) {
            drawRoute(positions, shapePositions, edges, route.pathEdges, route.shownPathEdges, camera);
        }
        drawRouteMarkers(positions, route.startNode, route.endNode, camera);
        EndMode2D();

        DrawFPS(20, 20);

        rlImGuiBegin();
        drawPanel(route, closures, requests, fileStatus, benchmarkPairs, benchmarkSummary);
        rlImGuiEnd();
        EndDrawing();
    }

    UnloadRenderTexture(searchTexture);
    UnloadRenderTexture(mapTexture);
    rlImGuiShutdown();
    CloseWindow();
    resetRoute(route);   // frees the path array
    delete[] routeVisited;
    delete[] routeParentEdge;
    delete[] routeDist;
    freeClosures(closures);
    delete[] shapePositions;
    delete[] positions;
    delete[] shapes;
    delete[] edges;
    delete[] nodes;
    return 0;
}
