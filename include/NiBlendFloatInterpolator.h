#pragma once

#include "NiBlendInterpolator.h"

// pdb: class NiBlendFloatInterpolator, size 0x34, bases: NiBlendInterpolator, 1 members
class NiBlendFloatInterpolator : public NiBlendInterpolator
{
public:
    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    NiObject* MakeClone(CloningProcess& process) override;
    bool IsEqual(NiObject* object) const override;
    const NiRTTI* GetRTTI() const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    bool IsFloatValueSupported() const override { return true; }
    bool InterpolatorIsCorrectType(NiInterpolator* interpolator) override;
    NiBlendFloatInterpolator(bool bManagerControlled, float fWeightThreshold, unsigned char ucArraySize);

    void LoadBinary(NiStream& kStream) override;
    void SaveBinary(NiStream& stream) override;
    bool UpdateFloat(float time, NiObjectNET* target, float& value) override;
    bool StoreSingleValue(float time, NiObjectNET* target, float& value);
    bool BlendValues(float time, NiObjectNET* target, float& value);

    float m_fFloatValue;
};
