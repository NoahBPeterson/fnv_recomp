#pragma once

#include "NiAVObject.h"
#include "NiColor.h"
#include "StrArr.h"

#include "NiTPointerList.h"

// pdb: class NiDynamicEffect, size 0xf0 (here 0xc4), bases: NiAVObject, 7 members
class NiDynamicEffect : public NiAVObject
{
  public:
    NiDynamicEffect();
    virtual ~NiDynamicEffect();
    const NiRTTI* GetRTTI() const override;
    bool RegisterStreamables(NiStream& stream) override;
    void DetachAllUnaffectedNodes();
    void CopyMemberData(NiDynamicEffect* dest, CloningProcess& process);
    virtual void LoadBinary(NiStream& kStream);
    virtual void LinkObject(NiStream& kStream);
    virtual void SaveBinary(NiStream& kStream);
    virtual bool IsEqual(NiObject* pkObject) const;

    void GetViewerStrings(NiViewerStringsArray* strings) override;

    void IncRevisionID();
    void SetEffectColor(const NiColor& color);
    using NiAVObject::SetEffectColor;

    bool switchState;
    unsigned char effectType;
    long iIndex;
    unsigned long pushCount;
    unsigned long revID;
    NiTPointerList<NiNode*> shadowGenerator;
    NiTPointerList<NiNode*> unaffectedNodes;
};

#if defined(_M_IX86)
static_assert(sizeof(NiDynamicEffect) == 0xc4 && offsetof(NiDynamicEffect, switchState) == 0x9c &&
              offsetof(NiDynamicEffect, iIndex) == 0xa0 && offsetof(NiDynamicEffect, unaffectedNodes) == 0xb8,
              "PC dynamic effect layout");
#endif
