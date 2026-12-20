#include "../../../../include/NiBlendAccumTransformInterpolator.h"
#include "../../../../include/NiPoint3.h"
#include "../../../../include/NiQuatTransform.h"
#include "../../../../include/NiQuaternion.h"
#include "../../../../include/NiAccumItem.h"
#include "niblendinterpolator_types_NiBlendInterpolator__InterpArrayItem.h"

// @fnv 0x00a393c0
// pdb: NiBlendAccumTransformInterpolator::RemoveInterpInfo | NiBlendAccumTransformInterpolator.obj | retail, object-file gap fill, high
// pdb params: ucIndex
// pdb locals: bint
void NiBlendAccumTransformInterpolator::RemoveInterpolatorAt(unsigned char idx)
{
    if (m_ucInterpCount == 1 && idx == m_ucSingleIdx &&
        !m_kAccumulatedTransformValue.IsInvalid())
    {
        NiQuatTransform* value = &m_pkAccumArray[m_ucSingleIdx].value;
        if (!value->IsInvalid())
            m_kAccumulatedTransformValue = m_kAccumulatedTransformValue.HierApply(*value);
    }
    bool active = m_pkInterpArray[idx].m_spControllerInterpolator.m_pObject != nullptr;
    NiBlendInterpolator::RemoveInterpolatorAt(idx);
    if (m_ucInterpCount == 1 && active)
    {
        AccumItem* item = &m_pkAccumArray[m_ucSingleIdx];
        m_bReset = true;
        item->time = -3.4028234663852886e38f;
        item->value.m_kTranslate = -3.4028234663852886e38f;
        item->value.qy = -3.4028234663852886e38f;
        item->value.m_fScale = -3.4028234663852886e38f;
        item->accum.m_kTranslate = -3.4028234663852886e38f;
        item->accum.qy = -3.4028234663852886e38f;
        item->accum.m_fScale = -3.4028234663852886e38f;
        item->ResetRotation();
    }
}
