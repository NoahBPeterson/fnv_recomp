#pragma once

#include "NiBSplineFloatInterpolator.h"
#include <cstddef>

// pdb: class NiBSplineCompFloatInterpolator, size 0x2c, bases: NiBSplineFloatInterpolator, 1 members
class NiBSplineCompFloatInterpolator : public NiBSplineFloatInterpolator
{
  public:
    NiBSplineCompFloatInterpolator();

    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& cloning) override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* other) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    bool UpdateFloat(float time, NiObjectNET* target, float& value) override;
    bool IsCompressed() const override;

    float m_afCompScalars[2]; // src: XBOX_RETAIL_PDB +0x24 (old: m_afOffsetAndHalfRange)
};

#if defined(_M_IX86)
static_assert(sizeof(NiBSplineCompFloatInterpolator) == 0x2c &&
              offsetof(NiBSplineCompFloatInterpolator, m_afCompScalars) == 0x24,
              "NiBSplineCompFloatInterpolator Win32 layout");
#endif
