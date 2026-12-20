
#include "../../../../include/BSBlendTreadTransfInterpolator.h"
#include "../../../../include/NiBlendInterpolator.h"
#include "../../../../include/NiBlendAccumTransformInterpolator.h"
#include "../../../../include/NiRTTI.h"
#include "niblendinterpolator_types_NiBlendInterpolator__InterpArrayItem.h"
#include <cfloat>
#include "../../../../include/NiInterpolator.h"
#include "../../../../include/NiQuatTransform.h"
#include "../../../../include/BSTreadTransfInterpolator.h"
#include "../../../../include/NiPoint3.h"
#include "../../../../include/NiQuaternion.h"
// @fnv 0x00a432d0
bool BSBlendTreadTransfInterpolator::UpdateTransform(float time, NiObjectNET* target, NiQuatTransform& arValue)
{
    bool result = false;
    if (m_ucInterpCount == 1)
        result = UpdateSingleInterpolator(time, target, arValue);
    else if (m_ucInterpCount > 0)
    {
        NormalizeWeights();
        result = UpdateAccumulatedTransform(time, target, arValue);
    }
    m_fLastTime = time;
    return result;
}

// @fnv 0x00fb4dc0
const NiRTTI BSBlendTreadTransfInterpolator::ms_RTTI("BSBlendTreadTransfInterpolator", &NiBlendInterpolator::ms_RTTI);

// @fnv 0x00a42fe0
const NiRTTI* BSBlendTreadTransfInterpolator::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a42ff0
NiObject* BSBlendTreadTransfInterpolator::MakeClone(CloningProcess& process)
{
    auto* clone = new BSBlendTreadTransfInterpolator();
    CopyMembers(clone, process);
    clone->fCurrLerp = fCurrLerp;
    return clone;
}

// @fnv 0x00a39100
// src: COMMUNITY 0x00a39100
// pdb: NiBlendAccumTransformInterpolator::InterpolatorIsCorrectType | NiBlendAccumTransformInterpolator.obj | debug, upstream name already matches, high
// pdb params: pkInterpolator
bool NiBlendAccumTransformInterpolator::InterpolatorIsCorrectType(NiInterpolator* interpolator)
{
    return interpolator->IsTransformValueSupported();
}

// The tread variant accepts transform children but is not itself a transform source (PC slot 46).
bool BSBlendTreadTransfInterpolator::InterpolatorIsCorrectType(NiInterpolator* interpolator)
{
    return interpolator->IsTransformValueSupported();
}

// @fnv 0x00a43160
bool BSBlendTreadTransfInterpolator::UpdateAccumulatedTransform(float time, NiObjectNET* object, NiQuatTransform& arResult)
{
    float total = 0.0f;
    for (unsigned char i = 0; i < m_ucArraySize; ++i)
    {
        NiBlendInterpolator__InterpArrayItem& item = m_pkInterpArray[i];
        if (item.m_spControllerInterpolator.m_pObject && item.m_fNormalizedWeight > 0.0f)
        {
            float sampleTime = time;
            if (item.m_fNormalizedWeight != 0.0f)
            {
                if (m_uFlags & 1)
                    sampleTime = item.m_fLastEvaluationTime;
                if (sampleTime != NiBlendInterpolator::INVALID_TIME)
                {
                    NiQuatTransform transform;
                    if (item.m_spControllerInterpolator.m_pObject->UpdateTransform(sampleTime, object, transform))
                    {
                        total += static_cast<BSTreadTransfInterpolator*>(item.m_spControllerInterpolator.m_pObject)->fDiffLerp * item.m_fNormalizedWeight;
                    }
                }
            }
        }
    }
    float& combined = fCurrLerp;
    combined += total;
    if (combined > 1.0f)
        fCurrLerp = combined - 1.0;
    else if (combined < 0.0f)
        fCurrLerp = combined + 1.0;
    arResult.m_fScale = arResult.qy = arResult.m_kTranslate = -FLT_MAX;
    return true;
}

// PC forwarding entries share the blend stream contract, including the registration result.
// @fnv 0x00a40a00
bool BSBlendTreadTransfInterpolator::RegisterStreamables(NiStream& stream)
{
    return NiBlendInterpolator::RegisterStreamables(stream);
}

// @fnv 0x00a40a10
void BSBlendTreadTransfInterpolator::SaveBinary(NiStream& stream)
{
    NiBlendInterpolator::SaveBinary(stream);
}

// @fnv 0x00a42fc0
void BSBlendTreadTransfInterpolator::LoadBinary(NiStream& stream)
{
    NiBlendInterpolator::LoadBinary(stream);
}

// @fnv 0x00a42fd0
// src: XBOX_PDB 0x00a42fd0
// pdb: BSBlendTreadTransfInterpolator::IsEqual | BSBlendTreadTransfInterpolator.obj | debug, upstream name already matches, high
// pdb params: apObject
// pdb locals: bret
bool BSBlendTreadTransfInterpolator::IsEqual(NiObject* object) const
{
    return NiBlendInterpolator::IsEqual(object);
}

// @fnv 0x00a43040
bool BSBlendTreadTransfInterpolator::UpdateSingleInterpolator(float afTime, NiObjectNET* target, NiQuatTransform& arTransform)
{
    if (m_uFlags & 1)
        afTime = m_fSingleTime;
    if (afTime == NiBlendInterpolator::INVALID_TIME)
    {
        arTransform.m_kTranslate = -3.4028234663852886e38f;
        arTransform.qy = -3.4028234663852886e38f;
        arTransform.m_fScale = -3.4028234663852886e38f;
        return false;
    }
    if (m_pkSingleInterpolator->UpdateTransform(afTime, target, arTransform))
    {
        fCurrLerp += static_cast<BSTreadTransfInterpolator*>(m_pkSingleInterpolator)->fDiffLerp;
        if (fCurrLerp > 1.0f)
            fCurrLerp = fCurrLerp - 1.0;
        else if (fCurrLerp < 0.0f)
            fCurrLerp = fCurrLerp + 1.0;
        if (arTransform.qy != -3.4028234663852886e38)
        {
            NiQuaternion rotation(arTransform.m_kRotate, arTransform.qy, arTransform.qz, arTransform.qw);
            rotation.MakeUnitLength();
            arTransform.m_kRotate = rotation.m_fW;
            arTransform.qy = rotation.m_fX;
            arTransform.qz = rotation.m_fY;
            arTransform.qw = rotation.m_fZ;
        }
        return true;
    }
    arTransform.m_kTranslate = -3.4028234663852886e38f;
    arTransform.qy = -3.4028234663852886e38f;
    arTransform.m_fScale = -3.4028234663852886e38f;
    return false;
}

// @fnv 0x00a36890
NiBlendInterpolator::NiBlendInterpolator() : NiBlendInterpolator(false, 0.f, 0)
{}
