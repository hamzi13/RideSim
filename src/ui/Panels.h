#ifndef RIDESIM_PANELS_H
#define RIDESIM_PANELS_H

#include "../RoutePlanner.h"
#include "../RoadClosures.h"
#include "../bench/RouteBenchmark.h"
#include "../bench/Timing.h"
#include <string>

struct PanelRequests {
    bool switchAlgorithm;
    bool undo;
    bool redo;
    bool nextStep;
    bool save;
    bool load;
    bool runBenchmark;
};

void drawPanel(RouteState& route, ClosureState& closures, PanelRequests& requests, std::string& fileStatus, int& benchmarkPairs, BenchmarkSummary& summary, PerfStats& perf);

#endif //RIDESIM_PANELS_H
