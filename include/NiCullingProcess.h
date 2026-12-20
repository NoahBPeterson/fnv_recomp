#pragma once

#include "NiCamera.h"

class NiGeometry;
class NiNodeX;
class NiVisibleArray;

// pdb: class NiCullingProcess, size 0x120 (here 0x90), 13 members
class NiCullingProcess
{
  public:
    NiCullingProcess(NiVisibleArray* pkVisibleSet);

    virtual void* GetRTTI();
    // PC 0109C28C, 0101E2EC and 01082CCC: the fifteen fast cast slots
    // between RTTI and destruction all dispatch to 00ACBB70 (return null).
    // Query names follow NiObject's order. Culling processes are not NiObjects.
    virtual NiNode* IsSceneNode() const { return nullptr; }
    virtual BSFadeNode* IsFadeNode() const { return nullptr; }
    virtual BSMultiBoundNode* IsMultiBoundNode() const { return nullptr; }
    virtual NiGeometry* IsGeometry() const { return nullptr; }
    virtual NiTriBasedGeom* IsTriBasedGeometry() const { return nullptr; }
    virtual NiTriStrips* IsTriStrips() const { return nullptr; }
    virtual NiTriShape* IsTriShape() const { return nullptr; }
    virtual BSSegmentedTriShape* IsSegmentedTriShape() const { return nullptr; }
    virtual BSResizableTriShape* IsResizableTriShape() const { return nullptr; }
    virtual NiParticles* IsParticlesGeom() const { return nullptr; }
    virtual NiLines* IsLineGeometry() const { return nullptr; }
    virtual bhkNiCollisionObject* IsBhkNiCollisionObject() const { return nullptr; }
    virtual bhkBlendCollisionObject* IsBhkBlendCollisionObject() const { return nullptr; }
    virtual bhkRigidBody* IsBhkRigidBody() const { return nullptr; }
    virtual bhkLimitedHingeConstraint* IsBhkLimitedHingeConstraint() const { return nullptr; }
    virtual void vfn_40();
    virtual void Process(NiAVObject* object);
    virtual void Slot18();
    virtual void Append(NiGeometry* geometry);

    const NiCamera* GetCamera() const;
    void NiCullingProcess_SetFrustum(void* kFrustum);
    void BSCullingProcess_Process_00c4f070(NiNodeX* apCamera, NiAVObject* apScene, int apVisibleSet);

    // Gamebryo's members (allocations of the derived cullers: 0x90 bytes up to BSCullingProcess's own at +0x90).
    const bool m_bUseVirtualAppend;  // +0x04
    void* m_pkVisibleSet;            // +0x08 the NiVisibleArray culled into
    const NiCamera* m_pkCamera;      // +0x0c
    NiFrustum m_kFrustum;            // +0x10
    // +0x2c Gamebryo's NiFrustumPlanes m_kPlanes: six NiPlanes (normal, constant) and the active plane mask.
    // NiFrustumPlanes is defined in ShadowSceneLight.h and several units define their own NiPlane, both after
    // this header, so the member spells the same layout out here.
    struct
    {
        struct
        {
            NiPoint3 m_kNormal;
            float m_fConstant;
        } m_akPlanes[6];
        unsigned int m_uiActivePlaneMask;
    } m_kPlanes;
};
