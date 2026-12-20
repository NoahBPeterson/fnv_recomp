#include "../../../../include/NiBSBoneLODController.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiTPrimitiveArray.h"
#include "fnv_native_stream_bytes.h"


// src/gamebryo2.2/corelibs/nianimation/nibonelodcontroller_od_variant.cpp - flag-variant unit created 2026-10-17 by flag_variants.py for src/gamebryo2.2/corelibs/nianimation/nibonelodcontroller.cpp functions whose prologue its flags cannot
// produce (ebp frame in an /O2 unit). Declarations copied from that unit's skeleton; move the functions to their real unit once identified.

// src/gamebryo2.2/corelibs/nianimation/nibonelodcontroller.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/nibonelodcontroller.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.
// The shared header supplies the controller layout. These method-only
// declarations cover implementations it does not declare yet.
struct NiBSBoneLODControllerMethods : NiBSBoneLODController
{
    NiRTTI* __thiscall NiBSBoneLODController_GetRTTI();
    void FUN_00a6cfe0(NiBSBoneLODController*, CloningProcess*);
    void NiBSBoneLODController_CopyMembers(NiBSBoneLODController*, CloningProcess*);
    void FUN_00c53e40();
    void* FUN_00c53e10(unsigned int);
    bool NiBSBoneLODController_TargetIsRequiredType();
    void NiBSBoneLODController_GetViewerStrings(NiTPrimitiveArray<unsigned int>* pkStrings);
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
    NiBSBoneLODController_SetBoneLOD(old);
}

namespace fnv_00c53cd0 {
extern const char g_012031b8_arg0[];
NiObject* __cdecl NiBSBoneLODController_CreateObject();
// @fnv 0x00c53cd0
// src: GUESS 0x00c53cd0 (confidence: medium)
// pdb: NiBSBoneLODController::InitLoaders | NiBSBoneLODController.obj | debug, object-file run extension, low
int __cdecl NiStream_RegisterObjectLoader_Thunk()
{
    return NiStream::RegisterObjectLoader(g_012031b8_arg0, NiBSBoneLODController_CreateObject);
}
}  // namespace fnv_00c53cd0

extern NiRTTI g_012031b8;
// @fnv 0x00c53e00
// src: COMMUNITY 0x00c53e00
NiRTTI* __thiscall NiBSBoneLODControllerMethods::NiBSBoneLODController_GetRTTI()
{
    return &g_012031b8;
}

// @fnv 0x00c533f0
// src: XBOX_PDB 0x00c533f0
// pdb: NiBSBoneLODController::CopyMembers | NiBSBoneLODController.obj | debug, upstream name already matches, high
// pdb params: pkDest, arCloneData
void NiBSBoneLODControllerMethods::NiBSBoneLODController_CopyMembers(NiBSBoneLODController* pkDest, CloningProcess* arCloneData)
{
    FUN_00a6cfe0(pkDest, arCloneData);
    pkDest->m_iLOD = m_iLOD;
    pkDest->m_uiNumLODs = m_uiNumLODs;
}

void operator delete(void*, unsigned int);
// @fnv 0x00c53e10
// pdb: NiBSBoneLODController::`scalar deleting destructor' | NiBSBoneLODController.obj | retail, vtable slot, high
void* NiBSBoneLODControllerMethods::FUN_00c53e10(unsigned int flags)
{
    int pad[2];
    this->FUN_00c53e40();
    if (flags & 1)
        ::operator delete(this, 0x4c);
    return this;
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

extern "C" char* __cdecl NiViewerStrings_NiGetViewerString_Title(unsigned int);
extern "C" char* __cdecl NiGetViewerString_00a7d4d0(char const*, unsigned int);
extern "C" char* __cdecl NiGetViewerString_00a7d510(char const*, unsigned int);

extern "C" char str_0109a388[];
extern "C" char str_0109a394[];

// The /Od original reserves 0x30 unused stack bytes before its four string
// temporaries; these helpers describe that stack frame, not a game class.
struct ViewerStringStackPadding
{
    unsigned int p00;
    unsigned int p04;
    unsigned int p08;
    unsigned int p0c;
    unsigned int p10;
    unsigned int p14;
    unsigned int p18;
    unsigned int p1c;
    unsigned int p20;
    unsigned int p24;
    unsigned int p28;
    unsigned int p2c;
};

struct ViewerStringValues
{
    unsigned int value3;
    unsigned int value2;
    unsigned int value1;
    unsigned int value0;
};

// @fnv 0x00c53c50
// src: XBOX_PDB 0x00c53c50
// pdb: NiBSBoneLODController::GetViewerStrings | NiBSBoneLODController.obj | retail, upstream name already matches, high
// pdb params: pkStrings
void __thiscall NiBSBoneLODControllerMethods::NiBSBoneLODController_GetViewerStrings(NiTPrimitiveArray<unsigned int>* pkStrings)
{
    ViewerStringStackPadding padding;
    ViewerStringValues values;

    values.value3 = *(unsigned int*)&g_012031b8;
    values.value0 = (unsigned int)NiViewerStrings_NiGetViewerString_Title(values.value3);
    pkStrings->AddFirstEmpty(values.value0);

    values.value1 = (unsigned int)NiGetViewerString_00a7d4d0(str_0109a394, (unsigned int)this->m_iLOD);
    pkStrings->AddFirstEmpty(values.value1);

    values.value2 = (unsigned int)NiGetViewerString_00a7d510(str_0109a388, this->m_uiNumLODs);
    pkStrings->AddFirstEmpty(values.value2);
}
