cmake_minimum_required(VERSION 3.20)
project(RideSim C CXX)
set(CMAKE_CXX_STANDARD 17)

include(FetchContent)
FetchContent_Declare(raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5)
FetchContent_MakeAvailable(raylib)

FetchContent_Declare(imgui
        GIT_REPOSITORY https://github.com/ocornut/imgui.git
        GIT_TAG v1.92.9b)
FetchContent_Declare(rlimgui
        GIT_REPOSITORY https://github.com/raylib-extras/rlImGui.git
        GIT_TAG 5c17e70e98ae9f50ca94bdcad0e3b3536b46a203)
FetchContent_MakeAvailable(imgui rlimgui)

add_library(imgui_lib STATIC
        ${imgui_SOURCE_DIR}/imgui.cpp
        ${imgui_SOURCE_DIR}/imgui_draw.cpp
        ${imgui_SOURCE_DIR}/imgui_tables.cpp
        ${imgui_SOURCE_DIR}/imgui_widgets.cpp
        ${rlimgui_SOURCE_DIR}/rlImGui.cpp)
target_include_directories(imgui_lib PUBLIC ${imgui_SOURCE_DIR} ${rlimgui_SOURCE_DIR})
target_compile_definitions(imgui_lib PUBLIC NO_FONT_AWESOME)
target_link_libraries(imgui_lib PUBLIC raylib)

add_executable(ridesim src/main.cpp
        src/MapLoader.cpp
        src/MapLoader.h
        src/Renderer.cpp
        src/Renderer.h
        src/CameraControl.cpp
        src/CameraControl.h
        src/RoadClosures.cpp
        src/RoadClosures.h
        src/RoutePlanner.cpp
        src/RoutePlanner.h
        src/RouteDraw.cpp
        src/RouteDraw.h
        src/ds/HashTable.cpp
        src/ds/HashTable.h
        src/ds/MinHeap.cpp
        src/ds/MinHeap.h
        src/ds/ArrayStack.cpp
        src/ds/ArrayStack.h
        src/ds/LinkedStack.cpp
        src/ds/LinkedStack.h
        src/ds/Sort.cpp
        src/ds/Sort.h
        src/ds/KDTree.cpp
        src/ds/KDTree.h
        src/graph/Graph.cpp
        src/graph/Graph.h
        src/graph/Dijkstra.cpp
        src/graph/Dijkstra.h
        src/bench/LookupBenchmark.cpp
        src/bench/LookupBenchmark.h
        src/bench/NearestBenchmark.cpp
        src/bench/NearestBenchmark.h
        src/bench/ClosureTest.cpp
        src/bench/ClosureTest.h
        src/bench/RouteBenchmark.cpp
        src/bench/RouteBenchmark.h
        src/bench/Timing.cpp
        src/bench/Timing.h
        src/ui/Panels.cpp
        src/ui/Panels.h
        src/io/SaveLoad.cpp
        src/io/SaveLoad.h
        src/MapTypes.h)
target_link_libraries(ridesim raylib imgui_lib)