#ifndef RIDESIM_TIMING_H
#define RIDESIM_TIMING_H

#include <chrono>

const int MAX_STARTUP_PHASES = 20;

struct StartupReport {
    const char* names[MAX_STARTUP_PHASES];
    double ms[MAX_STARTUP_PHASES];
    int count;
    double totalMs;
};

struct PerfStats {
    double startupMs;
    double frameMs;
    double worstFrameMs;
    double windowWorstMs;
    double windowTimeMs;
    double mapDrawMs;
    int mapSegments;
    double searchDrawMs;
    int searchSegments;
};

std::chrono::high_resolution_clock::time_point timeNow();

double msSince(std::chrono::high_resolution_clock::time_point start);

void resetStartupReport(StartupReport& report);

void addStartupPhase(StartupReport& report, const char* name, double ms);

void printStartupReport(StartupReport& report, const char* mapName);

void resetPerfStats(PerfStats& perf);

void updateFrameStats(PerfStats& perf, double frameMs);

#endif //RIDESIM_TIMING_H
