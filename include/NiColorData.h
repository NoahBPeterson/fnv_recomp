#pragma once

#include "NiObject.h"
#include "NiPosData.h"
#include "NiRTTI.h"
#include <cstddef>

class ColorAnimationKey;

// pdb: class NiColorData, size 0x18, bases: NiObject, 4 members
class NiColorData : public NiObject
{
  public:
    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    NiColorData();
    ~NiColorData() override;
    const NiRTTI* GetRTTI() const override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* other) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;

    void ReplaceAnim(ColorAnimationKey* keys, unsigned count, NiAnimationKey::KeyType type);
    void GuaranteeKeysAtStartAndEnd(float start, float end);
    void GetSequenceData(float start, float end, NiPointer<NiColorData>& output);

    unsigned int m_uiNumKeys;
    ColorAnimationKey* m_pkKeys; // src: XBOX_RETAIL_PDB +0xc (old: m_pKeyArray)
    NiAnimationKey::KeyType m_eType; // src: XBOX_RETAIL_PDB +0x10 (old: m_eRequestType)
    unsigned char m_ucKeySize; // src: XBOX_RETAIL_PDB +0x14 (old: m_ucKeyDataSize)
    unsigned char m_aucPad[3];

  private:
    static constexpr unsigned KeyRow = static_cast<unsigned>(NiAnimationKey::COLORKEY) * NiAnimationKey::NUMKEYTYPES;
};

#if defined(_M_IX86)
static_assert(sizeof(NiColorData) == 0x18 && offsetof(NiColorData, m_uiNumKeys) == 0x08 &&
              offsetof(NiColorData, m_pkKeys) == 0x0c && offsetof(NiColorData, m_eType) == 0x10 &&
              offsetof(NiColorData, m_ucKeySize) == 0x14, "NiColorData Win32 layout");
#endif
