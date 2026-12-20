#include <cstdarg>
#include "../../include/BSPreviousCamera.h"
#include "../../include/NiViewerStrings.h"
#include "../../include/NiRTTI.h"

#include "bsshaderproperty_decls.h"
#include "../../include/NiShadeProperty.h"

// Flag reader shared by the PC lighting, scene, geometry and decal paths.
// @fnv 0x004a2020
bool BSShaderProperty::GetFlag(unsigned int flag)
{
    return (ulFlags[flag >> 5] & (1UL << (flag & 31))) != 0;
}

// @fnv 0x00441130
// The PC invalidates the cached render pass only when a bit changes.
void BSShaderProperty::SetFlag(unsigned int flag, bool enabled)
{
    auto& word = ulFlags[flag >> 5];
    const unsigned long mask = 1UL << (flag & 31);
    if (((word & mask) != 0) != enabled)
        iLastRenderPassState = 0;
    if (enabled)
        word |= mask;
    else
        word &= ~mask;
}

void* BSShaderProperty::ShaderPassEntry::operator new(size_t size) noexcept
{
    return g_memoryManager.Allocate(static_cast<unsigned int>(size));
}

void BSShaderProperty::ShaderPassEntry::operator delete(void* memory) noexcept
{
    g_memoryManager.Deallocate(memory);
}

// A pass owns the array of light pointers; the lights themselves are borrowed.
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
        m_ppShadowSceneLights[0] = light0;
        va_list args;
        va_start(args, light0);
        for (unsigned int i = 1; i < numLights; ++i)
            m_ppShadowSceneLights[i] = va_arg(args, ShadowSceneLight*);
        va_end(args);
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
        auto* entry = new ShaderPassEntry(apGeometry, ausPassEnum, abFirstPass, ausNumLights,
                                          apSceneLight, apSceneLight1, apSceneLight2, apSceneLight3);
        unsigned int index = m_kRenderPasses.m_usSize;
        if (index >= m_kRenderPasses.m_usMaxSize)
            m_kRenderPasses.SetSize(index + m_kRenderPasses.m_usGrowBy);
        m_kRenderPasses.SetAt(index, entry);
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

// The pass owns the light pointer array, not the lights themselves.
// @fnv 0x00ba8cd0
void BSShaderProperty::ShaderPassEntry::ReleaseStorage()
{
    m_usShaderPassType = 0;
    if (m_ppShadowSceneLights)
    {
        g_memoryManager.Deallocate(m_ppShadowSceneLights);
        m_ppShadowSceneLights = nullptr;
    }
    m_ucPassIndex = 0;
}

// @fnv 0x00ba95e0
void BSShaderProperty::CheckCreateRenderPassArray(int aiNumPasses)
{
    if (!pRenderPassList)
        pRenderPassList = new ShaderPassList(aiNumPasses == -1 ? 5u : static_cast<unsigned int>(aiNumPasses));
}

// @fnv 0x00baa000
void BSShaderProperty::FreeRenderPasses()
{
    iLastRenderPassState = 0;
    auto release = [](void*& slot) {
        delete static_cast<ShaderPassList*>(slot);
        slot = nullptr;
    };
    release(pRenderPassList);
    release(pDepthMapRenderPassList);
    release(pLocalMapRenderPassList);
    release(pSIBlockRenderPassList);
    release(pConstAlphaRenderPassList);
    release(pWaterFogRenderPassList);
    release(pSilhouettePassList);
}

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

bool BSPreviousCamera::frozen = false;
bool BSPreviousCamera::toggled = false;

// @fnv 0x00ba8b60
// src: COMMUNITY 0x00ba8b60
void __cdecl BSPreviousCamera::SetFreeze(bool value)
{
    frozen = value;
}

// @fnv 0x00ba8b70
void __cdecl BSPreviousCamera::ToggleFreeze()
{
    toggled = !toggled;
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

// The two PC helpers change pointer storage only. Each caller publishes the
// capacity and count separately after populating its active-light entries.
// @fnv 0x00ba8c00
void BSShaderProperty::ShaderPassEntry::AllocateLightArray(unsigned char count)
{
    m_ppShadowSceneLights = static_cast<ShadowSceneLight**>(
        g_memoryManager.Allocate(static_cast<unsigned int>(count * sizeof(*m_ppShadowSceneLights))));
}

// @fnv 0x00ba8c30
void BSShaderProperty::ShaderPassEntry::FreeLightArray()
{
    if (m_ppShadowSceneLights)
    {
        g_memoryManager.Deallocate(m_ppShadowSceneLights);
        m_ppShadowSceneLights = nullptr;
    }
}

// PC 0x01200464, initialized by 0x00fba1b0.
const NiRTTI BSShaderProperty::ms_RTTI("BSShaderProperty", &NiShadeProperty::ms_RTTI);

// @fnv 0x00ba8eb0
const NiRTTI* BSShaderProperty::GetRTTI() const { return &ms_RTTI; }

// @fnv 0x00ba8c50
void __cdecl BSShaderProperty::ShaderPassEntry::BSShaderProperty_RenderPass_SetLights(unsigned char numLights,
                                                                                   ShadowSceneLight* light0, ...)
{
    if (numLights > m_ucLightCapacity)
    {
        if (m_ppShadowSceneLights)
            g_memoryManager.Deallocate(m_ppShadowSceneLights);
        m_ppShadowSceneLights = reinterpret_cast<ShadowSceneLight**>(new BSShaderPropertyLightSlot[numLights]);
        m_ucLightCapacity = numLights;
    }
    m_ucLightCount = numLights;
    if (numLights > 0)
    {
        m_ppShadowSceneLights[0] = light0;
        va_list args;
        va_start(args, light0);
        for (unsigned int i = 1; i < numLights; ++i)
            m_ppShadowSceneLights[i] = va_arg(args, ShadowSceneLight*);
        va_end(args);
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

void* BSShaderProperty::ShaderPassList::operator new(size_t size) noexcept
{
    return g_memoryManager.Allocate(static_cast<unsigned int>(size));
}

void BSShaderProperty::ShaderPassList::operator delete(void* memory) noexcept
{
    g_memoryManager.Deallocate(memory);
}

// @fnv 0x00ba94b0
BSShaderProperty::ShaderPassList::ShaderPassList(unsigned int count)
    : m_kRenderPasses(count, 3), m_uiCount(0)
{
    m_kRenderPasses.SetSize(count);
}

// @fnv 0x00ba9520
BSShaderProperty::ShaderPassList::~ShaderPassList()
{
    // Clearing m_uiCount allows passes to be reused. The dense list still owns
    // all populated entries, including cached ones beyond the active count.
    for (unsigned int i = 0; i < m_kRenderPasses.m_usESize; ++i)
    {
        if (auto* entry = m_kRenderPasses.m_pBase[i])
        {
            entry->ReleaseStorage();
            delete entry;
        }
    }
    m_uiCount = 0x00ffdead;
}

// @fnv 0x00ba8b80
BSShaderProperty::ShaderPassList::PassArray::PassArray(unsigned int capacity, unsigned int growBy)
    : m_pBase(nullptr), m_usMaxSize(static_cast<unsigned short>(capacity)), m_usSize(0), m_usESize(0),
      m_usGrowBy(static_cast<unsigned short>(growBy))
{
    // PC construction reserves storage; only slots below m_usSize are valid.
    if (m_usMaxSize)
        m_pBase = static_cast<ShaderPassEntry**>(g_memoryManager.Allocate(m_usMaxSize * sizeof(*m_pBase)));
}

// @fnv 0x00ba9230
BSShaderProperty::ShaderPassList::PassArray::~PassArray()
{
    g_memoryManager.Deallocate(m_pBase);
}

// The sole virtual slot (PC 0x010b8480 -> 0x00ba8e20) is the compiler's
// deleting destructor. The array owns only the pointer storage.
void BSShaderProperty::ShaderPassList::PassArray::operator delete(void* memory) noexcept
{
    g_memoryManager.Deallocate(memory);
}

// @fnv 0x00ba8d30
void BSShaderProperty::ShaderPassList::PassArray::SetSize(unsigned int capacity)
{
    if (capacity == m_usMaxSize)
        return;

    if (capacity < m_usSize)
    {
        for (unsigned int i = capacity; i < m_usSize; ++i)
        {
            if (m_pBase[i])
            {
                m_pBase[i] = nullptr;
                --m_usESize;
            }
        }
        m_usSize = static_cast<unsigned short>(capacity);
    }

    ShaderPassEntry** oldBase = m_pBase;
    m_usMaxSize = static_cast<unsigned short>(capacity);
    m_pBase = nullptr;
    if (capacity)
    {
        m_pBase = static_cast<ShaderPassEntry**>(g_memoryManager.Allocate(m_usMaxSize * sizeof(*m_pBase)));
        for (unsigned int i = 0; i < m_usSize; ++i)
            m_pBase[i] = oldBase[i];
        for (unsigned int i = m_usSize; i < m_usMaxSize; ++i)
            m_pBase[i] = nullptr;
    }
    g_memoryManager.Deallocate(oldBase);
}

// PC 0x00ba3aa0 (folded NiTArray::SetAt): the high-water mark and number
// of populated slots are independent. Never read an uninitialized new slot.
void BSShaderProperty::ShaderPassList::PassArray::SetAt(unsigned int index, ShaderPassEntry* const& entry)
{
    if (index >= m_usSize)
    {
        m_usSize = static_cast<unsigned short>(index + 1);
        if (entry)
            ++m_usESize;
    }
    else if (entry && !m_pBase[index])
        ++m_usESize;
    else if (!entry && m_pBase[index])
        --m_usESize;
    m_pBase[index] = entry;
}

// @fnv 0x00ba8d00
// src: COMMUNITY 0x00ba8d00
// pdb: BSShaderProperty::SetMotionBlurred | BSShaderProperty.obj | debug, upstream name already matches, high
// pdb params: abIsMotionBlurred
void BSShaderProperty::SetMotionBlurred(bool abIsMotionBlurred)
{
    SetFlag(4, abIsMotionBlurred);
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

namespace fnv_00bb73f0 {
struct FUN_00ba8ab0_shell : public BSShaderProperty
{
    void BSShaderProperty_SetAlpha(float);
};

struct FUN_00ba9820_shell : public BSShaderProperty
{
    void BSShaderProperty_CheckSilhouetteRenderPassArray(int);
};

struct FUN_00bb73f0_shell : public BSShaderProperty
{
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
            alpha = *(float*)((char*)shader + 0x3c) * fFadeAlpha;
        else
            alpha = fFadeAlpha;
        ((FUN_00ba8ab0_shell*)this)->BSShaderProperty_SetAlpha(alpha);
    }

    if (auiRenderMode == 0xf)
    {
        ((FUN_00ba9820_shell*)this)->BSShaderProperty_CheckSilhouetteRenderPassArray(1);
        auto* silhouette = static_cast<ShaderPassList*>(pSilhouettePassList);
        if (silhouette->m_uiCount == 0)
        {
            silhouette->Add((NiGeometry*)apGeom, 0x237, true, 0, 0, 0, 0, 0);
            silhouette->m_kRenderPasses.m_pBase[0]->m_ucLightIndex = 0;
        }
        return silhouette;
    }

    if (static_cast<unsigned int>(iLastRenderPassState) != pass)
    {
        CheckCreateRenderPassArray(1);
        auto* passes = static_cast<ShaderPassList*>(pRenderPassList);
        passes->m_uiCount = 0;
        passes->Add((NiGeometry*)apGeom, 0x236, true, 0, 0, 0, 0, 0);
        passes->m_kRenderPasses.m_pBase[0]->m_ucLightIndex = 0xa;
        iLastRenderPassState = pass;
    }
    return static_cast<ShaderPassList*>(pRenderPassList);
}
}  // namespace fnv_00bb73f0
