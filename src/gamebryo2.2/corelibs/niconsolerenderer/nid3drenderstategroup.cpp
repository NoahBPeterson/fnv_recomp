#include "nid3drenderstategroup_decls.h"
#include "fnv_dx9_render_state_bridge.h"

extern "C" FnvStartup::DX9RenderState* DAT_0126f714;

template <class Pool>
static auto* TakeRenderStateSlot(Pool& pool)
{
    if (!pool.available)
    {
        pool.Grow(pool.growth);
        pool.growth *= 2;
    }
    return pool.TakeAvailable();
}

// @fnv 0x00e7f5d0
D3DRenderStateGroup* D3DRenderStateGroup::GetCurrentRenderStateGroup()
{
    auto* group = TakeRenderStateSlot(*DAT_0126f718);
    group->pooled = true;
    return group;
}

// @fnv 0x00e7ef40
unsigned int D3DRenderStateGroup::RestoreRenderStates()
{
    for (auto* entry = saved; entry; entry = entry->older)
        FnvStartup::RestoreRenderState(DAT_0126f714, entry->state);
    return 0;
}

// @fnv 0x00e7eed0
unsigned int D3DRenderStateGroup::ApplyGroupEntries()
{
    for (auto* entry = ordinary; entry; entry = entry->older)
        FnvStartup::SetRenderState(DAT_0126f714, entry->state, entry->value, false, false);
    for (auto* entry = saved; entry; entry = entry->older)
        FnvStartup::SetRenderState(DAT_0126f714, entry->state, entry->value, true, false);
    return 0;
}

struct Sub00b8d460
{
    char _pad0[0x30];
    D3DRenderStateGroup* m_pHelper;
};

struct Owner00b8d460
{
    char _pad0[0x5c];
    Sub00b8d460* m_pSub;

    void ImageSpaceShaderVolumetricFog_SetState();
};

// Ensures m_pSub->m_pHelper exists, then initialises it three times with (0x34,1,1), (0x38,3,1) and (0x39,1,1).
// @fnv 0x00b8d460
// src: COMMUNITY 0x00b8d460
// pdb: ImageSpaceShaderVolumetricFog::SetState | ImageSpaceManager.obj | retail, upstream name already matches, high
void Owner00b8d460::ImageSpaceShaderVolumetricFog_SetState()
{
    Sub00b8d460* pSub = m_pSub;
    if (pSub->m_pHelper == 0)
    {
        pSub->m_pHelper = D3DRenderStateGroup::GetCurrentRenderStateGroup();
    }
    pSub->m_pHelper->SetRenderState(0x34, 1, true);

    pSub = m_pSub;
    if (pSub->m_pHelper == 0)
    {
        pSub->m_pHelper = D3DRenderStateGroup::GetCurrentRenderStateGroup();
    }
    pSub->m_pHelper->SetRenderState(0x38, 3, true);

    pSub = m_pSub;
    if (pSub->m_pHelper == 0)
    {
        pSub->m_pHelper = D3DRenderStateGroup::GetCurrentRenderStateGroup();
    }
    pSub->m_pHelper->SetRenderState(0x39, 1, true);
}

extern "C" void* __cdecl FUN_00ec61c0(void*, int, unsigned int);
extern "C" char str_010b0158;
extern "C" char str_010b5c70;
extern "C" char str_010b5c64;
extern "C" char str_010a93ec;
extern "C" char str_010a93cc;

struct RenderBuffer
{
    void* typeInfo;
    unsigned int state;
    unsigned int state08;
    unsigned int state0c;
    unsigned int state10;
    unsigned int state14;
    unsigned int state18;
    unsigned int state1c;
    unsigned int state20;
    unsigned int state24;
    unsigned int state28;
    unsigned int state2c;
    unsigned int state30;
    unsigned int state34;
    unsigned int state38;
    unsigned int state3c;
    unsigned int state40;
    unsigned int state44;
    unsigned int state48;
};

struct GroupState
{
    unsigned int unk00, unk04, unk08, unk0c, unk10, unk14;
    unsigned int unk18, unk1c, unk20, unk24, unk28, unk2c;
    D3DRenderStateGroup* state;
};

struct RenderOwner
{
    void** virtualTable;
    unsigned int unk04;
    unsigned int unk08;
    unsigned int unk0c;
    unsigned int unk10;
    unsigned int unk14;
    unsigned int unk18;
    unsigned int unk1c;
    unsigned int unk20;
    unsigned int unk24;
    unsigned int unk28;
    unsigned int unk2c;
    unsigned int unk30;
    unsigned int unk34;
    unsigned int unk38;
    unsigned int unk3c;
    unsigned int unk40;
    unsigned int unk44;
    unsigned int unk48;
    unsigned int unk4c;
    unsigned int unk50;
    unsigned int unk54;
    unsigned int unk58;
    GroupState* group;
    void ImageSpaceShaderVATSScan_ReloadShaders();
};

typedef void(__thiscall* ApplyState)(RenderOwner*, RenderBuffer*, RenderBuffer*, const void*, const void*, const void*);
typedef void(__thiscall* CommitState)(RenderOwner*);

// Builds two RenderBuffers, applies and commits them via virtual calls, then sets render states 0x1b, 0x13 and 0x14 on the group's state.
// @fnv 0x00b925b0
// src: XBOX_RETAIL_PDB 0x00b925b0
// pdb: ImageSpaceShaderVATSScan::ReloadShaders | ImageSpaceManager.obj | retail, string-set bridge, high
// pdb locals: vshader, pcvtarget, pcptarget, pshader, pcname
void RenderOwner::ImageSpaceShaderVATSScan_ReloadShaders()
{
    RenderBuffer currentBuffer;
    currentBuffer.typeInfo = &str_010b0158;
    currentBuffer.state = 0;
    FUN_00ec61c0(&currentBuffer.state08, 0, 0x44);

    RenderBuffer fallbackBuffer;
    fallbackBuffer.typeInfo = &str_010b5c70;
    fallbackBuffer.state = 0;
    FUN_00ec61c0(&fallbackBuffer.state08, 0, 0x44);

    reinterpret_cast<ApplyState>(virtualTable[0x13c / sizeof(void*)])(this, &currentBuffer, &fallbackBuffer,
                                                                      &str_010b5c64, &str_010a93ec, &str_010a93cc);
    reinterpret_cast<CommitState>(virtualTable[0x14c / sizeof(void*)])(this);

    GroupState* stateOwner = group;
    if (!stateOwner->state)
        stateOwner->state = D3DRenderStateGroup::GetCurrentRenderStateGroup();
    stateOwner->state->SetRenderState(0x1b, 1, true);

    GroupState* nextOwner = group;
    if (!nextOwner->state)
        nextOwner->state = D3DRenderStateGroup::GetCurrentRenderStateGroup();
    nextOwner->state->SetRenderState(0x13, 5, true);

    if (!nextOwner->state)
        nextOwner->state = D3DRenderStateGroup::GetCurrentRenderStateGroup();
    nextOwner->state->SetRenderState(0x14, 6, true);
}

// @fnv 0x00e7f430
void D3DRenderStateGroup::SetRenderState(unsigned state, unsigned value, bool save)
{
    bool wasSaved = false;
    auto* entry = FindRenderStateEntry(state, wasSaved);
    if (entry)
    {
        entry->value = value;
        if (wasSaved == save)
            return;
        if (wasSaved)
            RemoveRSEntryFromSavedList(entry);
        else
            RemoveRSEntryFromNoSaveList(entry);
    }
    else
    {
        entry = TakeRenderStateSlot(*DAT_0126f71c);
        entry->state = state;
        entry->value = value;
    }

    auto*& head = save ? saved : ordinary;
    entry->older = head;
    entry->newer = nullptr;
    if (head)
        head->newer = entry;
    head = entry;
    ++(save ? savedCount : ordinaryCount);
}

extern char DAT_011ad832;
struct Holder_b92d20
{
    char pad[0x30];
    D3DRenderStateGroup* pState;
    D3DRenderStateGroup* Get()
    {
        if (!pState)
            pState = D3DRenderStateGroup::GetCurrentRenderStateGroup();
        return pState;
    }
};
struct B92D20Obj
{
    char pad[0x5c];
    Holder_b92d20* pHolder;
    void ConfigureRenderState();
};
// @fnv 0x00b92d20
// pdb: ImageSpaceShaderWaterWadingHeightmap::~ImageSpaceShaderWaterWadingHeightmap | ImageSpaceManager.obj | debug, object-file run extension, low
void B92D20Obj::ConfigureRenderState()
{
    if (DAT_011ad832)
    {
        pHolder->Get()->SetRenderState(0x34, 1, true);
        pHolder->Get()->SetRenderState(0x38, 3, true);
        pHolder->Get()->SetRenderState(0x39, 1, true);
    }
}

// @fnv 0x00e7f550
void D3DRenderStateGroup::RemoveRenderState(unsigned state)
{
    bool wasSaved = false;
    auto* entry = FindRenderStateEntry(state, wasSaved);
    if (!entry)
        return;
    if (wasSaved)
        RemoveRSEntryFromSavedList(entry);
    else
        RemoveRSEntryFromNoSaveList(entry);
    DAT_0126f71c->Put(entry);
}

struct RenderPassB71 : GroupState
{
    void NiD3DPass_SetRenderState(unsigned int uiRenderState, unsigned int uiValue, int);
};

// This pass helper always requests saving the previous state, even when its third argument is zero.
// @fnv 0x00b71a10
// src: COMMUNITY 0x00b71a10
// pdb: NiD3DPass::SetRenderState | NiXenonFragmentShader.obj | retail, upstream name already matches, high
// pdb params: uiRenderState, uiValue, abSave
void RenderPassB71::NiD3DPass_SetRenderState(unsigned int uiRenderState, unsigned int uiValue, int)
{
    if (!state)
        state = D3DRenderStateGroup::GetCurrentRenderStateGroup();
    state->SetRenderState(uiRenderState, uiValue, true);
}

struct RenderOwnerEntryB8F160 : RenderOwner
{
    void ImageSpaceShaderCopyRenderTarget1_Func_84();
};

// Ensures the group's state object exists, then sets render states 0xA8 to 0 and 0xBE to 0xF with save enabled.
// @fnv 0x00b8f160
// src: COMMUNITY 0x00b8f160
// pdb: ImageSpaceShaderCopyRenderTarget1::`scalar deleting destructor' | ImageSpaceManager.obj | retail, object-file run extension, low
void RenderOwnerEntryB8F160::ImageSpaceShaderCopyRenderTarget1_Func_84()
{
    GroupState* pass = group;
    if (!pass->state)
        pass->state = D3DRenderStateGroup::GetCurrentRenderStateGroup();
    pass->state->SetRenderState(0xA8, 0, true);

    pass = group;
    if (!pass->state)
        pass->state = D3DRenderStateGroup::GetCurrentRenderStateGroup();
    pass->state->SetRenderState(0xBE, 0xF, true);
}

extern int DAT_011ae680;

// Ensures the owner's group state exists and sets node values 0x34, 0x38, and 0x39 to 1, 4, and DAT_011ae680 respectively.
// @fnv 0x00b8f2f0
// src: GUESS 0x00b8f2f0 (confidence: medium)
// pdb: ImageSpaceShaderStencilCopy::`scalar deleting destructor' | ImageSpaceManager.obj | retail, object-file run extension, low
// pdb note: debug build links it to ImageSpaceShaderStencilCopy::~ImageSpaceShaderStencilCopy
void __fastcall Nid3drenderstategroup_SetGroupNodeValues34And38And39(RenderOwner* owner)
{
    GroupState* group = owner->group;
    if (!group->state)
        group->state = D3DRenderStateGroup::GetCurrentRenderStateGroup();
    group->state->SetRenderState(0x34, 1, true);

    group = owner->group;
    if (!group->state)
        group->state = D3DRenderStateGroup::GetCurrentRenderStateGroup();
    group->state->SetRenderState(0x38, 4, true);

    group = owner->group;
    int reference = DAT_011ae680;
    if (!group->state)
        group->state = D3DRenderStateGroup::GetCurrentRenderStateGroup();
    group->state->SetRenderState(0x39, reference, true);
}

// If owner->group->state is null, assigns D3DRenderStateGroup::GetCurrentRenderStateGroup() to it, then sets node values 14, 52, and 56.
// @fnv 0x00b8f4b0
// src: GUESS 0x00b8f4b0 (confidence: medium)
// pdb: ImageSpaceShaderStencilCopyNoTextureNoDepth::`scalar deleting destructor' | ImageSpaceManager.obj | retail, object-file run extension, low
// pdb note: debug build links it to ImageSpaceShaderStencilCopyNoTextureNoDepth::~ImageSpaceShaderStencilCopyNoTextureNoDepth
void __fastcall Nid3drenderstategroup_SetGroupNodeValues14And52And56(RenderOwner* owner)
{
    GroupState* group = owner->group;
    if (!group->state)
        group->state = D3DRenderStateGroup::GetCurrentRenderStateGroup();
    group->state->SetRenderState(14, 0, true);

    group = owner->group;
    if (!group->state)
        group->state = D3DRenderStateGroup::GetCurrentRenderStateGroup();
    group->state->SetRenderState(52, 1, true);

    group = owner->group;
    if (!group->state)
        group->state = D3DRenderStateGroup::GetCurrentRenderStateGroup();
    group->state->SetRenderState(56, 3, true);
}
