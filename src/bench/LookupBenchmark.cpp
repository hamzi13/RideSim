#include "LookupBenchmark.h"
#include "../MapLoader.h"
#include <chrono>
#include <iostream>

void benchmarkLookups(Edge* edges, int edgeCount, Node* nodes, int nodeCount, HashTable& nodeIndex, std::unordered_map<long long, int>& stdIndex, int lookupMode) {   // BASELINE
    if (edgeCount < 1) {
        return;
    }

    long long checkSum = 0;   // all 3 methods must print the same sum, so it proves they find the same answers
    int misses = 0;

    std::chrono::high_resolution_clock::time_point start = std::chrono::high_resolution_clock::now();

    for (int i = 0; i < edgeCount; i++) {
        long long fromId = nodes[edges[i].from].osmId;
        long long toId = nodes[edges[i].to].osmId;

        int fromIndex = lookupNode(fromId, lookupMode, nodes, nodeCount, nodeIndex, stdIndex);   // BASELINE
        int toIndex = lookupNode(toId, lookupMode, nodes, nodeCount, nodeIndex, stdIndex);   // BASELINE

        if (fromIndex == -1) {
            misses++;
        }
        if (toIndex == -1) {
            misses++;
        }

        checkSum += fromIndex;
        checkSum += toIndex;
    }

    std::chrono::high_resolution_clock::time_point end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> elapsedMs = end - start;

    int lookups = edgeCount * 2;
    double totalMs = elapsedMs.count();
    double avgNs = (totalMs * 1000000.0) / lookups;

    std::cout << "Lookup benchmark (" << lookupModeName(lookupMode) << "):" << std::endl;
    std::cout << "  Lookups: " << lookups << std::endl;
    std::cout << "  Total: " << totalMs << " ms" << std::endl;
    std::cout << "  Average: " << avgNs << " ns per lookup" << std::endl;
    std::cout << "  Misses: " << misses << std::endl;
    std::cout << "  Check sum: " << checkSum << std::endl;
}
