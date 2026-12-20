
// src/gamebryo2.2/corelibs/nianimation/nirollcontroller.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/nirollcontroller.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../../../include/NiFloatKey.h"
#include "../../../../include/BSFadeNode.h"
#include "../../../../include/NiAVObject.h"
#include "../../../../include/NiMatrix3.h"
#include "../../../../include/NiRollController.h"
#include "../../../../include/NiUpdateData.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiViewerStrings.h"

// @fnv 0x00a485a0
const NiRTTI* NiFloatController::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a485b0
const NiRTTI* NiRollController::GetRTTI() const
{
    return &ms_RTTI;
}


void __fastcall FUN_00a6d220(void*);
extern int DAT_01098634;

// @fnv 0x00a48750
// src: EXE 0x00a48750
// pdb: NiRollController::CreateObject | NiRollController.obj | retail, upstream name already matches, high
// pdb locals: pkObject
void* __cdecl NiRollController_CreateObject()
{
    void* pFadeNode = BSFadeNode::operator new(0x3c);
    if (pFadeNode)
    {
        FUN_00a6d220(pFadeNode);
        *(int*)((char*)pFadeNode + 0x38) = 0;
        *(int*)((char*)pFadeNode + 0x34) = 0;
        *(int*)pFadeNode = (int)&DAT_01098634;
        return pFadeNode;
    }
    return 0;
}

void __cdecl _delete(void*, unsigned int);
// Calls FUN_00a57990, frees this with _delete when flags has bit 1 set, and returns this.
// @fnv 0x00a485c0
void* NiRollController::DestroyIfFlagged(unsigned int flags)
{
	FUN_00a57990();
	if (flags & 1)
		_delete(this, 0x3c);
	return this;
}

// The PC skips the intermediate float controller title here.
// @fnv 0x00a48790
void NiRollController::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiTimeController::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
}

// Initializes storage allocated for a roll controller.
static inline NiRollController* InitializeRollController(NiRollController* controller)
{
    FUN_00a6d220(controller);
    controller->m_spFloatData = 0;
    // Preserve the original initialization store order.
    *(volatile unsigned int*)&controller->m_uiLastIdx = 0;
    *(int*)controller = (int)&DAT_01098634;
    return controller;
}

// Allocates a new controller, copies this object's state into it via the cloning process, and returns the clone.
// @fnv 0x00a486f0
// src: XBOX_PDB 0x00a486f0
// pdb: NiRollController::CreateClone | NiRollController.obj | retail, object-file run extension, low
// pdb note: debug build links it to NiRollController::CopyMembers
// pdb params: kCloning
// pdb locals: pkObject
NiObject* NiRollController::CreateClone_00a486f0(CloningProcess& kCloning)
{
    NiRollController* allocation = (NiRollController*)NiObject::operator new(sizeof(NiRollController));
    NiRollController* pkClone = allocation ? InitializeRollController(allocation) : 0;
    CopyInterpTo(pkClone, &kCloning);
    return pkClone;
}

// @fnv 0x00a48560
void NiRollController::LinkObject(NiStream& stream)
{
    NiFloatController::LinkObject(stream);
}

// @fnv 0x00a48570
// src: XBOX_PDB 0x00a48570
// pdb: NiRollController::RegisterStreamables | NiRollController.obj | debug, upstream name already matches, high
// pdb params: stream
bool NiRollController::RegisterStreamables(NiStream& stream)
{
    return NiFloatController::RegisterStreamables(stream);
}

// @fnv 0x00a48580
void NiRollController::SaveBinary(NiStream& stream)
{
    NiFloatController::SaveBinary(stream);
}

// @fnv 0x00a48590
bool NiRollController::IsEqual(NiObject* object) const
{
    return NiFloatController::IsEqual(object);
}

#include "fnv_asm_helpers.h"   // project x87 helpers (fnv_SinCos, fnv_FloatToInt), kept last so earlier code is unchanged

// @fnv 0x00a48550
void NiRollController::LoadBinary(NiStream& stream)
{
    NiFloatController::LoadBinary(stream);
}


// one matrix row per macro use, entries in column order (the original update stores them in this order)
#define ROLL_M3_ROW(r, a, b, c) m_pEntry[r][0] = a; m_pEntry[r][1] = b; m_pEntry[r][2] = c;
// Inline the Z rotation used by the original update.
inline void NiMatrix3::MakeZRotation(float fAngle)
{
    float sn, cs;
    fnv_SinCos(fAngle, sn, cs);
    ROLL_M3_ROW(0, cs, sn, 0.0f)
    ROLL_M3_ROW(1, -sn, cs, 0.0f)
    ROLL_M3_ROW(2, 0.0f, 0.0f, 1.0f)
}
#undef ROLL_M3_ROW

// @fnv 0x00a485e0
// src: XBOX_PDB 0x00a485e0
// pdb: NiRollController::Update | NiRollController.obj | retail, object-file run extension, low
// pdb params: UpdateData
// pdb locals: uiNumKeys, pkKeys, fRoll, roll, rot, ucSize, eType
void NiRollController::Update_00a485e0(NiUpdateData& kUpdateData)
{
    if (!m_pkTarget || DontDoUpdate(kUpdateData.fTime))
        return;

    unsigned int uiNumKeys;
    NiAnimationKey::KeyType eType;
    unsigned char ucSize;
    auto* pkKeys = GetFloatKeys(uiNumKeys, eType, ucSize);
    float fRoll = NiFloatKey::InterpolatePosition(m_fScaledTime, pkKeys, eType, uiNumKeys, m_uiLastIdx, ucSize);

    NiMatrix3 kRot;
    kRot = ((NiAVObject*)m_pkTarget)->m_kLocal.m_Rotate;
    NiMatrix3 kRoll;
    kRoll.MakeZRotation(-fRoll);
    kRot = static_cast<const NiMatrix3&>(kRot) * kRoll;
    ((NiAVObject*)m_pkTarget)->m_kLocal.m_Rotate = kRot;
}
