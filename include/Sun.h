#pragma once

#include "SkyObject.h"
#include "NiAVObject.h"

class BSShaderAccumulator;
class NiCamera;

// pdb: class Sun, size 0x2c, bases: SkyObject, 9 members
class Sun : public SkyObject
{
public:
    Sun();
    ~Sun() override;
    void Initialize(NiNode* apSkyRoot) override;
    void Update(Sky* apSky, float afSecondsPassed) override;
    float GetSunOcclusionPercent();
    void CalculateSunGlare(unsigned int testNumber, BSShaderAccumulator* accumulator, NiCamera* camera);
    void StartSunOcclusion();
    void StopSunOcclusion();

    NiPointer<NiAVObject> spSunBaseNode; // src: XBOX_RETAIL_PDB +0x8 (old: m_pFirstSceneObject)
    NiPointer<NiAVObject> spSunGlareNode; // src: XBOX_RETAIL_PDB +0xc (old: m_pSecondSceneObject)
    NiPointer<NiAVObject> spSunBase; // src: XBOX_RETAIL_PDB +0x10 (old: m_pThirdSceneObject)
    NiPointer<NiAVObject> spSunGlare; // src: XBOX_RETAIL_PDB +0x14 (old: m_pFourthSceneObject)
    void* pSunGlarePick; // src: XBOX_RETAIL_PDB +0x18 (old: m_pSunGlarePick)
    NiPointer<NiAVObject> spLight; // src: XBOX_RETAIL_PDB +0x1c (old: m_pMenuLight)
    float fGlareScale; // src: XBOX_RETAIL_PDB +0x20 (old: m_fSunGlareIntensity)
    bool bDoOcclusionTests;
    NiPointer<BSShaderAccumulator> spSunAccumulator; // src: XBOX_RETAIL_PDB +0x28 (old: m_pSunShaderAccumulator)
};

FNV_NI_LAYOUT_CHECK(Sun_occlusion_flag, offsetof(Sun, bDoOcclusionTests), 0x24, 0x44);
FNV_NI_LAYOUT_CHECK(Sun_accumulator, offsetof(Sun, spSunAccumulator), 0x28, 0x48);
