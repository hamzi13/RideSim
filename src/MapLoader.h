//
// Created by 016 on 11/2/2026.
//

#ifndef RIDESIM_MAPLOADER_H
#define RIDESIM_MAPLOADER_H
#include <fstream>   // ifstream: open a file for reading
#include <sstream>   // stringstream: treat one line like its own mini-file
#include <string>

#include "MapTypes.h"

int countLines(const char* path);

Node* loadNodes(const char* path, int& count);

#endif //RIDESIM_MAPLOADER_H