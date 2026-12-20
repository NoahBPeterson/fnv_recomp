#pragma once

#include "NiBlendInterpolator.h"
#include "NiQuaternion.h"

// pdb: class NiBlendQuaternionInterpolator, size 0x40, bases: NiBlendInterpolator, 1 member
class NiBlendQuaternionInterpolator : public NiBlendInterpolator
{
public:
    NiBlendQuaternionInterpolator(bool managerControlled = false, float weightThreshold = 0.f,
                                  unsigned char arraySize = 0);
    static NiObject* __cdecl CreateObject();

    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& cloning) override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    bool UpdateQuaternion(float time, NiObjectNET* target, NiQuaternion& value) override;
    bool IsQuaternionValueSupported() const override { return true; }
    bool InterpolatorIsCorrectType(NiInterpolator* interpolator) override;

    bool UpdateSingle(float time, NiObjectNET* target, NiQuaternion& value);
    bool BlendValues(float time, NiObjectNET* target, NiQuaternion& value);

    NiQuaternion m_kQuaternionValue;
};
