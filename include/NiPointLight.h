#pragma once

#include <stddef.h>
#include "NiLight.h"
#include "NiPoint3.h"

// pdb: class NiPointLight, size 0x130 (here 0xfc), bases: NiLight, 3 members
class NiPointLight : public NiLight
{
  public:
    NiPointLight();
    static NiObject* __cdecl CreateObject();
    void CopyMemberData(NiPointLight* dest, CloningProcess& process);
    virtual const NiRTTI* GetRTTI() const;
    virtual NiObject* MakeClone(CloningProcess& process);
    virtual void LoadBinary(NiStream& stream);
    virtual void SaveBinary(NiStream& stream);
    virtual bool IsEqual(NiObject* object) const;
    virtual void GetViewerStrings(NiViewerStringsArray* pStrings);
    virtual void UpdateWorldData(NiUpdateData& update);


    void SetEffectColor(const NiPoint3& color);
    using NiLight::SetEffectColor;
    void SetConstantAttenuation(float value);
    void SetLinearAttenuation(float value);
    void SetQuadraticAttenuation(float value);
    void SetDimmer(float fDimmer);
    void SetSpecularColor(const NiPoint3& color);
    void IncRevisionID();

    void FUN_0050c630(float value);
    void FUN_0050c660(float value);
    void FUN_0050c690(float value);
    void NiLight_SetDimmer(float fDimmer);
    void FUN_0050dd50(const NiPoint3& color);
    void FUN_004bc2c0();

    float m_fAtten0;
    float m_fAtten1;
    float m_fAtten2;
};

#if defined(_M_IX86)
static_assert(sizeof(NiPointLight) == 0xfc && offsetof(NiPointLight, m_fAtten0) == 0xf0 &&
              offsetof(NiPointLight, m_fAtten1) == 0xf4 && offsetof(NiPointLight, m_fAtten2) == 0xf8,
              "PC point-light attenuation layout");
#endif
