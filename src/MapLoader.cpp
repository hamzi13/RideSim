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

    int lines = 0;
    while (std::getline(file, line)) {
        lines++;
    }

    return lines;
}

// file columns: osmid, y, x  (y is lat, x is lon)
Node *loadNodes(const char *path, int &count) {
    count = countLines(path) - 1;   // -1 for header
    if (count < 1) {
        return nullptr;
    }

    Node *nodes = new Node[count];

    std::ifstream file(path);
    std::string line;
    std::getline(file, line);   // skip header

    for (int i = 0; i < count; i++) {
        std::getline(file, line);
        std::stringstream ss(line);
        std::string piece;

        std::getline(ss, piece, ',');
        nodes[i].osmId = std::stoll(piece);

        std::getline(ss, piece, ',');
        nodes[i].lat = std::stod(piece);

        std::getline(ss, piece, ',');
        nodes[i].lon = std::stod(piece);
    }

    return nodes;
}

// linear search baseline we compare the hash table against
int findNodeIndex(Node *nodes, int nodeCount, long long osmId) {
    for (int i = 0; i < nodeCount; i++) {
        if (nodes[i].osmId == osmId) {
            return i;
        }
    }
    return -1;
}

void buildNodeIndex(HashTable &nodeIndex, Node *nodes, int nodeCount) {
    for (int i = 0; i < nodeCount; i++) {
        nodeIndex.insert(nodes[i].osmId, i);
    }
}

void buildStdIndex(std::unordered_map<long long, int> &stdIndex, Node *nodes, int nodeCount) {   // BASELINE
    for (int i = 0; i < nodeCount; i++) {
        stdIndex[nodes[i].osmId] = i;   // BASELINE
    }
}

int findInStdMap(std::unordered_map<long long, int> &stdIndex, long long osmId) {   // BASELINE
    std::unordered_map<long long, int>::iterator found = stdIndex.find(osmId);   // BASELINE
    if (found == stdIndex.end()) {   // BASELINE
        return -1;
    }
    return found->second;
}

int lookupNode(long long osmId, int lookupMode, Node *nodes, int nodeCount, HashTable &nodeIndex, std::unordered_map<long long, int> &stdIndex) {   // BASELINE
    if (lookupMode == LOOKUP_LINEAR) {
        return findNodeIndex(nodes, nodeCount, osmId);
    } else if (lookupMode == LOOKUP_OUR_HASH) {
        return nodeIndex.find(osmId);
    } else {
        return findInStdMap(stdIndex, osmId);   // BASELINE
    }
}

const char *lookupModeName(int lookupMode) {
    if (lookupMode == LOOKUP_LINEAR) {
        return "linear search";
    } else if (lookupMode == LOOKUP_OUR_HASH) {
        return "our hash table";
    } else {
        return "std::unordered_map, BASELINE";   // BASELINE
    }
}

// file columns: u, v, length, roadClass  (u and v are osm ids)
// we store array indexes instead of osm ids so later we can just do nodes[edge.from]
Edge *loadEdges(const char *path, int &count, Node *nodes, int nodeCount, HashTable &nodeIndex, std::unordered_map<long long, int> &stdIndex, int lookupMode) {   // BASELINE
    int rowCount = countLines(path) - 1;
    if (rowCount < 1) {
        count = 0;
        return nullptr;
    }

    Edge *edges = new Edge[rowCount];

    std::ifstream file(path);
    std::string line;
    std::getline(file, line);

    int loaded = 0;
    int skipped = 0;

    for (int i = 0; i < rowCount; i++) {
        if (i > 0 && i % 50000 == 0) {
            std::cout << "  ..." << i << " edges" << std::endl;
        }

        std::getline(file, line);
        std::stringstream ss(line);
        std::string piece;

        std::getline(ss, piece, ',');
        long long fromId = std::stoll(piece);

        std::getline(ss, piece, ',');
        long long toId = std::stoll(piece);

        std::getline(ss, piece, ',');
        float length = std::stof(piece);

        // older csvs only have 3 columns, fall back to class 4
        int roadClass = 4;
        if (std::getline(ss, piece, ',') && !piece.empty()) {
            roadClass = std::stoi(piece);
        }

        int fromIndex = lookupNode(fromId, lookupMode, nodes, nodeCount, nodeIndex, stdIndex);   // BASELINE
        int toIndex = lookupNode(toId, lookupMode, nodes, nodeCount, nodeIndex, stdIndex);   // BASELINE

        // road goes to a node we don't have, skip it
        if (fromIndex == -1 || toIndex == -1) {
            skipped++;
            continue;
        }

        edges[loaded].from = fromIndex;
        edges[loaded].to = toIndex;
        edges[loaded].length = length;
        edges[loaded].roadClass = roadClass;
        edges[loaded].firstShapePoint = 0;
        edges[loaded].shapePointCount = 0;
        loaded++;
    }

    if (skipped > 0) {
        std::cout << "Skipped " << skipped << " edges with unknown nodes" << std::endl;
    }

    count = loaded;
    return edges;
}

// file columns: edge, lat, lon
ShapePoint *loadShapes(const char *path, int &count) {
    int rowCount = countLines(path) - 1;   // -1 for header
    if (rowCount < 1) {
        count = 0;
        return nullptr;
    }

    ShapePoint *shapes = new ShapePoint[rowCount];   // freed in main

    std::ifstream file(path);
    std::string line;
    std::getline(file, line);   // skip header

    for (int i = 0; i < rowCount; i++) {
        std::getline(file, line);
        std::stringstream ss(line);
        std::string piece;

        std::getline(ss, piece, ',');
        shapes[i].edgeRow = std::stoi(piece);

        std::getline(ss, piece, ',');
        shapes[i].lat = std::stod(piece);

        std::getline(ss, piece, ',');
        shapes[i].lon = std::stod(piece);
    }

    count = rowCount;
    return shapes;
}

// shapes.csv rows are grouped by edge, so each edge just stores its first index and count
void linkShapes(Edge *edges, int edgeCount, ShapePoint *shapes, int shapeCount) {
    if (shapes == nullptr || shapeCount < 1) {
        return;
    }

    for (int i = 0; i < shapeCount; i++) {
        int edgeIndex = shapes[i].edgeRow;
        if (edgeIndex < 0 || edgeIndex >= edgeCount) {
            continue;
        }

        if (edges[edgeIndex].shapePointCount == 0) {
            edges[edgeIndex].firstShapePoint = i;
        }
        edges[edgeIndex].shapePointCount++;
    }
}
