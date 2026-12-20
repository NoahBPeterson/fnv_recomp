
// src/gamebryo2.2/corelibs/nianimation/bsrotaccumtransfinterpolator.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/bsrotaccumtransfinterpolator.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../../../include/NiFloatKey.h"
#include "../../../../include/NiTransformKeys.h"
#include "../../../../include/BSFadeNode.h"
#include "../../../../include/BSRotAccumTransfInterpolator.h"
#include "../../../../include/NiAVObject.h"
#include "../../../../include/NiPoint3.h"
#include "../../../../include/NiQuatTransform.h"
#include "../../../../include/NiRefObject.h"
#include "../../../../include/NiQuaternion.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiTransformData.h"
#include "../../../../include/NiTransformInterpolator.h"
#include <string.h>
#include <windows.h>

extern NiRTTI g_011f3ee0;

// @fnv 0x00a43ab0
// src: COMMUNITY 0x00a43ab0
NiRTTI* __cdecl BSRotAccumTransfInterpolator_GetRTTI()
{
    return &g_011f3ee0;
}

extern int DAT_01097af4;

// Both factory paths initialize PrevKeyRot from the same WXYZ identity.
// @fnv 0x00a43e40
BSRotAccumTransfInterpolator* CreateRotAccumTransfInterpolator()
{
    BSRotAccumTransfInterpolator* pInterpolator = (BSRotAccumTransfInterpolator*)BSFadeNode::operator new(0x58);
    if (pInterpolator)
    {
        pInterpolator->NiTransformInterpolator::CopyMemberData(0);
        *(void**)pInterpolator = (void*)&DAT_01097af4;
        memcpy(&pInterpolator->PrevKeyRot, &NiQuaternion::IDENTITY, sizeof(NiQuaternion));
        return pInterpolator;
    }
    return 0;
}

void* __cdecl Object_DispatchCommandFour(unsigned int size);

// @fnv 0x00a43e90
BSRotAccumTransfInterpolator* BSRotAccumTransfInterpolator::CreateInterpolator(int a)
{
    BSRotAccumTransfInterpolator* obj = (BSRotAccumTransfInterpolator*)Object_DispatchCommandFour(0x58);
    if (obj != 0)
    {
        obj->NiTransformInterpolator::CopyMemberData(0);
        *(void**)obj = (void*)&DAT_01097af4;
        memcpy(&obj->PrevKeyRot, &NiQuaternion::IDENTITY, sizeof(NiQuaternion));
    }
    else
    {
        obj = 0;
    }
    CopyMembers(obj, a);
    memcpy(&obj->PrevKeyRot, &PrevKeyRot, sizeof(NiQuaternion));
    return obj;
}

// Calls FUN_00a43330, then copies the first rotation key's quaternion into the accumulated rotation when rotation keys exist.
// @fnv 0x00a43ac0
void BSRotAccumTransfInterpolator::UpdateRotValue(int a)
{
    j_j_j_nullsub_3(a);
    unsigned int uiNumKeys;
    NiAnimationKey::KeyType eType;
    unsigned char ucSize;
    TimedRotationKey* pkKeys = GetRotData(uiNumKeys, eType, ucSize);
    if (uiNumKeys != 0)
    {
        memcpy(&PrevKeyRot, &pkKeys[0].m_kRotationValue, sizeof(NiQuaternion));
    }
}

void __cdecl FUN_00a3f7b0();
// @fnv 0x00a43a70
// src: XBOX_PDB 0x00a43a70
// pdb: BSRotAccumTransfInterpolator::LoadBinary | BSRotAccumTransfInterpolator.obj | debug, upstream name already matches, high
// pdb params: arStream
void __cdecl BSRotAccumTransfInterpolator_LoadBinary()
{
    FUN_00a3f7b0();
}

extern void __cdecl FUN_00a3f870();

// @fnv 0x00a43a80
// src: XBOX_PDB 0x00a43a80
// pdb: BSRotAccumTransfInterpolator::RegisterStreamables | BSRotAccumTransfInterpolator.obj | debug, upstream name already matches, high
// pdb params: arStream
// pdb locals: bret
void __cdecl BSRotAccumTransfInterpolator_RegisterStreamables()
{
    FUN_00a3f870();
}

void __cdecl FUN_00a3f8a0();
// @fnv 0x00a43a90
// src: XBOX_PDB 0x00a43a90
// pdb: BSRotAccumTransfInterpolator::SaveBinary | BSRotAccumTransfInterpolator.obj | debug, upstream name already matches, high
// pdb params: arStream
void __cdecl BSRotAccumTransfInterpolator_SaveBinary()
{
    FUN_00a3f8a0();
}

extern void FUN_00a3f8d0();

// @fnv 0x00a43aa0
// src: XBOX_PDB 0x00a43aa0
// pdb: BSRotAccumTransfInterpolator::IsEqual | BSRotAccumTransfInterpolator.obj | debug, upstream name already matches, high
// pdb params: apObject
// pdb locals: bret
void BSRotAccumTransfInterpolator_IsEqual()
{
    FUN_00a3f8d0();
}

inline NiPoint3& AssignPosition(NiPoint3& target, const NiPoint3& source)
{
    memcpy(&target, &source, sizeof(target));
    return target;
}

// The sampled key is kept unmodified for the next update. Only the target's output is normalized.
static NiQuaternion AccumulateRotation(const NiQuaternion& sample, const NiQuaternion& previous, const NiMatrix3* local)
{
    if (!local)
        return sample;
    const NiQuaternion delta = sample * NiQuaternion::UnitInverse(previous);
    NiQuaternion current = sample;
    current.FromRotationMatrix(*local);
    NiQuaternion result = current * delta;
    result.MakeUnitLength();
    return result;
}

inline NiQuatTransform& NiQuatTransform::operator=(const NiQuatTransform& r)
{
    memcpy(this, &r, sizeof(*this));
    return *this;
}

__forceinline bool HasValidTransform(const NiQuatTransform& value)
{
    if (value.m_fScale == -3.4028234663852886e38 && value.qy == -3.4028234663852886e38 &&
        value.m_kTranslate == -3.4028234663852886e38)
        return false;
    return true;
}
// Evaluates position, rotation and scale keys at time, applies rotation delta to object matrix, and stores the result in result.
// @fnv 0x00a43b00
bool BSRotAccumTransfInterpolator::UpdateTransform(float time, NiObjectNET* target, NiQuatTransform& output)
{
    NiAVObject* object = (NiAVObject*)target;
    NiQuatTransform& result = output;
    if (bPose)
    {
        m_fLastTime = time;
        result = m_kTransformValue;
        return true;
    }
    if (m_fLastTime == time)
    {
        result = m_kTransformValue;
        return HasValidTransform(m_kTransformValue);
    }
    unsigned int count;
    NiAnimationKey::KeyType type;
    unsigned char stride;
    unsigned int index;
    auto* positionKeys = GetPosData(count, type, stride);
    if (count > 0)
    {
        index = m_usLastTransIdx;
        AssignPosition(*(NiPoint3*)&m_kTransformValue.m_kTranslate,
                       PositionKeyInterpolator::InterpolatePosition(time, positionKeys, type, count, index, stride));
        m_usLastTransIdx = (unsigned short)index;
    }
    auto* rotationKeys = GetRotData(count, type, stride);
    if (count > 0)
    {
        index = m_usLastRotIdx;
        const NiQuaternion sample = TimedRotationKey::InterpolatePosition(time, rotationKeys, type, count, index, stride);
        const NiQuaternion rotation = AccumulateRotation(sample, PrevKeyRot, object ? &object->m_kLocal.m_Rotate : nullptr);
        m_kTransformValue.m_kRotate = rotation.m_fW;
        m_kTransformValue.qy = rotation.m_fX;
        m_kTransformValue.qz = rotation.m_fY;
        m_kTransformValue.qw = rotation.m_fZ;
        memcpy(&PrevKeyRot, &sample, sizeof(sample));
        m_usLastRotIdx = (unsigned short)index;
    }
    auto* scaleKeys = GetScaleData(count, type, stride);
    if (count > 0)
    {
        index = m_usLastScaleIdx;
        m_kTransformValue.m_fScale = NiFloatKey::InterpolatePosition(time, scaleKeys, type, count, index, stride);
        m_usLastScaleIdx = (unsigned short)index;
    }
    result = m_kTransformValue;
    if (!HasValidTransform(m_kTransformValue))
        return false;
    m_fLastTime = time;
    return true;
}


void __cdecl FUN_00aa1460(void* apMemory, unsigned int auiSize);

// Decrements the referenced object's count and calls DeleteThis at zero, then calls BaseCleanup and FUN_00aa1460 when bit 0 is set.
// @fnv 0x00a43df0
BSRotAccumTransfInterpolator* BSRotAccumTransfInterpolator::FUN_00a43df0(unsigned char acFlags)
{
    *(volatile int*)this = (int)&DAT_01097af4;
    NiRefObject* pCounted = *(NiRefObject* volatile*)&m_spData.m_pObject;
    if (pCounted != 0)
    {
        if (InterlockedDecrement((long volatile*)&pCounted->m_uiRefCount) == 0)
        {
            pCounted->DeleteThis();
        }
    }
    BaseCleanup();
    if (acFlags & 1)
    {
        FUN_00aa1460(this, 0x58);
    }
    return this;
}
