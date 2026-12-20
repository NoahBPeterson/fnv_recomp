#pragma once

#include "NiGeometry.h"

class NiTriBasedGeomData;
class NiShadeProperty;

// pdb: class NiTriBasedGeom, size 0xf0 (here 0xc4), bases: NiGeometry, 0 members
class NiTriBasedGeom : public NiGeometry
{
  public:
    NiTriBasedGeom() throw();
    NiTriBasedGeom(NiTriBasedGeomData* data) throw();
    virtual ~NiTriBasedGeom();

    const NiRTTI* GetRTTI() const override;
    NiTriBasedGeom* IsTriBasedGeometry() const override { return const_cast<NiTriBasedGeom*>(this); }
    void GetViewerStrings(NiViewerStringsArray* pkStrings) override;

    // PC slots 19, 20 and 57 forward to NiGeometry through distinct thunks.
    // Slots 21-23 inherit the same behavior. Slot 60 is pure here.
    void LoadBinary(NiStream& stream) override;
    void LinkObject(NiStream& stream) override;
    void ReplaceModelData(NiGeometryData* data) override;
    virtual void GetTrianglePoints(unsigned short triangle, NiPoint3** a, NiPoint3** b, NiPoint3** c) = 0;

    void CopyMemberData(NiTriBasedGeom* dest, CloningProcess* process);
    unsigned short GetTriangleCount();
    unsigned short GetActiveTriangleCount();
    void SetNumberOfVertices(unsigned short count);
    unsigned short GetNumberOfVertices();
    NiTriBasedGeom* IsTriBasedGeom();
    void GetTriangleVertexIndices(unsigned short triangle, unsigned short* a, unsigned short* b, unsigned short* c);
    void GetTriangleVertexIndices(unsigned short triangle, unsigned short& a, unsigned short& b, unsigned short& c);
    unsigned short* GetStripIndices();
    void GetTriangle(unsigned short triangle, unsigned short& a, unsigned short& b, unsigned short& c);
    NiShadeProperty* GetProperty(unsigned int type);
    void SetBitfield(unsigned short value, unsigned short mask, unsigned short shift);
    void vfn_dc();
    void vfn_e0();
    void __local_vftable_ctor_closure();
};
