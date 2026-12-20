#pragma once

#include "BSMultiBoundShape.h"
#include "NiPoint3.h"
#include "Vec4.h"

class NiFrustumPlanes;
namespace BoxGeometry { struct Geometry; struct Color; }

// pdb: class BSMultiBoundAABB, size 0x24, bases: BSMultiBoundShape, 2 members
class BSMultiBoundAABB : public BSMultiBoundShape
{
public:
    NiPoint3 Center;
    NiPoint3 HalfExtents; // src: XBOX_RETAIL_PDB +0x18 (old: m_kOffset)

    BSMultiBoundAABB();
    void CopyMembers(BSMultiBoundAABB* target, CloningProcess& cloning);
    int GetShapeType() override { return 1; }
    const NiRTTI* GetRTTI() const override;
    float GetRadius() const override;
    bool BSMultiBoundSphere_QPointWithin(NiPoint3*) override;
    NiObject* MakeClone(CloningProcess&) override;
    void LoadBinary(NiStream&) override;
    void SaveBinary(NiStream&) override;
    virtual ~BSMultiBoundAABB();
    virtual int GetDebugGeomShapeSize();
    virtual void SetGridPosition(const NiPoint3& center);

    const Vec57& extent();
    void setExtent(const Vec57& extent);

    float GetPointLength();
    void BSMultiBoundAABB_GetVertices(NiPoint3* apPoints);
    void BSMultiBoundAABB_MakeDebugGeom(BoxGeometry::Geometry* lines, BoxGeometry::Geometry* shape,
                                       BoxGeometry::Color color);
    bool WithinFrustum(NiFrustumPlanes* planes);
    void GetNiBound(Vec4* aBound);
    void* FUN_004a7060(unsigned int flags);
};
