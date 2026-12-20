#pragma once

#include "NiGeometryGroup.h"
#include "NiTPointerMap.h"

class NiVBSet;

// pdb: class NiStaticGeometryGroup, size 0x1c, bases: NiGeometryGroup, 1 members
class NiStaticGeometryGroup : public NiGeometryGroup
{
public:
    NiStaticGeometryGroup();

    virtual void Purge();
    NiVBChip* CreateChip(NiGeometryBufferData*, unsigned int) override;
    void ReleaseChip(NiGeometryBufferData*, unsigned int) override;
    virtual ~NiStaticGeometryGroup();

    void Purge_00e946b0();
    void FUN_00e98710();
    void* Destroy(unsigned int);

    NiTPointerMap<unsigned int, NiVBSet*> m_kSets; // src: XBOX_RETAIL_PDB +0xc (old: map)
};
