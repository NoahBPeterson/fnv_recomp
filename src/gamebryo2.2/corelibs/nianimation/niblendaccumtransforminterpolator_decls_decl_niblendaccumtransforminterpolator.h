#pragma once

#include "../../../../include/NiAccumItem.h"

class NiBlendInterpolator__InterpArrayItem
{
  public:
    NiInterpolator* interpolator;
    float weight;
    float normalizedWeight;
    char priority;
    char pad0d[3];
    float easeSpinner;
    float updateTime;
};
