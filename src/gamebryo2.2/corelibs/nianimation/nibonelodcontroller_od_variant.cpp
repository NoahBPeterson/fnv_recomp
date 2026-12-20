#include "../../../../include/NiBSBoneLODController.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiViewerStrings.h"
#include "fnv_native_stream_bytes.h"


// src/gamebryo2.2/corelibs/nianimation/nibonelodcontroller_od_variant.cpp - flag-variant unit created 2026-10-17 by flag_variants.py for src/gamebryo2.2/corelibs/nianimation/nibonelodcontroller.cpp functions whose prologue its flags cannot
// produce (ebp frame in an /O2 unit). Declarations copied from that unit's skeleton; move the functions to their real unit once identified.

// src/gamebryo2.2/corelibs/nianimation/nibonelodcontroller.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/nibonelodcontroller.cpp).
// The target test is still separate from the base controller's untyped slot.
struct NiBSBoneLODControllerMethods : NiBSBoneLODController
{
    bool NiBSBoneLODController_TargetIsRequiredType();
};

// @fnv 0x00c536a0
// src: XBOX_PDB 0x00c536a0
// pdb: NiBSBoneLODController::RegisterStreamables | NiBSBoneLODController.obj | retail, upstream name already matches, high
// pdb params: kStream
bool NiBSBoneLODController::RegisterStreamables(NiStream& stream)
{
    return NiTimeController::RegisterStreamables(stream);
}

// @fnv 0x00c53ab0
// src: XBOX_PDB 0x00c53ab0
// pdb: NiBSBoneLODController::PostLinkObject | NiBSBoneLODController.obj | retail, vtable slot, high
// pdb params: kStream
// pdb locals: iLOD
void NiBSBoneLODController::PostLinkObject(NiStream& kStream)
{
    NiObject::LinkObject(kStream);
    const int old = m_iLOD;
    m_iLOD = -1;
    SetBoneLOD(old);
}

namespace fnv_00c53cd0 {
NiObject* __cdecl NiBSBoneLODController_CreateObject();
// @fnv 0x00c53cd0
// src: GUESS 0x00c53cd0 (confidence: medium)
// pdb: NiBSBoneLODController::InitLoaders | NiBSBoneLODController.obj | debug, object-file run extension, low
int __cdecl NiStream_RegisterObjectLoader_Thunk()
{
    return NiStream::RegisterObjectLoader("NiBSBoneLODController", NiBSBoneLODController_CreateObject);
}
}  // namespace fnv_00c53cd0

// @fnv 0x00c53e00
const NiRTTI* NiBSBoneLODController::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00c533f0
void NiBSBoneLODController::CopyMemberData(NiBSBoneLODController* dest, CloningProcess& process)
{
    NiTimeController::CopyMemberData(dest, process);
    dest->m_iLOD = m_iLOD;
    dest->m_uiNumLODs = m_uiNumLODs;
}

// @fnv 0x00c53ed0
// src: XBOX_PDB 0x00c53ed0
// pdb: NiBSBoneLODController::TargetIsRequiredType | NiBSBoneLODController.obj | retail, upstream name already matches, high
bool NiBSBoneLODControllerMethods::NiBSBoneLODController_TargetIsRequiredType()
{
    if (m_pkTarget != 0 && m_pkTarget->IsSceneNode() != 0)
        return true;
    return false;
}

// @fnv 0x00c536d0
// src: XBOX_PDB 0x00c536d0
// pdb: NiBSBoneLODController::SaveBinary | NiBSBoneLODController.obj | retail, upstream name already matches, high
// pdb params: kStream
// pdb locals: ui, pkSet, uj, pkBone
void NiBSBoneLODController::SaveBinary(NiStream& stream)
{
    NiTimeController::SaveBinary(stream);
    FnvStartup::WriteStreamValue(stream, m_iLOD);
    FnvStartup::WriteStreamValue(stream, m_uiNumLODs);
    FnvStartup::WriteStreamValue(stream, static_cast<unsigned>(m_kBoneArray.high));
    for (unsigned i = 0; i < m_kBoneArray.high; ++i)
    {
        const auto* bones = m_kBoneArray.data[i];
        FnvStartup::WriteStreamValue(stream, bones ? bones->count : 0u);
        if (bones)
            for (unsigned j = 0; j < bones->count; ++j)
                stream.SaveLinkID(bones->data[j]);
    }
}

// @fnv 0x00c53a10
// src: XBOX_PDB 0x00c53a10
// pdb: NiBSBoneLODController::LinkObject | NiBSBoneLODController.obj | retail, upstream name already matches, high
// pdb params: kStream
// pdb locals: ui, pkSet, uj
void NiBSBoneLODController::LinkObject(NiStream& stream)
{
    NiTimeController::LinkObject(stream);
    for (unsigned i = 0; i < m_kBoneArray.high; ++i)
    {
        auto* bones = m_kBoneArray.data[i];
        if (!bones)
            continue;
        for (unsigned j = 0; j < bones->count; ++j)
        {
            auto* object = stream.GetLoadedObject();
            if (j < bones->count)
                bones->data[j] = object;
        }
    }
}

// @fnv 0x00c53cf0
// src: GUESS 0x00c53cf0 (confidence: low)
// pdb: NiBSBoneLODController::GetHasBones | NiBSBoneLODController.obj | debug, object-file run extension, low
// pdb locals: ui, pkSet, uj
bool NiBSBoneLODController::ProcessEntries_00c53cf0()
{
    for (unsigned int i = 0; i < m_kBoneArray.high; i++)
    {
        const auto* a = m_kBoneArray.data[i];
        if (a)
        {
            unsigned int idx;
            unsigned int size;
            for (idx = 0; idx < (size = a->count); idx++)
            {
                if (a->data[idx])
                {
                    return true;
                }
            }
        }
    }
    return false;
}

// @fnv 0x00c53c50
void NiBSBoneLODController::GetViewerStrings(NiViewerStringsArray* strings)
{
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d4d0("m_iLOD", m_iLOD));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_uiNumLODs", m_uiNumLODs));
}
