#pragma once

#include "NiBSplineInterpolator.h"
#include "NiPoint3.h"

// pdb: class NiBSplinePoint3Interpolator, size 0x2c, bases: NiBSplineInterpolator, 2 members
class NiBSplinePoint3Interpolator : public NiBSplineInterpolator
{
public:
    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    NiBSplinePoint3Interpolator(NiBSplineData* data = nullptr, unsigned handle = 0xffff,
                                NiBSplineBasisData* basis = nullptr);

    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& cloning) override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* other) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    bool UpdatePoint3(float time, NiObjectNET* target, NiPoint3& value) override;
    bool IsPoint3ValueSupported() const override;
    unsigned short GetChannelCount() const override;
    unsigned int GetDimension(unsigned short channel) const override;
    unsigned int GetDegree(unsigned short channel) const override;
    bool GetChannelPosed(unsigned short channel) override;
    unsigned int GetChannelHandle(unsigned short channel) const override;
    void SetControlPointHandle(unsigned int handle, unsigned short channel) override;

    void CopyMembers(NiBSplinePoint3Interpolator* dest, CloningProcess& cloning);

    NiPoint3 m_kPoint3Value;
    unsigned int m_kPoint3CPHandle;
};

#if defined(_M_IX86)
static_assert(sizeof(NiBSplinePoint3Interpolator) == 0x2c &&
              offsetof(NiBSplinePoint3Interpolator, m_kPoint3Value) == 0x1c &&
              offsetof(NiBSplinePoint3Interpolator, m_kPoint3CPHandle) == 0x28,
              "NiBSplinePoint3Interpolator Win32 layout");
#endif
