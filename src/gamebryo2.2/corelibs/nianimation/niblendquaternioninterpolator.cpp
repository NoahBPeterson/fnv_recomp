#include "../../../../include/BSFadeNode.h"
#include "../../../../include/NiBlendInterpolator.h"
#include "../../../../include/NiBlendQuaternionInterpolator.h"
#include "../../../../include/NiQuaternion.h"
#include "../../../../include/StrArr.h"
#include "../../../../include/NiColorA.h"

// src/gamebryo2.2/corelibs/nianimation/niblendquaternioninterpolator.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/niblendquaternioninterpolator.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include <cstring>

// These operations must inline here to preserve the original blend code.
inline NiQuaternion::NiQuaternion()
{}

inline NiQuaternion& NiQuaternion::operator=(const NiQuaternion& src)
{
    m_fW = src.m_fW;
    m_fX = src.m_fX;
    m_fY = src.m_fY;
    m_fZ = src.m_fZ;
    return *this;
}

inline void NiQuaternion::SetValues(float w, float x, float y, float z)
{
    m_fW = w;
    m_fX = x;
    m_fY = y;
    m_fZ = z;
}

inline float NiQuaternion::Dot(const NiQuaternion& p, const NiQuaternion& q)
{
    return p.m_fW * q.m_fW + p.m_fX * q.m_fX +
           p.m_fY * q.m_fY + p.m_fZ * q.m_fZ;
}

class NiBlendInterpolator__InterpArrayItem
{
public:
    NiInterpolator* m_spControllerInterpolator;
    float m_fWeight;
    float m_fNormalizedWeight;
    int m_cPriority;
    float m_fEaseSpinner;
    float m_fLastEvaluationTime;
};

inline bool NiBlendInterpolator::GetUpdateTimeForItem(float& fTime, unsigned char uc)
{
    NiBlendInterpolator__InterpArrayItem& kItem = m_pkInterpArray[uc];
    if (!kItem.m_spControllerInterpolator || kItem.m_fNormalizedWeight == 0.0f)
        return false;
    if (m_uFlags & 1)
        fTime = kItem.m_fLastEvaluationTime;
    return fTime != NiBlendInterpolator::INVALID_TIME;
}

// The shared color header has no stream helper yet; retain its original thiscall ABI locally.
void LoadNiColorABinary();
typedef void (__thiscall *NiColorABinaryLoader)(NiColorA* color, NiStream& stream);

// @fnv 0x00a554c0
// pdb: NiBlendQuaternionInterpolator::LoadBinary | NiBlendQuaternionInterpolator.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiBlendQuaternionInterpolator::LoadBinary(NiStream& kStream)
{
    NiBlendInterpolator::LoadBinary(kStream);
    reinterpret_cast<NiColorABinaryLoader>(&LoadNiColorABinary)(
        reinterpret_cast<NiColorA*>(&m_kQuaternionValue), kStream);
}

// @fnv 0x00a554e0
// pdb: NiBlendQuaternionInterpolator::SaveBinary | NiBlendQuaternionInterpolator.obj | retail, upstream name already matches, high
// pdb params: kStream
void NiBlendQuaternionInterpolator::SaveBinary(NiStream& kStream)
{
    NiBlendInterpolator::SaveBinary(kStream);
    ((NiQuaternion*)((char*)this + 0x30))->SaveBinary(&kStream);
}

extern int g_011f4064;

// @fnv 0x00a55500
// src: COMMUNITY 0x00a55500
int* __cdecl NiBlendQuaternionInterpolator_GetRTTI()
{
    return &g_011f4064;
}

void __fastcall NiBlendInterpolator_NiBlendInterpolator(void*);
extern int DAT_0109a3ac;

// @fnv 0x00a55470
// src: EXE 0x00a55470
// pdb: NiBlendQuaternionInterpolator::CreateObject | NiBlendQuaternionInterpolator.obj | retail, upstream name already matches, high
// pdb locals: pkObject
void* __cdecl NiBlendQuaternionInterpolator_CreateObject()
{
    void* p = BSFadeNode::operator new(0x40);
    if (p)
    {
        NiBlendInterpolator_NiBlendInterpolator(p);
        *(int**)((char*)p + 0) = &DAT_0109a3ac;
        std::memcpy((char*)p + 0x30, &NiInterpolator::INVALID_QUATERNION, sizeof(NiQuaternion));
        return p;
    }
    return 0;
}

// Returns whether the given NiInterpolator supports quaternion values.
// @fnv 0x00a55450
// src: XBOX_PDB 0x00a55450
// pdb: NiBlendQuaternionInterpolator::InterpolatorIsCorrectType | NiBlendQuaternionInterpolator.obj | debug, upstream name already matches, high
// pdb params: pkInterpolator
bool __stdcall NiBlendQuaternionInterpolator_InterpolatorIsCorrectType(NiInterpolator* pkInterpolator)
{
    return pkInterpolator->IsQuaternionValueSupported();
}

// @fnv 0x00a55510
NiObject* NiBlendQuaternionInterpolator::MakeClone(CloningProcess& kCloning)
{
    auto* pkObject = static_cast<NiBlendQuaternionInterpolator*>(NiMemObject::operator new(sizeof(NiBlendQuaternionInterpolator)));
    if (pkObject)
    {
        NiBlendInterpolator_NiBlendInterpolator(pkObject);
        *reinterpret_cast<void**>(pkObject) = &DAT_0109a3ac;
        pkObject->m_kQuaternionValue = NiInterpolator::INVALID_QUATERNION;
    }
    else
    {
        pkObject = 0;
    }
    NiBlendInterpolator::CopyMembers(pkObject, kCloning);
    pkObject->m_kQuaternionValue = m_kQuaternionValue;
    return pkObject;
}

// @fnv 0x00a55920
// pdb: NiBlendQuaternionInterpolator::Update | NiBlendQuaternionInterpolator.obj | retail, object-file gap fill, high
// pdb params: fTime, pkInterpTarget, kValue
// pdb locals: bReturnValue
bool NiBlendQuaternionInterpolator::Interpolate(float fTime, void* pkInterpTarget, NiQuaternion* kValue)
{
    bool bReturnValue = false;
    unsigned char ucCount = *(unsigned char*)((char*)this + 0xe);
    if (ucCount == 1)
    {
        bReturnValue = UpdateSingle(fTime, static_cast<NiObjectNET*>(pkInterpTarget), *kValue);
    }
    else if (ucCount > 0)
    {
        NormalizeWeights();
        bReturnValue = BlendValues(fTime, pkInterpTarget, *(NiQuaternion*)kValue);
    }
    *(float*)((char*)this + 8) = fTime;
    return bReturnValue;
}

char* __cdecl _FUN_00a7d330(int);

extern char str_01098800[];

// @fnv 0x00a55980
// pdb: NiBlendQuaternionInterpolator::GetViewerStrings | NiBlendQuaternionInterpolator.obj | retail, string-set bridge, high
// pdb params: pkStrings
void NiBlendQuaternionInterpolator::AppendInterpolatorStrings(StrArr* pkStrings)
{
    NiBlendInterpolator::AppendInterpolatorStrings(pkStrings);

    char* pString = _FUN_00a7d330(g_011f4064);

    unsigned int uiIndex = pkStrings->m_usSize;
    unsigned int uiSize = pkStrings->m_usMaxSize;
    if (uiIndex >= uiSize)
        pkStrings->SetSize(pkStrings->m_usGrowBy + uiIndex);

    pkStrings->SetAt(uiIndex, pString);

    pString = reinterpret_cast<NiQuaternion*>(reinterpret_cast<unsigned char*>(this) + 0x30)
                  ->GetViewerString(str_01098800);

    uiIndex = pkStrings->m_usSize;
    uiSize = pkStrings->m_usMaxSize;
    if (uiIndex >= uiSize)
        pkStrings->SetSize(pkStrings->m_usGrowBy + uiIndex);

    pkStrings->SetAt(uiIndex, pString);
}

// Compare the blend base, then compare the cached quaternion at offset 0x30.
// @fnv 0x00a55590
unsigned char NiBlendQuaternionInterpolator::CheckWithOffset(void* pkParam)
{
    if (!Probe(pkParam))
    {
        return false;
    }
    return !(*(const NiQuaternion*)&m_kQuaternionValue != *(const NiQuaternion*)((char*)pkParam + 0x30));
}


// @fnv 0x00a555c0
// pdb: NiBlendQuaternionInterpolator::StoreSingleValue | NiBlendQuaternionInterpolator.obj | retail, object-file run extension, low
// pdb params: fTime, pkInterpTarget, kValue
bool NiBlendQuaternionInterpolator::UpdateSingle(float time, NiObjectNET* target, NiQuaternion& value)
{
    if (m_uFlags & 1)
        time = m_fSingleTime;
    if (time == INVALID_TIME || !m_pkSingleInterpolator->UpdateQuaternion(time, target, m_kQuaternionValue))
    {
        value = INVALID_QUATERNION;
        m_kQuaternionValue = value;
        return false;
    }
    value = m_kQuaternionValue;
    return true;
}

// @fnv 0x00a556b0
// pdb: NiBlendQuaternionInterpolator::BlendValues | NiBlendQuaternionInterpolator.obj | retail, upstream name already matches, high
// pdb params: fTime, pkInterpTarget, kValue
// pdb locals: fTotalValueWeight, bValidValue, uc, pkInterpolator, fUpdateTime, bSuccess, fCos
bool NiBlendQuaternionInterpolator::BlendValues(float fTime, void* pkInterpTarget, NiQuaternion& kValue)
{
    m_kQuaternionValue.SetValues(0.0f, 0.0f, 0.0f, 0.0f);
    bool bModified = false;
    float fTotalWeight = 0.0f;
    for (unsigned char uc = 0; uc < m_ucArraySize; uc++)
    {
        NiBlendInterpolator__InterpArrayItem& kItem = m_pkInterpArray[uc];
        if (kItem.m_spControllerInterpolator && kItem.m_fNormalizedWeight > 0.0f)
        {
            float fUpdateTime = fTime;
            if (!GetUpdateTimeForItem(fUpdateTime, uc))
                continue;
            NiQuaternion kQuat;
            if (kItem.m_spControllerInterpolator->UpdateQuaternion(fUpdateTime, (NiObjectNET*)pkInterpTarget, (NiQuaternion&)kQuat))
            {
                if (fTotalWeight > 0.0f)
                {
                    float fCos = NiQuaternion::Dot(m_kQuaternionValue, kQuat);
                    if (fCos < 0.0f)
                        kQuat = kQuat.Negate();
                }
                kQuat = kQuat.ScaleFourComponents(m_pkInterpArray[uc].m_fNormalizedWeight);
                m_kQuaternionValue = m_kQuaternionValue.ScaleFourComponents(fTotalWeight);
                float fZ = m_kQuaternionValue.m_fZ;
                float fY = m_kQuaternionValue.m_fY;
                float fX = m_kQuaternionValue.m_fX;
                float fW = m_kQuaternionValue.m_fW;
                m_kQuaternionValue.Sum4(kQuat, fW, fX, fY, fZ);
                m_kQuaternionValue.MakeUnitLength();
                bModified = true;
                fTotalWeight += m_pkInterpArray[uc].m_fNormalizedWeight;
            }
        }
    }
    if (!bModified)
    {
        m_kQuaternionValue = INVALID_QUATERNION;
        kValue = m_kQuaternionValue;
        return false;
    }
    kValue = m_kQuaternionValue;
    return true;
}
