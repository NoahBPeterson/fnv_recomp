#pragma once

#include <stddef.h>
#include "NiLayoutCheck.h"
#include "NiProperty.h"
#include "NiTexture.h"


struct NiStream;
class TextureMapTransform;
class NiPixelData;

#include "NiTMallocInterface.h"
#include "NiTPrimitiveArray.h"

// pdb: class NiTexturingProperty, size 0x30, bases: NiProperty, 3 members
class NiTexturingProperty : public NiProperty
{
  public:
    enum NiProperty::Type GetType() const override { return TEXTURING; }

    enum ApplyMode  // values: Xbox PDB NiTexturingProperty::ApplyMode
    {
        APPLY_REPLACE = 0,
        APPLY_DECAL = 1,
        APPLY_MODULATE = 2,
        APPLY_DEPRECATED = 3,
        APPLY_DEPRECATED2 = 4,
        APPLY_MAX_MODES = 5
    };

    enum ClampMode  // values: Xbox PDB NiTexturingProperty::ClampMode
    {
        CLAMP_S_CLAMP_T = 0,
        CLAMP_S_WRAP_T = 1,
        WRAP_S_CLAMP_T = 2,
        WRAP_S_WRAP_T = 3,
        CLAMP_MAX_MODES = 4
    };

    enum FilterMode  // values: Xbox PDB NiTexturingProperty::FilterMode
    {
        FILTER_NEAREST = 0,
        FILTER_BILERP = 1,
        FILTER_TRILERP = 2,
        FILTER_NEAREST_MIPNEAREST = 3,
        FILTER_NEAREST_MIPLERP = 4,
        FILTER_BILERP_MIPNEAREST = 5,
        FILTER_ANISO = 6,
        FILTER_MAGLERP_MINANISO = 7,
        FILTER_MAX_MODES = 8
    };

    class Map;
    class BumpMap;
    class ParallaxMap;
    class ShaderMap;

    unsigned short m_uFlags; // src: XBOX_RETAIL_PDB +0x18 (old: m_uiObjectFlags)
    unsigned char unk1A[2];
    NiTPrimitiveArray<Map*> m_kMaps; // src: XBOX_RETAIL_PDB +0x1c (old: m_kStringArray)
    NiTPrimitiveArray<ShaderMap*>* m_pkShaderMaps; // src: XBOX_RETAIL_PDB +0x2c (old: m_pShaderMaps)

    NiTexturingProperty();
    NiTexturingProperty(NiPixelData* pixelData, const NiFixedString& name, const NiTexture::TextureFormatPreferences& preferences);
    virtual ~NiTexturingProperty();
    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& cloning) override;
    void CopyMemberData(NiTexturingProperty* dst, CloningProcess& cloning);
    bool IsEqual(NiObject* other) const override;
    void LoadBinary(NiStream& stream) override;
    void LinkObject(NiStream& stream) override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;

    static NiPointer<NiTexturingProperty> ms_pDefaultProperty;
    static NiFixedString ms_kTextureMapNames[10];
    static NiObject* CreateObject();
    static void SDMInit();
    static void InitializeMapNames();
    static NiTexturingProperty* GetDefault();

    unsigned int UpdateState_00a46410();
    void SetBaseTexture(NiTexture* texture);
    void SetBaseMap(Map*);
    void SetDecalMap(unsigned index, Map* map);
    void SetMultiTexture(Map* map);

    void SetApplyMode(ApplyMode mode);
    void SetMultiTexture(bool multi);
    void UpdateMultiTexture();
    void SetBaseMapFilterMode(FilterMode mode);
    void SetBaseMapClampMode(ClampMode eMode);

    Map* GetBaseMap() const;
    Map* GetDarkMap() const;
    Map* GetDetailMap() const;
    Map* GetGlossMap() const;
    Map* GetGlowMap() const;
    BumpMap* GetBumpMap() const;
    Map* GetNormalMap() const;
    ParallaxMap* GetParallaxMap() const;
    Map* GetDecalMap(unsigned int index) const;
    ShaderMap* GetShaderMap(unsigned int index) const;
};

#if defined(_M_X64)
#pragma pack(push, 8)
#endif
// A texture map: vftable 0x0109c4c4 (4 slots), 0x10 bytes; its flags hold the texture index (bits 0-7), the filter
// mode (bits 8-11) and the clamp mode (bits 12-13).
class NiTexturingProperty::Map
{
  public:
    // NiPointer<NiTexture> in the original. Its template (NiAVObject.h) cannot be included by this header's users, so
    // the smart pointer is spelled out here; units define the operations they inline.
    class TexturePtr
    {
      public:
        TexturePtr(NiTexture* pkTexture = 0);
        TexturePtr(const TexturePtr& kPtr);
        NiTexture* m_pObject;
    };

    Map();
    Map(NiTexture* texture, unsigned int index, ClampMode clamp, FilterMode filter,
        TextureMapTransform* transform);
    Map(const Map& kMap);
    virtual ~Map();
    virtual void LoadBinary(NiStream& kStream);
    virtual void SaveBinary(NiStream& kStream);
    virtual unsigned int GetClassID();
    bool IsEquivalent(const Map& other) const;

    void SetClampMode(ClampMode eMode);
    void SetFilterMode(FilterMode eFilterMode);
    void SetTextureIndex(unsigned int uiIndex);
    static void* operator new(size_t uiSize);
    static void operator delete(void* memory);

    unsigned short m_uFlags; // src: XBOX_RETAIL_PDB +0x4 (old: m_usFlags)
    TexturePtr m_spTexture;
    TextureMapTransform* m_pkTextureTransform; // src: XBOX_RETAIL_PDB +0xc (old: m_pTextureTransform)
};

// vftable 0x0109c4d8, 0x28 bytes.
class NiTexturingProperty::BumpMap : public Map
{
  public:
    BumpMap() throw();
    void LoadBinary(NiStream& kStream) override;
    void SaveBinary(NiStream& kStream) override;
    unsigned int GetClassID() override;
    bool IsEquivalent(const BumpMap& other) const;

    float m_fLumaScale;
    float m_fLumaOffset;
    float m_fBumpMat00;
    float m_fBumpMat01;
    float m_fBumpMat10;
    float m_fBumpMat11;
};

// vftable 0x0109c500, 0x14 bytes.
class NiTexturingProperty::ParallaxMap : public Map
{
  public:
    ParallaxMap() throw();
    void LoadBinary(NiStream& kStream) override;
    void SaveBinary(NiStream& kStream) override;
    unsigned int GetClassID() override;
    bool IsEquivalent(const ParallaxMap& other) const;

    float m_fOffset; // src: XBOX_RETAIL_PDB +0x10 (old: m_fParallaxOffset)
};

// vftable 0x0109c4ec.
class NiTexturingProperty::ShaderMap : public Map
{
  public:
    ShaderMap(unsigned int uiID = 0);
    ~ShaderMap() override = default;
    void LoadBinary(NiStream& kStream) override;
    void SaveBinary(NiStream& kStream) override;
    unsigned int GetClassID() override;
    bool IsEquivalent(const ShaderMap& other) const;

    unsigned int m_uiID;
};

// The extra 32-bit fields require tail padding when the base is 8-byte aligned.
FNV_NI_LAYOUT_CHECK(NiTexturingProperty_ShaderMap_size_check, sizeof(NiTexturingProperty::ShaderMap), 0x14, 0x28);
FNV_NI_LAYOUT_CHECK(NiTexturingProperty_Map_size_check, sizeof(NiTexturingProperty::Map), 0x10, 0x20);
FNV_NI_LAYOUT_CHECK(NiTexturingProperty_BumpMap_size_check, sizeof(NiTexturingProperty::BumpMap), 0x28, 0x38);
FNV_NI_LAYOUT_CHECK(NiTexturingProperty_ParallaxMap_size_check, sizeof(NiTexturingProperty::ParallaxMap), 0x14, 0x28);
#if defined(_M_X64)
#pragma pack(pop)
#endif
