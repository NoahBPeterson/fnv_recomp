#pragma once

#include "NiInterpolator.h"
#include "NiFixedString.h"
#include "NiQuatTransform.h"

class NiAVObjectPalette;

// PC 011F49E0: a default-constructed fixed string, distinct from its null handle.
extern NiFixedString DAT_011f49e0;

// pdb: class NiLookAtInterpolator, size 0x44, bases: NiInterpolator, 5 members
class NiLookAtInterpolator : public NiInterpolator
{
  public:
    static const NiRTTI ms_RTTI;
    static NiObject* __cdecl CreateObject();
    NiLookAtInterpolator(unsigned int pkLookAt, unsigned int eAxis, bool bFlip);
    virtual ~NiLookAtInterpolator();

    virtual const NiRTTI* GetRTTI() const;
    virtual NiObject* MakeClone(CloningProcess& arCloning);
    virtual void LoadBinary(NiStream& arStream);
    virtual bool RegisterStreamables(NiStream& arStream);
    virtual void SaveBinary(NiStream& kStream);
    virtual bool IsEqual(NiObject* apObject) const;
    virtual void GetViewerStrings(NiViewerStringsArray* pkStrings);
    virtual void ProcessClone(CloningProcess& arCloning);
    virtual bool UpdateTransform(float fTime, NiObjectNET* pkInterpTarget, NiQuatTransform& kValue);
    virtual bool IsTransformValueSupported() const;
    virtual void Collapse();
    virtual void GetInterpolatorTimeRange(float& arBeginKeyTime, float& arEndKeyTime) const;
    virtual void SetActiveTimeRange(float fStartTime, float fEndTime);
    virtual NiInterpolator* CloneForTimeRange(float fStartTime, float fEndTime);
    bool ResolveTargetObject(NiAVObjectPalette* pkPalette) override;
    bool SetUpDependencies() override;
    bool AlwaysUpdate() const override;

    void __thiscall CopyMembers_00a4c4b0(NiLookAtInterpolator* pkDest, CloningProcess& kCloning);
    void SetLookAtName(const NiFixedString& kName);
    void SetTranslateInterpolator(NiInterpolator* value);
    void SetRollInterpolator(NiInterpolator* value);
    void SetScaleInterpolator(NiInterpolator* value);

    unsigned short m_uFlags; // src: XBOX_RETAIL_PDB +0xc (old: m_usFlags)
    unsigned short unk0E;
    NiAVObject* m_pkLookAt;
    NiFixedString m_kLookAtName; // src: XBOX_RETAIL_PDB +0x14 (old: m_kTargetNodeName)
    NiQuatTransform m_kTransformValue; // src: XBOX_RETAIL_PDB +0x18 (old: m_kTransform)
    NiInterpolator* m_aspInterpolators[3]; // src: XBOX_RETAIL_PDB +0x38 (old: m_pItems)
};
