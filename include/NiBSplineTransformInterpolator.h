#pragma once

#include "NiBSplineInterpolator.h"
#include "NiQuatTransform.h"

// pdb: class NiBSplineTransformInterpolator, size 0x48, bases: NiBSplineInterpolator, 4 members
class NiBSplineTransformInterpolator : public NiBSplineInterpolator
{
public:
    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    NiBSplineTransformInterpolator(NiBSplineData* data = nullptr, unsigned trans = 0xffff,
        unsigned rot = 0xffff, unsigned scale = 0xffff, NiBSplineBasisData* basis = nullptr);

    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& cloning) override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* other) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    bool UpdateTransform(float time, NiObjectNET* target, NiQuatTransform& value) override;
    bool IsTransformValueSupported() const override;
    unsigned short GetChannelCount() const override;
    unsigned int GetDimension(unsigned short channel) const override;
    unsigned int GetDegree(unsigned short channel) const override;
    bool GetChannelPosed(unsigned short channel) override;
    unsigned int GetChannelHandle(unsigned short channel) const override;
    void SetControlPointHandle(unsigned int handle, unsigned short channel) override;

    void CopyMembers(NiBSplineTransformInterpolator* dest, CloningProcess& cloning);

    void CopyUnknownFields(NiBSplineTransformInterpolator* interpolator, CloningProcess& cloning);

    NiQuatTransform m_kTransformValue; // src: XBOX_RETAIL_PDB +0x1c (old: m_kDefaultTransform)
    unsigned int m_kTransCPHandle;
    unsigned int m_kRotCPHandle;
    unsigned int m_kScaleCPHandle;
};

#if defined(_M_IX86)
static_assert(sizeof(NiBSplineTransformInterpolator) == 0x48 &&
              offsetof(NiBSplineTransformInterpolator, m_kTransformValue) == 0x1c &&
              offsetof(NiBSplineTransformInterpolator, m_kTransCPHandle) == 0x3c &&
              offsetof(NiBSplineTransformInterpolator, m_kRotCPHandle) == 0x40 &&
              offsetof(NiBSplineTransformInterpolator, m_kScaleCPHandle) == 0x44, "Win32 spline transform");
#endif
