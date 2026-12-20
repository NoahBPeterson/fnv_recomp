#pragma once

#include "NiBSplineColorInterpolator.h"
#include <cstddef>

// pdb: class NiBSplineCompColorInterpolator, size 0x3c, bases: NiBSplineColorInterpolator, 1 members
class NiBSplineCompColorInterpolator : public NiBSplineColorInterpolator
{
public:
    NiBSplineCompColorInterpolator();

    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& cloning) override;
    void LoadBinary(NiStream& stream) override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* other) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    bool UpdateColorA(float time, NiObjectNET* target, NiColorA& value) override;
    bool IsCompressed() const override;

    float m_afCompScalars[2]; // src: XBOX_RETAIL_PDB +0x34 (offset, half-range)
};

#if defined(_M_IX86)
static_assert(sizeof(NiBSplineCompColorInterpolator) == 0x3c &&
              offsetof(NiBSplineCompColorInterpolator, m_afCompScalars) == 0x34,
              "NiBSplineCompColorInterpolator Win32 layout");
#endif
