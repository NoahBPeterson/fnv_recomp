#pragma once

#include "NiAVObject.h"
#include "NiDefaultBound.h"

class ShadowSceneNode;

// PC 00b5ff13 and 00b5ff73: share the sorted light list for small nodes only.
inline bool UseSingleLightList(NiAVObject* object)
{
    if (!object->IsSceneNode())
        return false;
    const auto* bound = reinterpret_cast<const NiBound*>(object->m_kWorldBound);
    return (bound ? bound : &DAT_011f4288)->m_fRadius < 150.0f;
}

bool ShadowSceneNode_UpdateQueuedObjectLightingStart(NiAVObject* object, ShadowSceneNode* scene,
                                                     bool activeLightsOnly, bool singleLightList);
