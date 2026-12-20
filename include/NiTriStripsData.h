#pragma once

#include "NiTriBasedGeomData.h"

// pdb: class NiTriStripsData, size 0x50, bases: NiTriBasedGeomData, 3 members
class NiTriStripsData : public NiTriBasedGeomData
{
  public:
    NiTriStripsData();
    NiTriStripsData(unsigned short, NiPoint3*, NiPoint3*, NiColorA*, NiPoint2*,
                    unsigned short, NiGeometryData__DataFlags, unsigned short,
                    unsigned short, unsigned short*, unsigned short*);
    virtual ~NiTriStripsData();
    virtual const NiRTTI* GetRTTI() const;
    virtual void LoadBinary(NiStream&);
    virtual void SaveBinary(NiStream&);
    void GetViewerStrings(NiViewerStringsArray*) override;
    NiTriStripsData* IsTriStripsData() override;
    unsigned int GetBlockAllocationSize() override;
    void Replace(unsigned short count, unsigned short* lengths, unsigned short* indices);
    void CalculateNormals() override;
    void GetTriangleIndices(unsigned short, unsigned short*, unsigned short*, unsigned short*) override;
    void GetStripData(unsigned short*, const unsigned short**, const unsigned short**, unsigned int*) override;

    unsigned short* GetTriangleStripData();
    bool IsEqual(NiObject* object) const override;

    unsigned short m_usStrips;
    unsigned char layoutPadding46[2];
    unsigned short* m_pusStripLengths;
    unsigned short* m_pusStripLists;

    static const NiRTTI ms_kRTTI;
};

NiObject* NiTriStripsData_CreateObject();
