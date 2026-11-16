//
// Created by 016 on 11/2/2026.
//

#include "MapLoader.h"
#include <fstream>
#include <string>

int countLines(const char *path) {
    std::ifstream file(path);
    std::string line;

    if (!file) {
        printf("%s is not a valid file path!\n", path);
        return -1;
    }

    int nodes = 0;
    while (std::getline(file, line)) {
        nodes++;
    }

    return nodes;
}

Node *loadNodes(const char *path, int &count) {
    count = countLines(path) - 1;
    if (count < 1) {
        return nullptr;
    }

    Node *nodes = new Node[count];

    return nodes;
}
