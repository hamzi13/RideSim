//
// Created by 016 on 11/2/2026.
//
#include "MapLoader.h"
#include <sstream>
#include <fstream>
#include <string>
#include <iostream>

int countLines(const char *path) {
    std::ifstream file(path);
    std::string line;

    if (!file) {
        std::cout << path << " is not a valid file path!" << std::endl;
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

    std::ifstream file(path);
    std::string line;
    std::getline(file, line);
    std::getline(file, line);

    std::stringstream ss(line);
    std::string piece;

    std::getline(ss, piece, ',');
    std::cout << "piece: " << piece << std::endl;

    std::getline(ss, piece, ',');
    std::cout << "piece: " << piece << std::endl;

    std::getline(ss, piece, ',');
    std::cout << "piece: " << piece << std::endl;

    return nodes;
}
