// fallout_shared/bsbipnode.cpp: biped controller updates

#include "bsbipnode_decls.h"
#include "../../include/NiControllerTypes.h"
#include "../../include/NiUpdateData.h"

// @fnv 0x004f0380
// src: XBOX_RETAIL_PDB 0x004f0380
// pdb: BSTransCon::UpdateAllButTarget | BSBipNode.obj | retail, call graph, high
// pdb params: afTime, abSkipSelectiveUpdateTest
// pdb locals: isize, kTransform, pt, i
void NiMultiTargetTransformController::UpdateInterpolatorsAtTime(float time, bool skipSelectiveUpdateTest)
{
    if (!(m_uiObjectFlags & 8) || !m_usNumInterps)
        return;

    NiQuatTransform transform;
    const int lastIndex = m_usNumInterps - 1;
    for (int i = 0; i <= lastIndex; ++i)
    {
        NiAVObject* target = m_ppTargetObjects[i];
        if (!target)
            continue;
        // The second pass selects nonselective targets, but always includes the last one.
        const bool selective = (target->m_uFlags & 2) != 0;
        if (skipSelectiveUpdateTest ? (i != lastIndex && selective) : !selective)
            continue;

        // Unlike Update, 004F0380 retains the target captured before dispatch.
        if (m_pkBlendInterpolators[i].UpdateTransform(time, target, transform))
            transform.ApplyTo(target->m_kLocal);
    }
}

struct FUN_004f0000_shell : public NiAVObject
{
    bool NiAVObject_GetHasPropertyController();
};

struct FUN_00456630_helper
{
    bool NiAVObject_GetBit(unsigned int);
};

// @fnv 0x004f0000
// src: COMMUNITY 0x004f0000
// pdb: NiAVObject::QHasPropController | BSBipNode.obj | debug, object-file run extension, low
bool FUN_004f0000_shell::NiAVObject_GetHasPropertyController()
{
    return ((FUN_00456630_helper*)this)->NiAVObject_GetBit(0x40000);
}

struct FUN_004f00e0_shell : public NiAVObject
{
    void NiAVObject_SetWorldTranslate(void*);
};

// @fnv 0x004f00e0
// src: XBOX_PDB 0x004f00e0
// pdb: NiAVObject::SetWorldTranslate | BSBipNode.obj | debug, upstream name already matches, high
// pdb params: kTrn
void FUN_004f00e0_shell::NiAVObject_SetWorldTranslate(void* kTrn)
{
    *reinterpret_cast<NiPoint3*>(reinterpret_cast<char*>(this) + 0x8C) = *reinterpret_cast<const NiPoint3*>(kTrn);
}

struct FUN_004f0040_shell
{
    void UpdateControls(float afTime);
};

// @fnv 0x004f0040
// pdb: BSBipNode::AdjustPos | BSBipNode.obj | debug, object-file run extension, low
// pdb params: apObject, arDelta
// pdb locals: pnode, I
void FUN_004f0040_shell::UpdateControls(float afTime)
{
    NiTimeController* pkControl;
    for (pkControl = ((NiObjectNET*)this)->GetControllers(); pkControl; pkControl = pkControl->GetNext())
    {
        if (pkControl->GetRTTI() == &NiControllerTypes::MultiTargetTransform)
        {
            static_cast<NiMultiTargetTransformController*>(pkControl)->UpdateInterpolatorsAtTime(afTime, false);
        }
        else if (pkControl->GetRTTI() == &NiControllerTypes::MultiTargetTread)
        {
            NiUpdateData updateData(afTime, false, false);
            pkControl->Update(updateData);
        }
    }
}

__declspec(thread) int DAT_tls_0x2c0;

// @fnv 0x004f0020
// src: XBOX_PDB 0x004f0020
void bhkNiCollisionObject_SetSyncMode(int value)
{
    DAT_tls_0x2c0 = value;
}
