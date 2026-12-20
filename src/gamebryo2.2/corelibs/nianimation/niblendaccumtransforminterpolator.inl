// Fallout: New Vegas - original source reconstruction.
// Source unit: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/niblendaccumtransforminterpolator.inl
//
// Covered functions (MSVC9 SP1 15.00.30729.01, /Od /Oy- /GS /EHsc /Gy):
//   0x00496340  NiBlendAccumTransformInterpolator::ResetAccumulation  (111 bytes)
#ifndef FNV_NIBLENDACCUMTRANSFORMINTERPOLATOR_INL
#define FNV_NIBLENDACCUMTRANSFORMINTERPOLATOR_INL

#include "../../../../include/NiBlendAccumTransformInterpolator.h"
#include "../../../../include/NiBlendInterpolator.h"
#include "../../../../include/NiInterpolator.h"
#include "../../../../include/NiObject.h"
#include "../../../../include/NiPoint3.h"
#include "../../../../include/NiQuatTransform.h"
#include "../../../../include/NiQuaternion.h"
#include "../../../../include/NiRefObject.h"

// @fnv 0x00496340
// src: XBOX_DEBUG_PDB 0x00496340
// pdb: NiBlendAccumTransformInterpolator::ClearAccumulatedTransform | Animation.obj | debug, call graph, high
// pdb locals: kEmpty
void NiBlendAccumTransformInterpolator::ClearAccumulatedTransform()
{
    if (m_ucInterpCount == 1)
    {
        m_kAccumulatedTransformValue = NiQuatTransform();
    }
    else
    {
        m_kAccumulatedTransformValue.SetTranslate(NiPoint3::ZERO);
        m_kAccumulatedTransformValue.SetRotate(NiQuaternion::IDENTITY);
        m_kAccumulatedTransformValue.SetScale(1.0f);
    }
    m_bReset = true;
}

#endif
