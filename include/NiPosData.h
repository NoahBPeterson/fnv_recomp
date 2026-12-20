#pragma once

#include "NiObject.h"
#include "NiAnimationKey.h"
#include "NiColorInterpolator.h"
#include "NiPoint3.h"
#include <cstddef>

class PositionKeyInterpolator;

// pdb: class NiPosData, size 0x18, bases: NiObject, 4 members
class NiPosData : public NiObject
{
  public:
    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    ~NiPosData() override;
    const NiRTTI* GetRTTI() const override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* other) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;

    void GuaranteeKeysAtStartAndEnd(float start, float end);
    void GetSequenceData(float start, float end, NiPointer<NiPosData>& output);
    void SetKeys(PositionKeyInterpolator*, unsigned int, NiAnimationKey::KeyType);
    void ReplaceAnim(PositionKeyInterpolator*, unsigned int, NiAnimationKey::KeyType);
    static NiPoint3* ComputePositionAtTime(NiPoint3*, float, const NiPoint3*);
    static NiPoint3 ComputePositionAtTime(float, const NiPoint3&);

    unsigned int m_uiNumKeys = 0;
    PositionKeyInterpolator* m_pkKeys = nullptr; // src: XBOX_RETAIL_PDB +0xc (old: m_pKeyArray)
    NiAnimationKey::KeyType m_eType = NiAnimationKey::NOINTERP; // src: XBOX_RETAIL_PDB +0x10 (old: m_eRequestType)
    unsigned char m_ucKeySize = 0; // src: XBOX_RETAIL_PDB +0x14 (old: m_ucKeyDataSize)
    unsigned char m_padding15[3];

  private:
    static constexpr unsigned KeyRow = static_cast<unsigned>(NiAnimationKey::POSKEY) * NiAnimationKey::NUMKEYTYPES;
};

#if defined(_M_IX86)
static_assert(sizeof(NiPosData) == 0x18 && offsetof(NiPosData, m_uiNumKeys) == 0x08 &&
              offsetof(NiPosData, m_pkKeys) == 0x0c && offsetof(NiPosData, m_eType) == 0x10 &&
              offsetof(NiPosData, m_ucKeySize) == 0x14, "NiPosData Win32 layout");
#endif
