//
// Created by 016 on 11/2/2026.
//

#include "MapLoader.h"
#include <fstream>
#include <string>

int countLines(const char* path) {
    std::ifstream file(path);
    std::string line;

    int nodes = 0;
    while (std::getline(file,line)) {
        nodes++;
    }

    return nodes;
}