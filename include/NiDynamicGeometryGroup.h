#pragma once

#include "NiGeometryGroup.h"
#include "NiTPrimitiveArray.h"
#include "NiTPointerMap.h"

// pdb: class NiDynamicGeometryGroup, size 0x50, bases: NiGeometryGroup, 5 members
class NiDynamicGeometryGroup : public NiGeometryGroup
{
public:
    NiDynamicGeometryGroup();
    virtual void Purge();
    NiVBChip* CreateChip(NiGeometryBufferData*, unsigned int) override;
    void ReleaseChip(NiGeometryBufferData*, unsigned int) override;
    virtual ~NiDynamicGeometryGroup();

    NiTPointerMap<unsigned int, NiVBDynamicSet*> m_kSets; // +0x0c
    NiTPointerMap<unsigned int, NiVBChip*> m_kChips;      // +0x1c
    // src: XBOX_PDB (NiTPrimitiveArray<NiVBDynamicSet *> / <NiVBChip *>); ctor 0x00e957b0.
    NiTPrimitiveArray<NiVBDynamicSet*> m_kMultiStreamSets; // src: XBOX_RETAIL_PDB +0x2c (old: streamSets)
    NiTPrimitiveArray<NiVBChip*> m_kMultiStreamChips; // src: XBOX_RETAIL_PDB +0x3c (old: streamChips)
    unsigned int m_uiNextIndex; // src: XBOX_RETAIL_PDB +0x4c (old: nextIndex)
};
