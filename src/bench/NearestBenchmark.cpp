#include "NearestBenchmark.h"
#include "../RoutePlanner.h"
#include <chrono>
#include <iostream>
#include <random>

void benchmarkNearest(KDTree& tree, Vector2* positions, int pointCount, int queryCount) {
    if (positions == nullptr || pointCount < 1 || queryCount < 1) {
        return;
    }

    float minX = positions[0].x;
    float maxX = positions[0].x;
    float minY = positions[0].y;
    float maxY = positions[0].y;
    for (int i = 1; i < pointCount; i++) {
        if (positions[i].x < minX) {
            minX = positions[i].x;
        }
        if (positions[i].x > maxX) {
            maxX = positions[i].x;
        }
        if (positions[i].y < minY) {
            minY = positions[i].y;
        }
        if (positions[i].y > maxY) {
            maxY = positions[i].y;
        }
    }

    std::mt19937 rng(42);
    std::uniform_real_distribution<float> distX(minX, maxX);
    std::uniform_real_distribution<float> distY(minY, maxY);

    Vector2* queries = new Vector2[queryCount];   // freed at the end of benchmarkNearest
    for (int i = 0; i < queryCount; i++) {
        queries[i].x = distX(rng);
        queries[i].y = distY(rng);
    }

    int* bruteAnswers = new int[queryCount];   // freed at the end of benchmarkNearest
    int* kdAnswers = new int[queryCount];      // freed at the end of benchmarkNearest

    std::chrono::high_resolution_clock::time_point bruteStart = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < queryCount; i++) {
        bruteAnswers[i] = findNearestNode(positions, pointCount, queries[i]);
    }
    std::chrono::high_resolution_clock::time_point bruteEnd = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> bruteMs = bruteEnd - bruteStart;

    long long totalChecked = 0;
    std::chrono::high_resolution_clock::time_point kdStart = std::chrono::high_resolution_clock::now();
    for (int i = 0; i < queryCount; i++) {
        kdAnswers[i] = tree.findNearest(queries[i]);
        totalChecked += tree.getLastCheckedCount();
    }
    std::chrono::high_resolution_clock::time_point kdEnd = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> kdMs = kdEnd - kdStart;

    int matches = 0;
    for (int i = 0; i < queryCount; i++) {
        int bruteNode = bruteAnswers[i];
        int kdNode = kdAnswers[i];
        if (bruteNode >= 0 && kdNode >= 0) {
            double bruteDx = positions[bruteNode].x - queries[i].x;
            double bruteDy = positions[bruteNode].y - queries[i].y;
            double bruteDistSq = bruteDx * bruteDx + bruteDy * bruteDy;

            double kdDx = positions[kdNode].x - queries[i].x;
            double kdDy = positions[kdNode].y - queries[i].y;
            double kdDistSq = kdDx * kdDx + kdDy * kdDy;

            // two nodes can be tied in distance, so compare distances instead of node indexes
            if (bruteDistSq == kdDistSq) {
                matches++;
            }
        }
    }

    double bruteTotalMs = bruteMs.count();
    double bruteAvgUs = (bruteTotalMs * 1000.0) / queryCount;
    double kdTotalMs = kdMs.count();
    double kdAvgUs = (kdTotalMs * 1000.0) / queryCount;
    double avgChecked = (double) totalChecked / queryCount;

    std::cout << "Nearest node check (" << queryCount << " random points):" << std::endl;
    std::cout << "  Matches: " << matches << " / " << queryCount << std::endl;
    std::cout << "  Brute force: " << bruteTotalMs << " ms total, " << bruteAvgUs << " us per query" << std::endl;
    std::cout << "  KD-tree: " << kdTotalMs << " ms total, " << kdAvgUs << " us per query, "
              << avgChecked << " nodes checked on average (of " << pointCount << ")" << std::endl;

    delete[] kdAnswers;
    delete[] bruteAnswers;
    delete[] queries;
}
