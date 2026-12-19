#include <windows.h>
#include <d3d9.h>
#include "../../../../include/NiDX9RenderState.h"
#include "../../../../include/NiDX9Renderer.h"
#include "fnv_dx9_render_state.h"

// the shared NiTArray first: NiNode.h then takes it (its own copy is only for units without one)
#include "../../../../include/NiTArray.h"
// gamebryo2.2/corelibs/niconsolerenderer/nid3dpass.cpp: NiD3DPass, Node, MyCls, Shader and more (53 functions)

#include "../../../../include/NiD3DPass.h"
#include "layout_support.h"
#include "nid3dpass_decls.h"
#include "../../../../include/BSShaderStagePool.h"
#include "../../../../include/BSRenderStateGroupPool.h"
#include "../../../../include/BSShaderPassPool.h"
#include "../../../../include/NiD3DPixelShader.h"
#include "../../../../include/NiD3DVertexShader.h"
#include "../../../../include/NiD3DShaderConstantMap.h"
#include "../../../../include/NiGeometry.h"
#include "../../../../include/NiGeometryBufferData.h"
#include "fnv_native_allocator.h"
#include "../../../../include/MemoryManager.h"
#include "../../../../include/NiPoint3.h"
#include "../../../../include/Bound.h"
#include "../../../../include/NiTransform.h"
__forceinline NiTransform::NiTransform() {}
// 0x00ee6df8 writes a four-float D3D transform result; caller overwrites w with scale.
struct D3dxTransformResult_00ee6df8 { float x, y, z, w; };
#include "../../../../include/NiTexture.h"
#include "../../../../include/BSShader.h"
#include "../../../../include/NiDX9AdditionalDepthStencilBufferData.h"

// Stores renderer in DAT_0126f710 and, if non-null, copies the pointer at offset 0x8b8 into DAT_0126f714, otherwise clears DAT_0126f714.
// @fnv 0x00e7eea0
// pdb: NiD3DRenderStateGroup::SetD3DRenderer | NiD3DRenderStateGroup.obj | debug, call graph, medium
// pdb params: pkD3DRenderer
void NiD3DPass::SetActiveRenderer(void* renderer)
{
    DAT_0126f710 = renderer;
    if (renderer)
        DAT_0126f714 = *reinterpret_cast<void**>(reinterpret_cast<unsigned char*>(renderer) + 0x8b8);
    else
        DAT_0126f714 = 0;
}

#ifndef _WIN64
static_assert(sizeof(NiD3DPass) == 0x68, "D3D pass block stride");
static_assert(offsetof(NiD3DPass, m_kStages) == 0x20, "pass stages");
static_assert(offsetof(NiD3DPass, m_pkRenderStateGroup) == 0x30, "pass state group");
static_assert(offsetof(NiD3DPass, m_spPixelShader) == 0x44, "pass pixel shader");
static_assert(offsetof(NiD3DPass, m_spVertexShader) == 0x5c, "pass vertex shader");
static_assert(offsetof(NiD3DPass, m_bRendererOwned) == 0x61, "pooled pass");
static_assert(offsetof(NiD3DPass, m_uiRefCount) == 0x64, "pass references");
#endif

template <class T> static void ReleasePassReference(NiPointer<T>& slot)
{
    if (NiRefObject* object = slot.m_pObject)
    {
        if (InterlockedDecrement(reinterpret_cast<volatile LONG*>(&object->m_uiRefCount)) == 0)
            object->DeleteThis();
        slot.m_pObject = nullptr;
    }
}

// Texture stages have non-atomic references and a separate return path.
static void ReleasePassReference(NiPointer<BeamStage>& slot)
{
    if (slot.m_pObject && --slot.m_pObject->m_uiRefCount == 0)
        slot.m_pObject->ReturnToPool();
    slot.m_pObject = nullptr;
}

template <class T> inline NiPointer<T>::NiPointer() : m_pObject(nullptr) {}
template <class T> inline NiPointer<T>::~NiPointer() { ReleasePassReference(*this); }

using PassStageArray = NiTArray<NiPointer<BeamStage>, NiTNewInterface<NiPointer<BeamStage>>>;

// @fnv 0x00e7fc30
template <> void PassStageArray::RemoveAll()
{
    for (unsigned i = 0; i < m_usSize; ++i)
        ReleasePassReference(m_pBase[i]);
    m_usSize = m_usESize = 0;
}

// @fnv 0x00e7eb00
bool BeamStage::ApplyRenderStateChanges(bool force)
{
    if (m_uiStage >= sizeof(BSStageState::textures) / sizeof(BSStageState::textures[0]))
        return false;
    void*& previous = BSStageState::textures[m_uiStage];
    if (!force && previous == m_pkTexture)
        return true;
    previous = m_pkTexture;
    if (m_pTextureState->Apply(m_uiStage))
        return false;
    ApplyPassState();
    return true;
}

// @fnv 0x00e7f0f0
template <>
ShaderBlockPool<RenderStateEntry>::Block::Block(unsigned n, Block* previous)
    : entries(n ? new RenderStateEntry[n] : nullptr), count(n), next(previous)
{
}

// @fnv 0x00e804d0
// pdb: NiD3DPass::CreateNewPass | NiD3DPass.obj | retail, call graph, high
// pdb params: aspD3DPass
// pdb locals: spReturn
void NiD3DPass::CreateD3DPass(NiPointer<NiD3DPass>& output)
{
    CreateD3DPass(output.m_pObject);
}

void NiD3DPass::CreateD3DPass(NiD3DPass*& output)
{
    NiD3DPass* pass = DAT_0126f72c->Get();
    ++pass->m_uiRefCount;
    if (!pass->m_bRendererOwned)
        pass->m_bRendererOwned = true;
    D3DRenderStateGroup* group = D3DRenderStateGroup::GetCurrentRenderStateGroup();
    if (pass->m_pkRenderStateGroup != group)
        D3DRenderStateGroup::ReleaseRenderStateGroup(pass->m_pkRenderStateGroup);
    pass->m_pkRenderStateGroup = group;
    if (output != pass)
    {
        NiD3DPass* old = output;
        if (old && --old->m_uiRefCount == 0)
            old->DestroyPass();
        output = pass;
        ++pass->m_uiRefCount;
    }
    if (--pass->m_uiRefCount == 0)
        pass->DestroyPass();
}

// @fnv 0x00e80190
// pdb: NiD3DPass::ReturnPassToPool | NiD3DPass.obj | retail, call graph, high
void NiD3DPass::DestroyPass()
{
    if (!m_bRendererOwned)
    {
        delete this;
        return;
    }
    ReleasePassReference(m_spPixelConstantMap);
    ReleasePassReference(m_spPixelShader);
    ReleasePassReference(m_spVertexConstantMap);
    ReleasePassReference(m_spVertexShader);
    D3DRenderStateGroup::ReleaseRenderStateGroup(m_pkRenderStateGroup);
    m_pkRenderStateGroup = 0;
    _NiFree_00aa10f0(m_pcPixelShaderProgramFile);
    m_pcPixelShaderProgramFile = 0;
    _NiFree_00aa10f0(m_pcPixelShaderEntryPoint);
    m_pcPixelShaderEntryPoint = 0;
    _NiFree_00aa10f0(m_pcPixelShaderTarget);
    m_pcPixelShaderTarget = 0;
    _NiFree_00aa10f0(m_pcVertexShaderProgramFile);
    m_pcVertexShaderProgramFile = 0;
    _NiFree_00aa10f0(m_pcVertexShaderEntryPoint);
    m_pcVertexShaderEntryPoint = 0;
    _NiFree_00aa10f0(m_pcVertexShaderTarget);
    m_pcVertexShaderTarget = 0;
    m_kStages.RemoveAll();
    m_uiCurrentStage = 0;
    m_uiStageCount = 0;
    m_uiTexturesPerPass = 0;
    m_bSoftwareVP = false;
    DAT_0126f72c->Put(this);
}

// @fnv 0x00e7f000
RenderStateEntry* D3DRenderStateGroup::FindRenderStateEntry(unsigned state, bool& foundSaved)
{
    for (auto* entry = ordinary; entry; entry = entry->older)
    {
        if (entry->state == state)
        {
            foundSaved = false;
            return entry;
        }
    }
    for (auto* entry = saved; entry; entry = entry->older)
    {
        if (entry->state == state)
        {
            foundSaved = true;
            return entry;
        }
    }
    return nullptr;
}


extern MemoryManager g_memoryManager;

// Releases each NiPointer element in the array, returning objects whose refcount drops to zero to the pool, then deallocates the array block.
// @fnv 0x00e7fcd0
void __cdecl FreePointerArray(NiPointer<BeamStage>* pkElement)
{
    delete[] pkElement;
}

template <>
PassStageArray::NiTArray(unsigned maxSize, unsigned growBy)
    : m_usMaxSize(static_cast<unsigned short>(maxSize)), m_usSize(0), m_usESize(0),
      m_usGrowBy(static_cast<unsigned short>(growBy))
{
    m_pBase = m_usMaxSize ? new NiPointer<BeamStage>[m_usMaxSize] : nullptr;
}

// @fnv 0x00e7fe70
template <>
PassStageArray::~NiTArray()
{
    FreePointerArray(m_pBase);
}

// @fnv 0x00e80020
template <>
NiTObjectArray<NiPointer<BeamStage>>::NiTObjectArray(unsigned maxSize, unsigned growBy)
    : PassStageArray(maxSize, growBy)
{
}

// MSVC supplies the pass vector deleting destructor (0x00e80080) and
// matching array cookie for the blocks allocated by CreatePassArray.
extern "C" { NiD3DPassPool* DAT_0126f72c = nullptr; }

namespace fnv_00e80150 {
// @fnv 0x00e80150
// src: COMMUNITY 0x00e80150
// pdb: NiD3DPass::InitializePools | NiD3DPass.obj | retail, upstream name already matches, high
void __cdecl NiD3DPass_InitializePools()
{
    if (!DAT_0126f72c)
        DAT_0126f72c = new NiD3DPassPool;
}
}  // namespace fnv_00e80150

extern NiTexture* DAT_011f9510;
extern NiTexture* DAT_011f9518;
// Returns the NiTexture at index idx from the array at obj+0xb0, falling back to a default texture based on the flag at obj+0x20.
// @fnv 0x00c03230
NiTexture* __stdcall GetTextureByIndex(char* apObject, int aiIndex)
{
    NiTexture* pTexture = (*(NiTexture***)(apObject + 0xb0))[aiIndex];
    if (!pTexture)
    {
        pTexture = DAT_011f9518;
        if ((*(unsigned int*)(apObject + 0x20) & 0x80) <= 0)
            pTexture = DAT_011f9510;
    }
    return pTexture;
}

struct GlobalObjectO2_00a7b610
{
    int x;
};
extern GlobalObjectO2_00a7b610 g_0126f5c4;
// @fnv 0x00e7d9c0
// src: COMMUNITY 0x00e7d9c0
GlobalObjectO2_00a7b610* __cdecl NiDX9AdditionalDepthStencilBufferData_GetRTTI()
{
    return &g_0126f5c4;
}

namespace fnv_00e7e7a0 {
extern MemoryManager g_memoryManager;
void __fastcall ReleaseStorage_00e7ec60(void*);
// @fnv 0x00e7e7a0
void* __fastcall FUN_00e7e7a0(void* self, int edx, unsigned int flags)
{
    ReleaseStorage_00e7ec60(self);
    if (flags & 1)
        g_memoryManager.Deallocate(self);
    return self;
}
}  // namespace fnv_00e7e7a0

// @fnv 0x00e7f070
// ShaderBlockPool owns the chain and destroys one block at a time.
template <>
ShaderBlockPool<RenderStateEntry>::Block::~Block()
{
    delete[] entries;
}

// The allocator is instantiated in the separate entry-pool growth unit.
// Emit the specialized constructor here even when this unit only deletes.
template struct ShaderBlockPool<RenderStateEntry>::Block;

// @fnv 0x00e7f050
RenderStateEntryPool::Block* __fastcall DeleteRenderStateEntryBlock(
    RenderStateEntryPool::Block* block, void*, unsigned flags)
{
    auto* next = block->next;
    block->~Block();
    while (next)
    {
        auto* current = next;
        next = current->next;
        delete current;
    }
    if (flags & 1)
        NiMemObject::operator delete(block, sizeof(*block));
    return block;
}

// @fnv 0x00e7f7d0
// src: XBOX_PDB 0x00e7f7d0
// pdb: NiD3DPass::PostProcessRenderingPass | NiD3DPass.obj | retail, upstream name already matches, high
// pdb params: uiPass
// pdb locals: kErr
unsigned int NiD3DPass::PostProcessRenderingPass(unsigned int)
{
    if (m_pkRenderStateGroup)
        m_pkRenderStateGroup->RestoreRenderStates();
    return 0;
}

// @fnv 0x00e7f830
// src: COMMUNITY 0x00e7f830
void __cdecl NiD3DPass_SetMaxTextureBlendStages(int v)
{
    BSStageState::maxBlendStages = v;
}

unsigned int DAT_011bf55c = 2;
// @fnv 0x00e7f840
// src: COMMUNITY 0x00e7f840
void __cdecl NiD3DPass_SetMaxSimultaneousTextures(int v)
{
    DAT_011bf55c = v;
}

unsigned int DAT_011bf560 = 2;
// @fnv 0x00e7f850
// src: COMMUNITY 0x00e7f850
void __cdecl NiD3DPass_SetMaxSamplers(int v)
{
    DAT_011bf560 = v;
}

namespace {
NiDX9Renderer* passRenderer;                  // 0x0126f724
IDirect3DDevice9* passDevice;                 // 0x0126f720
FnvStartup::DX9RenderState* passRenderState; // 0x0126f728
}

// @fnv 0x00e7f920
// src: COMMUNITY 0x00e7f920
// pdb: NiD3DPass::SetD3DRenderer | NiD3DPass.obj | retail, upstream name already matches, high
// pdb params: pkD3DRenderer
void __cdecl NiD3DPass_SetD3DRenderer(GraphicsRenderer* renderer)
{
    // This legacy interface receives the same NiDX9Renderer as the stage code.
    passRenderer = reinterpret_cast<NiDX9Renderer*>(renderer);
    auto* nextDevice = passRenderer ? passRenderer->pD3DDevice : nullptr;
    if (passDevice)
        passDevice->Release();
    passDevice = nextDevice;
    if (passDevice)
        passDevice->AddRef();
    passRenderState = passRenderer ? passRenderer->pRenderState : nullptr;
}

// @fnv 0x00e800f0
// pdb: NiD3DPass::NiD3DPass | NiD3DPass.obj | retail, object-file run extension, low
NiD3DPass::NiD3DPass()
    : m_szName{}, m_uiCurrentStage(0), m_uiStageCount(0), m_uiTexturesPerPass(0),
      m_kStages(BSStageState::maxBlendStages, 4), m_pkRenderStateGroup(nullptr),
      m_pcPixelShaderProgramFile(nullptr), m_pcPixelShaderEntryPoint(nullptr),
      m_pcPixelShaderTarget(nullptr), cEnabledStages(0), m_pcVertexShaderProgramFile(nullptr),
      m_pcVertexShaderEntryPoint(nullptr), m_pcVertexShaderTarget(nullptr),
      m_bSoftwareVP(false), m_bRendererOwned(false), m_uiRefCount(0)
{
}

// @fnv 0x00e7dc60
StageReturn::StageReturn() : BeamStage()
{
    m_bEnableState = true;
    m_pTextureState = AllocatePoolItem();
}

struct Dummy00e7dc40
{
    void ReleaseStorage_00e7dbc0();
    void* FUN_00e7dc40(unsigned int);
};
void __cdecl _delete(void*, unsigned int);
// Calls FUN_00e7dbc0, then if bit 0 of flags is set frees this with _delete, and returns this.
// @fnv 0x00e7dc40
void* Dummy00e7dc40::FUN_00e7dc40(unsigned int flags)
{
    ReleaseStorage_00e7dbc0();
    if (flags & 1)
        _delete(this, 0x28);
    return this;
}

// @fnv 0x00e7ddf0
unsigned int BeamStage::GetTexCoordIndex() const
{
    int value = 0;
    bool saved = false;
    return m_pTextureState->GetSlotValue(11, &value, &saved) ? static_cast<unsigned int>(value) : m_uiStage;
}

extern "C" __declspec(dllimport) long __stdcall InterlockedIncrement(volatile long*);
extern "C" __declspec(dllimport) long __stdcall InterlockedDecrement(volatile long*);
// @fnv 0x00e7de30
BeamStage::~BeamStage()
{
    ReleaseConstant();
    ResetAndRegister(m_pTextureState);
}

// @fnv 0x00e7fc80
// The pool walks the chain, each block owns its array.
template <>
ShaderBlockPool<NiD3DPass>::Block::~Block()
{
    delete[] entries;
}
// The pool shutdown caller is in a different unit.
template struct ShaderBlockPool<NiD3DPass>::Block;

// @fnv 0x00e89060
bool BeamTextureState::GetSlotValue(int index, int* value, bool* savedSlot)
{
    if (static_cast<unsigned int>(index) >= 33)
        return false;
    const auto slot = BSStageState::stageIndex[index];
    if (slot >= 8 || (!current.enabled[slot] && !saved.enabled[slot]))
        return false;
    *savedSlot = !current.enabled[slot];
    *value = (*savedSlot ? saved : current).values[slot];
    return true;
}

namespace fnv_00e7f7f0 {
struct DummyStruct
{
    unsigned char _pad0[0x14];
    unsigned int m14;
    unsigned int _pad1;
    unsigned int m1c;
    unsigned char NiD3DPass_CheckFreeStages(unsigned int, unsigned int);
};
// @fnv 0x00e7f7f0
// src: COMMUNITY 0x00e7f7f0
unsigned char DummyStruct::NiD3DPass_CheckFreeStages(unsigned int a1, unsigned int a2)
{
    if (BSStageState::maxBlendStages < a1 + m14)
        return 0;
    if (DAT_011bf55c < m1c + a2)
        return 0;
    return DAT_011bf55c >= m14 + a2;
}
}  // namespace fnv_00e7f7f0

void* __cdecl _NiMalloc(unsigned int);
void* __cdecl _memmove(void*, const void*, unsigned int);
struct MyCls
{
    char _pad[0x28];
    unsigned int m28;
    unsigned int m2c;
    void* m30;
    bool m34;
    void SetBuffer(unsigned int, unsigned int, void*, bool);
};
// @fnv 0x00e81ca0
// pdb: NiShaderConstantMapEntry::SetData | NiD3DShaderConstantMap.obj | retail, call graph, low
// pdb note: debug build links it to NiD3DShaderConstantMap::SetD3DDevice
// pdb params: uiDataSize, uiDataStride, pvDataSource, bCopyData
// pdb locals: uiByteSize
void MyCls::SetBuffer(unsigned int uiSize, unsigned int a1, void* pData, bool bCopy)
{
    m28 = uiSize;
    m2c = a1;
    if (bCopy)
    {
        m34 = true;
        NiFree(m30);
        void* p = _NiMalloc(uiSize);
        m30 = p;
        _memmove(p, pData, uiSize);
    }
    else
    {
        m34 = false;
        m30 = pData;
    }
}

inline void DecRef_e7fd20(BeamStage* p)
{
    if (--p->m_uiRefCount == 0)
        p->ReturnToPool();
}

struct TexPtr_e7fd20
{
    BeamStage* m_pObject;
    TexPtr_e7fd20(BeamStage* pObject = 0) : m_pObject(pObject)
    {
        if (m_pObject)
            m_pObject->m_uiRefCount++;
    }
    ~TexPtr_e7fd20()
    {
        if (m_pObject)
            DecRef_e7fd20(m_pObject);
    }
    TexPtr_e7fd20& operator=(BeamStage* pObject)
    {
        if (m_pObject != pObject)
        {
            if (m_pObject)
                DecRef_e7fd20(m_pObject);
            m_pObject = pObject;
            if (m_pObject)
                m_pObject->m_uiRefCount++;
        }
        return *this;
    }
    TexPtr_e7fd20& operator=(const TexPtr_e7fd20& kPtr)
    {
        if (m_pObject != kPtr.m_pObject)
        {
            if (m_pObject)
                DecRef_e7fd20(m_pObject);
            m_pObject = kPtr.m_pObject;
            if (m_pObject)
                m_pObject->m_uiRefCount++;
        }
        return *this;
    }
    bool operator!=(const TexPtr_e7fd20& kPtr) const
    {
        return m_pObject != kPtr.m_pObject;
    }
};

void* __cdecl NiTObjectArray_NiPointer_NiScreenTexture_NiTObjectArray_NiPointer_NiScreenTexture(unsigned int ItemUpdateArray);
void __cdecl FreePointerArray(TexPtr_e7fd20* pBase);

struct TexArray_e7fd20
{
    void* m_pVtbl;
    TexPtr_e7fd20* m_pBase;
    unsigned short m_usMaxSize;
    unsigned short m_usSize;
    unsigned short m_usESize;
    unsigned short m_usGrowBy;
    void NiD3DPass_SetAtGrow(unsigned int uiMaxSize);
};

// Resizes the array to uiMaxSize: releases entries above the new size, reallocates the base, copies existing entries and clears the rest.
// @fnv 0x00e7fd20
// src: COMMUNITY 0x00e7fd20
void TexArray_e7fd20::NiD3DPass_SetAtGrow(unsigned int uiMaxSize)
{
    if (uiMaxSize == m_usMaxSize)
        return;

    unsigned short i;
    if (uiMaxSize < m_usSize)
    {
        for (i = (unsigned short)uiMaxSize; i < m_usSize; i++)
        {
            if (m_pBase[i] != TexPtr_e7fd20(0))
            {
                m_pBase[i] = (BeamStage*)0;
                m_usESize--;
            }
        }
        m_usSize = (unsigned short)uiMaxSize;
    }

    TexPtr_e7fd20* pOldEntries = m_pBase;
    m_usMaxSize = (unsigned short)uiMaxSize;
    if (uiMaxSize > 0)
    {
        m_pBase = (TexPtr_e7fd20*)NiTObjectArray_NiPointer_NiScreenTexture_NiTObjectArray_NiPointer_NiScreenTexture(m_usMaxSize);
        for (i = 0; i < m_usSize; i++)
            m_pBase[i] = pOldEntries[i];
        for (i = m_usSize; i < m_usMaxSize; i++)
            m_pBase[i] = (BeamStage*)0;
    }
    else
    {
        m_pBase = 0;
    }

    FreePointerArray(pOldEntries);
}

namespace BSStageState
{
    unsigned int maxBlendStages = 2;
    static NiDX9Renderer* renderer = nullptr;
    static IDirect3DDevice9* device = nullptr;
    static FnvStartup::DX9RenderState* renderState = nullptr;
    static D3DMATRIX transform = {};
}

#ifndef _WIN64
static_assert(offsetof(NiDX9Renderer, pD3DDevice) == 0x288, "Stage device");
static_assert(offsetof(NiDX9Renderer, pRenderState) == 0x8b8, "Stage render state");
#endif

// @fnv 0x00e7e8d0
void NiD3DTextureStage_SetD3DRenderer(NiDX9Renderer* next)
{
    using namespace BSStageState;
    renderer = next;
    IDirect3DDevice9* nextDevice = next ? next->pD3DDevice : nullptr;
    if (device)
        device->Release();
    device = nextDevice;
    if (device)
        device->AddRef();
    renderState = next ? next->pRenderState : nullptr;
    // A remembered bind on one device is not a bind on its replacement.
    for (auto& texture : textures)
        texture = nullptr;
}

// @fnv 0x00e89670
void ResetAndRegister(BeamTextureState* state)
{
    if (state && state->pooled)
    {
        *state = BeamTextureState();
        state->pooled = 1;
        DAT_0126f9a0->Put(state);
    }
}

struct Matrix4
{
    float m00, m01, m02, m03, m10, m11, m12, m13, m20, m21, m22, m23, m30, m31, m32, m33;
};
struct Texture
{
    int unk00;
};
struct TextureRef
{
    Texture* value;
};
struct Geometry
{
    virtual void v0();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void v21();
    virtual void v22();
    virtual void v23();
    virtual void v24();
    virtual void v25();
    virtual void v26();
    virtual void v27();
    virtual void v28();
    virtual void v29();
    virtual void v30();
    virtual void v31();
    virtual void v32();
    virtual void v33();
    virtual void v34();
    virtual void v35();
    virtual void v36();
    virtual void v37();
    virtual void v38();
    virtual void v39();
    virtual void v40();
    virtual void v41();
    virtual void v42();
    virtual void v43();
    virtual void v44();
    virtual void v45();
    virtual void v46();
    virtual void v47();
    virtual void v48();
    virtual void v49();
    virtual void v50();
    virtual void v51();
    virtual void v52();
    virtual void v53();
    virtual void v54();
    virtual void v55();
    virtual int v56();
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
    int unk2c;
    int unk30;
    int unk34;
    int unk38;
    int unk3c;
    int unk40;
    int unk44;
    int unk48;
    int unk4c;
    int unk50;
    int unk54;
    int unk58;
    int unk5c;
    int unk60;
    int unk64;
    NiTransform transform;
    int unk9c;
    int unka0;
    int unka4;
    int unka8;
    TextureRef* texture;
};
struct Arg
{
    int unk00, unk04, unk08;
    Geometry* geometry;
};
struct Pass
{
    int unk00, unk04, unk08, unk0c, unk10, unk14, unk18, unk1c, unk20;
    BeamStage** stages;
    int unk28, unk2c, unk30, unk34, unk38, unk3c, unk40;
    void* target;
};
extern Pass* DAT_0126f74c;
extern Geometry** DAT_011f91e0;
struct Device
{
    virtual void d0();
    virtual void d1();
    virtual void d2();
    virtual void d3();
    virtual void d4();
    virtual void d5();
    virtual void d6();
    virtual void d7();
    virtual void d8();
    virtual void d9();
    virtual void d10();
    virtual void d11();
    virtual void d12();
    virtual void d13();
    virtual void d14();
    virtual void d15();
    virtual void d16();
    virtual void d17();
    virtual void d18();
    virtual void d19();
    virtual void d20();
    virtual void d21();
    virtual void d22();
    virtual void d23();
    virtual void d24();
    virtual void d25();
    virtual void d26();
    virtual void d27();
    virtual void d28();
    virtual void d29();
    virtual void Draw(void*, int, int, int, int, int, int, NiTransform*, Bound*, int, int);
};
void __cdecl BSUtilities_GetInverseWorldMatrix(NiTransform*, int, Matrix4*);
struct Shader
{
    int unk00, unk04, unk08, unk0c, unk10, unk14, unk18, unk1c, unk20, unk24, unk28, unk2c;
    Device* device;
    Texture* GetTextureByIndex(Geometry*, int);
    void ShadowLightShader_SetupGeometryOpt_WorldViewProj(Geometry*, NiTransform*);
    void UpdateLightShaderConstants(Matrix4*, float);
    void SetupTextureStages(Arg*);
};
// Assigns textures to both texture stages from the geometry, builds a matrix from DAT_011f91e0[0]'s transform, and draws the pass target through the device.
// @fnv 0x00b7ded0
// pdb: ShadowLightShader::SetupGeometry_ADT4_Opt | ShadowLightShader.obj | debug, object-file run extension, low
// pdb params: apState
// pdb locals: pgeometry, d3dInvWorld, apRenderPass, pkStage, aWorld, pprop
void Shader::SetupTextureStages(Arg* arg)
{
    Geometry* geometry = arg->geometry;
    BeamStage* stage = DAT_0126f74c->stages[0];
    stage->m_pkTexture = geometry->texture->value;
    stage->ApplyPairToState(geometry->v56());
    stage = DAT_0126f74c->stages[1];
    stage->m_pkTexture = GetTextureByIndex(geometry, 0);
    stage->ApplyPairToState(geometry->v56());
    DAT_0126f74c->stages[0]->ApplyRenderStateChanges(false);
    DAT_0126f74c->stages[1]->ApplyRenderStateChanges(false);
    Geometry* source = DAT_011f91e0[0];
    NiTransform* transform = &source->transform;
    Matrix4 matrix;
    BSUtilities_GetInverseWorldMatrix(transform, 0, &matrix);
    ShadowLightShader_SetupGeometryOpt_WorldViewProj(source, transform);
    UpdateLightShaderConstants(&matrix, transform->m_fScale);
    // The draw call receives uninitialized scratch storage; no constructor runs.
    float boundStorage[sizeof(Bound) / sizeof(float)];
    Bound& bound = *reinterpret_cast<Bound*>(boundStorage);
    NiTransform output;
    Device* active = device;
    if (active && DAT_0126f74c->target)
        active->Draw(DAT_0126f74c->target, 0, 0, 0, 0, 0, 0, &output, &bound, 0, 1);
}

// NiDX9AdditionalDepthStencilBufferData's constructor: the base constructors are
// inline; the object is then linked into the global list of live objects.
//
// The list node allocated by the pool allocator keeps a back pointer, a forward
// pointer and a back-pointer to the owning object.

struct NiDSBListNode
{
    NiDSBListNode* m_pSecondNode;
    NiDSBListNode* m_next;
    void* m_pOwnerObject;
};

inline NiRefObject::NiRefObject()
{
    m_uiRefCount = 0;
    InterlockedIncrement((volatile long*)&ms_lObjectCount);
}

inline Ni2DBuffer::RendererData::RendererData() throw() : m_pkBuffer(0), m_pkPixelFormat(0)
{
}

// Head / tail of the global list of live objects.
extern NiDSBListNode* DAT_0126f5cc;
extern NiDSBListNode* DAT_0126f5d0;

// The pool object and the critical section that guards the list.
extern int DAT_0126f5d4;
extern int DAT_0126f600;


// Pool allocator: hands out a fresh, zeroed list node.
extern NiDSBListNode* __fastcall NiDSBPoolAddHead(void* pPool);

// Runs the inline base constructors, clears the D3D format, then under a critical section allocates a list node and links it into the global list.
// @fnv 0x00e7d940
// pdb: NiRenderTargetGroup::Create | NiRenderTargetGroup.obj | debug, object-file run extension, low
// pdb params: pkBuffer, apkRenderer, bUseDefaultDepthStencil, bCreateCompatibleDepthStencil
// pdb locals: pkRenderer, pkDSBuffer
NiDX9AdditionalDepthStencilBufferData::NiDX9AdditionalDepthStencilBufferData() throw() : m_eCreateFormat(0)
{
    EnterCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(&DAT_0126f600));
    NiDSBListNode* pNode = NiDSBPoolAddHead(&DAT_0126f5d4);
    pNode->m_pOwnerObject = this;
    pNode->m_next = 0;
    pNode->m_pSecondNode = DAT_0126f5cc;
    if (DAT_0126f5cc)
        DAT_0126f5cc->m_next = pNode;
    else
        DAT_0126f5d0 = pNode;
    DAT_0126f5d4 = DAT_0126f5d4 + 1;
    DAT_0126f5cc = pNode;
    LeaveCriticalSection(reinterpret_cast<CRITICAL_SECTION*>(&DAT_0126f600));
}


// The native renderer registers the common stage device and state directly;
// the legacy shader interface also retains a pass-specific device reference.
static IDirect3DDevice9* PassDevice()
{
    return passRenderer ? passDevice : BSStageState::device;
}

static FnvStartup::DX9RenderState* PassState()
{
    return passRenderer ? passRenderState : BSStageState::renderState;
}

// @fnv 0x00e7dd50
// src: COMMUNITY 0x00e7dd50
void __cdecl NiD3DTextureStage_DisableStage(int start)
{
    using namespace BSStageState;
    if (!device || !renderState)
        return;
    unsigned i = static_cast<unsigned>(start);
    for (; i < maxBlendStages || i < DAT_011bf560; ++i)
    {
        device->SetTexture(i, nullptr);
        if (i < sizeof(textures) / sizeof(textures[0]))
            textures[i] = nullptr;
        if (i < maxBlendStages)
        {
            renderState->SetStage(i, D3DTSS_COLOROP, D3DTOP_DISABLE);
            renderState->SetStage(i, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
            renderState->SetStage(i, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
        }
    }
}

// @fnv 0x00e7de90
void BeamStage::ApplyPairToState(unsigned int index)
{
    m_pTextureState->NiD3DTextureStageGroup_SetSamplerState(1, BSStageState::addresses[index].u, 0, false);
    m_pTextureState->NiD3DTextureStageGroup_SetSamplerState(2, BSStageState::addresses[index].v, 0, false);
}

// @fnv 0x00e7def0
void BeamStage::NiD3DTextureStage_SetFilterMode(unsigned int mode)
{
    const auto& filter = BSStageState::filters[mode];
    m_pTextureState->NiD3DTextureStageGroup_SetSamplerState(5, filter.magFilter, 0, false);
    m_pTextureState->NiD3DTextureStageGroup_SetSamplerState(6, filter.minFilter, 0, false);
    m_pTextureState->NiD3DTextureStageGroup_SetSamplerState(7, filter.mipFilter, 0, false);
    unk00 = mode;
}

// The native renderer has a state cache, not the original DX9 vtable.
void BSStageState::SetGroupStage(unsigned stage, unsigned key, unsigned value)
{
    groupRenderer->SetStage(stage, static_cast<D3DTEXTURESTAGESTATETYPE>(key), value);
}

void BSStageState::SetGroupSampler(unsigned stage, unsigned key, unsigned value)
{
    groupRenderer->SetSampler(stage, static_cast<D3DSAMPLERSTATETYPE>(key), value);
}

// @fnv 0x00e7ea00
void BeamStage::ApplyPassState()
{
    using namespace BSStageState;
    if (m_uiStage < maxBlendStages)
        renderState->SetStage(m_uiStage, D3DTSS_TEXCOORDINDEX, GetTexCoordIndex());

    bool mipmaps = false, nonPowerOfTwo = false;
    auto* texture = m_pkTexture ? GetTextureData(*renderer, *static_cast<NiTexture*>(m_pkTexture),
                                               mipmaps, nonPowerOfTwo) : nullptr;
    device->SetTexture(m_uiStage, texture);
    if (texture)
    {
        if (!mipmaps)
            renderState->SetSampler(m_uiStage, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
        SendDeviceCommands(nonPowerOfTwo);
        BindTexture();
    }
    if (unk00 == 6)
        device->SetSamplerState(m_uiStage, D3DSAMP_MAXANISOTROPY, maxAnisotropy);
}

// 0x00e91190. The PC renderer obtains its +0x5d5 flag from bit 7 of
// the D3D device's creation behavior (0x00e7338a). A change in processing
// mode invalidates the current vertex shader (0x00e90e70).
static void SetPassSoftwareVP(IDirect3DDevice9& device, bool software)
{
    D3DDEVICE_CREATION_PARAMETERS creation{};
    if (SUCCEEDED(device.GetCreationParameters(&creation)) &&
        (creation.BehaviorFlags & D3DCREATE_MIXED_VERTEXPROCESSING) &&
        !!device.GetSoftwareVertexProcessing() != software)
    {
        device.SetSoftwareVertexProcessing(software);
        device.SetVertexShader(nullptr);
    }
}

// @fnv 0x00e7f860
unsigned NiD3DPass::SetupRenderingPass(
    NiGeometry*, const NiSkinInstance*, NiGeometryBufferData*, const NiPropertyState*,
    const NiDynamicEffectState*, const NiTransform*, const NiBound*, unsigned)
{
    if (auto* device = PassDevice())
    {
        const auto* vertex = m_spVertexShader.m_pObject;
        SetPassSoftwareVP(*device, vertex ? vertex->UsesSoftwareVP() : m_bSoftwareVP);
    }
    if (m_pkRenderStateGroup)
        m_pkRenderStateGroup->ApplyGroupEntries();

    unsigned result = 0;
    unsigned i = 0;
    for (; i < m_kStages.m_usSize; ++i)
    {
        auto* stage = m_kStages.m_pBase[i].m_pObject;
        if (!stage)
            break;
        if (stage->m_bEnableState)
            result = stage->ApplyRenderStateChanges(false);
    }
    if (i < DAT_011bf560)
        NiD3DTextureStage_DisableStage(i);
    return result;
}

// @fnv 0x00e7fea0
NiD3DPass::~NiD3DPass()
{
    D3DRenderStateGroup::ReleaseRenderStateGroup(m_pkRenderStateGroup);
    ReleasePassReference(m_spPixelConstantMap);
    _NiFree_00aa10f0(m_pcPixelShaderProgramFile);
    _NiFree_00aa10f0(m_pcPixelShaderEntryPoint);
    _NiFree_00aa10f0(m_pcPixelShaderTarget);
    ReleasePassReference(m_spPixelShader);
    ReleasePassReference(m_spVertexConstantMap);
    _NiFree_00aa10f0(m_pcVertexShaderProgramFile);
    _NiFree_00aa10f0(m_pcVertexShaderEntryPoint);
    _NiFree_00aa10f0(m_pcVertexShaderTarget);
    ReleasePassReference(m_spVertexShader);
    m_kStages.RemoveAll();
    m_uiCurrentStage = m_uiStageCount = m_uiTexturesPerPass = 0;
}

namespace fnv_00b7c7b0 {
struct Vec3f
{
    float x;
    float y;
    float z;
};

// 0x011f91e0 holds the current geometry/pass context; +0x0c is its geometry, as in rw_b7e1::DrawArg.
struct GeometryDrawContext
{
    int unk00;
    int unk04;
    int unk08;
    void* unk0C;
};

struct GeomStub
{
    int unk00;
    int unk04;
    int unk08;
    int unk0C;
    int unk10;
    int unk14;
    int unk18;
    int unk1C;
    int unk20;
    int unk24;
    int unk28;
    int unk2C;
    int unk30;
    int unk34;
    int unk38;
    int unk3C;
    int unk40;
    int unk44;
    int unk48;
    int unk4C;
    int unk50;
    int unk54;
    int unk58;
    int unk5C;
    int unk60;
    int unk64;
    int unk68;
    int unk6C;
    int unk70;
    int unk74;
    int unk78;
    int unk7C;
    int unk80;
    int unk84;
    int unk88;
    int unk8C;
    int unk90;
    int unk94;
    int unk98;
    int unk9C;
    int unkA0;
    int unkA4;
    int unkA8;
    int unkAC;
    int unkB0;
    int unkB4;
    int unkB8;
    int unkBC;
    int unkC0;
    int unkC4;
    int unkC8;
    int unkCC;
    int unkD0;
    int unkD4;
    int unkD8;
    int unkDC;
    int unkE0;
    int unkE4;
    int unkE8;
    int unkEC;
    Vec3f kTranslate;
};

struct BloodSplatterStub
{
    int unk00;
    int unk04;
    int unk08;
    int unk0C;
    int unk10;
    int unk14;
    int unk18;
    int unk1C;
    int unk20;
    int unk24;
    int unk28;
    int unk2C;
    int unk30;
    int unk34;
    int unk38;
    int unk3C;
    int unk40;
    int unk44;
    int unk48;
    int unk4C;
    int unk50;
    int unk54;
    int unk58;
    void* unk5C;
};

struct BloodSplatterHubStub
{
    int unk00;
    int unk04;
    int unk08;
    int unk0C;
    int unk10;
    int unk14;
    int unk18;
    int unk1C;
    void* unk20;
};

extern "C" GeometryDrawContext* DAT_011f91e0;
extern "C" BloodSplatterStub* DAT_0126f74c;

void __stdcall D3DXVec3TransformNormal_00ee6df2(Vec3f* out, Vec3f* in, unsigned int param);
void __stdcall D3DXVec3Normalize_00ee6dec(float* a, Vec3f* b);

// @fnv 0x00b7c7b0
// src: XBOX_DEBUG_PDB 0x00b7c7b0 (was COMMUNITY)
// pdb: ShadowLightShader::SetupGeometryOpt_LightDir | ShadowLightShader.obj | debug, call graph, high
// pdb params: aInvworld
// pdb locals: vLightDir, psslLight, pdirLight, vLightObjectDir, apRenderPass
void __stdcall ShadowLightShader_SetupGeometryOpt_LightDir(unsigned int aInvworld)
{
    void* owner = DAT_011f91e0->unk0C;
    void** ownerVt = *(void***)owner;
    Vec3f* pSrcTranslate = &((GeomStub*)ownerVt[0x3e])->kTranslate;

    volatile float scaledY = (float)(pSrcTranslate->y * -1.0);
    float scaledZ = (float)(pSrcTranslate->z * -1.0);

    Vec3f v1;
    v1.x = (float)(pSrcTranslate->x * -1.0);
    v1.y = scaledY;
    v1.z = scaledZ;

    Vec3f out;
    D3DXVec3TransformNormal_00ee6df2(&out, &v1, aInvworld);
    D3DXVec3Normalize_00ee6dec(&v1.x, &out);

    BloodSplatterHubStub* hub = (BloodSplatterHubStub*)DAT_0126f74c->unk5C;
    void* obj = hub->unk20;
    void** objVt = *(void***)obj;
    ((void(__stdcall*)(void*, int, Vec3f*, int))objVt[0x178 / 4])(obj, 0x19, &out, 1);
}
}  // namespace fnv_00b7c7b0


struct D3D9DeviceInterface
{
    virtual void v000(), v004(), v008(), v00C(), v010(), v014(), v018(), v01C();
    virtual void v020(), v024(), v028(), v02C(), v030(), v034(), v038(), v03C();
    virtual void v040(), v044(), v048(), v04C(), v050(), v054(), v058(), v05C();
    virtual void v060(), v064(), v068(), v06C(), v070(), v074(), v078(), v07C();
    virtual void v080(), v084(), v088(), v08C(), v090(), v094(), v098(), v09C();
    virtual void v0A0(), v0A4(), v0A8(), v0AC(), v0B0(), v0B4(), v0B8(), v0BC();
    virtual void v0C0(), v0C4(), v0C8(), v0CC(), v0D0(), v0D4(), v0D8(), v0DC();
    virtual void v0E0(), v0E4(), v0E8(), v0EC(), v0F0(), v0F4(), v0F8(), v0FC();
    virtual void v100(), v104(), v108(), v10C(), v110(), v114(), v118(), v11C();
    virtual void v120(), v124(), v128(), v12C(), v130(), v134(), v138(), v13C();
    virtual void v140(), v144(), v148(), v14C(), v150(), v154(), v158(), v15C();
    virtual void v160(), v164(), v168(), v16C(), v170(), v174();
    virtual long __stdcall SetVertexShaderConstantF(unsigned int auiStart, const float* apData, unsigned int auiCount);
};

struct BSDeviceHolder
{
    int unk000, unk004, unk008, unk00C, unk010, unk014, unk018, unk01C;
    D3D9DeviceInterface* pDevice;
};

struct S
{
    int unk000, unk004, unk008, unk00C, unk010, unk014, unk018, unk01C;
    int unk020;
    BeamStage** ppPasses;
    int unk028, unk02C, unk030, unk034, unk038, unk03C, unk040;
    void* m_pOpaqueData;
    int unk048, unk04C, unk050, unk054, unk058;
    BSDeviceHolder* pDeviceHolder;
};

extern S* g_bsShaderPassContext;

struct BSProperty
{
    BSTexture* pTexture;
};

struct BSGeom
{
    virtual void v000(), v004(), v008(), v00C(), v010(), v014(), v018(), v01C();
    virtual void v020(), v024(), v028(), v02C(), v030(), v034(), v038(), v03C();
    virtual void v040(), v044(), v048(), v04C(), v050(), v054(), v058(), v05C();
    virtual void v060(), v064(), v068(), v06C(), v070(), v074(), v078(), v07C();
    virtual void v080(), v084(), v088(), v08C(), v090(), v094(), v098(), v09C();
    virtual void v0A0(), v0A4(), v0A8(), v0AC(), v0B0(), v0B4(), v0B8(), v0BC();
    virtual void v0C0(), v0C4(), v0C8(), v0CC(), v0D0(), v0D4(), v0D8(), v0DC();
    virtual unsigned int GetModelData();
    int unk004, unk008, unk00C, unk010, unk014, unk018, unk01C;
    int unk020, unk024, unk028, unk02C, unk030, unk034, unk038, unk03C;
    int unk040, unk044, unk048, unk04C, unk050, unk054, unk058, unk05C;
    int unk060, unk064, unk068, unk06C, unk070, unk074, unk078, unk07C;
    int unk080, unk084, unk088, unk08C, unk090, unk094, unk098, unk09C;
    int unk0A0, unk0A4, unk0A8;
    BSProperty* pProperty;
};

struct BSTransform
{
    int unk000, unk004, unk008, unk00C, unk010, unk014, unk018, unk01C;
    int unk020, unk024, unk028, unk02C;
    float fScale;
};

struct BSCamera
{
    int unk000, unk004, unk008, unk00C, unk010, unk014, unk018, unk01C;
    int unk020, unk024, unk028, unk02C, unk030, unk034, unk038, unk03C;
    int unk040, unk044, unk048, unk04C, unk050, unk054, unk058, unk05C;
    int unk060, unk064;
    BSTransform kWorld;
};

struct BSCameraHolder
{
    BSCamera* pCamera;
    char cUnk04, cUnk05, cUnk06, cUnk07, cUnk08;
    unsigned char ucLevel;
};

extern BSCameraHolder* g_pBSCameraHolder;

struct BSVec4
{
    float x, y, z, w;
};

struct SwizzledMatrix
{
    float m[4][4];
};

struct BSLightOut
{
    float f[13];
};

extern BSVec4 g_kBSOrigin;

struct BSShaderParam
{
    int unk00;
    int unk04;
    int iUnk08;
    BSGeom* pGeom;
};

struct BSLightHandler
{
    virtual void v000(), v004(), v008(), v00C(), v010(), v014(), v018(), v01C();
    virtual void v020(), v024(), v028(), v02C(), v030(), v034(), v038(), v03C();
    virtual void v040(), v044(), v048(), v04C(), v050(), v054(), v058(), v05C();
    virtual void v060(), v064(), v068(), v06C(), v070(), v074();
    virtual void Apply(void* apLightData, int a1, int a2, int a3, int a4, int a5, int a6, BSLightOut* apOut,
                       BSVec4* apVec, int a7, int a8);
};

void __cdecl BSBuildMatrix(BSTransform* aWorld, int apSkin, SwizzledMatrix* aOut);
BSVec4* __stdcall BSTransformCoord(BSVec4* apOut, const BSVec4* apIn, const SwizzledMatrix* apMatrix);



// Assigns textures and geometry to both render passes, resets them, builds the camera matrix, sets the vertex shader constant, and applies the light handler.
// @fnv 0x00b7dfe0
void BSShader::SetupShaderPasses(BSShaderParam* apParam)
{
    BSGeom* pGeom = apParam->pGeom;
    BeamStage* pPass = g_bsShaderPassContext->ppPasses[0];
    pPass->m_pkTexture = pGeom->pProperty->pTexture;
    pPass->ApplyPairToState(pGeom->GetModelData());
    pPass = g_bsShaderPassContext->ppPasses[1];
    pPass->m_pkTexture = GetTexture(pGeom, 0);
    pPass->ApplyPairToState(pGeom->GetModelData());
    g_bsShaderPassContext->ppPasses[0]->ApplyRenderStateChanges(false);
    g_bsShaderPassContext->ppPasses[1]->ApplyRenderStateChanges(false);

    BSCameraHolder* pHolder = g_pBSCameraHolder;
    BSCamera* pCamera = pHolder->pCamera;
    BSTransform* pTransform = &pCamera->kWorld;
    SwizzledMatrix kMatrix;
    BSBuildMatrix(pTransform, 0, &kMatrix);
    SetupCamera(pCamera, pTransform);
    SetupMatrix(&kMatrix, pTransform->fScale, apParam->iUnk08);

    BSVec4 kPos;
    float fW = (float)pHolder->ucLevel - 1.0;
    BSTransformCoord(&kPos, &g_kBSOrigin, &kMatrix);
    kPos.w = fW;
    g_bsShaderPassContext->pDeviceHolder->pDevice->SetVertexShaderConstantF(0x10, &kPos.x, 1);

    BSLightOut kLight;
    BSLightHandler* pHandler = reinterpret_cast<BSLightHandler*>(m_spPixelConstantMap.m_pObject);
    if (pHandler && g_bsShaderPassContext->m_pOpaqueData)
        pHandler->Apply(g_bsShaderPassContext->m_pOpaqueData, 0, 0, 0, 0, 0, 0, &kLight, &kPos, 0, 1);
}

// @fnv 0x00e7dc90
void BeamStage::SendDeviceCommands(bool nonPowerOfTwo)
{
    using namespace BSStageState;
    if (!nonPowerOfTwo || (renderer->GetFlags() & 8) || !(renderer->GetFlags() & 4))
        return;

    renderState->SetSampler(m_uiStage, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
    renderState->SetSampler(m_uiStage, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
    for (unsigned int i = 0; i < 8; ++i)
    {
        renderState->SetState(D3DRS_WRAP0 + i, 0, false, false);
        renderState->SetState(D3DRS_WRAP8 + i, 0, false, false);
    }
}

bool __stdcall NiD3DTextureStage_CalculateTransformationMatrix(int mode, float* matrix);

// @fnv 0x00e7e940
void BeamStage::BindTexture()
{
    using namespace BSStageState;
    if (m_uiStage >= maxBlendStages)
        return;
    if (!m_byte5e)
    {
        renderState->SetStage(m_uiStage, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
        return;
    }
    const auto mode = m_uiState & 0xf0000000;
    if (mode > 0x20000000)
        return;
    float* input = mode == 0x10000000 ? m_pConstant->transform : m_transform;
    const auto op = mode ? m_uiState & 0x0fffffff : 0;
    const auto slot = static_cast<D3DTRANSFORMSTATETYPE>(D3DTS_TEXTURE0 + m_uiStage);
    if (!op)
        device->SetTransform(slot, reinterpret_cast<const D3DMATRIX*>(input));
    else if (NiD3DTextureStage_CalculateTransformationMatrix(op, input))
        device->SetTransform(slot, &transform);
}

extern int DAT_0109b220;

typedef int(__stdcall* FnvInterlockedOperation)(void*);
extern FnvInterlockedOperation DAT_00fdf1c0;
extern FnvInterlockedOperation DAT_00fdf1c4;

void __cdecl NiShaderFactory_ReleaseGlobalShaderConstant(int* kKey);
void __cdecl ResetAndRegister(void* value);
void __cdecl NiMemObject_ReleaseStorage_00aa1490(void* value, unsigned int size);
void __cdecl FUN_00aa1460(void* value, unsigned int size);

struct Holder
{
    int unk00;
    int unk04;
    int name;
};

struct HolderRef
{
    Holder* holder;
    void Release()
    {
        Holder* h = holder;
        if (h)
        {
            if (h->name != DAT_0109b220)
                DAT_00fdf1c0((void*)(h->name - 8));
            int value = h->name;
            NiShaderFactory_ReleaseGlobalShaderConstant(&value);
            if (value != DAT_0109b220)
                DAT_00fdf1c4((void*)(value - 8));
        }
    }
};

struct RenderRef
{
    void* renderGroup;
    void Release()
    {
        ResetAndRegister(renderGroup);
    }
};

struct Element
{
    int unk00, unk04, unk08, unk0c;
    RenderRef render;
    int unk14;
    HolderRef holder;
    int unk1c, unk20, unk24, unk28, unk2c, unk30, unk34, unk38, unk3c;
    int unk40, unk44, unk48, unk4c, unk50, unk54, unk58, unk5c, unk60, unk64;

    void UpdateReferenceState_00e7de30();
    void* FUN_00e7e7c0(unsigned int flags);

    void Release()
    {
        RenderRef& r = render;
        holder.Release();
        r.Release();
    }
};

// In array mode releases the preceding count of elements; otherwise calls FUN_00e7de30, then conditionally calls a helper and returns a pointer.
// @fnv 0x00e7e7c0
void* Element::FUN_00e7e7c0(unsigned int flags)
{
    if (flags & 2)
    {
        int* base = (int*)this - 1;
        int count = *base;
        Element* end = this + count;
        while (--count >= 0)
        {
            --end;
            end->Release();
        }
        if (flags & 1)
            NiMemObject_ReleaseStorage_00aa1490(base, 0x68);
        return base;
    }
    UpdateReferenceState_00e7de30();
    if (flags & 1)
        FUN_00aa1460(this, 0x68);
    return this;
}

namespace fnv_00e7fb80 {
class StageReturn
{
  public:
    int unk00;
    int unk04;
    int unk08;
    int unk0C;
    int unk10;
    int unk14;
    int unk18;
    int unk1C;
    int unk20;
    int unk24;
    int unk28;
    int unk2C;
    int unk30;
    int unk34;
    int unk38;
    int unk3C;
    int unk40;
    int unk44;
    int unk48;
    int unk4C;
    int unk50;
    int unk54;
    int unk58;
    int unk5C;
    unsigned int m_uiRefCount;
    void ReturnToPool();
    void DecRefCount()
    {
        if (--m_uiRefCount == 0)
            ReturnToPool();
    }
};
struct StagePtr
{
    StageReturn* m_pObject;
    StagePtr(StageReturn* p = 0) : m_pObject(p)
    {}
    ~StagePtr()
    {
        if (m_pObject != 0)
            m_pObject->DecRefCount();
    }
    StagePtr& operator=(const StagePtr& rhs)
    {
        if (m_pObject != rhs.m_pObject)
        {
            if (m_pObject != 0)
                m_pObject->DecRefCount();
            m_pObject = rhs.m_pObject;
            if (m_pObject)
                ++m_pObject->m_uiRefCount;
        }
        return *this;
    }
};
extern "C" unsigned int DAT_0126f734;
extern "C" StagePtr DAT_0126f730;
extern "C" void __cdecl FUN_00fde350();
extern "C" int __cdecl atexit(void(__cdecl*)());
struct StageArrayStorage_e7fea0
{
    void* m_pVtbl;
    StagePtr* m_pBase;
    unsigned short m_usMaxSize;
    unsigned short m_usSize;
    unsigned short m_usESize;
    unsigned short m_usGrowBy;
    void Set(unsigned int index, const StagePtr& value);
};
// Sets the StagePtr at the given index, growing the array if needed and updating the element count when the value differs from the default.
// @fnv 0x00e7fb80
// pdb: NiD3DPass::SetupRenderingPass | NiD3DPass.obj | debug, object-file run extension, low
// pdb params: pkGeometry, pkSkin, pkBuffData, pkState, pkEffects, kWorld, kWorldBound, uiPass
// pdb locals: uiRet, uiNumStages, ui, kErr, pkStage
void StageArrayStorage_e7fea0::Set(unsigned int index, const StagePtr& value)
{
    if (!(DAT_0126f734 & 1))
    {
        DAT_0126f734 |= 1;
        DAT_0126f730.m_pObject = 0;
        atexit(FUN_00fde350);
    }
    if (index >= m_usSize)
    {
        m_usSize = index + 1;
        if (value.m_pObject != DAT_0126f730.m_pObject)
            ++m_usESize;
    }
    else
    {
        if (value.m_pObject != DAT_0126f730.m_pObject)
        {
            if (m_pBase[index].m_pObject == DAT_0126f730.m_pObject)
                ++m_usESize;
        }
        else
        {
            if (m_pBase[index].m_pObject != DAT_0126f730.m_pObject)
                --m_usESize;
        }
    }
    m_pBase[index] = value;
}
}  // namespace fnv_00e7fb80

// The sixteen output words form one D3D matrix shared by texture transforms.
// @fnv 0x00e7df90
// src: COMMUNITY 0x00e7df90
bool __stdcall NiD3DTextureStage_CalculateTransformationMatrix(int mode, float* m)
{
    bool result = true;
    switch (mode)
    {
    case 1: {
        float* pMatrix = (float*)BSStageState::renderer;
        {
            double term0 = pMatrix[0x291] * m[4];
            double term1 = ((volatile float*)pMatrix)[0x290];
            term1 *= m[0];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x292] * m[8];
            BSStageState::transform.m[0][0] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x295];
            term0 *= m[4];
            double term1 = ((volatile float*)m)[0];
            term1 *= pMatrix[0x294];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x296] * m[8];
            BSStageState::transform.m[1][0] = term0;
        }
        {
            double term0 = ((volatile float*)m)[4];
            term0 *= pMatrix[0x299];
            double term1 = ((volatile float*)pMatrix)[0x298];
            term1 *= m[0];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x29a] * m[8];
            BSStageState::transform.m[2][0] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x290];
            term0 *= m[1];
            double term1 = ((volatile float*)pMatrix)[0x291];
            term1 *= m[5];
            term0 += term1;
            term0 += (double)((volatile float*)m)[9] * pMatrix[0x292];
            BSStageState::transform.m[0][1] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x295];
            term0 *= m[5];
            double term1 = ((volatile float*)pMatrix)[0x294];
            term1 *= m[1];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x296] * m[9];
            BSStageState::transform.m[1][1] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x298];
            term0 *= m[1];
            double term1 = ((volatile float*)m)[5];
            term1 *= pMatrix[0x299];
            term0 += term1;
            term0 += (double)((volatile float*)m)[9] * pMatrix[0x29a];
            BSStageState::transform.m[2][1] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x290];
            term0 *= m[2];
            double term1 = ((volatile float*)pMatrix)[0x291];
            term1 *= m[6];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x292] * m[10];
            BSStageState::transform.m[0][2] = term0;
        }
        {
            double term0 = ((volatile float*)m)[2];
            term0 *= pMatrix[0x294];
            double term1 = ((volatile float*)pMatrix)[0x295];
            term1 *= m[6];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x296] * m[10];
            BSStageState::transform.m[1][2] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x299];
            term0 *= m[6];
            double term1 = ((volatile float*)pMatrix)[0x298];
            term1 *= m[2];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x29a] * m[10];
            BSStageState::transform.m[2][2] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x29d];
            term0 *= m[4];
            double term1 = ((volatile float*)m)[0];
            term1 *= pMatrix[0x29c];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x29e] * m[8];
            double term3 = m[12];
            term0 += term3;
            BSStageState::transform.m[3][0] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x29d];
            term0 *= m[5];
            double term1 = ((volatile float*)pMatrix)[0x29c];
            term1 *= m[1];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x29e] * m[9];
            double term3 = m[13];
            term0 += term3;
            BSStageState::transform.m[3][1] = term0;
        }
        {
            double term0 = ((volatile float*)m)[2];
            term0 *= pMatrix[0x29c];
            double term1 = ((volatile float*)pMatrix)[0x29d];
            term1 *= m[6];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x29e] * m[10];
            double term3 = m[14];
            term0 += term3;
            BSStageState::transform.m[3][2] = term0;
        }
        BSStageState::transform.m[0][3] = 0.0f;
        BSStageState::transform.m[1][3] = 0.0f;
        BSStageState::transform.m[2][3] = 0.0f;
        BSStageState::transform.m[3][3] = 0.0f;
        break;
    }
    case 2: {
        float* pMatrix = (float*)BSStageState::renderer;
        {
            double term0 = m[4] * pMatrix[0x291];
            double term1 = ((volatile float*)pMatrix)[0x290];
            term1 *= m[0];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x292] * m[8];
            BSStageState::transform.m[0][0] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x295];
            term0 *= m[4];
            double term1 = ((volatile float*)m)[0];
            term1 *= pMatrix[0x294];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x296] * m[8];
            BSStageState::transform.m[1][0] = term0;
        }
        {
            double term0 = ((volatile float*)m)[4];
            term0 *= pMatrix[0x299];
            double term1 = ((volatile float*)pMatrix)[0x298];
            term1 *= m[0];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x29a] * m[8];
            BSStageState::transform.m[2][0] = term0;
        }
        {
            double term0 = ((volatile float*)m)[5];
            term0 *= pMatrix[0x291];
            double term1 = ((volatile float*)pMatrix)[0x290];
            term1 *= m[1];
            term0 += term1;
            term0 += (double)((volatile float*)m)[9] * pMatrix[0x292];
            BSStageState::transform.m[0][1] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x295];
            term0 *= m[5];
            double term1 = ((volatile float*)pMatrix)[0x294];
            term1 *= m[1];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x296] * m[9];
            BSStageState::transform.m[1][1] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x298];
            term0 *= m[1];
            double term1 = ((volatile float*)m)[5];
            term1 *= pMatrix[0x299];
            term0 += term1;
            term0 += (double)((volatile float*)m)[9] * pMatrix[0x29a];
            BSStageState::transform.m[2][1] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x290];
            term0 *= m[2];
            double term1 = ((volatile float*)m)[6];
            term1 *= pMatrix[0x291];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x292] * m[10];
            BSStageState::transform.m[0][2] = term0;
        }
        {
            double term0 = ((volatile float*)m)[2];
            term0 *= pMatrix[0x294];
            double term1 = ((volatile float*)pMatrix)[0x295];
            term1 *= m[6];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x296] * m[10];
            BSStageState::transform.m[1][2] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x299];
            term0 *= m[6];
            double term1 = ((volatile float*)pMatrix)[0x298];
            term1 *= m[2];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x29a] * m[10];
            BSStageState::transform.m[2][2] = term0;
        }
        {
            double term0 = ((volatile float*)m)[4];
            term0 *= pMatrix[0x29d];
            double term1 = ((volatile float*)pMatrix)[0x29c];
            term1 *= m[0];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x29e] * m[8];
            double term3 = m[12];
            term0 += term3;
            BSStageState::transform.m[3][0] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x29c];
            term0 *= m[1];
            double term1 = ((volatile float*)m)[5];
            term1 *= pMatrix[0x29d];
            term0 += term1;
            term0 += (double)((volatile float*)m)[9] * pMatrix[0x29e];
            double term3 = m[13];
            term0 += term3;
            BSStageState::transform.m[3][1] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x29d];
            term0 *= m[6];
            double term1 = ((volatile float*)pMatrix)[0x29c];
            term1 *= m[2];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x29e] * m[10];
            double term3 = m[14];
            term0 += term3;
            BSStageState::transform.m[3][2] = term0;
        }
        BSStageState::transform.m[0][3] = 0.0f;
        BSStageState::transform.m[1][3] = 0.0f;
        BSStageState::transform.m[2][3] = 0.0f;
        BSStageState::transform.m[3][3] = 0.0f;
        break;
    }
    case 3: {
        float* pMatrix = (float*)BSStageState::renderer;
        {
            double term0 = m[4] * pMatrix[0x291];
            double term1 = ((volatile float*)pMatrix)[0x290];
            term1 *= m[0];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x292] * m[8];
            BSStageState::transform.m[0][0] = term0;
        }
        {
            double term0 = ((volatile float*)m)[4];
            term0 *= pMatrix[0x295];
            double term1 = ((volatile float*)pMatrix)[0x294];
            term1 *= m[0];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x296] * m[8];
            BSStageState::transform.m[1][0] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x299];
            term0 *= m[4];
            double term1 = ((volatile float*)m)[0];
            term1 *= pMatrix[0x298];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x29a] * m[8];
            BSStageState::transform.m[2][0] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x290];
            term0 *= m[1];
            double term1 = ((volatile float*)m)[5];
            term1 *= pMatrix[0x291];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x292] * m[9];
            BSStageState::transform.m[0][1] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x294];
            term0 *= m[1];
            double term1 = ((volatile float*)m)[5];
            term1 *= pMatrix[0x295];
            term0 += term1;
            term0 += (double)((volatile float*)m)[9] * pMatrix[0x296];
            BSStageState::transform.m[1][1] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x299];
            term0 *= m[5];
            double term1 = ((volatile float*)pMatrix)[0x298];
            term1 *= m[1];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x29a] * m[9];
            BSStageState::transform.m[2][1] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x290];
            term0 *= m[2];
            double term1 = ((volatile float*)pMatrix)[0x291];
            term1 *= m[6];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x292] * m[10];
            BSStageState::transform.m[0][2] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x295];
            term0 *= m[6];
            double term1 = ((volatile float*)pMatrix)[0x294];
            term1 *= m[2];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x296] * m[10];
            BSStageState::transform.m[1][2] = term0;
        }
        {
            double term0 = ((volatile float*)m)[2];
            term0 *= pMatrix[0x298];
            double term1 = ((volatile float*)pMatrix)[0x299];
            term1 *= m[6];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x29a] * m[10];
            BSStageState::transform.m[2][2] = term0;
        }
        BSStageState::transform.m[3][0] = m[12];
        BSStageState::transform.m[3][1] = m[13];
        BSStageState::transform.m[3][2] = m[14];
        BSStageState::transform.m[0][3] = 0.0f;
        BSStageState::transform.m[1][3] = 0.0f;
        BSStageState::transform.m[2][3] = 0.0f;
        BSStageState::transform.m[3][3] = 0.0f;
        break;
    }
    case 4: {
        BSStageState::transform = {};
        BSStageState::transform.m[1][1] = 0.5f;
        BSStageState::transform.m[2][0] = 0.5f;
        BSStageState::transform.m[3][0] = 0.5f;
        BSStageState::transform.m[3][1] = 0.5f;
        break;
    }
    case 5: {
        float* pMatrix = (float*)BSStageState::renderer;
        {
            double term0 = pMatrix[0x291] * m[4];
            double term1 = ((volatile float*)m)[0];
            term1 *= pMatrix[0x290];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x292] * m[8];
            BSStageState::transform.m[0][0] = term0;
        }
        {
            double term0 = ((volatile float*)m)[4];
            term0 *= pMatrix[0x295];
            double term1 = ((volatile float*)pMatrix)[0x294];
            term1 *= m[0];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x296] * m[8];
            BSStageState::transform.m[1][0] = term0;
        }
        {
            double term0 = ((volatile float*)m)[4];
            term0 *= pMatrix[0x299];
            double term1 = ((volatile float*)pMatrix)[0x298];
            term1 *= m[0];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x29a] * m[8];
            BSStageState::transform.m[2][0] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x291];
            term0 *= m[5];
            double term1 = ((volatile float*)m)[1];
            term1 *= pMatrix[0x290];
            term0 += term1;
            term0 += (double)((volatile float*)m)[9] * pMatrix[0x292];
            BSStageState::transform.m[0][1] = term0;
        }
        {
            double term0 = ((volatile float*)m)[5];
            term0 *= pMatrix[0x295];
            double term1 = ((volatile float*)pMatrix)[0x294];
            term1 *= m[1];
            term0 += term1;
            term0 += (double)((volatile float*)m)[9] * pMatrix[0x296];
            BSStageState::transform.m[1][1] = term0;
        }
        {
            double term0 = ((volatile float*)m)[5];
            term0 *= pMatrix[0x299];
            double term1 = ((volatile float*)pMatrix)[0x298];
            term1 *= m[1];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x29a] * m[9];
            BSStageState::transform.m[2][1] = term0;
        }
        {
            double term0 = ((volatile float*)m)[2];
            term0 *= pMatrix[0x290];
            double term1 = ((volatile float*)pMatrix)[0x291];
            term1 *= m[6];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x292] * m[10];
            BSStageState::transform.m[0][2] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x294];
            term0 *= m[2];
            double term1 = ((volatile float*)pMatrix)[0x295];
            term1 *= m[6];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x296] * m[10];
            BSStageState::transform.m[1][2] = term0;
        }
        {
            double term0 = ((volatile float*)m)[6];
            term0 *= pMatrix[0x299];
            double term1 = ((volatile float*)m)[2];
            term1 *= pMatrix[0x298];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x29a] * m[10];
            BSStageState::transform.m[2][2] = term0;
        }
        BSStageState::transform.m[3][0] = m[12];
        BSStageState::transform.m[3][1] = m[13];
        BSStageState::transform.m[3][2] = m[14];
        BSStageState::transform.m[0][3] = 0.0f;
        BSStageState::transform.m[1][3] = 0.0f;
        BSStageState::transform.m[2][3] = 0.0f;
        BSStageState::transform.m[3][3] = 0.0f;
        break;
    }
    case 6: {
        float* pMatrix = (float*)BSStageState::renderer;
        {
            double term0 = m[4] * pMatrix[0x291];
            double term1 = ((volatile float*)m)[0];
            term1 *= pMatrix[0x290];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x292] * m[8];
            BSStageState::transform.m[0][0] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x295];
            term0 *= m[4];
            double term1 = ((volatile float*)m)[0];
            term1 *= pMatrix[0x294];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x296] * m[8];
            BSStageState::transform.m[1][0] = term0;
        }
        {
            double term0 = ((volatile float*)m)[4];
            term0 *= pMatrix[0x299];
            double term1 = ((volatile float*)pMatrix)[0x298];
            term1 *= m[0];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x29a] * m[8];
            BSStageState::transform.m[2][0] = term0;
        }
        {
            double term0 = ((volatile float*)m)[5];
            term0 *= pMatrix[0x291];
            double term1 = ((volatile float*)pMatrix)[0x290];
            term1 *= m[1];
            term0 += term1;
            term0 += (double)((volatile float*)m)[9] * pMatrix[0x292];
            BSStageState::transform.m[0][1] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x295];
            term0 *= m[5];
            double term1 = ((volatile float*)pMatrix)[0x294];
            term1 *= m[1];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x296] * m[9];
            BSStageState::transform.m[1][1] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x298];
            term0 *= m[1];
            double term1 = ((volatile float*)m)[5];
            term1 *= pMatrix[0x299];
            term0 += term1;
            term0 += (double)((volatile float*)m)[9] * pMatrix[0x29a];
            BSStageState::transform.m[2][1] = term0;
        }
        {
            double term0 = ((volatile float*)m)[2];
            term0 *= pMatrix[0x290];
            double term1 = ((volatile float*)m)[6];
            term1 *= pMatrix[0x291];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x292] * m[10];
            BSStageState::transform.m[0][2] = term0;
        }
        {
            double term0 = ((volatile float*)m)[2];
            term0 *= pMatrix[0x294];
            double term1 = ((volatile float*)pMatrix)[0x295];
            term1 *= m[6];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x296] * m[10];
            BSStageState::transform.m[1][2] = term0;
        }
        {
            double term0 = ((volatile float*)pMatrix)[0x299];
            term0 *= m[6];
            double term1 = ((volatile float*)pMatrix)[0x298];
            term1 *= m[2];
            term0 += term1;
            term0 += (double)((volatile float*)pMatrix)[0x29a] * m[10];
            BSStageState::transform.m[2][2] = term0;
        }
        BSStageState::transform.m[3][0] = m[12];
        BSStageState::transform.m[3][1] = m[13];
        BSStageState::transform.m[3][2] = m[14];
        BSStageState::transform.m[0][3] = 0.0f;
        BSStageState::transform.m[1][3] = 0.0f;
        BSStageState::transform.m[2][3] = 0.0f;
        BSStageState::transform.m[3][3] = 0.0f;
        break;
    }
    default:
        result = false;
        break;
    }
    return result;
}

#ifndef _WIN64
static_assert(offsetof(NiSkinPartition::Partition, m_pkBuffData) == 0x28, "partition renderer data");
static_assert(offsetof(NiGeometryData, m_pkBuffData) == 0x34, "geometry renderer data");
static_assert(offsetof(NiGeometryBufferData, m_uiGroupIndex) == 0xc, "fixed vertex format");
static_assert(offsetof(NiGeometryBufferData, m_pkVertexDeclaration) == 0x10, "vertex declaration");
#endif

// @fnv 0x00e7f990
// src: XBOX_PDB 0x00e7f990
// pdb: NiD3DPass::SetupShaderPrograms | NiD3DPass.obj | debug, upstream name already matches, high
// pdb params: pkGeometry, pkSkin, pkPartition, pkBuffData, pkState, pkEffects, kWorld, kWorldBound, uiPass
unsigned NiD3DPass::SetupShaderPrograms(
    NiGeometry* geometry, const NiSkinInstance* skin, void* rendererData,
    NiGeometryBufferData* bufferData, const NiPropertyState* properties,
    const NiDynamicEffectState* effects, const NiTransform* world,
    const NiBound* bound, unsigned pass)
{
    auto* device = PassDevice();
    auto* state = PassState();
    if (!device || !state)
        return 0;
    auto* partition = static_cast<const NiSkinPartition::Partition*>(rendererData);
    auto setConstants = [&](NiD3DShaderConstantMap* map, NiD3DShaderProgram* shader)
    {
        if (map && world && bound)
            map->ConfigureShaderConstantMap(shader, geometry, skin, partition, bufferData,
                                           properties, effects, *world, *bound, pass, false);
    };

    auto* pixel = m_spPixelShader.m_pObject;
    device->SetPixelShader(pixel ? reinterpret_cast<IDirect3DPixelShader9*>(pixel->GetD3DPixelShader()) : nullptr);
    if (pixel)
        setConstants(m_spPixelConstantMap.m_pObject, pixel);

    auto* vertex = m_spVertexShader.m_pObject;
    device->SetVertexShader(vertex ? vertex->GetVertexShaderHandle() : nullptr);
    if (vertex)
    {
        setConstants(m_spVertexConstantMap.m_pObject, vertex);
        for (unsigned i = 0; i < BSStageState::maxBlendStages; ++i)
        {
            state->SetStage(i, D3DTSS_TEXCOORDINDEX, i);
            auto* stage = i < m_uiStageCount ? m_kStages.m_pBase[i].m_pObject : nullptr;
            int value = 0;
            bool saved = false;
            const bool projected = stage && stage->m_pTextureState &&
                stage->m_pTextureState->GetSlotValue(D3DTSS_TEXTURETRANSFORMFLAGS, &value, &saved) &&
                (value & D3DTTFF_PROJECTED);
            state->SetStage(i, D3DTSS_TEXTURETRANSFORMFLAGS, projected ? D3DTTFF_PROJECTED : D3DTTFF_DISABLE);
        }
    }
    else
    {
        if (!bufferData)
        {
            if (partition)
                bufferData = static_cast<NiGeometryBufferData*>(partition->m_pkBuffData);
            else if (geometry && geometry->m_spModelData.m_pObject)
                bufferData = static_cast<NiGeometryBufferData*>(geometry->m_spModelData.m_pObject->m_pkBuffData);
        }
        // PC 0x00e90ec0 calls SetFVF for the nonzero +0xc word; otherwise
        // 0x00e90fc0 selects the vertex declaration if one is present.
        if (bufferData && bufferData->m_uiGroupIndex)
            device->SetFVF(bufferData->m_uiGroupIndex);
        else if (bufferData && bufferData->m_pkVertexDeclaration)
            device->SetVertexDeclaration(reinterpret_cast<IDirect3DVertexDeclaration9*>(bufferData->m_pkVertexDeclaration));
    }
    return 0;
}

struct DepthRendererView
{
    virtual void slot0();
    virtual void slot1();
    virtual void slot2();
    virtual void slot3();
    virtual void slot4();
    virtual void slot5();
    virtual void slot6();
    virtual void slot7();
    virtual void slot8();
    virtual void slot9();
    virtual void slot10();
    virtual void slot11();
    virtual void slot12();
    virtual void slot13();
    virtual void slot14();
    virtual void slot15();
    virtual void slot16();
    virtual void slot17();
    virtual void slot18();
    virtual void slot19();
    virtual void slot20();
    virtual void slot21();
    virtual void slot22();
    virtual void slot23();
    virtual void slot24();
    virtual void slot25();
    virtual void slot26();
    virtual void slot27();
    virtual void slot28();
    virtual void slot29();
    virtual void slot30();
    virtual void slot31();
    virtual void slot32();
    virtual void slot33();
    virtual void slot34();
    virtual void slot35();
    virtual void slot36();
    virtual void slot37();
    virtual void slot38();
    virtual void slot39();
    virtual void slot40();
    virtual void slot41();
    virtual void slot42();
    virtual void slot43();
    virtual void slot44();
    virtual void slot45();
    virtual void slot46();
    virtual void slot47();
    virtual void slot48();
    virtual void slot49();
    virtual void PrepareDepthSurface();
    unsigned int unk004;
    unsigned int unk008;
    unsigned int unk00c;
    unsigned int unk010;
    unsigned int unk014;
    unsigned int unk018;
    unsigned int unk01c;
    unsigned int unk020;
    unsigned int unk024;
    unsigned int unk028;
    unsigned int unk02c;
    unsigned int unk030;
    unsigned int unk034;
    unsigned int unk038;
    unsigned int unk03c;
    unsigned int unk040;
    unsigned int unk044;
    unsigned int unk048;
    unsigned int unk04c;
    unsigned int unk050;
    unsigned int unk054;
    unsigned int unk058;
    unsigned int unk05c;
    unsigned int unk060;
    unsigned int unk064;
    unsigned int unk068;
    unsigned int unk06c;
    unsigned int unk070;
    unsigned int unk074;
    unsigned int unk078;
    unsigned int unk07c;
    unsigned int unk080;
    unsigned int unk084;
    unsigned int unk088;
    unsigned int unk08c;
    unsigned int unk090;
    unsigned int unk094;
    unsigned int unk098;
    unsigned int unk09c;
    unsigned int unk0a0;
    unsigned int unk0a4;
    unsigned int unk0a8;
    unsigned int unk0ac;
    unsigned int unk0b0;
    unsigned int unk0b4;
    unsigned int unk0b8;
    unsigned int unk0bc;
    unsigned int unk0c0;
    unsigned int unk0c4;
    unsigned int unk0c8;
    unsigned int unk0cc;
    unsigned int unk0d0;
    unsigned int unk0d4;
    unsigned int unk0d8;
    unsigned int unk0dc;
    unsigned int unk0e0;
    unsigned int unk0e4;
    unsigned int unk0e8;
    unsigned int unk0ec;
    unsigned int unk0f0;
    unsigned int unk0f4;
    unsigned int unk0f8;
    unsigned int unk0fc;
    unsigned int unk100;
    unsigned int unk104;
    unsigned int unk108;
    unsigned int unk10c;
    unsigned int unk110;
    unsigned int unk114;
    unsigned int unk118;
    unsigned int unk11c;
    unsigned int unk120;
    unsigned int unk124;
    unsigned int unk128;
    unsigned int unk12c;
    unsigned int unk130;
    unsigned int unk134;
    unsigned int unk138;
    unsigned int unk13c;
    unsigned int unk140;
    unsigned int unk144;
    unsigned int unk148;
    unsigned int unk14c;
    unsigned int unk150;
    unsigned int unk154;
    unsigned int unk158;
    unsigned int unk15c;
    unsigned int unk160;
    unsigned int unk164;
    unsigned int unk168;
    unsigned int unk16c;
    unsigned int unk170;
    unsigned int unk174;
    unsigned int unk178;
    unsigned int unk17c;
    unsigned int unk180;
    unsigned int unk184;
    unsigned int unk188;
    unsigned int unk18c;
    unsigned int unk190;
    unsigned int unk194;
    unsigned int unk198;
    unsigned int unk19c;
    unsigned int unk1a0;
    unsigned int unk1a4;
    unsigned int unk1a8;
    unsigned int unk1ac;
    unsigned int unk1b0;
    unsigned int unk1b4;
    unsigned int unk1b8;
    unsigned int unk1bc;
    unsigned int unk1c0;
    unsigned int unk1c4;
    unsigned int unk1c8;
    unsigned int unk1cc;
    unsigned int unk1d0;
    unsigned int unk1d4;
    unsigned int unk1d8;
    unsigned int unk1dc;
    unsigned int unk1e0;
    unsigned int unk1e4;
    unsigned int unk1e8;
    unsigned int unk1ec;
    unsigned int unk1f0;
    unsigned int unk1f4;
    unsigned int unk1f8;
    unsigned int unk1fc;
    unsigned int unk200;
    unsigned int unk204;
    unsigned int unk208;
    unsigned int unk20c;
    unsigned int unk210;
    unsigned int unk214;
    unsigned int unk218;
    unsigned int unk21c;
    unsigned int unk220;
    unsigned int unk224;
    unsigned int unk228;
    unsigned int unk22c;
    unsigned int unk230;
    unsigned int unk234;
    unsigned int unk238;
    unsigned int unk23c;
    unsigned int unk240;
    unsigned int unk244;
    unsigned int unk248;
    unsigned int unk24c;
    unsigned int unk250;
    unsigned int unk254;
    unsigned int unk258;
    unsigned int unk25c;
    unsigned int unk260;
    unsigned int unk264;
    unsigned int unk268;
    unsigned int unk26c;
    unsigned int unk270;
    unsigned int unk274;
    unsigned int unk278;
    unsigned int unk27c;
    unsigned int unk280;
    unsigned int unk284;
    unsigned int unk288;
    unsigned int unk28c;
    unsigned int unk290;
    unsigned int unk294;
    unsigned int unk298;
    unsigned int unk29c;
    unsigned int unk2a0;
    unsigned int unk2a4;
    unsigned int unk2a8;
    unsigned int unk2ac;
    unsigned int unk2b0;
    unsigned int unk2b4;
    unsigned int unk2b8;
    unsigned int unk2bc;
    unsigned int unk2c0;
    unsigned int unk2c4;
    unsigned int unk2c8;
    unsigned int unk2cc;
    unsigned int unk2d0;
    unsigned int unk2d4;
    unsigned int unk2d8;
    unsigned int unk2dc;
    unsigned int unk2e0;
    unsigned int unk2e4;
    unsigned int unk2e8;
    unsigned int unk2ec;
    unsigned int unk2f0;
    unsigned int unk2f4;
    unsigned int unk2f8;
    unsigned int unk2fc;
    unsigned int unk300;
    unsigned int unk304;
    unsigned int unk308;
    unsigned int unk30c;
    unsigned int unk310;
    unsigned int unk314;
    unsigned int unk318;
    unsigned int unk31c;
    unsigned int unk320;
    unsigned int unk324;
    unsigned int unk328;
    unsigned int unk32c;
    unsigned int unk330;
    unsigned int unk334;
    unsigned int unk338;
    unsigned int unk33c;
    unsigned int unk340;
    unsigned int unk344;
    unsigned int unk348;
    unsigned int unk34c;
    unsigned int unk350;
    unsigned int unk354;
    unsigned int unk358;
    unsigned int unk35c;
    unsigned int unk360;
    unsigned int unk364;
    unsigned int unk368;
    unsigned int unk36c;
    unsigned int unk370;
    unsigned int unk374;
    unsigned int unk378;
    unsigned int unk37c;
    unsigned int unk380;
    unsigned int unk384;
    unsigned int unk388;
    unsigned int unk38c;
    unsigned int unk390;
    unsigned int unk394;
    unsigned int unk398;
    unsigned int unk39c;
    unsigned int unk3a0;
    unsigned int unk3a4;
    unsigned int unk3a8;
    unsigned int unk3ac;
    unsigned int unk3b0;
    unsigned int unk3b4;
    unsigned int unk3b8;
    unsigned int unk3bc;
    unsigned int unk3c0;
    unsigned int unk3c4;
    unsigned int unk3c8;
    unsigned int unk3cc;
    unsigned int unk3d0;
    unsigned int unk3d4;
    unsigned int unk3d8;
    unsigned int unk3dc;
    unsigned int unk3e0;
    unsigned int unk3e4;
    unsigned int unk3e8;
    unsigned int unk3ec;
    unsigned int unk3f0;
    unsigned int unk3f4;
    unsigned int unk3f8;
    unsigned int unk3fc;
    unsigned int unk400;
    unsigned int unk404;
    unsigned int unk408;
    unsigned int unk40c;
    unsigned int unk410;
    unsigned int unk414;
    unsigned int unk418;
    unsigned int unk41c;
    unsigned int unk420;
    unsigned int unk424;
    unsigned int unk428;
    unsigned int unk42c;
    unsigned int unk430;
    unsigned int unk434;
    unsigned int unk438;
    unsigned int unk43c;
    unsigned int unk440;
    unsigned int unk444;
    unsigned int unk448;
    unsigned int unk44c;
    unsigned int unk450;
    unsigned int unk454;
    unsigned int unk458;
    unsigned int unk45c;
    unsigned int unk460;
    unsigned int unk464;
    unsigned int unk468;
    unsigned int unk46c;
    unsigned int unk470;
    unsigned int unk474;
    unsigned int unk478;
    unsigned int unk47c;
    unsigned int unk480;
    unsigned int unk484;
    unsigned int unk488;
    unsigned int unk48c;
    unsigned int unk490;
    unsigned int unk494;
    unsigned int unk498;
    unsigned int unk49c;
    unsigned int unk4a0;
    unsigned int unk4a4;
    unsigned int unk4a8;
    unsigned int unk4ac;
    unsigned int unk4b0;
    unsigned int unk4b4;
    unsigned int unk4b8;
    unsigned int unk4bc;
    unsigned int unk4c0;
    unsigned int unk4c4;
    unsigned int unk4c8;
    unsigned int unk4cc;
    unsigned int unk4d0;
    unsigned int unk4d4;
    unsigned int unk4d8;
    unsigned int unk4dc;
    unsigned int unk4e0;
    unsigned int unk4e4;
    unsigned int unk4e8;
    unsigned int unk4ec;
    unsigned int unk4f0;
    unsigned int unk4f4;
    unsigned int unk4f8;
    unsigned int unk4fc;
    unsigned int unk500;
    unsigned int unk504;
    unsigned int unk508;
    unsigned int unk50c;
    unsigned int unk510;
    unsigned int unk514;
    unsigned int unk518;
    unsigned int unk51c;
    unsigned int unk520;
    unsigned int unk524;
    unsigned int unk528;
    unsigned int unk52c;
    unsigned int unk530;
    unsigned int unk534;
    unsigned int unk538;
    unsigned int unk53c;
    unsigned int unk540;
    unsigned int unk544;
    unsigned int unk548;
    unsigned int unk54c;
    unsigned int unk550;
    unsigned int unk554;
    unsigned int unk558;
    unsigned int unk55c;
    unsigned int unk560;
    unsigned int unk564;
    unsigned int unk568;
    unsigned int unk56c;
    unsigned int unk570;
    unsigned int unk574;
    unsigned int unk578;
    unsigned int unk57c;
    unsigned int unk580;
    unsigned int unk584;
    unsigned int unk588;
    unsigned int unk58c;
    unsigned int unk590;
    unsigned int unk594;
    unsigned int unk598;
    unsigned int unk59c;
    unsigned int unk5a0;
    unsigned int unk5a4;
    unsigned int unk5a8;
    unsigned int unk5ac;
    unsigned int unk5b0;
    unsigned int unk5b4;
    unsigned int unk5b8;
    unsigned int unk5bc;
    unsigned int unk5c0;
    unsigned int adapter;
    D3DDEVTYPE deviceType;
    unsigned int unk5cc;
    D3DFORMAT format;
    unsigned int GetAdapter()
    {
        return adapter;
    }
    D3DDEVTYPE GetDeviceType()
    {
        return deviceType;
    }
    D3DFORMAT GetFormat()
    {
        return format;
    }
};
extern DepthRendererView* g_011f4748;
extern IDirect3D9* g_0126f0d8;
inline IDirect3D9* GetDepthD3D()
{
    return g_0126f0d8;
}
struct DepthPixelFormat;
DepthPixelFormat* CreatePixelFormat(D3DFORMAT format);
const char* GetHResultName(HRESULT result);
void Object_DoNothing(const char* format, ...);
// The D3DMULTISAMPLE_TYPE for a buffer's multisample preference.
__forceinline D3DMULTISAMPLE_TYPE GetD3DMultiSampleType(Ni2DBuffer::MultiSamplePreference ePref)
{
    switch (ePref)
    {
    case Ni2DBuffer::MULTISAMPLE_NONE:
        return D3DMULTISAMPLE_NONE;
    case Ni2DBuffer::MULTISAMPLE_2:
        return D3DMULTISAMPLE_2_SAMPLES;
    case Ni2DBuffer::MULTISAMPLE_4:
        return D3DMULTISAMPLE_4_SAMPLES;
    case Ni2DBuffer::MULTISAMPLE_8:
        return D3DMULTISAMPLE_8_SAMPLES;
    default:
        return D3DMULTISAMPLE_NONE;
    }
}
// Recreates the depth stencil surface on the given D3D device, releasing the old surface and updating the pixel format from the new surface description.
// @fnv 0x00e7cf50
bool NiDX9AdditionalDepthStencilBufferData::Recreate(IDirect3DDevice9* pkD3DDevice9)
{
    IDirect3DDevice9* device = pkD3DDevice9;
    if (m_pkSurface)
        Shutdown();
    if (!m_eCreateFormat)
        return false;
    DepthRendererView* renderer = g_011f4748;
    renderer->PrepareDepthSurface();
    D3DFORMAT displayFormat = renderer->GetFormat();
    D3DDEVTYPE deviceType = renderer->GetDeviceType();
    const D3DFORMAT& targetFormat = reinterpret_cast<const D3DFORMAT&>(m_eCreateFormat);
    unsigned int adapter = renderer->GetAdapter();
    HRESULT result = GetDepthD3D()->CheckDeviceFormat(adapter, deviceType, displayFormat, D3DUSAGE_DEPTHSTENCIL,
                                                      D3DRTYPE_SURFACE, targetFormat);
    if (result >= 0)
    {
        result = device->CreateDepthStencilSurface(
            GetWidth(), GetHeight(), static_cast<D3DFORMAT>(m_eCreateFormat),
            GetD3DMultiSampleType(GetMSAAPref()), 0, m_bDiscard, &m_pkSurface, 0);
    }
    if (result < 0)
    {
        Object_DoNothing("NiDX9AdditionalDepthStencilBufferData::Recreate> FAILED %s", GetHResultName(result));
        return false;
    }
    D3DSURFACE_DESC surfaceDesc;
    IDirect3DSurface9*& surface = m_pkSurface;
    if (surface->GetDesc(&surfaceDesc) < 0)
    {
        surface->Release();
        surface = 0;
        return false;
    }
    m_pkPixelFormat = reinterpret_cast<const NiPixelFormat*>(CreatePixelFormat(surfaceDesc.Format));
    return true;
}

namespace rw_b7e1 {
struct Matrix4
{
    float m[16];
};
struct TransformData
{
    float rotation[9];
    NiPoint3 position;
    float scale;
};
struct GeoMaterial
{
    void* texture;
};
struct GeometryData
{
    virtual void v00();
    virtual void v01();
    virtual void v02();
    virtual void v03();
    virtual void v04();
    virtual void v05();
    virtual void v06();
    virtual void v07();
    virtual void v08();
    virtual void v09();
    virtual void v0A();
    virtual void v0B();
    virtual void v0C();
    virtual void v0D();
    virtual void v0E();
    virtual void v0F();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v1A();
    virtual void v1B();
    virtual void v1C();
    virtual void v1D();
    virtual void v1E();
    virtual void v1F();
    virtual void v20();
    virtual void v21();
    virtual void v22();
    virtual void v23();
    virtual void v24();
    virtual void v25();
    virtual void v26();
    virtual void v27();
    virtual void v28();
    virtual void v29();
    virtual void v2A();
    virtual void v2B();
    virtual void v2C();
    virtual void v2D();
    virtual void v2E();
    virtual void v2F();
    virtual void v30();
    virtual void v31();
    virtual void v32();
    virtual void v33();
    virtual void v34();
    virtual void v35();
    virtual void v36();
    virtual void v37();
    virtual unsigned int GetTextureState();
    virtual void v39();
    virtual void v3A();
    virtual void v3B();
    virtual void v3C();
    virtual void* GetTexture(int, int);
    unsigned int unk04;
    unsigned int unk08;
    unsigned int unk0C;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int unk18;
    unsigned int unk1C;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2C;
    unsigned int unk30;
    unsigned int unk34;
    unsigned int unk38;
    unsigned int unk3C;
    unsigned int unk40;
    unsigned int unk44;
    unsigned int unk48;
    unsigned int unk4C;
    unsigned int unk50;
    unsigned int unk54;
    unsigned int unk58;
    unsigned int unk5C;
    unsigned int unk60;
    unsigned int unk64;
    TransformData world;
    unsigned int unk9C, unkA0, unkA4, unkA8;
    GeoMaterial* material;
};
struct DrawArg
{
    unsigned int unk00, unk04, unk08;
    GeometryData* geom;
};
// Exe 0x00b7e150: unit-local RendererData view; declarations and layout are preserved.
struct ShaderConstantDeviceAccess
{ // distinct from the nested RendererData classes: 0x00b7e150 uploads D3D constants through device +0x20; this is a renderer-device access prefix.
    unsigned int unk00, unk04, unk08, unk0C, unk10, unk14, unk18, unk1C;
    IDirect3DDevice9* device;
    void SetConstants(const float* values)
    {
        device->SetVertexShaderConstantF(16, values, 1);
    }
};
struct RendererStageContext
{
    unsigned int unk00, unk04, unk08, unk0C, unk10, unk14, unk18, unk1C, unk20;
    BeamStage** stages;
    unsigned int unk28, unk2C, unk30, unk34, unk38, unk3C, unk40, unk44, unk48, unk4C, unk50, unk54, unk58;
    ShaderConstantDeviceAccess* renderer;
};
extern RendererStageContext* DAT_0126f74c;
extern void* DAT_011f951c;
extern GeometryData** DAT_011f91e0;
extern NiPoint3 DAT_011fa2a0;
void BSUtilities_GetInverseWorldMatrix(TransformData const*, int, Matrix4*);
D3dxTransformResult_00ee6df8* __stdcall D3DXVec3TransformCoord_00ee6df8(D3dxTransformResult_00ee6df8*, NiPoint3 const*, Matrix4 const*);
struct Shell_b7e1
{
    void* GetTextureByIndex(GeometryData*, int);
    void ShadowLightShader_SetupGeometryOpt_WorldViewProj(GeometryData*, TransformData*);
    void ShadowLightShader_SetupGeometryOpt_LightDir(Matrix4*);
    void ShadowLightShader_Setup_ADT_PxOpt(DrawArg*);
};
// Sets stage textures and states from the geometry, computes a world transform, and uploads vertex shader constants.
// @fnv 0x00b7e150
// src: COMMUNITY 0x00b7e150
void Shell_b7e1::ShadowLightShader_Setup_ADT_PxOpt(DrawArg* apDrawArg)
{
    GeometryData* geom = apDrawArg->geom;
    BeamStage* stage = DAT_0126f74c->stages[0];
    stage->m_pkTexture = geom->material->texture;
    stage->ApplyPairToState(geom->GetTextureState());
    stage = DAT_0126f74c->stages[1];
    stage->m_pkTexture = GetTextureByIndex(geom, 0);
    stage->ApplyPairToState(geom->GetTextureState());
    stage = DAT_0126f74c->stages[3];
    if (geom->GetTexture(3, 0))
        stage->m_pkTexture = geom->GetTexture(3, 0);
    else
        stage->m_pkTexture = DAT_011f951c;
    DAT_0126f74c->stages[0]->ApplyRenderStateChanges(false);
    DAT_0126f74c->stages[1]->ApplyRenderStateChanges(false);
    DAT_0126f74c->stages[3]->ApplyRenderStateChanges(false);
    Matrix4 matrix;
    GeometryData* world = *DAT_011f91e0;
    TransformData* transform = &world->world;
    BSUtilities_GetInverseWorldMatrix(transform, 0, &matrix);
    ShadowLightShader_SetupGeometryOpt_WorldViewProj(world, transform);
    ShadowLightShader_SetupGeometryOpt_LightDir(&matrix);
    float scale = transform->scale;
    // FUN_00ee6df8 fills the vector without a separate constructor call.
    float dataStorage[sizeof(D3dxTransformResult_00ee6df8) / sizeof(float)];
    D3dxTransformResult_00ee6df8& data = *reinterpret_cast<D3dxTransformResult_00ee6df8*>(dataStorage);
    D3DXVec3TransformCoord_00ee6df8(&data, &DAT_011fa2a0, &matrix);
    data.w = scale;
    DAT_0126f74c->renderer->SetConstants(&data.x);
}
}
