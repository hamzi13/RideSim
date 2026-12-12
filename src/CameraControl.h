#ifndef RIDESIM_CAMERACONTROL_H
#define RIDESIM_CAMERACONTROL_H

#include "raylib.h"

Camera2D makeFitCamera(Vector2* positions, int nodeCount, int screenWidth, int screenHeight);

void updateCamera(Camera2D& camera);

bool cameraChanged(Camera2D a, Camera2D b);

#endif //RIDESIM_CAMERACONTROL_H
