#pragma once

#include "NiKeyBasedInterpolator.h"
#include "NiAVObject.h"
#include "NiColorA.h"
#include "NiPointer.h"
#include <cstddef>

class NiColorData;
class ColorAnimationKey;

#include "NiAnimationKey.h"

// pdb: class NiColorInterpolator, size 0x24, bases: NiKeyBasedInterpolator, 3 members
class NiColorInterpolator : public NiKeyBasedInterpolator
{
  public:
    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();

    NiColorInterpolator(NiColorData* data = nullptr) throw();
    NiColorInterpolator(NiColorA value) throw();
    ~NiColorInterpolator() override;
    NiColorInterpolator& operator=(const NiColorInterpolator&);

    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess&) override;
    void CopyMembers(NiColorInterpolator* dest, CloningProcess& cloning);
    void LoadBinary(NiStream&) override;
    void LinkObject(NiStream&) override;
    bool RegisterStreamables(NiStream&) override;
    void SaveBinary(NiStream&) override;
    bool IsEqual(NiObject*) const override;
    void GetViewerStrings(NiViewerStringsArray*) override;
    bool UpdateColorA(float, NiObjectNET*, NiColorA&) override;
    bool IsColorAValueSupported() const override;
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

    NiColorData* GetColorData() const;
    void SetColorData(NiColorData*);
    void SetColorValue(NiColorA);
    void ReplaceKeys(ColorAnimationKey*, unsigned int, NiAnimationKey::KeyType);

    NiColorA m_kColorValue;
    NiPointer<NiColorData> m_spColorData;
    unsigned int m_uiLastIdx; // src: XBOX_RETAIL_PDB +0x20 (old: m_uiLastKeyIndex)
};

#if defined(_M_IX86)
static_assert(sizeof(NiColorInterpolator) == 0x24 && offsetof(NiColorInterpolator, m_kColorValue) == 0x0c &&
              offsetof(NiColorInterpolator, m_spColorData) == 0x1c && offsetof(NiColorInterpolator, m_uiLastIdx) == 0x20,
              "NiColorInterpolator Win32 layout");
#endif
