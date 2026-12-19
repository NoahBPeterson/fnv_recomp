// Check the real stage group and its state tables, stopping at device submission.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Win32 with active checks required
#endif
#include <cassert>
#include <cstdio>
#include "BSShaderStage.h"

struct Call
{
    bool sampler;
    unsigned stage, key, value;
};
static Call calls[13];
static unsigned count;

namespace BSStageState
{
    unsigned maxBlendStages = 2;
    void SetGroupStage(unsigned stage, unsigned key, unsigned value)
    {
        assert(count < 13);
        calls[count++] = {false, stage, key, value};
    }
    void SetGroupSampler(unsigned stage, unsigned key, unsigned value)
    {
        assert(count < 13);
        calls[count++] = {true, stage, key, value};
    }
}

#include "stage_state_bodies.inl"

static constexpr unsigned stages[] = {1, 2, 3, 4, 5, 6, 7, 24};
static constexpr unsigned samplers[] = {1, 2, 5, 6, 7};

template <size_t N>
static unsigned Slot(const unsigned (&keys)[N], unsigned key)
{
    for (unsigned i = 0; i < N; ++i)
        if (keys[i] == key)
            return i;
    return 0xffff;
}

static void CheckOrder(BeamTextureState& state, unsigned stage, bool includeStages)
{
    count = 0;
    assert(!state.Apply(stage));
    assert(count == (includeStages ? 13u : 5u));
    unsigned next = 0;
    if (includeStages)
    {
        for (unsigned key : stages)
        {
            const Call& c = calls[next++];
            assert(!c.sampler && c.stage == stage && c.key == key && c.value == 100 + key);
        }
    }
    for (unsigned key : samplers)
    {
        const Call& c = calls[next++];
        assert(c.sampler && c.stage == stage && c.key == key && c.value == 200 + key);
    }
    count = 0;
}

int main()
{
    using namespace BSStageState;
    InitializeTables();
    stageIndex[32] = 2;
    DAT_0126f92c[13] = 1;
    InitializeTables();
    BeamTextureState state{};
    state.pooled = 1;
    for (unsigned key = 0; key < 36; ++key)
    {
        assert(StageSlot(key) == Slot(stages, key));
        assert(SamplerSlot(key) == Slot(samplers, key));
        if (StageSlot(key) == 0xffff)
            state.SetStageValue(key, 1, true);
        if (SamplerSlot(key) == 0xffff)
            state.NiD3DTextureStageGroup_SetSamplerState(key, 1, 1, true);
    }
    state.SetStageValue(~0u, 3, true);
    state.NiD3DTextureStageGroup_SetSamplerState(~0u, 3, 1, true);
    assert(!state.Apply(0) && count == 0 && !state.flaggedCount);

    for (unsigned key : stages)
        state.SetStageValue(key, 100 + key, (key & 1) != 0);
    for (unsigned key : samplers)
        state.NiD3DTextureStageGroup_SetSamplerState(key, 200 + key, key & 1, true);
    assert(state.saved.count == 4 && state.current.count == 4);
    assert(state.savedSamplers.count == 3 && state.currentSamplers.count == 2);
    assert(state.flaggedCount == 5);
    CheckOrder(state, 1, true);
    CheckOrder(state, 2, false);
    CheckOrder(state, 7, false);

    state.ClearStageStates();
    state.ClearSamplerStates();
    assert(!state.Apply(1) && count == 0 && state.pooled == 1);
    assert(!state.saved.count && !state.current.count && !state.flaggedCount);
    assert(!state.savedSamplers.count && !state.currentSamplers.count);
    state.SetStageValue(24, 1, true);
    state.SetStageValue(24, 2, true);
    assert(state.saved.count == 1 && state.saved.values[7] == 2);
    state.SetStageValue(24, 3, false);
    assert(!state.saved.count && state.current.count == 2); // PC increments twice.
    state.SetStageValue(24, 4, true);
    assert(state.saved.count == 2 && state.current.count == 1);
    assert(state.saved.enabled[7] && !state.current.enabled[7]);
    state.NiD3DTextureStageGroup_SetSamplerState(7, 8, 0x100, true);
    assert(state.currentSamplers.count == 1 && state.flaggedCount == 1);
    state.NiD3DTextureStageGroup_SetSamplerState(7, 9, 1, true);
    assert(state.savedSamplers.count == 1 && !state.currentSamplers.count && state.flaggedCount == 1);
    state.NiD3DTextureStageGroup_SetSamplerState(7, 10, 1, false);
    assert(!state.flagged[4] && !state.flaggedCount);
    state.NiD3DTextureStageGroup_SetSamplerState(7, 11, 0, true);
    assert(!state.savedSamplers.count && state.currentSamplers.count == 1 && state.flaggedCount == 1);
    assert(!state.Apply(0) && count == 2);
    assert(calls[0].value == 4 && calls[1].value == 11);

    // A current entry wins even if both groups contain the same slot.
    state.savedSamplers.enabled[4] = state.current.enabled[7] = true;
    count = 0;
    assert(!state.Apply(0) && count == 2);
    assert(calls[0].value == 3 && calls[1].value == 11);
    std::puts("Win32: stage/sampler tables, invalid keys, group moves, flags, priority and order passed");
}
