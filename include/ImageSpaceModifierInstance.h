#pragma once

#include "NiObject.h"
#include "NiAVObject.h"

class ImageSpaceModifierInstanceForm;

// pdb: class ImageSpaceModifierInstance, size 0x1c, bases: NiObject, 5 members
class ImageSpaceModifierInstance : public NiObject
{
  public:
    ImageSpaceModifierInstance(float, float, NiAVObject*);
    virtual ~ImageSpaceModifierInstance();

    // Slots 0 through 34 are inherited from NiObject.
    // Win32 slots 35-37: false on the base, pure Apply, null except on a form.
    virtual bool IsExpired() { return false; }
    virtual void Apply() = 0;
    virtual ImageSpaceModifierInstanceForm* GetInstanceForm() { return nullptr; }
    virtual void PrintInfo(char* apBuffer) = 0;

    static float GetTime();
    bool IsFlagSet();
    void __thiscall PlayerCharacter_StopVatsImageSpace();

    bool bIsWeather; // src: XBOX_RETAIL_PDB +0x8 (old: m_bHasBeenApplied)
    unsigned char layoutPadding9[3];
    float fStrength; // src: XBOX_RETAIL_PDB +0xc (old: fWaterLevelItem)
    NiPointer<NiAVObject> spTarget; // src: XBOX_RETAIL_PDB +0x10 (old: m_spTargetObject)
    float fStartTime; // src: XBOX_RETAIL_PDB +0x14 (old: m_fStartTime)
    unsigned int iFlags;
};
