#pragma once

#include "NiTexture.h"
#include "NiFixedString.h"
#include "NiAVObject.h"

class NiFile;
class NiPersistentSrcTextureRendererData;
class NiPixelData;
class NiTexture__FormatPrefs;

// pdb: class NiSourceTexture, size 0x48, bases: NiTexture, 9 members
class NiSourceTexture : public NiTexture
{
  public:
    NiSourceTexture() throw();
    ~NiSourceTexture() override;
    void SetAppPixelData(NiPixelData* pixels);
    unsigned int GetWidth() override;
    unsigned int GetHeight() override;
    const NiFixedString& GetPath() const override;
    void Unk_23() override;
    void Unk_24() override;
    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;

    void SetTexturePath(const NiFixedString& name);
    void LoadBinary(NiStream&) override;
    void LinkObject(NiStream&) override;
    void PostLinkObject(NiStream&) override;
    bool RegisterStreamables(NiStream&) override;
    void SaveBinary(NiStream&) override;
    bool IsEqual(NiObject*) const override;
    virtual void LoadPixelDataFromFile();
    virtual void DestroyAppPixelData();
    virtual bool CreateRendererData();

    static NiObject* CreateObject();
    static NiSourceTexture* Create(NiFile*, const char*, const TextureFormatPreferences&, bool directToRenderer);
    static NiSourceTexture* Create(NiPixelData*, const char*, const TextureFormatPreferences&);
    static NiSourceTexture* Create(NiPixelData*, const NiFixedString&, const TextureFormatPreferences&, bool preload);
    static NiSourceTexture* Create(const NiFixedString&, NiTexture::TextureFormatPreferences&, bool, bool);
    static NiSourceTexture* Create(const NiFixedString&, NiTexture__FormatPrefs&, bool, bool);
    void IncRefCount();
    void DecRefCount();
    const NiFixedString& GetFilename();
    bool NiSourceTexture_GetLookNormal();  // 0x004af860: tests the byte at +0x43 against mask 0 (always false)
    void NiSourceTexture_SetLookNormal();  // 0x004af880: rewrites the byte at +0x43 with itself

    NiFixedString m_kFilename;
    NiFixedString m_kPlatformFilename;
    NiPointer<NiPersistentSrcTextureRendererData> m_spPersistentSrcRendererData;
    NiPointer<NiPixelData> m_spSrcPixelData;
    bool m_bStatic;
    bool m_bLoadDirectToRendererHint;
    bool m_bSrcRendererDataIsPersistent;
    char cLooked;
    NiFile* m_pFile;
};
