#pragma once

#include "NiBlendInterpolator.h"

// pdb: class NiBlendTransformInterpolator, size 0x30, bases: NiBlendInterpolator, 0 members
class NiBlendTransformInterpolator : public NiBlendInterpolator
{
  public:
    bool IsTransformValueSupported() const override { return true; }
    bool InterpolatorIsCorrectType(NiInterpolator* interpolator) override;
    NiBlendTransformInterpolator() throw();
    NiBlendTransformInterpolator(bool managed, float threshold, unsigned char size);
    static NiObject* __cdecl CreateObject();
    NiObject* MakeClone(CloningProcess& process) override;
    virtual ~NiBlendTransformInterpolator() throw();
    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    bool IsEqual(NiObject* object) const override;
    void CreateCloneInPlace(NiBlendTransformInterpolator* dest, CloningProcess& process);

    void LoadBinary(NiStream& stream) override;
    bool UpdateTransform(float fTime, NiObjectNET* pkObject, NiQuatTransform& kTransform) override;

    bool BlendValues(float fTime, NiObjectNET* pkInterpTarget, NiQuatTransform& kValue);
    bool StoreSingleValue(float fTime, NiObjectNET* pkInterpTarget, NiQuatTransform& kValue);

};
