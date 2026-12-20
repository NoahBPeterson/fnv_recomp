#pragma once

#include "NiSourceTexture.h"
#include "StrArr.h"

class NiSearchPath;
class NiRenderer;

// pdb: class NiSourceCubeMap, size 0x4c, bases: NiSourceTexture, 1 members
class NiSourceCubeMap : public NiSourceTexture
{
  public:
    NiSourceCubeMap() throw() { m_eFace = 0; }
    ~NiSourceCubeMap() override;
    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;


    bool IsEqual(NiObject*) const override;
    bool CreateRendererData() override;
    void LinkObject(NiStream&) override;
    void LoadBinary(NiStream&) override;
    bool RegisterStreamables(NiStream&) override;
    void SaveBinary(NiStream&) override;
    void LoadPixelDataFromFile() override;
    void LoadFromPixelData(NiPixelData*, NiPixelData*, NiPixelData*,
                           NiPixelData*, NiPixelData*, NiPixelData*);
    void LoadResources(char*, char*, char*, char*, char*, char*, NiSearchPath*);

    unsigned int m_eFace; // src: XBOX_RETAIL_PDB +0x48 (old: m_uiFace)
};

NiObject* __cdecl CreateNiSourceCubeMap();
NiSourceCubeMap* __cdecl CreateSpawnedCubeShell(const NiFixedString&, NiRenderer*,
                                              const NiTexture::TextureFormatPreferences&);
NiSourceCubeMap* __cdecl NiSourceCubeMap_Create(const NiFixedString&, NiFile*, NiRenderer*,
                                               const NiTexture::TextureFormatPreferences&);
NiSourceCubeMap* __cdecl CreateCubeMap(char*, char*, char*, char*, char*, char*, NiRenderer*,
                                     const NiFixedString&, const NiTexture::TextureFormatPreferences&);
