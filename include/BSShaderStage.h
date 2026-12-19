#pragma once

#include <stddef.h>
#include "NiMemObject.h"

struct BeamStageConstantRef
{
    unsigned int unk00, unk04;
    void* m_08;
    unsigned int unk0c, unk10;
    float* transform;
};
class NiDX9RenderState;
namespace FnvStartup { class DX9RenderState; }
class NiDX9Renderer;
class NiTexture;
struct IDirect3DBaseTexture9;
void NiD3DTextureStage_SetD3DRenderer(NiDX9Renderer* renderer);
namespace BSStageState
{
    struct Filter { unsigned int minFilter, magFilter, mipFilter; };
    struct Address { unsigned int u, v; };
    extern Filter filters[8];
    extern Address addresses[4];
    extern unsigned int maxBlendStages;
    extern FnvStartup::DX9RenderState* groupRenderer;
    void SetGroupStage(unsigned stage, unsigned key, unsigned value);
    void SetGroupSampler(unsigned stage, unsigned key, unsigned value);
    extern unsigned short stageIndex[33];
    void InitializeTables();
    void InitializeSamplers(unsigned filterCaps, unsigned textureCaps);
    extern void* textures[16];
    extern unsigned int maxAnisotropy;
    IDirect3DBaseTexture9* GetTextureData(NiDX9Renderer& renderer, NiTexture& texture,
        bool& hasMipmaps, bool& nonPowerOfTwo);
    IDirect3DBaseTexture9* GetRenderTarget(NiTexture& texture);
}

struct BeamTextureState : NiMemObject
{
    // These are render-state values, not addresses. Their widths do not grow.
    struct Slots
    {
        unsigned int count, reserved, values[8];
        bool enabled[8];
    };
    struct Samplers
    {
        unsigned int count, reserved, values[5];
        bool enabled[5];
    };
    unsigned int pooled;
    Slots saved, current;
    Samplers savedSamplers, currentSamplers;
    unsigned int flaggedCount;
    bool flagged[5];

    int ApplyStages(unsigned int stage);
    int ApplySamplers(unsigned int stage);
    int Apply(unsigned int stage);
    bool GetSlotValue(int index, int* value, bool* savedSlot);
    void SetStageValue(unsigned int, unsigned int, bool);
    void NiD3DTextureStageGroup_SetSamplerState(unsigned int, unsigned int, unsigned int, bool);
    void ClearStageStates();
    void ClearSamplerStates();
};
static_assert(sizeof(BeamTextureState) == 0xb8, "Texture stage settings");
static_assert(offsetof(BeamTextureState, current) == 0x34, "Current texture slots");
static_assert(offsetof(BeamTextureState, currentSamplers) == 0x88, "Current sampler slots");
static_assert(offsetof(BeamTextureState, savedSamplers) == 0x64, "Sampler slots");

// The pooled stage and the one configured by BSShader are the same object.
// The texture is borrowed; the stage itself is reference-counted.
struct BeamStage : NiMemObject
{
    bool ApplyRenderStateChanges(bool force);
    unsigned int GetTexCoordIndex() const;
    void ApplyPassState();
    void SendDeviceCommands(bool enabled);
    void BindTexture();

    unsigned int unk00;
    unsigned int m_uiStage;
    void* m_pkTexture;
    unsigned int m_uiTextureFormat;
    BeamTextureState* m_pTextureState;
    unsigned int m_uiState;
    BeamStageConstantRef* m_pConstant;
    float m_transform[16];
    unsigned short m_flags;
    unsigned char m_byte5e;
    unsigned char m_bPooled;
    unsigned int m_uiRefCount;
    bool m_bEnableState;

    ~BeamStage();
    void ApplyPairToState(unsigned int);
    void NiD3DTextureStage_SetFilterMode(unsigned int);
    void ReturnToPool();
    void ReleaseConstant();
};
#ifndef _WIN64
static_assert(offsetof(BeamStage, m_uiStage) == 4, "Texture stage index");
static_assert(offsetof(BeamStage, m_pkTexture) == 8, "Texture binding");
static_assert(offsetof(BeamStage, m_pTextureState) == 0x10, "Texture state group");
static_assert(offsetof(BeamStage, m_transform) == 0x1c, "Inline texture transform");
static_assert(offsetof(BeamStage, m_byte5e) == 0x5e, "Transform switch");
static_assert(offsetof(BeamStageConstantRef, transform) == 0x14, "Indirect transform");
#endif

// Retain the existing pool entry point used by the other shader units.
struct StageReturn : BeamStage
{
    StageReturn();
    void ReturnToPool();
    void IncRefCount() { ++m_uiRefCount; }
    void DecRefCount()
    {
        if (--m_uiRefCount == 0)
            ReturnToPool();
    }
};

static_assert(sizeof(StageReturn) == sizeof(BeamStage), "Stage handoff cannot add storage");
static_assert(offsetof(BeamStage, m_pTextureState) == (sizeof(void*) == 4 ? 0x10 : 0x18), "Texture state");
static_assert(offsetof(BeamStage, m_bPooled) == (sizeof(void*) == 4 ? 0x5f : 0x73), "Pool flag");
static_assert(offsetof(BeamStage, m_uiRefCount) == (sizeof(void*) == 4 ? 0x60 : 0x74), "Stage references");
static_assert(sizeof(BeamStage) == (sizeof(void*) == 4 ? 0x68 : 0x80), "Texture stage");

void __cdecl AssignStageFromPool(StageReturn*& output);
void __cdecl ConfigureBeamStage(BeamStage* stage, unsigned int index, unsigned int address,
                                unsigned int mipFilter, bool anisotropic);

struct StagePtr
{
    StageReturn* m_p;
    explicit StagePtr(StageReturn* stage) : m_p(stage)
    {
        if (m_p)
            m_p->IncRefCount();
    }
    ~StagePtr()
    {
        if (m_p)
            m_p->DecRefCount();
    }
    StagePtr(const StagePtr&) = delete;
    StagePtr& operator=(const StagePtr&) = delete;
};

struct StageArray
{
    void* m_vtbl;
    StagePtr* m_pBase;
    unsigned short m_usMaxSize, m_usSize, m_usESize, m_usGrowBy;
    void NiD3DPass_SetAtGrow(unsigned int size) throw();
    void Set(unsigned int index, const StagePtr& obj) throw();
};

// Prefix of NiD3DPass through m_kStages. Counters stay 32-bit on both targets.
struct StageSet
{
    void* m_vtbl;
    char m_szName[16];
    unsigned int m_uiCurrentStage;
    unsigned int m_uiStageCount;
    unsigned int m_uiTexturesPerPass;
    StageArray m_kStages;

    int NiD3DPass_SetStage(unsigned int index, StageReturn* stage);
};

static_assert(sizeof(StagePtr) == sizeof(void*), "Stage array stride");
static_assert(offsetof(StageSet, m_kStages) == (sizeof(void*) == 4 ? 0x20 : 0x28), "Pass stages");
