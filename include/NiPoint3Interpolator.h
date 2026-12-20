#pragma once

#include "NiKeyBasedInterpolator.h"
#include "NiPoint3.h"
#include "NiPointer.h"

class NiPosData;
class PositionKeyInterpolator;

// PC A49A30 allocates exactly 0x20 bytes. The unrelated 009C6C30 receiver is VATS.
class NiPoint3Interpolator : public NiKeyBasedInterpolator
{
  public:
    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();

    NiPoint3Interpolator(NiPosData* data = nullptr) throw();
    NiPoint3Interpolator(NiPoint3 value) throw();
    ~NiPoint3Interpolator() override;

    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess&) override;
    void CopyMembers(NiPoint3Interpolator* dest, CloningProcess& cloning);
    void LoadBinary(NiStream&) override;
    void LinkObject(NiStream&) override;
    bool RegisterStreamables(NiStream&) override;
    void SaveBinary(NiStream&) override;
    bool IsEqual(NiObject*) const override;
    void GetViewerStrings(NiViewerStringsArray*) override;
    bool UpdatePoint3(float, NiObjectNET*, NiPoint3&) override;
    bool IsPoint3ValueSupported() const override;
    void Collapse() override;
    void SetActiveTimeRange(float, float) override;
    NiInterpolator* CloneForTimeRange(float, float) override;

    unsigned short GetKeyChannelCount() const override;
    unsigned int GetColorKeyCount(unsigned short usChannel) const override;
    NiAnimationKey::KeyType GetKeyType(unsigned short usChannel) const override;
    NiAnimationKey::KeyContent GetKeyContent(unsigned short usChannel) const override;
    NiAnimationKey* GetChannelKeys(unsigned short usChannel) const override;
    unsigned char GetColorKeySize(unsigned short usChannel) const override;
    bool GetChannelPosed(unsigned short usChannel) const override;

    void SetPoseValue(NiPoint3 kPoseValue);
    void SetKeys(PositionKeyInterpolator* keys, unsigned count, NiAnimationKey::KeyType type);

    NiPoint3 m_kValue;
    NiPointer<NiPosData> m_spPosData;
    unsigned int m_uiLastKeyIndex;
};

static_assert(sizeof(void*) != 4 ||
              (sizeof(NiPoint3Interpolator) == 0x20 && offsetof(NiPoint3Interpolator, m_kValue) == 0x0c &&
               offsetof(NiPoint3Interpolator, m_spPosData) == 0x18 && offsetof(NiPoint3Interpolator, m_uiLastKeyIndex) == 0x1c),
              "NiPoint3Interpolator Win32 layout");
