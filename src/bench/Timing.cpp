#include "Timing.h"
#include <iostream>

std::chrono::high_resolution_clock::time_point timeNow() {
    return std::chrono::high_resolution_clock::now();
}

double msSince(std::chrono::high_resolution_clock::time_point start) {
    std::chrono::high_resolution_clock::time_point end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double, std::milli> elapsed = end - start;
    return elapsed.count();
}

void resetStartupReport(StartupReport& report) {
    for (int i = 0; i < MAX_STARTUP_PHASES; i++) {
        report.names[i] = nullptr;
        report.ms[i] = 0.0;
    }
    report.count = 0;
    report.totalMs = 0.0;
}

void addStartupPhase(StartupReport& report, const char* name, double ms) {
    if (report.count >= MAX_STARTUP_PHASES) {
        return;
    }
    report.names[report.count] = name;
    report.ms[report.count] = ms;
    report.count++;
    report.totalMs += ms;
}

void printStartupReport(StartupReport& report, const char* mapName) {
    std::cout << "Startup (" << mapName << "):" << std::endl;
    for (int i = 0; i < report.count; i++) {
        std::cout << "  " << report.names[i] << ": " << report.ms[i] << " ms" << std::endl;
    }
    std::cout << "  Total to first frame: " << report.totalMs << " ms" << std::endl;
}

void resetPerfStats(PerfStats& perf) {
    perf.startupMs = 0.0;
    perf.frameMs = 0.0;
    perf.worstFrameMs = 0.0;
    perf.windowWorstMs = 0.0;
    perf.windowTimeMs = 0.0;
    perf.mapDrawMs = 0.0;
    perf.mapSegments = 0;
    perf.searchDrawMs = 0.0;
    perf.searchSegments = 0;
}

void updateFrameStats(PerfStats& perf, double frameMs) {
    perf.frameMs = frameMs;
    if (frameMs > perf.windowWorstMs) {
        perf.windowWorstMs = frameMs;
    }
    perf.windowTimeMs += frameMs;
    if (perf.windowTimeMs >= 1000.0) {
        perf.worstFrameMs = perf.windowWorstMs;
        perf.windowWorstMs = 0.0;
        perf.windowTimeMs = 0.0;
    }
}
