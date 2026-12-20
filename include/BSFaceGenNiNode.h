#pragma once

#include "NiNode.h"

class BSFaceGenAnimationData;

// pdb: class BSFaceGenNiNode, size 0x130 (here 0xf0), bases: NiNode, 15 members
class BSFaceGenNiNode : public NiNode
{
  public:
    BSFaceGenNiNode();
    ~BSFaceGenNiNode() override;
    NiObject* MakeClone(CloningProcess& process) override;
    void CopyMembers(BSFaceGenNiNode* target, CloningProcess& process);
    virtual const NiRTTI* GetRTTI() const;

    virtual BSFaceGenAnimationData* GetAnimationData();
    virtual void SetAnimationData(BSFaceGenAnimationData* apData);
    virtual void Unk_108();
    virtual void Unk_10C();
    virtual void Unk_110();
    virtual void SetAnimationUpdate(bool abUpdate);
    virtual void Unk_118();
    virtual void SetApplyRotToParent(bool abApply);
    virtual void vf72();
    virtual void vf73();
    virtual void vf74();

    char GetFixedNormals();
    void SetFixedNormals(bool abFixedNormals);
    void UpdateFaceGenAnimation(NiUpdateData* apUpdateData);
    void UpdateFaceGenAnimation(NiUpdateData& arUpdateData);
    void BSFaceGenNiNode_UpdateAllChildrenMorphData(bool abUpdate);

    void BSMultiBoundRoom_SetCullResult(unsigned int kcullres);
    void SceneGraph_SetCameraFOV(float f, int a, void* b, int c);
    void StopMoving(bool stop);
    void SetApplyRotToParent(int apply);

    static const NiRTTI ms_kRTTI;

    NiPointer<BSFaceGenAnimationData> spAnimationData;
    NiMatrix3 rotation;
    bool unkD4;
    bool unkD5;
    bool bAnimationUpdate;
    bool unkD7;
    bool bApplyRotationToParent;
    float unkDC;
    bool unkE0;
    bool unkE1;
    bool unkE2;
    int unkE4;
    void* owner;
    bool unkEC;
};

#if defined(_M_IX86)
FNV_NI_LAYOUT_CHECK(FaceGenNodeSize, sizeof(BSFaceGenNiNode), 0xf0, 0);
FNV_NI_LAYOUT_CHECK(FaceGenAnimation, offsetof(BSFaceGenNiNode, spAnimationData), 0xac, 0);
FNV_NI_LAYOUT_CHECK(FaceGenRotation, offsetof(BSFaceGenNiNode, rotation), 0xb0, 0);
FNV_NI_LAYOUT_CHECK(FaceGenUpdates, offsetof(BSFaceGenNiNode, bAnimationUpdate), 0xd6, 0);
FNV_NI_LAYOUT_CHECK(FaceGenParentRotation, offsetof(BSFaceGenNiNode, bApplyRotationToParent), 0xd8, 0);
FNV_NI_LAYOUT_CHECK(FaceGenValueDC, offsetof(BSFaceGenNiNode, unkDC), 0xdc, 0);
FNV_NI_LAYOUT_CHECK(FaceGenOwner, offsetof(BSFaceGenNiNode, owner), 0xe8, 0);
#endif
