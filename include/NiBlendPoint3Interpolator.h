#pragma once

#include "NiBlendInterpolator.h"
#include "NiPoint3.h"

// pdb: class NiBlendPoint3Interpolator, size 0x40, bases: NiBlendInterpolator, 2 members
class NiBlendPoint3Interpolator : public NiBlendInterpolator
{
  public:
    NiBlendPoint3Interpolator(bool managerControlled, float weightThreshold, unsigned char arraySize);
    ~NiBlendPoint3Interpolator() override;
    static NiObject* __cdecl CreateObject();

    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& cloning) override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& kStream) override;
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    bool UpdatePoint3(float time, NiObjectNET* target, NiPoint3& value) override;
    bool IsPoint3ValueSupported() const override { return true; }
    bool InterpolatorIsCorrectType(NiInterpolator* interpolator) override;

    bool StoreSingleValue(float time, NiObjectNET* target, NiPoint3& value);
    bool BlendValues(float time, NiObjectNET* target, NiPoint3& value);
    NiBlendPoint3Interpolator& operator=(const NiBlendPoint3Interpolator& other);

    NiPoint3 m_kPoint3Value;
    unsigned char m_bValidValue; // PC +0x3c: cloned verbatim, omitted from the stream.
};
