#pragma once

#include "../../include/NiPointer.h"
#include "../../include/NiRefObject.h"
#include "tallgrass_cache.h"

class TallGrassShaderProperty::GeometryCacheEntry : public NiRefObject
{
  public:
    NiPointer<NiRefObject> geometry;
    void* data;
    unsigned int field10;
    NiPointer<NiRefObject> field14;
    NiPointer<NiRefObject> field18;
    NiPointer<NiRefObject> field1c;
    NiPointer<NiRefObject> field20;
    unsigned char padding24[4];
    float radiusAdjustment;
    unsigned char padding2c[6];
    bool owned;
};
