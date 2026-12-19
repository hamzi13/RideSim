#include "SaveLoad.h"
#include "raylib.h"
#include <fstream>
#include <iostream>
#include <string>

bool readActionList(std::ifstream& file, RoadAction* actions, int count, int edgeCount) {
    for (int i = 0; i < count; i++) {
        int closingFlag = 0;
        int edgeA = -1;
        int edgeB = -1;
        if (!(file >> closingFlag >> edgeA >> edgeB)) {
            std::cout << "Save file ended early while reading road actions" << std::endl;
            return false;
        }
        if (closingFlag != 0 && closingFlag != 1) {
            std::cout << "Invalid closing flag in save file" << std::endl;
            return false;
        }
        if (edgeA < 0 || edgeA >= edgeCount) {
            std::cout << "Edge index " << edgeA << " out of range in save file" << std::endl;
            return false;
        }
        if (edgeB != -1 && (edgeB < 0 || edgeB >= edgeCount)) {
            std::cout << "Reverse edge index " << edgeB << " out of range in save file" << std::endl;
            return false;
        }

        actions[i].closing = (closingFlag == 1);
        actions[i].edgeA = edgeA;
        actions[i].edgeB = edgeB;
    }
    return true;
}

bool saveState(const char* path, const char* mapName, ClosureState& closures, int routeStart, int routeEnd, bool useAStar) {
    if (MakeDirectory("saves") != 0) {
        std::cout << "Could not create saves folder" << std::endl;
        return false;
    }

    std::ofstream file(path);
    if (!file.is_open()) {
        std::cout << "Could not open save file: " << path << std::endl;
        return false;
    }

    int aStarFlag = 0;
    if (useAStar) {
        aStarFlag = 1;
    }

    file << "RideSim save\n";
    file << "map " << mapName << "\n";
    file << "edges " << closures.edgeCount << "\n";
    file << "closedRoads " << closures.closedRoadCount << "\n";
    file << "undo " << closures.undoStack.getSize() << "\n";
    closures.undoStack.writeToFile(file);
    file << "redo " << closures.redoStack.getSize() << "\n";
    closures.redoStack.writeToFile(file);
    file << "route " << routeStart << " " << routeEnd << " " << aStarFlag << "\n";

    std::cout << "Saved " << closures.closedRoadCount << " closed roads to " << path << std::endl;
    return true;
}

bool loadState(const char* path, const char* mapName, ClosureState& closures, Graph& graph, Edge* edges, int& routeStart, int& routeEnd, bool& useAStar) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cout << "Could not open save file: " << path << std::endl;
        return false;
    }

    std::string header;
    std::getline(file, header);
    if (!header.empty() && header.back() == '\r') {
        header.pop_back();
    }
    if (header != "RideSim save") {
        std::cout << "Not a RideSim save file: " << path << std::endl;
        return false;
    }

    std::string label;
    std::string savedMap;
    if (!(file >> label >> savedMap) || label != "map") {
        std::cout << "Save file is missing the map line" << std::endl;
        return false;
    }
    if (savedMap != mapName) {
        std::cout << "Save is for map " << savedMap << ", this is " << mapName << std::endl;
        return false;
    }

    int savedEdges = -1;
    if (!(file >> label >> savedEdges) || label != "edges") {
        std::cout << "Save file is missing the edges line" << std::endl;
        return false;
    }
    if (savedEdges != closures.edgeCount) {
        std::cout << "Save has " << savedEdges << " edges, this map has " << closures.edgeCount << std::endl;
        return false;
    }

    int savedClosedRoads = -1;
    if (!(file >> label >> savedClosedRoads) || label != "closedRoads" || savedClosedRoads < 0) {
        std::cout << "Save file is missing the closedRoads line" << std::endl;
        return false;
    }

    int undoCount = -1;
    if (!(file >> label >> undoCount) || label != "undo" || undoCount < 0) {
        std::cout << "Save file is missing the undo count" << std::endl;
        return false;
    }

    RoadAction* undoActions = nullptr;   // freed before every return
    if (undoCount > 0) {
        undoActions = new RoadAction[undoCount];
        if (!readActionList(file, undoActions, undoCount, closures.edgeCount)) {
            delete[] undoActions;
            return false;
        }
    }

    int redoCount = -1;
    if (!(file >> label >> redoCount) || label != "redo" || redoCount < 0) {
        std::cout << "Save file is missing the redo count" << std::endl;
        delete[] undoActions;
        return false;
    }

    RoadAction* redoActions = nullptr;   // freed before every return
    if (redoCount > 0) {
        redoActions = new RoadAction[redoCount];
        if (!readActionList(file, redoActions, redoCount, closures.edgeCount)) {
            delete[] redoActions;
            delete[] undoActions;
            return false;
        }
    }

    int savedStart = -1;
    int savedEnd = -1;
    int savedAStarFlag = 0;
    if (!(file >> label >> savedStart >> savedEnd >> savedAStarFlag) || label != "route" ||
        (savedAStarFlag != 0 && savedAStarFlag != 1)) {
        std::cout << "Save file is missing the route line" << std::endl;
        delete[] redoActions;
        delete[] undoActions;
        return false;
    }

    // file is valid, now reset the map to clean before replaying
    while (!closures.undoStack.isEmpty()) {
        undoRoadAction(closures, graph, edges);
    }
    closures.redoStack.clear();

    for (int i = 0; i < undoCount; i++) {
        setRoadClosed(closures, graph, edges, undoActions[i], undoActions[i].closing);
        closures.undoStack.push(undoActions[i]);
    }
    for (int i = 0; i < redoCount; i++) {
        closures.redoStack.push(redoActions[i]);
    }

    delete[] redoActions;
    delete[] undoActions;

    if (closures.closedRoadCount != savedClosedRoads) {
        std::cout << "Warning: save said " << savedClosedRoads
                  << " closed roads, replaying gave " << closures.closedRoadCount << std::endl;
    }

    routeStart = savedStart;
    routeEnd = savedEnd;
    useAStar = (savedAStarFlag == 1);

    std::cout << "Loaded " << closures.closedRoadCount << " closed roads, undo "
              << closures.undoStack.getSize() << ", redo "
              << closures.redoStack.getSize() << std::endl;
    return true;
}
