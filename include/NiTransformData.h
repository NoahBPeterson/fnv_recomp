#pragma once

#include "NiObject.h"
#include "NiPosData.h"

class TimedRotationKey;
class PositionKeyInterpolator;
class TimedAnimationKey;

// pdb: class NiTransformData, size 0x2c, bases: NiObject, 12 members
class NiTransformData : public NiObject
{
  public:
    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    ~NiTransformData() override;
    const NiRTTI* GetRTTI() const override;
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    void GuaranteeKeysAtStartAndEnd(float start, float end);
    void GetSequenceData(float start, float end, NiPointer<NiTransformData>& output);

    unsigned short m_usNumRotKeys = 0;
    unsigned short m_usNumPosKeys = 0;
    unsigned short m_usNumScaleKeys = 0;
    unsigned char layoutPaddingE[2];
    NiAnimationKey::KeyType m_eRotationKeyType = NiAnimationKey::NOINTERP;
    NiAnimationKey::KeyType m_ePosType = NiAnimationKey::NOINTERP; // src: XBOX_RETAIL_PDB +0x14 (old: m_ePositionKeyType)
    NiAnimationKey::KeyType m_eScaleType = NiAnimationKey::NOINTERP; // src: XBOX_RETAIL_PDB +0x18 (old: m_eScaleKeyType)
    unsigned char m_ucRotSize = 0; // src: XBOX_RETAIL_PDB +0x1c (old: m_ucRotationKeySize)
    unsigned char m_ucPosSize = 0; // src: XBOX_RETAIL_PDB +0x1d (old: m_ucPositionKeySize)
    unsigned char m_ucScaleSize = 0; // src: XBOX_RETAIL_PDB +0x1e (old: m_ucScaleKeySize)
    unsigned char layoutPadding1F[1];
    TimedRotationKey* m_pkRotationKeys = nullptr;
    PositionKeyInterpolator* m_pkPositionKeys = nullptr;
    TimedAnimationKey* m_pkScaleKeyArray = nullptr;

    TimedRotationKey* GetRotAnim(unsigned int&, NiAnimationKey::KeyType&, unsigned char&) const;
    // Assign storage without destroying the old keys. The converter transfers them to another track.
    void SetPositionKeyStorage(PositionKeyInterpolator*, unsigned int, NiAnimationKey::KeyType);
    void SetScaleKeyStorage(TimedAnimationKey*, unsigned int, NiAnimationKey::KeyType);

    void ReplaceRotAnim(TimedRotationKey*, unsigned int, NiAnimationKey::KeyType);
    void ReplacePosAnim(PositionKeyInterpolator*, unsigned int, NiAnimationKey::KeyType);
    void ReplaceScaleAnim(TimedAnimationKey*, unsigned int, NiAnimationKey::KeyType);

  private:
    static constexpr unsigned RotRow = NiAnimationKey::ROTKEY * NiAnimationKey::NUMKEYTYPES;
    static constexpr unsigned PosRow = NiAnimationKey::POSKEY * NiAnimationKey::NUMKEYTYPES;
    static constexpr unsigned ScaleRow = NiAnimationKey::FLOATKEY * NiAnimationKey::NUMKEYTYPES;
};
