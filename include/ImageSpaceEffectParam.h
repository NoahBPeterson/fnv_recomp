#pragma once

#include "BSTextureManager.h"
#include "NiTexturingProperty.h"
#include "NiTPrimitiveArray.h"
#include "NiTMallocInterface.h"

// 004EBA20 constructs the texture type and filter arrays with (0, 1).
class ImageSpaceEffectParam
{
public:
    ImageSpaceEffectParam();
    virtual ~ImageSpaceEffectParam();

    NiTPrimitiveArray<BSTextureManager::eTextureType> m_kTextureTypes;
    NiTPrimitiveArray<NiTexturingProperty::FilterMode> m_kFilterModes;
};

#if defined(_M_IX86)
static_assert(sizeof(ImageSpaceEffectParam) == 0x24);
static_assert(offsetof(ImageSpaceEffectParam, m_kTextureTypes) == 0x04);
static_assert(offsetof(ImageSpaceEffectParam, m_kFilterModes) == 0x14);
#endif
