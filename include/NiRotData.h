#pragma once

#include "NiObject.h"
#include "NiAnimationKey.h"
#include <cstddef>

class TimedRotationKey;

// pdb: class NiRotData, size 0x18, bases: NiObject, 4 members
class NiRotData : public NiObject
{
  public:
    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    ~NiRotData() override;
    const NiRTTI* GetRTTI() const override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* other) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;

    void SetKeys(TimedRotationKey* pkKeys, unsigned int uiNumKeys, NiAnimationKey::KeyType eType);
    void GuaranteeKeysAtStartAndEnd(float fStartTime, float fEndTime);
    void GetSequenceData(float start, float end, NiPointer<NiRotData>& output);
    TimedRotationKey* ComputePositionAtTime(unsigned int& uiNumKeys, int& eType, unsigned char& ucSize) const;

    unsigned int m_uiNumKeys = 0;
    TimedRotationKey* m_pkKeys = nullptr; // src: XBOX_RETAIL_PDB +0xc (old: m_pKeyArray)
    NiAnimationKey::KeyType m_eType = NiAnimationKey::NOINTERP; // src: XBOX_RETAIL_PDB +0x10 (old: m_eRequestType)
    unsigned char m_ucKeySize = 0; // src: XBOX_RETAIL_PDB +0x14 (old: m_ucKeyDataSize)

  private:
    static constexpr unsigned KeyRow = static_cast<unsigned>(NiAnimationKey::ROTKEY) * NiAnimationKey::NUMKEYTYPES;
};

#if defined(_M_IX86)
static_assert(sizeof(NiRotData) == 0x18 && offsetof(NiRotData, m_uiNumKeys) == 0x08 &&
              offsetof(NiRotData, m_pkKeys) == 0x0c && offsetof(NiRotData, m_eType) == 0x10 &&
              offsetof(NiRotData, m_ucKeySize) == 0x14, "NiRotData Win32 layout");
#endif
