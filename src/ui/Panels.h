#ifndef RIDESIM_PANELS_H
#define RIDESIM_PANELS_H

#include "../RoutePlanner.h"
#include "../RoadClosures.h"

struct PanelRequests {
    bool switchAlgorithm;
    bool undo;
    bool redo;
    bool nextStep;
};

void drawPanel(RouteState& route, ClosureState& closures, PanelRequests& requests);

#endif //RIDESIM_PANELS_H
