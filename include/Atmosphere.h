#pragma once

#include "SkyObject.h"
#include "NiFogProperty.h"

// pdb: class Atmosphere, size 0x1c, bases: SkyObject, 5 members
class Atmosphere : public SkyObject
{
public:
    Atmosphere();
    ~Atmosphere() override;
    void Update(Sky* apSky, float afSecondsPassed) override;
    using SkyObject::Initialize;
    virtual void Initialize(NiNode* apSkyRoot, NiFogProperty* apFog);

    void LoadGeometry(void*);

    NiPointer<NiNode> spAtmosphere; // src: XBOX_RETAIL_PDB +0x8 (old: m_spAtmosphere)
    NiPointer<NiFogProperty> spFog; // src: XBOX_RETAIL_PDB +0xc (old: m_spFog)
    NiPointer<NiNode> spSkyQuadNode; // src: XBOX_RETAIL_PDB +0x10 (old: m_spSkyNode)
    NiPointer<NiNode> spSkyQuad; // src: XBOX_RETAIL_PDB +0x14 (old: m_spSkyShape)
    unsigned char bUpdateFogDistance; // src: XBOX_RETAIL_PDB +0x18 (old: unk18)
    unsigned char unk19[3];
};
