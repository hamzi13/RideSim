//
// Created by 016 on 11/2/2026.
//

#ifndef RIDESIM_MAPTYPES_H
#define RIDESIM_MAPTYPES_H
#include <cstdio>
struct Node {
    long long int osmId;
    double lat;
    double lon;
};

struct Edge {
    int from;
    int to;
    float length;
};

#endif //RIDESIM_MAPTYPES_H