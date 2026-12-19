#pragma once

#include "CombatManager.h"
#include "CombatCoverMap.h"
#include "CombatThreatMap.h"
#include "CombatTargetMap.h"
#include "NiNode.h"
#include "fnv_native_allocator.h"

#include "BSSimpleArray.h"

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
    ~ReservedCoverLocation();
};

class CombatTargetData {
public:
    BSSimpleArray<Actor*> actors;
    NiPointer<NiAVObject> geometry;
    ~CombatTargetData();
};

class CombatThreat {
public:
    TESObjectREFR* source = nullptr;
    float radius = 0;
    float start = 0;
    float end = 0;
    float damage = 0;
    NiPointer<NiAVObject> geometry;
    unsigned state[2]{};
    float location[3]{};
    float timestamp = 0;
    ~CombatThreat();
};

static_assert(sizeof(CombatManager) == (sizeof(void*) == 4 ? 0x3c : 0x58), "manager");
static_assert(sizeof(CombatCoverMap) == (sizeof(void*) == 4 ? 0x1c : 0x30), "cover map");
static_assert(sizeof(CombatThreatMap) == (sizeof(void*) == 4 ? 0x18 : 0x28), "threat map");
static_assert(sizeof(CombatTargetMap) == (sizeof(void*) == 4 ? 0x10 : 0x20), "target map");
static_assert(sizeof(CombatThreat) == (sizeof(void*) == 4 ? 0x30 : 0x38), "threat");
static_assert(sizeof(CombatTargetData) == (sizeof(void*) == 4 ? 0x14 : 0x20), "target");
static_assert(sizeof(CoverReservation) == 2 * sizeof(void*), "reservation pair");
static_assert(sizeof(ReservedCoverLocation) == (sizeof(void*) == 4 ? 0x1c : 0x28), "reservation");
