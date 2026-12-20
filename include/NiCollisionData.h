#pragma once

#include "NiCollisionObject.h"
#include "NiOBBContact.h"
class NiOBBRoot;
#include "NiBoundingVolume.h"
#include "NiPoint3.h"

// pdb: class NiCollisionData, size 0x50, bases: NiCollisionObject, 16 members
class NiCollisionData : public NiCollisionObject
{
  public:
    NiCollisionData();
    ~NiCollisionData() override;
    static const NiRTTI ms_RTTI;
    static NiObject* CreateObject();
    static bool ms_bUpdateWorldVelocity;

    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& arCloning) override;
    void LoadBinary(NiStream& arStream) override;
    void LinkObject(NiStream& arStream) override;
    bool RegisterStreamables(NiStream& arStream) override;
    void SaveBinary(NiStream& arStream) override;
    bool IsEqual(NiObject* pkObject) const override;
    void GetViewerStrings(NiViewerStringsArray* apStrings) override;
    void AddViewerStrings(NiViewerStringsArray* apStrings) override;
    void SetSceneObject(NiAVObject*) override;
    void Unk_24(NiUpdateData&) override;
    void Unk25() override {} // PC slot 37: 00a29680, ret
    void Initialize(void* data) override;
    void UpdateCollideState(unsigned version, unsigned userVersion) override;
    virtual NiPoint3 GetVelocity();

    void SetModelSpaceABV(NiBoundingVolume* pkBV);
    void CreateTriData(int);
    void CloneCollisionData(NiCollisionData* pkDest, CloningProcess& kCloning);
    void* DestroyIfFlagged(unsigned int);
    void CreateWorldVertices();
    void UpdateWorldVertices();

    NiPoint3 m_kLocalVelocity;
    NiPoint3 m_kWorldVelocity;
    int m_ePropagationMode;
    int m_eCollisionMode;
    NiBoundingVolume* m_pkModelABV;
    NiBoundingVolume* m_pkWorldABV; // src: XBOX_RETAIL_PDB +0x30 (old: unk30)
    NiOBBRoot* m_pkOBBRoot;
    NiOBBCollideCallback m_pfnCollideCallback;
    void* m_pvCollideCallbackData;
    NiPoint3* m_pkWorldVertex; // src: XBOX_RETAIL_PDB +0x40 (old: m_pWorldVertices)
    void* m_pkWorldNormal; // src: XBOX_RETAIL_PDB +0x44 (old: unk44)
    unsigned char m_bWorldVerticesNeedUpdate; // src: XBOX_RETAIL_PDB +0x48 (old: unk48)
    unsigned char m_bWorldNormalsNeedUpdate; // src: XBOX_RETAIL_PDB +0x49 (old: unk49)
    unsigned short m_usNumVertices; // src: XBOX_RETAIL_PDB +0x4a (old: unk4A)
    unsigned short m_usNumTriangles; // src: XBOX_RETAIL_PDB +0x4c (old: unk4C)
    unsigned char m_bAuxCallbacks; // src: XBOX_RETAIL_PDB +0x4e (old: unk4E)
    unsigned char unk4F;
};

#if !defined(_WIN64)
static_assert(sizeof(NiCollisionData) == 0x50 && offsetof(NiCollisionData, m_ePropagationMode) == 0x24 &&
              offsetof(NiCollisionData, m_eCollisionMode) == 0x28 && offsetof(NiCollisionData, m_pkModelABV) == 0x2c &&
              offsetof(NiCollisionData, m_pkOBBRoot) == 0x34 && offsetof(NiCollisionData, m_pfnCollideCallback) == 0x38 &&
              offsetof(NiCollisionData, m_pkWorldVertex) == 0x40 && offsetof(NiCollisionData, m_bAuxCallbacks) == 0x4e,
              "PC collision data layout");
#endif
