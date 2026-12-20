#pragma once

#include "NiBoundingVolume.h"
#include "NiTMallocInterface.h"
#include "NiTPrimitiveArray.h"
#include <cstddef>

// pdb: class NiUnionBV, size 0x18, bases: NiBoundingVolume, 2 members
class NiUnionBV : public NiBoundingVolume
{
public:
    NiTPrimitiveArray<NiBoundingVolume*> m_kBoundingVolume; // src: XBOX_RETAIL_PDB +0x4 (old: m_kBoundingVolumes)
    unsigned int m_uiWhichObjectIntersect; // PC slot 4 reads a dword at +0x14

    NiUnionBV() throw();
    NiUnionBV(const NiUnionBV& other);
    NiUnionBV& operator=(const NiUnionBV&) = delete;

    virtual void LoadBinary(NiStream& kStream);
    virtual void __thiscall SaveBinary(NiStream& stream);
    virtual ~NiUnionBV();
    virtual int F3() const;
    unsigned int GetWhichObjectIntersect() const override;
    virtual void v5(NiBoundingVolume*, void*);
    virtual NiBoundingVolume* v6();
    virtual NiBoundingVolume* Clone();
    virtual void Copy(const NiBoundingVolume& kABV);
    bool IsEqual(const NiBoundingVolume& kABV) const override;
    bool IsDifferent(NiBoundingVolume* pkOther) override;
    virtual void AddViewerStrings(char* pcPrefix, NiTPrimitiveArray<char*>* pkStrings);

    void RemoveAllBoundingVolumes();
};

#if !defined(_WIN64)
static_assert(sizeof(NiUnionBV) == 0x18 && offsetof(NiUnionBV, m_uiWhichObjectIntersect) == 0x14,
              "PC NiUnionBV layout");
#endif
