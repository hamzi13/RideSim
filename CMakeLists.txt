cmake_minimum_required(VERSION 3.20)
project(RideSim C CXX)
set(CMAKE_CXX_STANDARD 17)

include(FetchContent)
FetchContent_Declare(raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5)
FetchContent_MakeAvailable(raylib)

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
        src/MapTypes.h)
target_link_libraries(ridesim raylib)