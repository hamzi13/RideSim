#ifndef RIDESIM_NEARESTBENCHMARK_H
#define RIDESIM_NEARESTBENCHMARK_H

#include "raylib.h"
#include "../ds/KDTree.h"

void benchmarkNearest(KDTree& tree, Vector2* positions, int pointCount, int queryCount);

#endif //RIDESIM_NEARESTBENCHMARK_H
