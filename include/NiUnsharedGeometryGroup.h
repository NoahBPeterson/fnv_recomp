#pragma once

#include "NiGeometryGroup.h"

// pdb: class NiUnsharedGeometryGroup, size 0xc, bases: NiGeometryGroup, 0 members
class NiUnsharedGeometryGroup : public NiGeometryGroup
{
public:
    NiVBChip* CreateChip(NiGeometryBufferData*, unsigned int) override;
    void ReleaseChip(NiGeometryBufferData*, unsigned int) override;
    virtual ~NiUnsharedGeometryGroup();

    void* __thiscall Destroy(unsigned int flags);
    static NiGeometryGroup* Create();
    void CreateScreenTextureBufferData(NiScreenTexture*);

};
