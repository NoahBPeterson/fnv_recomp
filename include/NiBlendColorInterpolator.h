#pragma once

#include "NiBlendInterpolator.h"
#include "NiColorA.h"

class ArraySource;

// pdb: class NiBlendColorInterpolator, size 0x44, bases: NiBlendInterpolator, 2 members
class NiBlendColorInterpolator : public NiBlendInterpolator
{
public:
    NiBlendColorInterpolator(bool bManagerControlled, float fWeightThreshold, unsigned char ucArraySize);
    ~NiBlendColorInterpolator() override;
    static NiObject* __cdecl CreateObject();

    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& cloning) override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    bool UpdateColorA(float time, NiObjectNET* target, NiColorA& value) override;
    bool IsColorAValueSupported() const override { return true; }
    bool InterpolatorIsCorrectType(NiInterpolator* interpolator) override;

    bool StoreSingleValue(float time, NiObjectNET* target, NiColorA& value);
    bool UpdateBlend(float time, NiObjectNET* target, NiColorA& value);
    void AppendTwoEntries(ArraySource* pkStrings);

    NiColorA m_kColorValue;
    unsigned char m_bValidValue; // PC +0x40: copied verbatim, not serialized.
};
