#pragma once

#include "BSMultiBoundAABB.h"

class NiPoint3;
class NiFrustumPlanes;
struct Mat57;
class Vec57;

// pdb: class BSMultiBoundOBB, size 0x60 (here 0x48), bases: BSMultiBoundAABB, 1 members
class BSMultiBoundOBB : public BSMultiBoundAABB
{
public:
    BSMultiBoundOBB();
    void CopyMembers(BSMultiBoundOBB* target, CloningProcess& cloning);
    int GetShapeType() override { return 2; }
    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess&) override;
    void LoadBinary(NiStream&) override;
    void SaveBinary(NiStream&) override;
    virtual ~BSMultiBoundOBB();


    void rotation(const Mat57& rotation);
    const Vec57& extent();
    void setExtent(const Vec57& extent);
    void GetCorners(NiPoint3* corners);
    void BSMultiBoundOBB_GetVertices(NiPoint3* apPoints);
    bool WithinFrustum(NiFrustumPlanes* planes);
    bool BSMultiBoundOBB_CompletelyWithinFrustum(const NiFrustumPlanes& frustum);
    void DestroyBase_Thunk();
    void* FUN_004a7100(unsigned int flags);

    union
    {
        float axis[3][3];
        struct
        {
            int unk24;
            int unk28;
            int unk2c;
            int unk30;
            int unk34;
            int unk38;
            int unk3c;
            int unk40;
            int unk44;
        };
    };
};
