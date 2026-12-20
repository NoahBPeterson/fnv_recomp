#pragma once

#include "NiNode.h"
#include "BSFadeMultipliers.h"

class BSNiBoundArray;
class INISettingCollection;
template <class T> class SettingT;

// pdb: class BSFadeNode, size 0x110 (here 0xe4), bases: NiNode, 12 members
class BSFadeNode : public NiNode
{
  public:
    float fNearDistSqr;
    float fFarDistSqr;
    float fLastFade;
    float fCurrentFade;
    float fBoundRadius;
    float fTimeSinceUpdate;
    int eMultType;
    int iFrameCounter;
    void* pUserData;
    BSNiBoundArray* pBoundArray;
    unsigned char ParentRoomList[8];
    unsigned char ParentPortalList[8];

    BSFadeNode();
    BSFadeNode(const char* name);
    BSFadeNode(const char* name, void* rectangle);
    ~BSFadeNode();
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    void UpdateDownwardPass(NiUpdateData& data, unsigned flags) override;
    void UpdateSelectedChildren(NiUpdateData& data, unsigned flags);

    static NiObject* __cdecl CreateObject();
    static void InitializeMultiBounds();
    static SettingT<INISettingCollection> ms_kMinimumFadeDistanceSetting;
    static NiPointer<NiAlphaProperty> ms_pAlphaProperty;
    static NiFixedString* ms_pFadeNodeAnimationName;

    void __thiscall _Call_a5d3a0();
    void SetRange(float, float);
    void* GetLODMultType();
    LOD_MULT_TYPE GetLODMultType() const;
    void SetTaskFlag(bool culled);
    void SetFadeMode(int);
    void IncRefCount();
    void DecRefCount();
    bool IsVisible();

    void SetIgnoreFade(bool enabled);
    using NiNode::NiAVObject_SetTranslate;
    void NiAVObject_SetTranslate(const NiPoint3& position);
    void NiAVObject_Update(UpdData* data);
    void* FUN_0043b1b0();
    void FUN_004381b0();
    bool NiNode_QNotVisible() const;
    unsigned int QUserData();
    int FUN_004b9900(int flags);
    void* FUN_00a4bcf0(unsigned int a, unsigned int b, unsigned int c);
    void FUN_00c31af0();
    BSFadeNode* NiParticleSystem_00c1b5c0();
    void* FUN_00a94ce0();
    void* FUN_00c32d80();
    void FUN_00a744a0();
    void* FUN_00a981d0();
    void* FUN_00a2eed0();
};
