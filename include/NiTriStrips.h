#pragma once

#include "NiTriBasedGeom.h"
#include "NiGeometryData.h"

class NiTriStripsData;

// pdb: class NiTriStrips, size 0xf0 (here 0xc4), bases: NiTriBasedGeom, 0 members
class NiTriStrips : public NiTriBasedGeom
{
  public:
    NiTriStrips() throw();
    NiTriStrips(NiTriStripsData* pkModelData);
    NiTriStrips(unsigned short vertices, NiPoint3* positions, NiPoint3* normals, NiColorA* colors,
                NiPoint2* textures, unsigned short textureSets, NiGeometryData__DataFlags flags,
                unsigned short triangles, unsigned short strips, unsigned short* lengths, unsigned short* indices);
    ~NiTriStrips() throw() override;
    static NiObject* CreateObject();
    const NiRTTI* GetRTTI() const override;
    NiTriStrips* IsTriStrips() const override { return const_cast<NiTriStrips*>(this); }
    NiObject* MakeClone(CloningProcess& process) override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    void RenderImmediate(NiRenderer* renderer) override;
    void RenderWithRenderer(NiRenderer* renderer) override;
    void GetTrianglePoints(unsigned short triangle, NiPoint3** a, NiPoint3** b, NiPoint3** c) override;
};
