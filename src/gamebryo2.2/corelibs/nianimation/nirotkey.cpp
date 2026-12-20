// gamebryo2.2/corelibs/nianimation/nirotkey.cpp: TimedRotationKey (5 functions)

#include "nirotkey_decls.h"
#include <cfloat>

// The original interpolation temporaries leave their components uninitialized.
inline NiQuaternion::NiQuaternion() {}

#define KEY_TIME(keys, index, size)                                                                                    \
    (*reinterpret_cast<const float*>(reinterpret_cast<const char*>(keys) + (index) * (size)))
#define KEY_AT(keys, index, size)                                                                                      \
    reinterpret_cast<const TimedRotationKey*>(reinterpret_cast<const char*>(keys) + (index) * (size))

// @fnv 0x00a28740
// pdb: NiRotKey::GenInterp | NiRotKey.obj | retail, call graph (shared callers), medium
// pdb params: fTime, pkKeys, eType, uiNumKeys, uiLastIdx, ucSize
// pdb locals: fLastTime, uiNextIdx, fNormTime, uiNumKeysM1, interp, kQuat, fNextTime, uiLastIdxCopy
NiQuaternion __cdecl TimedRotationKey::InterpolatePosition(float fTime, TimedRotationKey* pkKeys,
                                                           NiAnimationKey::KeyType eType, unsigned int uiNumKeys,
                                                           unsigned int& ruiLastIndex, unsigned char ucKeySize)
{
    NiQuaternion kEulerResult;
    NiQuaternion kResult;
    if (uiNumKeys == 1 || fTime == -FLT_MAX)
    {
        if (eType != NiAnimationKey::EULERKEY)
            return pkKeys[0].m_kRotationValue;
    }
    if (eType == NiAnimationKey::EULERKEY)
    {
        DAT_011f3cc0[eType](fTime, pkKeys, 0, &kEulerResult);
        return kEulerResult;
    }
    {
        unsigned int uiLowerIndex = ruiLastIndex;
        unsigned int uiLastKey = uiNumKeys - 1;
        float fLowerTime = KEY_TIME(pkKeys, uiLowerIndex, ucKeySize);
        if (fLowerTime > fTime)
        {
            uiLowerIndex = 0;
            fLowerTime = KEY_TIME(pkKeys, 0, ucKeySize);
        }

        unsigned int uiUpperIndex = uiLowerIndex + 1;
        float fNextTime = 0.0f;
    // As on PC, dispatch even when the cached lower key is the last key.
        while (uiUpperIndex <= uiLastKey)
        {
            fNextTime = KEY_TIME(pkKeys, uiUpperIndex, ucKeySize);
            if (fTime <= fNextTime)
                break;
            fLowerTime = fNextTime;
            ++uiLowerIndex;
            ++uiUpperIndex;
        }

        const TimedRotationKey* pkLower = KEY_AT(pkKeys, uiLowerIndex, ucKeySize);
        const TimedRotationKey* pkUpper = KEY_AT(pkKeys, uiUpperIndex, ucKeySize);
        float fInterpFactor = (fTime - fLowerTime) / (fNextTime - fLowerTime);
        DAT_011f3cc0[eType](fInterpFactor, pkLower, pkUpper, &kResult);
        ruiLastIndex = uiLowerIndex;
        return kResult;
    }
}

// Compares the four floats of pThis with those of q and returns 1 only if all four are exactly equal.
// @fnv 0x00a92660
// src: GUESS 0x00a92660 (confidence: high)
// pdb: NiBound::operator== | BSOrderedNode.obj | debug, call graph, medium
// pdb params: bound
int __fastcall Object_HasEqualFloatComponents(const float* pThis, int, const float* q)
{
    return pThis[0] == q[0] && pThis[1] == q[1] && pThis[2] == q[2] && pThis[3] == q[3];
}

#include "../../../../include/NiPathInterpolator.h"
#include "../../../../include/NiPosData.h"

void* __cdecl NiMalloc(unsigned bytes);
void __cdecl _NiFree(void* storage);

// @fnv 0x00a3e9a0
float NiPathInterpolator::CalcTotalLength()
{
    if (m_fTotalLength < 0.f)
    {
        // As on PC this path requires at least one position key.
        const unsigned count = m_spPathData ? m_spPathData->m_uiNumKeys : 0;
        _NiFree(m_pfPartialLength);
        m_pfPartialLength = static_cast<float*>(NiMalloc(count * sizeof(float)));
        m_pfPartialLength[0] = 0.f;
        for (unsigned i = 1; i < count; ++i)
        {
            const float segment = PathLength(i - 1, i, 1.f);
            m_pfPartialLength[i] = m_pfPartialLength[i - 1] + segment;
        }
        m_fTotalLength = m_pfPartialLength[count - 1];
    }
    return m_fTotalLength;
}
