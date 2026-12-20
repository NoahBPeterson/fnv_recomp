#pragma once

#include "NiBlendInterpolator.h"

class NiBoolInterpolator;

// pdb: class NiBlendBoolInterpolator, size 0x34, bases: NiBlendInterpolator, 1 members
class NiBlendBoolInterpolator : public NiBlendInterpolator
{
public:
    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    NiObject* MakeClone(CloningProcess& process) override;
    bool IsEqual(NiObject* object) const override;
    const NiRTTI* GetRTTI() const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    bool IsBoolValueSupported() const override { return true; }
    bool InterpolatorIsCorrectType(NiInterpolator* interpolator) override;
    NiBlendBoolInterpolator(bool managerControlled, float weightThreshold, unsigned char arraySize);

    void LoadBinary(NiStream& kStream) override;
    void SaveBinary(NiStream& kStream) override;
    bool UpdateBool(float time, NiObjectNET* target, bool& value) override;
    bool StoreSingleValue(float fTime, NiObjectNET* pkInterpTarget, bool& bValue);
    bool BlendValues(float time, NiObjectNET* target, bool& value);

    unsigned char m_bBoolValue;
    unsigned char layoutPadding31[3];
};
