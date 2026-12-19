#include "../../include/NiTArray.h"
#include "../../include/NiViewerStrings.h"
#include "../../include/NiRTTI.h"

#include "bsshaderproperty_decls.h"
#include "../../include/NiShadeProperty.h"

// Initializes the shader property with geometry, pass, first-pass flag, light count, and copies the given lights into a newly allocated array.
// @fnv 0x00ba8ec0
// pdb: BSShaderProperty::RenderPass::RenderPass | BSShaderProperty.obj | retail, call graph (shared callers), medium
BSShaderProperty::ShaderPassEntry::ShaderPassEntry(NiGeometry* geometry, unsigned short passEnum, bool firstPass,
                                                   unsigned char numLights, ShadowSceneLight* light0, ...)
{
    m_pShaderGeometry = geometry;
    m_usShaderPassType = passEnum;
    m_ucLightCount = numLights;
    m_ucLightCapacity = 0;
    m_bIsBest = firstPass;
    m_bRendered = false;
    m_ppShadowSceneLights = 0;
    m_ucLightIndex = 0;
    if (numLights > 0)
    {
        m_ppShadowSceneLights = reinterpret_cast<ShadowSceneLight**>(new BSShaderPropertyLightSlot[numLights]);
        m_ucLightCapacity = numLights;
        ShadowSceneLight** lights = &light0;
        for (int i = 0; i < numLights; ++i)
            m_ppShadowSceneLights[i] = lights[i];
    }
    m_ucPassIndex = 0;
}

// @fnv 0x00ba9ee0
// pdb: BSShaderProperty::RenderPassArray::Add | BSShaderProperty.obj | retail, call graph, high
// pdb params: apGeometry, ausPassEnum, abFirstPass, ausNumLights, apSceneLight, apSceneLight1, apSceneLight2, apSceneLight3
// pdb locals: prenderPass
void BSShaderProperty::ShaderPassList::Add(NiGeometry* apGeometry, unsigned short ausPassEnum, bool abFirstPass,
                                           unsigned char ausNumLights, ShadowSceneLight* apSceneLight, ShadowSceneLight* apSceneLight1,
                                           ShadowSceneLight* apSceneLight2, ShadowSceneLight* apSceneLight3)
{
    if (m_uiCount >= m_kRenderPasses.m_usESize)
    {
        reinterpret_cast<NiTObjectArray<ShaderPassEntry*>&>(m_kRenderPasses).Add(
            new ShaderPassEntry(apGeometry, ausPassEnum, abFirstPass, ausNumLights, apSceneLight, apSceneLight1, apSceneLight2, apSceneLight3));
    }
    else
    {
        ShaderPassEntry* pass = m_kRenderPasses.m_pBase[m_uiCount];
        pass->BSShaderProperty_RenderPass_SetLights(ausNumLights, apSceneLight, apSceneLight1, apSceneLight2, apSceneLight3);
        pass->SetFirstPass(abFirstPass);
        pass->SetGeometry(apGeometry);
        pass->SetPassEnum(ausPassEnum);
        pass->m_bRendered = false;
        pass->m_ucLightIndex = 0;
        pass->m_ucPassIndex = 0;
    }
    ++m_uiCount;
}

struct FUN_00ba8ab0_shell : public BSShaderProperty
{
    void BSShaderProperty_SetAlpha(float);
};

// Resets the int at offset 0x38 when the stored float at 0x28 crosses the 1.0 threshold, then stores afAlpha at 0x28.
// @fnv 0x00ba8ab0
// src: XBOX_PDB 0x00ba8ab0
// pdb: NiPropertyState::GetMaterial | NiXenonRenderState.obj | debug, call graph, medium
void FUN_00ba8ab0_shell::BSShaderProperty_SetAlpha(float afAlpha)
{
    if ((*(float*)((char*)this + 0x28) >= 1.0f && afAlpha < 1.0f) ||
        (*(float*)((char*)this + 0x28) < 1.0f && afAlpha >= 1.0f))
    {
        *(int*)((char*)this + 0x38) = 0;
    }
    *(float*)((char*)this + 0x28) = afAlpha;
}

// Resets the count at offset 4, frees the light pointer at offset 0xC if set, and clears the byte at offset 0xB.
// @fnv 0x00ba8cd0
// src: GUESS 0x00ba8cd0 (confidence: low)
// pdb: NiShadeProperty::`scalar deleting destructor' | BSShaderProperty.obj | retail, object-file run extension, low
// pdb note: debug build links it to BSShaderProperty::RenderPass::~RenderPass
void __fastcall BSShaderProperty_ReleaseStorage_00ba8cd0(char* pThis)
{
    *(unsigned short*)(pThis + 4) = 0;
    void* pLights = *(void**)(pThis + 0xC);
    if (pLights)
    {
        g_memoryManager.Deallocate(pLights);
        *(void**)(pThis + 0xC) = 0;
    }
    *(unsigned char*)(pThis + 0xB) = 0;
}

struct FUN_00baa000_shell : public BSShaderProperty
{
    void BSShaderProperty_FreeRenderPasses();
};

void __fastcall FUN_00ba9520(void* pThis);

// Clears the int at offset 0x38, then for each pointer at offsets 0x3c-0x54 calls FUN_00ba9520, deallocates it via g_memoryManager and nulls it.
// @fnv 0x00baa000
// src: XBOX_PDB 0x00baa000
// pdb: BSShaderProperty::FreeRenderPasses | BSShaderProperty.obj | retail, upstream name already matches, high
void FUN_00baa000_shell::BSShaderProperty_FreeRenderPasses()
{
    char* self = reinterpret_cast<char*>(this);
    *reinterpret_cast<int*>(self + 0x38) = 0;

    void* p = *reinterpret_cast<void**>(self + 0x3c);
    if (p)
    {
        FUN_00ba9520(p);
        g_memoryManager.Deallocate(p);
        *reinterpret_cast<void**>(self + 0x3c) = 0;
    }

    p = *reinterpret_cast<void**>(self + 0x40);
    if (p)
    {
        FUN_00ba9520(p);
        g_memoryManager.Deallocate(p);
        *reinterpret_cast<void**>(self + 0x40) = 0;
    }

    p = *reinterpret_cast<void**>(self + 0x48);
    if (p)
    {
        FUN_00ba9520(p);
        g_memoryManager.Deallocate(p);
        *reinterpret_cast<void**>(self + 0x48) = 0;
    }

    p = *reinterpret_cast<void**>(self + 0x4c);
    if (p)
    {
        FUN_00ba9520(p);
        g_memoryManager.Deallocate(p);
        *reinterpret_cast<void**>(self + 0x4c) = 0;
    }

    p = *reinterpret_cast<void**>(self + 0x44);
    if (p)
    {
        FUN_00ba9520(p);
        g_memoryManager.Deallocate(p);
        *reinterpret_cast<void**>(self + 0x44) = 0;
    }

    p = *reinterpret_cast<void**>(self + 0x50);
    if (p)
    {
        FUN_00ba9520(p);
        g_memoryManager.Deallocate(p);
        *reinterpret_cast<void**>(self + 0x50) = 0;
    }

    p = *reinterpret_cast<void**>(self + 0x54);
    if (p)
    {
        FUN_00ba9520(p);
        g_memoryManager.Deallocate(p);
        *reinterpret_cast<void**>(self + 0x54) = 0;
    }
}

// @fnv 0x00a81450
const NiRTTI* NiShadeProperty::GetRTTI() const { return &ms_RTTI; }

struct BSSP_stub4;
struct NiObject_stub
{
    void NiShadeProperty_CopyMembers(BSSP_stub4*, int);
};
struct BSSP_stub4 : NiObject_stub
{
    int a[8];
    unsigned int m_f0, m_f1;
    float m_fAlpha, m_fFade;
    int b[2];
    int m_iLast;
    int c[7];
    int m_iShader;
    float m_fFogDepth;
};
// @fnv 0x00ba8b10
// src: XBOX_PDB 0x00ba8b10
// pdb: BSShaderProperty::CopyMembers | BSShaderProperty.obj | retail, upstream name already matches, high
// pdb params: pDest, arCloneData
// pdb locals: i
void __fastcall BSShaderProperty_CopyMembers(BSSP_stub4* self, int, BSSP_stub4* dst, int arg)
{
    self->NiShadeProperty_CopyMembers(dst, arg);
    dst->m_f0 = self->m_f0;
    dst->m_f1 = self->m_f1;
    dst->m_fAlpha = self->m_fAlpha;
    dst->m_fFade = self->m_fFade;
    dst->m_iLast = 0;
    dst->m_iShader = self->m_iShader;
    dst->m_fFogDepth = self->m_fFogDepth;
}

extern bool DAT_0120045c;
// @fnv 0x00ba8b60
// src: COMMUNITY 0x00ba8b60
void __cdecl BSShaderProperty_PreviousTransform_SetFreeze(bool v)
{
    DAT_0120045c = v;
}

extern bool DAT_0120045d;
// @fnv 0x00ba8b70
void __cdecl ToggleGlobalFlag()
{
    DAT_0120045d = !DAT_0120045d;
}

struct NiObjectNET_stub
{
    void NiObjectNET_PostLinkObject(int);
};
struct BSSP_stub : NiObjectNET_stub
{
    int a[8];
    unsigned int m_flags;
    int b[14];
    float m_depth;
};
// @fnv 0x00ba8be0
// src: XBOX_PDB 0x00ba8be0
// pdb: BSShaderProperty::PostLinkObject | BSShaderProperty.obj | retail, upstream name already matches, high
// pdb params: kStream
void __fastcall BSShaderProperty_PostLinkObject(BSSP_stub* self, int, int arg)
{
    self->NiObjectNET_PostLinkObject(arg);
    if ((self->m_flags & 0x4000000) > 0)
        self->m_depth = 1.0f;
}

struct AllocElem
{
    int v;
    static void* operator new[](unsigned int size)
    {
        return g_memoryManager.Allocate(size);
    }
};
struct BSSP_stub2
{
    int a[3];
    AllocElem* m_p;
};
// Allocates an array of n AllocElem objects and stores its pointer in self->m_p.
// @fnv 0x00ba8c00
// src: XBOX_RETAIL_PDB 0x00ba8c00
// pdb: BSShaderProperty::RenderPass::AllocateLightArray | BSShaderProperty.obj | retail, object-file gap fill, high
// pdb params: aucNumLights
void __fastcall BSShaderProperty_RenderPass_AllocateLightArray(BSSP_stub2* self, int, unsigned char n)
{
    self->m_p = new AllocElem[n];
}

struct FUN_00ba8c30_shell2
{
    int a[3];
    void* m_p;
    void BSShaderProperty_RenderPass_ClearSceneLights();
};
// @fnv 0x00ba8c30
// src: XBOX_RETAIL_PDB 0x00ba8c30 (was COMMUNITY)
// pdb: BSShaderProperty::RenderPass::FreeLightArray | BSShaderProperty.obj | retail, object-file gap fill, high
void __fastcall BSShaderProperty_RenderPass_FreeLightArray(FUN_00ba8c30_shell2* self, int)
{
    if (self->m_p)
    {
        g_memoryManager.Deallocate(self->m_p);
        self->m_p = 0;
    }
}

// PC 0x01200464, initialized by 0x00fba1b0.
const NiRTTI BSShaderProperty::ms_RTTI("BSShaderProperty", &NiShadeProperty::ms_RTTI);

// @fnv 0x00ba8eb0
const NiRTTI* BSShaderProperty::GetRTTI() const { return &ms_RTTI; }

void __fastcall DestroyFogProperty(void*);
void __cdecl _delete(void*, unsigned int);
// Calls DestroyFogProperty on this, frees this with _delete when flags has bit 0 set, and returns this.
// @fnv 0x00a81460
void* NiShadeProperty::Destroy(unsigned int flags)
{
    DestroyFogProperty(this);
    if (flags & 1)
        _delete(this, 0x20);
    return this;
}

struct S_00ba8c50_Slot
{
    ShadowSceneLight* light;
    static void* operator new[](unsigned int size)
    {
        return g_memoryManager.Allocate(size);
    }
    static void operator delete[](void* p)
    {
        g_memoryManager.Deallocate(p);
    }
};

// Grows the light array to numLights if needed, then stores numLights and copies the variadic ShadowSceneLight pointers into it.
// @fnv 0x00ba8c50
// src: COMMUNITY 0x00ba8c50
// pdb: BSShaderProperty::RenderPass::SetLights | BSShaderProperty.obj | retail, upstream name already matches, high
void __cdecl BSShaderProperty::ShaderPassEntry::BSShaderProperty_RenderPass_SetLights(unsigned char numLights, ShadowSceneLight*, ...)
{
    ShadowSceneLight** args = (ShadowSceneLight**)((unsigned int*)&numLights + 1);

    if (numLights > m_ucLightCapacity)
    {
        if (m_ppShadowSceneLights != 0)
        {
            delete[] reinterpret_cast<S_00ba8c50_Slot*>(m_ppShadowSceneLights);
            m_ppShadowSceneLights = 0;
        }
        m_ppShadowSceneLights = reinterpret_cast<ShadowSceneLight**>(new S_00ba8c50_Slot[numLights]);
        m_ucLightCapacity = numLights;
    }
    m_ucLightCount = numLights;
    if (numLights > 0)
    {
        int count = numLights;
        for (int i = 0; i < count; ++i)
        {
            m_ppShadowSceneLights[i] = args[i];
        }
    }
}

extern int DAT_010b8488;

struct FUN_00ba8e50_base
{
    void InitBase();
};

struct FUN_00ba8e50_cls : FUN_00ba8e50_base
{
    int m_vptr00;
    int unk04;
    int unk08;
    int unk0c;
    int unk10;
    int unk14;
    volatile unsigned short m_18;
    volatile int m_1c;
    volatile int m_20;
    volatile int m_24;
    volatile float m_28;
    volatile float m_2c;
    volatile float m_30;
    float m_34;
    volatile int m_38;
    int m_3c;
    int m_40;
    int m_44;
    int m_48;
    int m_4c;
    int m_50;
    int unk54;
    int m_58;
    float m_5c;

    FUN_00ba8e50_cls* InitializeFields_00ba8e50();
};

// Initializes the object: calls InitBase, sets the vtable pointer, and zeroes or defaults the member fields, returning this.
// @fnv 0x00ba8e50
// src: GUESS 0x00ba8e50 (confidence: low)
// pdb: PrecipitationShaderProperty::PrecipitationShaderProperty | PrecipitationShaderProperty.obj | retail, call graph, low
// pdb note: debug build links it to NiTArray<TESObjectREFR *,NiTNewInterface<TESObjectREFR *> >::Add
FUN_00ba8e50_cls* FUN_00ba8e50_cls::InitializeFields_00ba8e50()
{
    InitBase();
    m_18 = 1;
    m_1c = -1;
    *(volatile int*)&m_vptr00 = (int)&DAT_010b8488;
    m_20 = 0;
    m_24 = 0;
    m_28 = 1.0f;
    m_2c = 1.0f;
    m_38 = 0;
    m_30 = 1.0f;
    m_3c = 0;
    m_40 = 0;
    m_5c = 0.0f;
    m_48 = 0;
    m_4c = 0;
    m_34 = 0.0f;
    m_44 = 0;
    m_50 = 0;
    m_58 = 0;
    return this;
}

typedef NiTArray<ShadowSceneLight*, NiTMallocInterface<ShadowSceneLight*> > FUN_00ba8b80;


// @fnv 0x00ba8b80
// pdb: NiTArray<BSShaderProperty::RenderPass *,NiTNewInterface<BSShaderProperty::RenderPass *> >::NiTArray<BSShaderProperty::RenderPass *,NiTNewInterface<BSShaderProperty::RenderPass *> > | BSShaderProperty.obj | retail, call graph, high
// pdb params: uiMaxSize, uiGrowBy
template <> NiTArray<ShadowSceneLight*, NiTMallocInterface<ShadowSceneLight*> >::NiTArray(unsigned int uiMaxSize, unsigned int uiGrowBy)
{
    unsigned short n = (unsigned short)uiMaxSize;
    m_usMaxSize = n;
    m_usGrowBy = uiGrowBy;
    m_usSize = 0;
    m_usESize = 0;
    if (n > 0)
    {
        m_pBase = (ShadowSceneLight**)new BSShaderPropertyLightSlot[m_usMaxSize];
    }
    else
    {
        m_pBase = 0;
    }
}

// Resizes the array to newSize: clears and shrinks entries above the new size, reallocates the base buffer, copies existing entries and zero-fills the rest.
// @fnv 0x00ba8d30
// pdb: NiTArray<TESObjectREFR *,NiTNewInterface<TESObjectREFR *> >::SetSize | GarbageCollector.obj | retail, call graph (shared callers), high
// pdb params: uiMaxSize
// pdb locals: pSaveBase, i
template <>
void NiTArray<BSShaderProperty::ShaderPassEntry*, NiTNewInterface<BSShaderProperty::ShaderPassEntry*> >::SetSize(
    unsigned int uiMaxSize)
{
    if (uiMaxSize != m_usMaxSize)
    {
        if (uiMaxSize < m_usSize)
        {
            for (unsigned short i = (unsigned short)uiMaxSize; i < m_usSize; ++i)
            {
                if (m_pBase[i] != 0)
                {
                    m_pBase[i] = 0;
                    m_usESize += 0xffff;
                }
            }
            m_usSize = (unsigned short)uiMaxSize;
        }
        BSShaderProperty::ShaderPassEntry** oldBase = m_pBase;
        m_usMaxSize = (unsigned short)uiMaxSize;
        if (uiMaxSize > 0)
        {
            m_pBase = (BSShaderProperty::ShaderPassEntry**)new BSShaderPropertyLightSlot[m_usMaxSize];
            for (unsigned short i = 0; i < m_usSize; ++i)
                m_pBase[i] = oldBase[i];
            for (unsigned short i = m_usSize; i < m_usMaxSize; ++i)
                m_pBase[i] = 0;
        }
        else
        {
            m_pBase = 0;
        }
        g_memoryManager.Deallocate(oldBase);
    }
}

struct FUN_00ba8d00_cls
{
    int unk00;
    int unk04;
    int unk08;
    int unk0C;
    int unk10;
    int unk14;
    int unk18;
    int unk1C;
    unsigned int unk20;
    int unk24;
    int unk28;
    int unk2C;
    int unk30;
    int unk34;
    int unk38;

    void BSShaderProperty_SetMotionBlurred(bool abIsMotionBlurred);
};
// Sets or clears bit 0x10 in unk20, zeroing unk38 when the bit's state changes.
// @fnv 0x00ba8d00
// src: COMMUNITY 0x00ba8d00
// pdb: BSShaderProperty::SetMotionBlurred | BSShaderProperty.obj | debug, upstream name already matches, high
// pdb params: abIsMotionBlurred
void FUN_00ba8d00_cls::BSShaderProperty_SetMotionBlurred(bool abIsMotionBlurred)
{
    if (abIsMotionBlurred)
    {
        unsigned int f = 0x10;
        if (!(*reinterpret_cast<const unsigned char*>(&unk20) & f))
            unk38 = 0;
        unk20 |= f;
    }
    else
    {
        if (*reinterpret_cast<const unsigned char*>(&unk20) & 0x10)
            unk38 = 0;
        unk20 &= ~0x10;
    }
}

const char* BSShaderManager_GetPassName(int passNo);

// @fnv 0x00ba9890
// PC reads two flag words at +0x20, the pass list at +0x3c and the
// shader index at +0x58. Every entry in the viewer is an owned string.
void BSShaderProperty::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiShadeProperty::GetViewerStrings(strings);
    auto add = [strings](char* line) { AppendViewerString(*strings, line); };
    add(NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));

    static const char* const flagNames[] = {
        "specular", "skinned", "lowdetail", "vertex alpha",
        "motion blur", "single pass", "EMPTY", "environment mapping",
        "alpha texture", "z prepass", "facegen", "parallax",
        "model-space normals", "non-projective shadows", "landscape", "refraction",
        "fire refraction", "eye environment mapping", "hair", "dynamic alpha",
        "localmap hide secret", "window environment mapping", "tree billboard", "shadow frustum",
        "multiple textures", "remappable textures", "decal", "dynamic decal",
        "parallax occlusion", "external emittance", "shadowmap", "zbuffer test",
        "zbuffer write", "lod landscape", "lod building", "no fade",
        "refraction tint", "vertex colors", "1st person", "1st light is point light",
        "2nd light", "3rd light", "vertex lighting", "uniform scale",
        "fit slope", "billboard", "no lod land blend", "envmap light fade",
        "wireframe", "vats selection", "show in local map", "premult alpha",
        "skip normal maps", "alpha decal", "no transparency multisampling", "stinger prop",
    };
    static_assert(sizeof(flagNames) / sizeof(*flagNames) == 56);
    for (unsigned i = 0; i < 56; ++i)
        if (ulFlags[i / 32] & (1u << (i % 32)))
            add(NiGetViewerString(flagNames[i], true));

    if (fAlpha < 1.0f)
        add(NiGetViewerString_00a7d550("fAlpha", fAlpha));
    if (fFadeAlpha < 1.0f)
        add(NiGetViewerString_00a7d550("fFadeAlpha", fFadeAlpha));
    if (fDepthBias > 0.0f)
        add(NiGetViewerString_00a7d550("fDepthBias", fDepthBias));
    if (ulFlags[0] & 0x80u)
        add(NiGetViewerString_00a7d550("Envmap Scale", fEnvmapScale));
    add(NiGetViewerString_00a7d4d0("Shader Index", iShader));
    add(NiGetViewerString_00a7d4d0("iLastRenderPassState", iLastRenderPassState));

    const auto* passes = static_cast<const ShaderPassList*>(pRenderPassList);
    if (!passes) {
        add(NiViewerStrings_NiGetViewerString_Title("pRenderPassList not found"));
        return;
    }
    add(NiGetViewerString_00a7d510("number of passes", passes->m_uiCount));
    for (unsigned i = 0; i < passes->m_uiCount; ++i) {
        const auto* pass = passes->m_kRenderPasses.m_pBase[i];
        if (pass && pass->m_usShaderPassType < 0x2f7) {
            const char* name = BSShaderManager_GetPassName(pass->m_usShaderPassType);
            add(NiGetViewerString_00a7d5e0(pass->m_bIsBest ? " Fpass" : "  pass", name));
        }
    }
}

struct FUN_00ba8e20
{
    void* m_p;
    FUN_00ba8e20();
    virtual ~FUN_00ba8e20();
    static void operator delete(void* p)
    {
        g_memoryManager.Deallocate(p);
    }
};
// Default constructor for FUN_00ba8e20; performs no initialization.
// @fnv 0x00ba8e20
// pdb: NiTArray<TESObjectREFR *,NiTNewInterface<TESObjectREFR *> >::`scalar deleting destructor' | GarbageCollector.obj | retail, object-file run extension, low
// pdb note: debug build links it to NiTArray<TESObjectREFR *,NiTNewInterface<TESObjectREFR *> >::GetAt
// pdb params: this
FUN_00ba8e20::FUN_00ba8e20()
{}
FUN_00ba8e20::~FUN_00ba8e20()
{
    g_memoryManager.Deallocate(m_p);
}

namespace fnv_00bb73f0 {
struct FUN_00ba8ab0_shell : public BSShaderProperty
{
    void BSShaderProperty_SetAlpha(float);
};

struct FUN_00ba9820_shell : public BSShaderProperty
{
    void BSShaderProperty_CheckSilhouetteRenderPassArray(int);
};

struct FUN_00ba95e0_shell : public BSShaderProperty
{
    void FUN_00ba95e0(int);
};

struct FUN_00bb73f0_shell
{
    void* vtable;
    int unk04;
    int unk08;
    int unk0c;
    int unk10;
    int unk14;
    int unk18;
    int unk1c;
    int unk20;
    int unk24;
    int unk28;
    float m_fAlpha;
    int unk30;
    int unk34;
    unsigned int m_uiPass;
    BSShaderProperty::ShaderPassList* m_pRenderPassArray3c;
    int unk40;
    int unk44;
    int unk48;
    int unk4c;
    int unk50;
    BSShaderProperty::ShaderPassList* m_pRenderPassArray54;

    BSShaderProperty::ShaderPassList* BSDistantTreeShaderProperty_GetRenderPasses(int apGeom, unsigned int aiEnabledPasses, int asCount, unsigned int auiRenderMode,
                                                   int apAccumulator, int abUpdateList);
};

// Computes a pass key from arg2 and arg4, sets alpha and light index, and returns the appropriate render pass list for the given geometry.
// @fnv 0x00bb73f0
// src: XBOX_PDB 0x00bb73f0
// pdb: BSDistantTreeShaderProperty::GetRenderPasses | BSDistantTreeShaderProperty.obj | retail, upstream name already matches, high
// pdb params: apGeom, aiEnabledPasses, asCount, auiRenderMode, apAccumulator, abUpdateList
// pdb locals: ppropertyState, idebugPasses, pmatprop, fnewAlpha
BSShaderProperty::ShaderPassList* FUN_00bb73f0_shell::BSDistantTreeShaderProperty_GetRenderPasses(int apGeom, unsigned int aiEnabledPasses, int asCount,
                                                                   unsigned int auiRenderMode, int apAccumulator, int abUpdateList)
{
    int* shaderSlot = (int*)((char*)apGeom + 0x9c);
    float alpha;
    unsigned int pass = (auiRenderMode << 8) | aiEnabledPasses;
    if (auiRenderMode == 7)
        return 0;

    if (shaderSlot)
    {
        int shader = shaderSlot[2];
        if (shader)
            alpha = *(float*)((char*)shader + 0x3c) * m_fAlpha;
        else
            alpha = m_fAlpha;
        ((FUN_00ba8ab0_shell*)this)->BSShaderProperty_SetAlpha(alpha);
    }

    if (auiRenderMode == 0xf)
    {
        ((FUN_00ba9820_shell*)this)->BSShaderProperty_CheckSilhouetteRenderPassArray(1);
        if (m_pRenderPassArray54->m_uiCount == 0)
        {
            m_pRenderPassArray54->Add((NiGeometry*)apGeom, 0x237, true, 0, 0, 0, 0, 0);
            m_pRenderPassArray54->m_kRenderPasses.m_pBase[0]->m_ucLightIndex = 0;
        }
        return m_pRenderPassArray54;
    }

    if (m_uiPass != pass)
    {
        ((FUN_00ba95e0_shell*)this)->FUN_00ba95e0(1);
        m_pRenderPassArray3c->m_uiCount = 0;
        m_pRenderPassArray3c->Add((NiGeometry*)apGeom, 0x236, true, 0, 0, 0, 0, 0);
        m_pRenderPassArray3c->m_kRenderPasses.m_pBase[0]->m_ucLightIndex = 0xa;
        m_uiPass = pass;
    }
    return m_pRenderPassArray3c;
}
}  // namespace fnv_00bb73f0
