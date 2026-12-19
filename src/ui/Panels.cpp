#include "Panels.h"
#include "imgui.h"
#include "raylib.h"
#include <cmath>
#include <sstream>
#include <string>

const float PANEL_WIDTH = 340.0f;

void drawWrappedText(const std::string& text) {
    ImGui::PushTextWrapPos(0.0f);
    ImGui::TextUnformatted(text.c_str());
    ImGui::PopTextWrapPos();
}

std::string intToString(int value) {
    std::stringstream ss;
    ss << value;
    return ss.str();
}

std::string doubleToString(double value) {
    std::stringstream ss;
    ss << value;
    return ss.str();
}

double roundOneDecimal(double value) {
    return std::floor(value * 10.0 + 0.5) / 10.0;
}

void drawTableRow(const char* label, const std::string& dijkstraText, const std::string& aStarText) {
    ImGui::TableNextRow();
    ImGui::TableSetColumnIndex(0);
    ImGui::TextUnformatted(label);
    ImGui::TableSetColumnIndex(1);
    ImGui::TextUnformatted(dijkstraText.c_str());
    ImGui::TableSetColumnIndex(2);
    ImGui::TextUnformatted(aStarText.c_str());
}

void drawRouteSection(RouteState& route, PanelRequests& requests) {
    if (!ImGui::CollapsingHeader("Route", ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }

    if (ImGui::RadioButton("Dijkstra", !route.useAStar)) {
        if (route.useAStar) {
            requests.switchAlgorithm = true;
        }
    }
    ImGui::SameLine();
    if (ImGui::RadioButton("A*", route.useAStar)) {
        if (!route.useAStar) {
            requests.switchAlgorithm = true;
        }
    }

    std::stringstream ss;
    if (route.startNode == -1) {
        ss << "Right-click a road to pick the start";
    } else if (route.endNode == -1) {
        ss << "Start picked. Right-click a road to pick the end";
    } else if (route.exploring) {
        ss << "Exploring... " << route.visitedCount << " nodes visited, " << route.timeMs << " ms";
    } else if (route.found) {
        int metres = (int) (route.distance + 0.5);
        ss << "Route: " << metres << " m, " << route.roadCount << " roads, "
           << route.visitedCount << " nodes visited, " << route.timeMs << " ms";
    } else {
        ss << "No route between these two points";
    }
    drawWrappedText(ss.str());

    std::string dijkstraDist = "-";
    std::string dijkstraRoads = "-";
    std::string dijkstraVisited = "-";
    std::string dijkstraTime = "-";
    if (route.dijkstraStats.has) {
        dijkstraDist = intToString((int) (route.dijkstraStats.distance + 0.5));
        dijkstraRoads = intToString(route.dijkstraStats.roadCount);
        dijkstraVisited = intToString(route.dijkstraStats.visitedCount);
        dijkstraTime = doubleToString(route.dijkstraStats.timeMs);
    }

    std::string aStarDist = "-";
    std::string aStarRoads = "-";
    std::string aStarVisited = "-";
    std::string aStarTime = "-";
    if (route.aStarStats.has) {
        aStarDist = intToString((int) (route.aStarStats.distance + 0.5));
        aStarRoads = intToString(route.aStarStats.roadCount);
        aStarVisited = intToString(route.aStarStats.visitedCount);
        aStarTime = doubleToString(route.aStarStats.timeMs);
    }

    ImGuiTableFlags tableFlags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg;
    if (ImGui::BeginTable("RouteStats", 3, tableFlags)) {
        ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthStretch, 1.5f);
        ImGui::TableSetupColumn("Dijkstra", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("A*", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableHeadersRow();

        drawTableRow("Distance (m)", dijkstraDist, aStarDist);
        drawTableRow("Roads", dijkstraRoads, aStarRoads);
        drawTableRow("Visited", dijkstraVisited, aStarVisited);
        drawTableRow("Time (ms)", dijkstraTime, aStarTime);

        ImGui::EndTable();
    }
}

void drawPerformanceSection(PerfStats& perf) {
    if (!ImGui::CollapsingHeader("Performance", ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }

    std::stringstream fpsSs;
    fpsSs << "FPS: " << GetFPS();
    std::string fpsText = fpsSs.str();
    ImGui::TextUnformatted(fpsText.c_str());

    std::stringstream frameSs;
    frameSs << "Frame: " << roundOneDecimal(perf.frameMs)
            << " ms (worst last second " << roundOneDecimal(perf.worstFrameMs) << " ms)";
    std::string frameText = frameSs.str();
    ImGui::TextUnformatted(frameText.c_str());

    std::stringstream mapSs;
    mapSs << "Map redraw: " << roundOneDecimal(perf.mapDrawMs)
          << " ms, " << perf.mapSegments << " segments";
    std::string mapText = mapSs.str();
    ImGui::TextUnformatted(mapText.c_str());

    std::stringstream searchSs;
    searchSs << "Search redraw: " << roundOneDecimal(perf.searchDrawMs)
             << " ms, " << perf.searchSegments << " segments";
    std::string searchText = searchSs.str();
    ImGui::TextUnformatted(searchText.c_str());

    std::stringstream startupSs;
    startupSs << "Startup: " << (int) (perf.startupMs + 0.5) << " ms";
    std::string startupText = startupSs.str();
    ImGui::TextUnformatted(startupText.c_str());
}

void drawAnimationSection(RouteState& route, PanelRequests& requests) {
    if (!ImGui::CollapsingHeader("Animation", ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }

    ImGui::SliderInt("Slowness", &route.speedDivisor, 5, 300);
    ImGui::Checkbox("Instant", &route.instantMode);
    ImGui::Checkbox("Step mode", &route.stepMode);
    if (ImGui::Button("Next step (N)")) {
        requests.nextStep = true;
    }
}

void drawClosureSection(ClosureState& closures, PanelRequests& requests) {
    if (!ImGui::CollapsingHeader("Road closures", ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }

    std::stringstream closedSs;
    closedSs << "Closed roads: " << closures.closedRoadCount;
    std::string closedText = closedSs.str();
    ImGui::TextUnformatted(closedText.c_str());

    std::stringstream stackSs;
    stackSs << "Undo: " << closures.undoStack.getSize()
            << "   Redo: " << closures.redoStack.getSize();
    std::string stackText = stackSs.str();
    ImGui::TextUnformatted(stackText.c_str());

    if (ImGui::Button("Undo (Ctrl+Z)")) {
        requests.undo = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Redo (Ctrl+Y)")) {
        requests.redo = true;
    }

    drawWrappedText("Shift + right-click a road to close/reopen it");
}

void drawSaveLoadSection(PanelRequests& requests, std::string& fileStatus) {
    if (!ImGui::CollapsingHeader("Save / Load", ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }

    if (ImGui::Button("Save (Ctrl+S)")) {
        requests.save = true;
    }
    ImGui::SameLine();
    if (ImGui::Button("Load (Ctrl+L)")) {
        requests.load = true;
    }

    if (!fileStatus.empty()) {
        drawWrappedText(fileStatus);
    }
}

void drawBenchmarkSection(PanelRequests& requests, int& benchmarkPairs, BenchmarkSummary& summary) {
    if (!ImGui::CollapsingHeader("Benchmark", ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }

    ImGui::SliderInt("Pairs", &benchmarkPairs, 10, 1000);
    if (ImGui::Button("Run benchmark")) {
        requests.runBenchmark = true;
    }
    drawWrappedText("Window freezes while it runs");

    if (!summary.has) {
        return;
    }

    const char* rowNames[4] = {"Dijkstra", "A*", "Linear", "std heap"};
    ImGuiTableFlags tableFlags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg;
    if (ImGui::BeginTable("BenchmarkStats", 3, tableFlags)) {
        ImGui::TableSetupColumn("Algorithm", ImGuiTableColumnFlags_WidthStretch, 1.15f);
        ImGui::TableSetupColumn("avg ms", ImGuiTableColumnFlags_WidthStretch, 0.9f);
        ImGui::TableSetupColumn("avg visited", ImGuiTableColumnFlags_WidthStretch, 1.25f);
        ImGui::TableHeadersRow();

        for (int a = 0; a < 4; a++) {
            if (a == 2 && summary.linearPairs == 0) {
                drawTableRow(rowNames[a], "skipped", "skipped");
            } else if (a == 2 && summary.linearPairs < summary.pairs) {
                std::stringstream labelSs;
                labelSs << rowNames[a] << " (first " << summary.linearPairs << " pairs)";
                std::string label = labelSs.str();
                drawTableRow(label.c_str(), doubleToString(summary.avgMs[a]), doubleToString(summary.avgVisited[a]));
            } else {
                drawTableRow(rowNames[a], doubleToString(summary.avgMs[a]), doubleToString(summary.avgVisited[a]));
            }
        }

        ImGui::EndTable();
    }

    std::stringstream infoSs;
    infoSs << "Mismatches: " << summary.mismatches
           << "   No route: " << summary.noRoutePairs;
    std::string infoText = infoSs.str();
    ImGui::TextUnformatted(infoText.c_str());
}

void drawControlsSection() {
    if (!ImGui::CollapsingHeader("Controls", ImGuiTreeNodeFlags_DefaultOpen)) {
        return;
    }

    ImGui::TextUnformatted("Drag = pan");
    ImGui::TextUnformatted("Scroll = zoom");
    ImGui::TextUnformatted("Right-click = start / end");
    ImGui::TextUnformatted("TAB = Dijkstra / A*");
    ImGui::TextUnformatted("F11 = fullscreen");
}

void drawPanel(RouteState& route, ClosureState& closures, PanelRequests& requests, std::string& fileStatus, int& benchmarkPairs, BenchmarkSummary& summary, PerfStats& perf) {
    requests.switchAlgorithm = false;
    requests.undo = false;
    requests.redo = false;
    requests.nextStep = false;
    requests.save = false;
    requests.load = false;
    requests.runBenchmark = false;

    float screenWidth = (float) GetScreenWidth();
    float screenHeight = (float) GetScreenHeight();
    ImGui::SetNextWindowPos(ImVec2(screenWidth - PANEL_WIDTH, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(PANEL_WIDTH, screenHeight));

    ImGuiWindowFlags windowFlags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse;
    if (ImGui::Begin("RideSim", nullptr, windowFlags)) {
        drawRouteSection(route, requests);
        drawPerformanceSection(perf);
        drawAnimationSection(route, requests);
        drawClosureSection(closures, requests);
        drawSaveLoadSection(requests, fileStatus);
        drawBenchmarkSection(requests, benchmarkPairs, summary);
        drawControlsSection();
    }
    ImGui::End();
}
