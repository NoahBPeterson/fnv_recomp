#pragma once

#include "NiTriBasedGeomData.h"
#include "NiLayoutCheck.h"
#include <stddef.h>

// PC 0x00a8eeea reads the count and the index pointer from an 8-byte row.
class NiTriShapeData__SharedNormalArray
{
  public:
    NiTriShapeData__SharedNormalArray() noexcept;
    unsigned short m_usNormalCount;
    unsigned short* m_pusNormalIndices;
};

#ifndef _WIN64   // a 32-bit layout (4-byte pointers): checked on 32-bit builds
FNV_NI_LAYOUT_CHECK(NiTriShape_shared_normal_size, sizeof(NiTriShapeData__SharedNormalArray), 8, 16);
FNV_NI_LAYOUT_CHECK(NiTriShape_shared_normal_indices, offsetof(NiTriShapeData__SharedNormalArray, m_pusNormalIndices), 4, 8);
#endif

class NiTriShapeData__SNAMemBlock;

// pdb: class NiTriShapeData, size 0x58, bases: NiTriBasedGeomData, 5 members
class NiTriShapeData : public NiTriBasedGeomData
{
  public:
    NiTriShapeData();
    NiTriShapeData(unsigned short, NiPoint3*, NiPoint3*, NiColorA*, NiPoint2*,
                   unsigned short, NiGeometryData__DataFlags, unsigned short,
                   unsigned short*) throw();
    virtual ~NiTriShapeData();
    static const NiRTTI ms_kRTTI;
    const NiRTTI* GetRTTI() const override;
    void Replace(unsigned short triangles, unsigned short* indices);

    virtual void LoadBinary(NiStream&);
    virtual void SaveBinary(NiStream&);
    bool IsEqual(NiObject*) const override;
    void GetViewerStrings(NiViewerStringsArray*) override;
    NiTriShapeData* IsTriShapeData() override;
    void CalculateNormals() override;
    void GetTriangleIndices(unsigned short, unsigned short*, unsigned short*, unsigned short*) override;
    void GetStripData(unsigned short*, const unsigned short**, const unsigned short**, unsigned int*) override;

    unsigned short* GetTriangleList();

    unsigned int m_uiTriListLength;
    unsigned short* m_pusTriList;
    NiTriShapeData__SharedNormalArray* m_pkSharedNormals;
    unsigned short m_usSharedNormalsArraySize;
    unsigned char _pad52[2];
    NiTriShapeData__SNAMemBlock* m_pkSNAMemoryBlocks;
};

NiObject* NiTriShapeData_CreateObject();
