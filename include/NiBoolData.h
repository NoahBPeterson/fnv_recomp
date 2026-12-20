#pragma once

#include "NiObject.h"
#include "NiAnimationKey.h"
#include <cstddef>

class BooleanKey;

// pdb: class NiBoolData, size 0x18, bases: NiObject, 4 members
class NiBoolData : public NiObject
{
  public:
    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    ~NiBoolData() override;
    const NiRTTI* GetRTTI() const override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* other) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;

    void ReplaceAnim(BooleanKey* keys, unsigned count, NiAnimationKey::KeyType type);
    void GuaranteeKeysAtStartAndEnd(float start, float end);
    void GetSequenceData(float start, float end, NiPointer<NiBoolData>& output);

    unsigned m_uiNumKeys = 0;
    BooleanKey* m_pkKeys = nullptr;
    NiAnimationKey::KeyType m_eType = NiAnimationKey::NOINTERP;
    unsigned char m_ucKeySize = 0;
};

#if defined(_M_IX86)
static_assert(sizeof(NiBoolData) == 0x18 && offsetof(NiBoolData, m_uiNumKeys) == 0x08 &&
              offsetof(NiBoolData, m_pkKeys) == 0x0c && offsetof(NiBoolData, m_eType) == 0x10 &&
              offsetof(NiBoolData, m_ucKeySize) == 0x14, "NiBoolData Win32 layout");
#endif
