#ifndef RIDESIM_PANELS_H
#define RIDESIM_PANELS_H

#include "../RoutePlanner.h"
#include "../RoadClosures.h"
#include <string>

struct PanelRequests {
    bool switchAlgorithm;
    bool undo;
    bool redo;
    bool nextStep;
    bool save;
    bool load;
};

void drawPanel(RouteState& route, ClosureState& closures, PanelRequests& requests, std::string& fileStatus);

#endif //RIDESIM_PANELS_H
