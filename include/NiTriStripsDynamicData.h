#pragma once

#include "NiTriStripsData.h"

// pdb: class NiTriStripsDynamicData, size 0x54, bases: NiTriStripsData, 2 members
class NiTriStripsDynamicData : public NiTriStripsData
{
  public:
    NiTriStripsDynamicData();
    NiTriStripsDynamicData(unsigned short vertices, NiPoint3*, NiPoint3*, NiColorA*, NiPoint2*,
                           unsigned short textureSets, NiGeometryData__DataFlags, unsigned short triangles,
                           unsigned short strips, unsigned short* lengths, unsigned short* indices,
                           unsigned short activeVertices, unsigned short activeTriangles);
    ~NiTriStripsDynamicData() override = default;
    static const NiRTTI ms_kRTTI;
    const NiRTTI* GetRTTI() const override;
    void LoadBinary(NiStream&) override;
    void SaveBinary(NiStream&) override;
    bool IsEqual(NiObject*) const override;
    void GetViewerStrings(NiViewerStringsArray*) override;
    void SetActiveVertexCount(unsigned short) override;
    unsigned short GetActiveVertexCount() const override;
    void SetActiveTriangleCount(unsigned short) override;
    unsigned short GetActiveTriangleCount() override;
    void GetStripData(unsigned short*, const unsigned short**, const unsigned short**, unsigned int*) override;

    unsigned short m_usActiveVertices;
    unsigned short m_usActiveTriangles;
};

NiObject* NiTriStripsDynamicData_CreateObject();
