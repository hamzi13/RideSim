#ifndef RIDESIM_LOOKUPBENCHMARK_H
#define RIDESIM_LOOKUPBENCHMARK_H

#include <unordered_map>   // BASELINE
#include "../MapTypes.h"
#include "../ds/HashTable.h"

void benchmarkLookups(Edge* edges, int edgeCount, Node* nodes, int nodeCount, HashTable& nodeIndex, std::unordered_map<long long, int>& stdIndex, int lookupMode);   // BASELINE

#endif //RIDESIM_LOOKUPBENCHMARK_H
