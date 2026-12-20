#pragma once

#include "NiGeometryData.h"

// pdb: class NiTriBasedGeomData, size 0x44, bases: NiGeometryData, 1 members
class NiTriBasedGeomData : public NiGeometryData
{
  public:
    NiTriBasedGeomData();
    NiTriBasedGeomData(unsigned short, NiPoint3*, NiPoint3*, NiColorA*, NiPoint2*,
                       unsigned short, NiGeometryData__DataFlags, unsigned short);
    virtual ~NiTriBasedGeomData();
    static const NiRTTI ms_kRTTI;
    const NiRTTI* GetRTTI() const override;

    virtual void LoadBinary(NiStream&);
    virtual void LinkObject(NiStream&);
    virtual bool RegisterStreamables(NiStream&);
    virtual void SaveBinary(NiStream&);
    bool IsEqual(NiObject*) const override;
    void GetViewerStrings(NiViewerStringsArray*) override;

    virtual void SetActiveTriangleCount(unsigned short);
    virtual unsigned short GetActiveTriangleCount();
    virtual void GetTriangleIndices(unsigned short, unsigned short*, unsigned short*, unsigned short*);
    virtual void GetStripData(unsigned short*, const unsigned short**, const unsigned short**, unsigned int*);

    unsigned short GetNumTriangles();

    unsigned short m_usTriangles;
    unsigned char _pad42[2];
};
