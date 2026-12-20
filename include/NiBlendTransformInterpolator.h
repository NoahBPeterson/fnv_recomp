#pragma once

#include "NiBlendInterpolator.h"

// pdb: class NiBlendTransformInterpolator, size 0x30, bases: NiBlendInterpolator, 0 members
class NiBlendTransformInterpolator : public NiBlendInterpolator
{
  public:
    bool IsTransformValueSupported() const override { return true; }
    bool InterpolatorIsCorrectType(NiInterpolator* interpolator) override;
    NiBlendTransformInterpolator() throw();
    virtual ~NiBlendTransformInterpolator() throw();
    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    bool IsEqual(NiObject* object) const override;
    void CreateCloneInPlace(NiBlendTransformInterpolator* dest, CloningProcess& process);

    virtual bool UpdateTransform(float fTime, NiObjectNET* pkObject, NiQuatTransform& kTransform);

    bool Update(float fTime, NiObjectNET* pkInterpTarget, NiQuatTransform& kValue);
    bool UpdateAccumulatedTransform(float fTime, NiObjectNET* pkInterpTarget, NiQuatTransform& kValue);
    bool UpdateSingleInterpolator(float fTime, NiObjectNET* pkInterpTarget, NiQuatTransform& kValue);
    bool StoreSingleValue(float fTime, NiObjectNET* pkInterpTarget, NiQuatTransform& kValue);

};
