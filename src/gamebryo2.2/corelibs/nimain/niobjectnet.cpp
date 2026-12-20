// Gamebryo NiObjectNET, controller-chain ownership and related accessors.

#define FNV64_NIPOINTER_INLINE_BODIES
#include <stddef.h>
#include <limits.h>
#include "../../../../include/NiCloningProcess.h"
#include "fnv_native_allocator.h"
#include <string.h>

#include "../../../../include/NiFixedString.h"
#include "../../../../include/NiGlobalStringTable.h"
#include "NiRefObject_inline.h"

#include "niobjectnet_decls.h"
#include "../../../../include/NiNode.h"

#include "../../../../include/BSFadeNode.h"
#include "../../../../include/MemoryManager.h"
#include "../../../../include/NiExtraData.h"
#include "../../../../include/NiExtraDataController.h"
#include <cstdint>


// PC 00a5bba0: SetExtraDataSize shares the native scene lock with insertion.

// PC 00a5c080 and 00a5c0e0: typed load/link in fnv_native_objectnet_stream.inl.

#pragma optimize("", off)
// @fnv 0x0043b480
// pdb: NiNode::GetArrayCount | ModelLoader.obj | debug, call graph, medium
unsigned int NiNode::GetNumChildren()
{
    return m_kChildren.GetSize();
}
#pragma optimize("", on)

// PC 0x00a5b8f0: shared scene ProcessClone lives in fnv_native_objectnet_stream.inl.

// The morph-target accessor sharing the PC assignment body has its own
// implementation in nimorphdata_noehsc_variant.cpp.
#include "../../../../include/NiControllerChain.inl"

#pragma optimize("", off)
// Increments DAT_01268280 and passes the radius, converted via FUN_004a3e90 when convert is set, to FUN_0056ea00.
// @fnv 0x0056e950
// pdb: bhkSphereShape::bhkSphereShape | TESObjectREFR.obj | retail, call graph, high
bhkSphereShape::bhkSphereShape(float afRadius, bool abBS)
{
    DAT_01268280 = DAT_01268280 + 1;
    bhkSphereShape_Init(abBS ? NI2HK_004a3e90(afRadius) : afRadius);
}
#pragma optimize("", on)


// @fnv 0x00a57240
// The receiver is the controller. The target stores the named extra data.
void NiExtraDataController::RefreshExtraData()
{
    m_spExtraData = m_pkTarget->GetExtraData(m_kExtraDataName);
}

// PC 00a5b950: the shared interned-name setter lives in fnv_native_scene_handles.inl.

// PC 00a5bfa0: RemoveAllExtraData lives with DeleteExtraData in fnv_native_objectnet_postlink.inl.

extern int DAT_0109b23c;

// @fnv 0x00a5c760
// src: GUESS 0x00a5c760 (confidence: low)
void __fastcall Object_UpdateFields_00a5c760(void** pThis)
{
    *pThis = &DAT_0109b23c;
    NiFree(pThis[1]);
}

extern char const* const g_011f3e6c_arg1;
// @fnv 0x00a57290
// src: COMMUNITY 0x00a57290
char const* const* __cdecl NiExtraDataController_GetRTTI()
{
    return &g_011f3e6c_arg1;
}

// PC 00a5c180 and 00a5c5b0: NiObjectNET registers and saves through
// fnv_native_niobjectnet.inl, including its inherited sequence-helper slots.

// PC 0x00a5c290: shared scene CopyMemberData lives in fnv_native_objectnet_stream.inl.

// PC 00a5c7b0 is the compiler-generated deleting destructor of NiObjectNET.

// PC 0x00a5c820: the typed comparison is shared in NiObjectNETEquality.inl.

// PC 0x00a5c6a0: NiObjectNET::PostLinkObject lives with the native extra-data storage.

// PC 00a5bca0, 00a5be90: AddExtraData and RemoveExtraData share the stream implementation.

extern ::MemoryManager g_memoryManager;
struct FUN_00a5c780
{
    void* m_pData;
    virtual ~FUN_00a5c780();
    static void operator delete(void* p)
    {
        g_memoryManager.Deallocate(p);
    }
};
// Frees the m_pData buffer held by the object via NiFree.
// @fnv 0x00a5c780
FUN_00a5c780::~FUN_00a5c780()
{
    NiFree(m_pData);
}

