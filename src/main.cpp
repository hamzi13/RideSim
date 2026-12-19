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
#include "bench/Timing.h"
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
const int NEAREST_TEST_QUERIES_BIG_MAP = 100;
const float PICK_DISTANCE_PIXELS = 12.0f;

// GIKI test pairs, answers checked with a python dijkstra on the csvs
const long long TEST_START_ID = 2279796208;
const long long TEST_FAR_ID = 2279796553;
const long long TEST_MID_ID = 10963802891;

int main() {
    StartupReport startup;
    resetStartupReport(startup);
    std::chrono::high_resolution_clock::time_point lap = timeNow();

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
    std::chrono::high_resolution_clock::time_point nodesStart = timeNow();
    Node* nodes = loadNodes(nodesPath, nodeCount);
    double nodesMs = msSince(nodesStart);
    std::cout << "Loaded " << nodeCount << " nodes" << std::endl;
    std::cout << "Loading nodes took " << nodesMs << " ms" << std::endl;
    addStartupPhase(startup, "Load nodes", msSince(lap));
    lap = timeNow();

    HashTable nodeIndex;   // destructor frees all nodes and buckets when main ends
    std::unordered_map<long long, int> stdIndex;   // BASELINE
    if (LOOKUP_MODE == LOOKUP_OUR_HASH || RUN_ALL_BENCHMARKS) {
        std::chrono::high_resolution_clock::time_point indexStart = timeNow();
        buildNodeIndex(nodeIndex, nodes, nodeCount);
        double indexMs = msSince(indexStart);
        std::cout << "Built hash table in " << indexMs << " ms" << std::endl;
        nodeIndex.printStats();
    }
    if (LOOKUP_MODE == LOOKUP_STD_MAP || RUN_ALL_BENCHMARKS) {
        std::chrono::high_resolution_clock::time_point indexStart = timeNow();
        buildStdIndex(stdIndex, nodes, nodeCount);   // BASELINE
        double indexMs = msSince(indexStart);
        std::cout << "Built std::unordered_map in " << indexMs << " ms (BASELINE)" << std::endl;   // BASELINE
    }
    addStartupPhase(startup, "Build ID index", msSince(lap));
    lap = timeNow();

    int edgeCount = 0;
    int edgeRowCount = 0;
    std::chrono::high_resolution_clock::time_point edgesStart = timeNow();
    Edge* edges = loadEdges(edgesPath, edgeCount, edgeRowCount, nodes, nodeCount, nodeIndex, stdIndex, LOOKUP_MODE);   // BASELINE
    double edgesMs = msSince(edgesStart);
    std::cout << "Loaded " << edgeCount << " edges" << std::endl;
    std::cout << "Loading edges took " << edgesMs << " ms (" << lookupModeName(LOOKUP_MODE) << ")" << std::endl;

    if (nodeCount < 1 || edgeCount < 1) {
        std::cout << "Map failed to load, check the data folder" << std::endl;
        delete[] edges;
        delete[] nodes;
        return 1;
    }
    addStartupPhase(startup, "Load edges", msSince(lap));
    lap = timeNow();

    if (RUN_ALL_BENCHMARKS) {
        benchmarkLookups(edges, edgeCount, nodes, nodeCount, nodeIndex, stdIndex, LOOKUP_OUR_HASH);
        benchmarkLookups(edges, edgeCount, nodes, nodeCount, nodeIndex, stdIndex, LOOKUP_STD_MAP);   // BASELINE
        benchmarkLookups(edges, edgeCount, nodes, nodeCount, nodeIndex, stdIndex, LOOKUP_LINEAR);
    } else {
        benchmarkLookups(edges, edgeCount, nodes, nodeCount, nodeIndex, stdIndex, LOOKUP_MODE);   // BASELINE
    }
    addStartupPhase(startup, "Lookup check", msSince(lap));
    lap = timeNow();

    int shapeCount = 0;
    ShapePoint* shapes = loadShapes(shapesPath, shapeCount);
    std::cout << "Loaded " << shapeCount << " shape points" << std::endl;

    if (shapeCount > 0) {
        // edge row numbers only match if loadEdges didn't skip any rows
        if (edgeCount == edgeRowCount) {
            linkShapes(edges, edgeCount, shapes, shapeCount);
        } else {
            std::cout << "Some edges were skipped, drawing roads straight" << std::endl;
        }
    }
    addStartupPhase(startup, "Load + link shapes", msSince(lap));
    lap = timeNow();

    Graph graph(nodeCount);   // destructor frees all adjacency nodes when main ends
    std::chrono::high_resolution_clock::time_point graphStart = timeNow();
    buildGraph(graph, edges, edgeCount);
    double graphMs = msSince(graphStart);
    std::cout << "Built graph in " << graphMs << " ms" << std::endl;
    addStartupPhase(startup, "Build graph", msSince(lap));
    lap = timeNow();

    ClosureState closures;
    setupClosures(closures, graph, edges, edgeCount);
    addStartupPhase(startup, "Find reverse roads", msSince(lap));
    lap = timeNow();

    Vector2* positions = projectNodes(nodes, nodeCount);
    addStartupPhase(startup, "Project nodes", msSince(lap));
    lap = timeNow();

    KDTree kdTree;   // destructor frees all nodes when main ends
    std::chrono::high_resolution_clock::time_point kdStart = timeNow();
    kdTree.build(positions, nodeCount);
    double kdMs = msSince(kdStart);
    std::cout << "Built KD-tree in " << kdMs << " ms (" << kdTree.getSize() << " nodes)" << std::endl;
    addStartupPhase(startup, "Build KD-tree", msSince(lap));
    lap = timeNow();

    int nearestQueries = NEAREST_TEST_QUERIES;
    if (nodeCount > 20000) {
        nearestQueries = NEAREST_TEST_QUERIES_BIG_MAP;
    }
    benchmarkNearest(kdTree, positions, nodeCount, nearestQueries);
    addStartupPhase(startup, "Nearest check", msSince(lap));
    lap = timeNow();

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
    addStartupPhase(startup, "Startup tests", msSince(lap));
    lap = timeNow();

    BenchmarkSummary benchmarkSummary;
    benchmarkSummary.has = false;
    int benchmarkPairs = 100;
    if (RUN_ROUTE_BENCHMARK) {
        benchmarkSummary = runRouteBenchmark(graph, edges, nodeCount, positions, 100, mapName, closures.closedRoadCount);
        addStartupPhase(startup, "Route benchmark", msSince(lap));
        lap = timeNow();
    }

    double* routeDist = new double[nodeCount];       // freed at the end of main
    int* routeParentEdge = new int[nodeCount];       // freed at the end of main
    bool* routeVisited = new bool[nodeCount];        // freed at the end of main
    RouteState route;
    resetRoute(route);

    Vector2* shapePositions = projectShapes(shapes, shapeCount, nodes, nodeCount);
    addStartupPhase(startup, "Arrays + project shapes", msSince(lap));
    lap = timeNow();

    DrawIndex drawIndex;
    buildDrawIndex(drawIndex, positions, shapePositions, edges, edgeCount);
    addStartupPhase(startup, "Build draw index", msSince(lap));
    lap = timeNow();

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
    PerfStats perf;
    resetPerfStats(perf);
    bool firstFrameDone = false;
    addStartupPhase(startup, "Open window + ImGui", msSince(lap));
    lap = timeNow();

    while (!WindowShouldClose()) {
        updateFrameStats(perf, GetFrameTime() * 1000.0);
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
                std::chrono::high_resolution_clock::time_point mapStart = timeNow();
                BeginTextureMode(mapTexture);
                ClearBackground({15, 15, 20, 255});
                BeginMode2D(camera);
                perf.mapSegments = drawRoads(positions, shapePositions, edges, edgeCount, drawIndex, camera, screenWidth, screenHeight, closures.edgeClosed);
                EndMode2D();
                EndTextureMode();
                perf.mapDrawMs = msSince(mapStart);
                lastCamera = camera;
                mapNeedsRedraw = false;
                mapWasRedrawn = true;
            }

            if (route.searchChanged || mapWasRedrawn) {
                std::chrono::high_resolution_clock::time_point searchStart = timeNow();
                int drawnSearchSegments = 0;
                BeginTextureMode(searchTexture);
                ClearBackground(BLANK);   // transparent, so the map shows through
                // the arrays only hold real data once a run has started
                if (route.endNode != -1) {
                    BeginMode2D(camera);
                    drawnSearchSegments = drawSearch(positions, shapePositions, edges, nodeCount, drawIndex, routeDist, routeParentEdge, routeVisited, camera, screenWidth, screenHeight);
                    EndMode2D();
                }
                EndTextureMode();
                perf.searchDrawMs = msSince(searchStart);
                perf.searchSegments = drawnSearchSegments;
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
        drawPanel(route, closures, requests, fileStatus, benchmarkPairs, benchmarkSummary, perf);
        rlImGuiEnd();
        EndDrawing();

        if (!firstFrameDone) {
            addStartupPhase(startup, "First frame", msSince(lap));
            printStartupReport(startup, mapName);
            perf.startupMs = startup.totalMs;
            firstFrameDone = true;
        }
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
    freeDrawIndex(drawIndex);
    delete[] shapePositions;
    delete[] positions;
    delete[] shapes;
    delete[] edges;
    delete[] nodes;
    return 0;
}
