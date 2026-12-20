#pragma once

#include "NiDynamicEffect.h"
#include "NiColor.h"
#include "StrArr.h"

// pdb: class NiLight, size 0x120 (here 0xf0), bases: NiDynamicEffect, 5 members
class NiLight : public NiDynamicEffect
{
  public:
    NiLight();
    virtual ~NiLight();
    bool RegisterStreamables(NiStream& stream) override;
    virtual const NiRTTI* GetRTTI() const;
    virtual void LoadBinary(NiStream& stream);
    virtual void LinkObject(NiStream& stream);
    virtual void SaveBinary(NiStream& stream);
    virtual bool IsEqual(NiObject* object) const;

    void GetViewerStrings(NiViewerStringsArray* strings) override;

    void IncRefCount();
    void DecRefCount();
    void CopyMemberData(NiLight* light, CloningProcess& process);

    float m_fDimmer;
    NiColor m_kAmb;
    NiColor m_kDiff;
    NiColor m_kSpec;
    void* m_pMaterialData;
};

#if defined(_M_IX86)
static_assert(sizeof(NiLight) == 0xf0 && offsetof(NiLight, m_fDimmer) == 0xc4 &&
              offsetof(NiLight, m_pMaterialData) == 0xec, "PC light layout");
#endif
