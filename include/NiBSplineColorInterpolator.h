#pragma once

#include "NiBSplineInterpolator.h"
#include "NiColorA.h"

// pdb: class NiBSplineColorInterpolator, size 0x34, bases: NiBSplineInterpolator, 3 members
class NiBSplineColorInterpolator : public NiBSplineInterpolator
{
public:
    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    NiBSplineColorInterpolator(NiBSplineData* data = nullptr, unsigned handle = 0xffff,
                               NiBSplineBasisData* basis = nullptr);

    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& cloning) override;
    void LoadBinary(NiStream& stream) override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* other) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    bool UpdateColorA(float time, NiObjectNET* target, NiColorA& value) override;
    bool IsColorAValueSupported() const override;
    unsigned short GetChannelCount() const override;
    unsigned int GetDimension(unsigned short channel) const override;
    unsigned int GetDegree(unsigned short channel) const override;
    bool GetChannelPosed(unsigned short channel) override;
    unsigned int GetChannelHandle(unsigned short channel) const override;
    void SetControlPointHandle(unsigned int handle, unsigned short channel) override;

    void CopyMembers(NiBSplineColorInterpolator* dest, CloningProcess& cloning);

    NiColorA m_kColorAValue; // src: XBOX_RETAIL_PDB +0x1c (old: m_kDiffuseColor)
    unsigned int m_kColorACPHandle;
    unsigned int m_kBasisHandle; // src: XBOX_RETAIL_PDB +0x30 (old: unk30)
};

#if defined(_M_IX86)
static_assert(sizeof(NiBSplineColorInterpolator) == 0x34 &&
              offsetof(NiBSplineColorInterpolator, m_kColorAValue) == 0x1c &&
              offsetof(NiBSplineColorInterpolator, m_kColorACPHandle) == 0x2c &&
              offsetof(NiBSplineColorInterpolator, m_kBasisHandle) == 0x30,
              "NiBSplineColorInterpolator Win32 layout");
#endif
