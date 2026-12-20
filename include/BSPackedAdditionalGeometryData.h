#pragma once

#include "NiAdditionalGeometryData.h"

// pdb: class BSPackedAdditionalGeometryData, size 0x34, bases: NiAdditionalGeometryData, 2 members
class BSPackedAdditionalGeometryData : public NiAdditionalGeometryData
{
public:
    bool IsPacked() const override;
    NiAGDDataBlock* CreateNiAGDDataBlock() override;
    unsigned int m_uiShaderDeclarationIndex;
    unsigned int m_uiUnknownValue;

    struct NiBSPackedAGDDataBlock
    {
        unsigned int unk00;
        unsigned int unk04;
        void* unk08;
        unsigned char unk0C;
        unsigned char unk0D;
    };
};
