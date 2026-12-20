// PC 00fb5a30 and 00fb4a80: type identities used by the animation palette.
#include "NiControllerManager.h"
#include "NiControllerTypes.h"
#include "fnv_scene_names.h"

NiRTTI DAT_011f49e4("NiTimeController", &NiObject::ms_RTTI);
NiRTTI DAT_011f36ac("NiControllerManager", &DAT_011f49e4);

// PC 00a7b610 stores two pointers. Initialize parents before children;
// the two multi-target controllers are siblings, not interchangeable.
static_assert(sizeof(NiRTTI) == 2 * sizeof(void*));
namespace NiControllerTypes
{
NiRTTI Interp("NiInterpController", &DAT_011f49e4);                    // 011f36b4
NiRTTI GeomMorpher("NiGeomMorpherController", &Interp);                // 011f3728
NiRTTI MultiTargetTransform("NiMultiTargetTransformController", &Interp); // 011f36bc
NiRTTI MultiTargetTread("BSMultiTargetTreadTransfController", &Interp);   // 011f36e4
NiRTTI SingleInterp("NiSingleInterpController", &Interp);              // 011f3714
NiRTTI Transform("NiTransformController", &SingleInterp);              // 011f36ec
NiRTTI Force("bhkForceController", &DAT_011f49e4);                     // 012683f4
}

namespace FnvPlayerNodes {
NiAVObject* looking = nullptr;
NiAVObject* first = nullptr;
NiAVObject* third = nullptr;
NiAVObject* skeleton = nullptr;
}

void FnvSetSceneName(void* object, const NiFixedString& name)
{
    static_cast<NiObjectNET*>(object)->SetName(name);
}

// 0047a520: the controller map stores character keys and sequence pointers.
// Preserve the map's own hashing and comparison policies on both widths.
NiControllerSequence* NiControllerManager::NiControllerManager_GetSequenceByName(const NiFixedString& name)
{
    const auto& map = m_kStringMap;
    if (!name.m_kHandle || !map.m_ppkHashTable || !map.m_uiHashSize)
        return nullptr;
    const auto bucket = map.KeyToHashIndex(name.m_kHandle);
    for (auto* item = map.m_ppkHashTable[bucket]; item; item = item->m_pkNext)
        if (map.IsKeysEqual(name.m_kHandle, item->m_key))
            return item->m_val;
    return nullptr;
}

NiControllerSequence* FnvFindSequence(void* manager, const NiFixedString& name)
{
    return manager ? static_cast<NiControllerManager*>(manager)->NiControllerManager_GetSequenceByName(name) : nullptr;
}

const NiRTTI* NiTimeController::GetRTTI() const { return &DAT_011f49e4; }
const NiRTTI* NiControllerManager::GetRTTI() const { return &DAT_011f36ac; }

// 00a5c570 follows both the controller chain and each object's RTTI bases.
NiTimeController* NiAVObject::GetController(const NiRTTI* wanted)
{
    for (auto* item = m_spControllers; item; item = item->m_spNext.m_pObject)
        for (auto* type = item->GetRTTI(); type; type = type->m_pkBaseRTTI)
            if (type == wanted)
                return item;
    return nullptr;
}

// 00c4b470: the named palette wins over a same-named node in the graph.
NiAVObject* BSUtilities_GetObjectByName_00c4b470(NiAVObject* scene, const NiFixedString& name,
                                                 bool searchGraph)
{
    if (!scene || !name.m_kHandle)
        return nullptr;
    if (auto* manager = static_cast<NiControllerManager*>(scene->GetController(&DAT_011f36ac))) {
        if (auto* palette = manager->m_spControllerManager.m_pObject)
            if (auto* object = palette->FindAVObject(name))
                return object;
    }
    return searchGraph ? scene->GetObjectByName(name) : nullptr;
}

NiAVObject* BSUtilities_GetObjectByName_004ade00(NiAVObject* scene, const NiFixedString& name)
{
    return BSUtilities_GetObjectByName_00c4b470(scene, name, true);
}

NiAVObject* BSUtilities_GetObjectByName_004ade00(NiNode* scene, const NiFixedString& name)
{
    return BSUtilities_GetObjectByName_00c4b470(scene, name, true);
}
