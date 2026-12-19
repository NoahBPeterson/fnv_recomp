#pragma once
#include "NiPoint3.h"
#include <cstddef>

class hkpCdBody;
unsigned int TESHavokUtilities_GetMaterial(const hkpCdBody*, const NiPoint3*);

namespace ImpactSound {
struct ImpactObject;
struct ImpactData
{
    NiPoint3 kPos;
    float fImpulse;
    float friction;
    char cMaterialA;
    char cMaterialB;
    short sUnk16;
    unsigned int uiKey;
    ImpactObject* pObjectA;
    ImpactObject* pObjectB;
};
static_assert(offsetof(ImpactData, pObjectA) == (sizeof(void*) == 4 ? 28 : 32));
static_assert(sizeof(ImpactData) == (sizeof(void*) == 4 ? 36 : 48));
void ImpactMixer_PlayCollisionSound(ImpactData*);
}
