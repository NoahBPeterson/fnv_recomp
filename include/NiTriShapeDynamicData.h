#pragma once

#include "NiTriShapeData.h"

// pdb: class NiTriShapeDynamicData, size 0x5c, bases: NiTriShapeData, 2 members
class NiTriShapeDynamicData : public NiTriShapeData
{
  public:
    NiTriShapeDynamicData();
    NiTriShapeDynamicData(unsigned short vertices, NiPoint3*, NiPoint3*, NiColorA*, NiPoint2*,
                          unsigned short textureSets, NiGeometryData__DataFlags, unsigned short triangles,
                          unsigned short* indices, unsigned short activeVertices, unsigned short activeTriangles);
    static const NiRTTI ms_kRTTI;
    const NiRTTI* GetRTTI() const override;
    void LoadBinary(NiStream&) override;
    void SaveBinary(NiStream&) override;
    void GetViewerStrings(NiViewerStringsArray*) override;
    bool IsEqual(NiObject*) const override;
    void SetActiveVertexCount(unsigned short) override;
    unsigned short GetActiveVertexCount() const override;
    void SetActiveTriangleCount(unsigned short) override;
    unsigned short GetActiveTriangleCount() override;
    void GetStripData(unsigned short*, const unsigned short**, const unsigned short**, unsigned int*) override;

    unsigned short m_usActiveVertices;
    unsigned short m_usActiveTriangles;
};

NiObject* NiTriShapeDynamicData_CreateObject();
