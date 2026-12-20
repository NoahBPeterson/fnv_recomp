#pragma once

#include "NiObject.h"
#include "NiAVObject.h"
#include "NiPointer.h"

class NiSkinData;
class NiSkinPartition;

// PC: 0x34, including the renderer cache after the non-owning bone links.
class NiSkinInstance : public NiObject
{
  public:
    NiSkinInstance() throw();
    virtual ~NiSkinInstance();
    virtual const NiRTTI* GetRTTI() const;
    NiObject* MakeClone(CloningProcess& arCloning) override;
    virtual void LoadBinary(NiStream& kStream);
    virtual void LinkObject(NiStream& kStream);
    virtual bool RegisterStreamables(NiStream& arStream);
    virtual void SaveBinary(NiStream& arStream);
    virtual bool IsEqual(NiObject* apObject) const;
    virtual void GetViewerStrings(NiViewerStringsArray* pkStrings);
    virtual void PostLinkObject(NiStream& kStream);
    void UpdateModelBound(NiBound& result) const;

    bool NeedClone(CloningProcess& cloning) const;
    void CopyMemberData(NiSkinInstance* dest, CloningProcess& cloning);
    void RemapBones(NiSkinInstance* dest, CloningProcess& cloning) const;

    NiSkinData* GetSkinData();
    NiObject* const* GetBones() const;
    NiSkinPartition* GetSkinPartition();
    void SetSkinPartition(NiSkinPartition* partition);
    void SetRootParent(NiAVObject* root);
    void SetBone(unsigned int index, NiAVObject* bone);
    void __thiscall EnsureSkinPartition(NiGeometry* geometry);

    static const NiRTTI ms_kRTTI;

    NiPointer<NiObject> m_pSkinData;
    NiPointer<NiObject> m_pkSkinMeshPartition;
    NiObject* m_pRootParent;
    NiObject** m_ppBones;

    // DX9 skinning cache (00e6fe30). +2c is not set by the PC factory.
    int m_iFrameID;
    unsigned int m_uiCachedBones;
    unsigned int m_uiRegisterRows;
    unsigned int m_uiBoneMatrixBytes;
    void* m_pBoneMatrices;
    unsigned int unk2C;
    unsigned int unk30;
};

NiObject* NiSkinInstance_CreateObject();
