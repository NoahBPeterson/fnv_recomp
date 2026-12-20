#pragma once

#include "NiBSplineInterpolator.h"

// pdb: class NiBSplineFloatInterpolator, size 0x24, bases: NiBSplineInterpolator, 2 members
class NiBSplineFloatInterpolator : public NiBSplineInterpolator
{
  public:
    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    NiBSplineFloatInterpolator(NiBSplineData* data = nullptr, unsigned handle = 0xffff,
                               NiBSplineBasisData* basis = nullptr);

    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& cloning) override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* other) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    bool UpdateFloat(float time, NiObjectNET* target, float& value) override;
    bool IsFloatValueSupported() const override;
    unsigned short GetChannelCount() const override;
    unsigned int GetDimension(unsigned short channel) const override;
    unsigned int GetDegree(unsigned short channel) const override;
    bool GetChannelPosed(unsigned short channel) override;
    unsigned int GetChannelHandle(unsigned short channel) const override;
    void SetControlPointHandle(unsigned int handle, unsigned short channel) override;

    void CopyMembers(NiBSplineFloatInterpolator* dest, CloningProcess& cloning);

    float m_fFloatValue;
    unsigned int m_kFloatCPHandle;
};

#if defined(_M_IX86)
static_assert(sizeof(NiBSplineFloatInterpolator) == 0x24 &&
              offsetof(NiBSplineFloatInterpolator, m_fFloatValue) == 0x1c &&
              offsetof(NiBSplineFloatInterpolator, m_kFloatCPHandle) == 0x20,
              "NiBSplineFloatInterpolator Win32 layout");
#endif
