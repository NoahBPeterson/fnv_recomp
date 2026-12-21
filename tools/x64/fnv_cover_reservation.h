#pragma once

#include "BSSimpleArray.h"
#include "NiPointer.h"

class NiAVObject;
class CombatController;
class CoverLocation;

// 00982e70/00982f40 construct the pair from a controller and a location.
// Only the occupancy mask following the array is a fixed-width integer.
struct CoverReservation {
    CombatController* controller;
    CoverLocation* location;
};

class ReservedCoverLocation {
public:
    BSSimpleArray<CoverReservation> reservations;
    unsigned occupied = 0;
    unsigned char flags[4]{};
    NiPointer<NiAVObject> geometry;
    bool CanReserveCoverLocation(CombatController* controller);
    ~ReservedCoverLocation();
};

static_assert(sizeof(CoverReservation) == 2 * sizeof(void*), "reservation pair");
static_assert(sizeof(ReservedCoverLocation) == (sizeof(void*) == 4 ? 0x1c : 0x28), "reservation");
