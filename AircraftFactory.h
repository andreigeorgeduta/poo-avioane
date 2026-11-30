#ifndef AIRCRAFTFACTORY_H
#define AIRCRAFTFACTORY_H

#include "Aircraft.h"

enum class AircraftType { BOMBER, FIGHTER };

class AircraftFactory {
public:
    static Aircraft* createAircraft(AircraftType type, int x, int y, Direction dir) {
        switch (type) {
            case AircraftType::BOMBER:
                return new BomberPlane(x, y, dir);
            case AircraftType::FIGHTER:
                return new FighterJet(x, y, dir);
        }
        return nullptr;
    }
};

#endif