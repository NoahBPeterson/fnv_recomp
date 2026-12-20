#pragma once

#include "NiBSplinePoint3Interpolator.h"
#include <cstddef>

// pdb: class NiBSplineCompPoint3Interpolator, size 0x34, bases: NiBSplinePoint3Interpolator, 1 members
class NiBSplineCompPoint3Interpolator : public NiBSplinePoint3Interpolator
{
public:
    NiBSplineCompPoint3Interpolator();

    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& cloning) override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* other) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    bool UpdatePoint3(float time, NiObjectNET* target, NiPoint3& value) override;
    bool IsCompressed() const override;

    float m_afCompScalars[2]; // src: XBOX_RETAIL_PDB +0x2c (offset, half-range)
};

#if defined(_M_IX86)
static_assert(sizeof(NiBSplineCompPoint3Interpolator) == 0x34 &&
              offsetof(NiBSplineCompPoint3Interpolator, m_afCompScalars) == 0x2c,
              "NiBSplineCompPoint3Interpolator Win32 layout");
#endif
