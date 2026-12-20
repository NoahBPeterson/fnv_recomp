#pragma once

#include "NiInterpolator.h"
#include "NiAVObject.h"
#include "NiBSplineData.h"
#include "NiBSplineBasisData.h"
#include <cstddef>

// pdb: class NiBSplineInterpolator, size 0x1c, bases: NiInterpolator, 4 members
class NiBSplineInterpolator : public NiInterpolator
{
  public:
    static const NiRTTI ms_RTTI;
    NiBSplineInterpolator(NiBSplineData* data = nullptr, NiBSplineBasisData* basis = nullptr);
    ~NiBSplineInterpolator() override;
    NiBSplineInterpolator& operator=(const NiBSplineInterpolator&);

    const NiRTTI* GetRTTI() const override;
    void LoadBinary(NiStream& stream) override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    void GetInterpolatorTimeRange(float& beginTime, float& endTime) const override;
    NiInterpolator* CloneForTimeRange(float startTime, float endTime) override;

    // PC 0109AE8C, slots 55-63. Six channel operations are pure virtual.
    virtual unsigned short GetChannelCount() const = 0;
    virtual unsigned int vf56(unsigned short channel);
    virtual unsigned int GetDimension(unsigned short channel) const = 0;
    virtual unsigned int GetDegree(unsigned short channel) const = 0;
    virtual bool GetChannelPosed(unsigned short channel) = 0;
    virtual bool IsCompressed() const;
    virtual unsigned int vf61(unsigned short channel);
    virtual unsigned int GetChannelHandle(unsigned short channel) const = 0;
    virtual void SetControlPointHandle(unsigned int handle, unsigned short channel) = 0;

    void CopyMembers(NiBSplineInterpolator* dest, CloningProcess& cloning);

    float m_fStartTime;
    float m_fEndTime;
    NiPointer<NiBSplineData> m_spData; // src: XBOX_RETAIL_PDB +0x14 (old: m_spTransformData)
    NiPointer<NiBSplineBasisData> m_spBasisData; // src: XBOX_RETAIL_PDB +0x18 (old: m_spSplineBasisData)
};

#if defined(_M_IX86)
static_assert(sizeof(NiBSplineInterpolator) == 0x1c &&
              offsetof(NiBSplineInterpolator, m_fStartTime) == 0x0c &&
              offsetof(NiBSplineInterpolator, m_fEndTime) == 0x10 &&
              offsetof(NiBSplineInterpolator, m_spData) == 0x14 &&
              offsetof(NiBSplineInterpolator, m_spBasisData) == 0x18, "NiBSplineInterpolator Win32 layout");
#endif
