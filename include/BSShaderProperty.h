#pragma once

#include <stddef.h>
#include "NiLayoutCheck.h"
#include "NiShadeProperty.h"

class NiAVObject;
class NiGeometry;
class ShadowSceneLight;

// pdb: class BSShaderProperty, size 0x60, bases: NiShadeProperty, 15 members
class BSShaderProperty : public NiShadeProperty
{
  public:
    class ShaderPassEntry;
    class ShaderPassList;

    enum TextureTypeEnum  // values: Xbox PDB BSShaderProperty::TextureTypeEnum
    {
        TEXTYPE_DIFFUSE = 0,
        TEXTYPE_BASE = 0,
        TEXTYPE_NORMAL = 1,
        TEXTYPE_GLOSS = 1,
        TEXTYPE_GLOW = 2,
        TEXTYPE_SKIN_SST = 2,
        TEXTYPE_HAIR_LAYER = 2,
        TEXTYPE_HEIGHT = 3,
        TEXTYPE_ENV = 4,
        TEXTYPE_ENV_MASK = 5,
        TEXTYPE_SPECULAR = 6,
        TEXTYPE_COUNT = 7
    };

    BSShaderProperty();
    BSShaderProperty& operator=(const BSShaderProperty& property);

    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;

    void CopyMemberData(BSShaderProperty* property, CloningProcess* cloning);
    static NiObject* CreateObject();
    void* QRenderPasses();
    void CheckCreateRenderPassArray(int aiNumPasses);
    void CheckCreateDepthMapRenderPassArray(int aiNumPasses);
    void CheckCreateLocalMapRenderPassArray(int aiNumPasses);
    void CheckCreateSIBlockRenderPassArray(int count);
    void CheckCreateConstAlphaRenderPassArray(int aiNumPasses);
    void CheckCreateWaterFogRenderPassArray(int aiNumPasses);
    void CheckSilhouetteRenderPassArray(int aiNumPasses);
    void SetLastRenderPassState(int state);
    bool CompareFlags(BSShaderProperty* property);
    bool GetFlag(unsigned int flag);
    void SetFlag(unsigned int aiFlag, bool abSetFlag);
    void SetAlpha(float alpha);
    float GetAlpha();
    float GetFadeAlpha();
    void SetFadeAlpha(float alpha);
    void FreeRenderPasses();
    void ClearRenderPasses();
    void SetObjectType(unsigned int type);
    unsigned int GetObjectType();
    int QShader();
    void SetShader(int shader);
    float QEnvmapScale();
    void SetEnvmapScale(float scale);
    static void ToggleMotionBlurRecurse(NiAVObject* object);
    static void SetMotionBlurRecurse(NiAVObject* object, bool enabled);
    static void SetFlagRecurse(NiAVObject* object, int flag, bool enabled);
    bool Get1stPerson();
    void Set1stPerson(bool enabled);
    float GetDepthBias();
    void SetDepthBias(float bias);
    static void ResetDebugStats();
    static void GetDebugStats(unsigned int* stats);
    void SetMotionBlurred(bool abIsMotionBlurred);
    float GetCameraDistance();
    static void ClearRenderPassGarbage();

    unsigned long ulFlags[2];
    float fAlpha;
    float fFadeAlpha;
    float fEnvmapScale;
    float fCameraDistance;
    int iLastRenderPassState;
    void* pRenderPassList;
    void* pDepthMapRenderPassList;
    void* pConstAlphaRenderPassList;
    void* pLocalMapRenderPassList;
    void* pSIBlockRenderPassList;
    void* pWaterFogRenderPassList;
    void* pSilhouettePassList;
    int iShader;
    float fDepthBias;
};

// A render pass (0x10 bytes): the geometry, its pass type, and the shadow-scene lights it is lit by.
class BSShaderProperty::ShaderPassEntry
{
  public:
    NiGeometry* m_pShaderGeometry;
    unsigned short m_usShaderPassType;
    unsigned char m_ucLightIndex;
    bool m_bIsBest;
    bool m_bRendered;
    unsigned char m_ucLightCount;
    unsigned char m_ucLightCapacity;
    unsigned char m_ucPassIndex;
    ShadowSceneLight** m_ppShadowSceneLights;

    ShaderPassEntry(NiGeometry* geometry, unsigned short passType, bool first, unsigned char lightCount,
                    ShadowSceneLight* light0, ...);  // 0x00ba8ec0
    void AllocateLightArray(unsigned char count);  // 0x00ba8c00
    void FreeLightArray();  // 0x00ba8c30
    void __cdecl BSShaderProperty_RenderPass_SetLights(unsigned char lightCount, ShadowSceneLight* light0, ...);  // 0x00ba8c50
    void SetPassEnum(unsigned short value)
    {
        m_usShaderPassType = value;
    }
    void SetFirstPass(bool value)
    {
        m_bIsBest = value;
    }
    void SetGeometry(NiGeometry* value)
    {
        m_pShaderGeometry = value;
    }
    void ReleaseStorage();
    static void* operator new(size_t size) noexcept;
    static void operator delete(void* memory) noexcept;
};

// A property's render-pass list (0x14 bytes): the pass array and the number of passes in use.
class BSShaderProperty::ShaderPassList
{
  public:
    explicit ShaderPassList(unsigned int count);
    ~ShaderPassList();
    ShaderPassList(const ShaderPassList&) = delete;
    ShaderPassList& operator=(const ShaderPassList&) = delete;
    static void* operator new(size_t size) noexcept;
    static void operator delete(void* memory) noexcept;

    void Add(NiGeometry* apGeometry, unsigned short ausPassEnum, bool abFirstPass, unsigned char ausNumLights, ShadowSceneLight* apSceneLight,
             ShadowSceneLight* apSceneLight1, ShadowSceneLight* apSceneLight2, ShadowSceneLight* apSceneLight3);

    // NiTObjectArray<ShaderPassEntry*> in the original (vftable, base, max size, size, used, grow by); its layout is
    // spelled out here because the shared array templates (NiNode.h) cannot be included by this header's users.
    class PassArray
    {
      public:
        PassArray(unsigned int capacity, unsigned int growBy);
        virtual ~PassArray();
        PassArray(const PassArray&) = delete;
        PassArray& operator=(const PassArray&) = delete;
        static void operator delete(void* memory) noexcept;
        void SetSize(unsigned int capacity);
        void SetAt(unsigned int index, ShaderPassEntry* const& entry);

        ShaderPassEntry** m_pBase;
        unsigned short m_usMaxSize;
        unsigned short m_usSize;
        unsigned short m_usESize;
        unsigned short m_usGrowBy;
    };

    PassArray m_kRenderPasses;
    unsigned int m_uiCount;
};
FNV_NI_LAYOUT_CHECK(BSShaderProperty_ShaderPassEntry_size_check, sizeof(BSShaderProperty::ShaderPassEntry), 0x10, 0x18);
FNV_NI_LAYOUT_CHECK(BSEntry_type_offset, offsetof(BSShaderProperty::ShaderPassEntry, m_usShaderPassType), 4, 8);
FNV_NI_LAYOUT_CHECK(BSEntry_index_offset, offsetof(BSShaderProperty::ShaderPassEntry, m_ucPassIndex), 0xb, 0xf);
FNV_NI_LAYOUT_CHECK(BSEntry_lights_offset, offsetof(BSShaderProperty::ShaderPassEntry, m_ppShadowSceneLights), 0xc, 0x10);
FNV_NI_LAYOUT_CHECK(BSPassArray_size, sizeof(BSShaderProperty::ShaderPassList::PassArray), 0x10, 0x18);
FNV_NI_LAYOUT_CHECK(BSPassArray_base_offset, offsetof(BSShaderProperty::ShaderPassList::PassArray, m_pBase), 4, 8);
FNV_NI_LAYOUT_CHECK(BSPassArray_capacity_offset, offsetof(BSShaderProperty::ShaderPassList::PassArray, m_usMaxSize), 8, 0x10);
FNV_NI_LAYOUT_CHECK(BSPassArray_size_offset, offsetof(BSShaderProperty::ShaderPassList::PassArray, m_usSize), 0xa, 0x12);
FNV_NI_LAYOUT_CHECK(BSPassArray_used_offset, offsetof(BSShaderProperty::ShaderPassList::PassArray, m_usESize), 0xc, 0x14);
FNV_NI_LAYOUT_CHECK(BSPassArray_growth_offset, offsetof(BSShaderProperty::ShaderPassList::PassArray, m_usGrowBy), 0xe, 0x16);
FNV_NI_LAYOUT_CHECK(BSShaderProperty_ShaderPassList_size_check, sizeof(BSShaderProperty::ShaderPassList), 0x14, 0x20);
FNV_NI_LAYOUT_CHECK(BSPassList_count_offset, offsetof(BSShaderProperty::ShaderPassList, m_uiCount), 0x10, 0x18);
