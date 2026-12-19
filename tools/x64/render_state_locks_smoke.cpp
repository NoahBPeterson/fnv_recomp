// Win32: use the actual bridge and count calls at the DX9 state cache boundary.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Win32 with active checks required
#endif
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "bsbatchrenderer_render_state.h"
#include "fnv_dx9_render_state_bridge.h"

namespace FnvStartup {
class DX9RenderState
{
public:
    unsigned calls = 0, lastId = 0, lastValue = 0;
    void SetState(unsigned id, unsigned value, bool save, bool lock)
    {
        assert(!save && !lock);
        ++calls;
        lastId = id;
        lastValue = value;
    }
    void Check(unsigned count, unsigned id, unsigned value) const
    {
        assert(calls == count && lastId == id && lastValue == value);
    }
};
}

struct NiRenderer {};
struct NiDX9Renderer : NiRenderer
{
    unsigned char prefix[0x8b8]{};
    FnvStartup::DX9RenderState* pRenderState = nullptr;
};
#include "render_state_lock_bodies.inl"
NiRenderer* DAT_011f9508 = nullptr;

static void ResetAndCheck()
{
    // Independent state ID -> lock index pairs in PC startup store order, 0xb97c10.
    constexpr struct { unsigned id; int index; } entries[] = {
        {25, 5}, {24, 5}, {19, 7}, {20, 7}, {53, 10}, {54, 10}, {55, 10},
        {56, 11}, {57, 11}, {58, 11}, {7, 0}, {14, 1}, {23, 2}, {195, 3},
        {15, 4}, {27, 6}, {171, 8}, {52, 9}, {59, 12}, {174, 13}, {152, 15},
        {168, 16}, {190, 17}, {191, 17}, {192, 17}, {8, 18}, {22, 19},
    };
    InitializeShaderBufferTables();
    for (int value : DAT_011ff9d8)
        assert(value == 0);
    for (unsigned id = 0; id < 255; ++id)
    {
        int expected = -1;
        for (const auto& entry : entries)
            if (entry.id == id)
                expected = entry.index;
        assert(DAT_011ffa30[id] == expected);
    }
}

int main()
{
    NiDX9Renderer renderer;
    FnvStartup::DX9RenderState device;
    renderer.pRenderState = &device;
    DAT_011f9508 = &renderer;
    for (auto& value : DAT_011ff9d8)
        value = 123;
    for (auto& index : DAT_011ffa30)
        index = 12;
    ResetAndCheck();

    // The current count guards submission. Unlocking to zero does not replay a state.
    BSRenderState_SetZEnable(true, 1);
    BSRenderState_SetZEnable(false, 2);
    assert(DAT_011ff9d8[0] == 3);
    BSRenderState_SetZEnable(false, -3);
    device.Check(1, 7, 1);
    assert(DAT_011ff9d8[0] == 0);
    BSRenderState_SetZEnable(false, 0);
    device.Check(2, 7, 0);
    BSRenderState_SetZWriteEnable(0x81, 1);
    BSRenderState_SetZWriteEnable(0, 0);
    device.Check(3, 14, 0x81);
    assert(DAT_011ff9d8[1] == 1);

    BSRenderState_SetDepthBias(-0.5f, 1);
    BSRenderState_SetDepthBias(1.0f, -1);
    device.Check(4, 195, 0xbf000000);
    assert(!DAT_011ff9d8[3]);
    BSRenderState_SetDepthBias(-0.0f, 0);
    device.Check(5, 195, 0x80000000);

    BSRenderState_SetRenderState(55, 41, 1);
    BSRenderState_SetRenderState(53, 42, 1);
    BSRenderState_SetRenderState(54, 43, 0);
    device.Check(6, 55, 41);
    assert(DAT_011ff9d8[10] == 2);
    BSRenderState_SetRenderState(56, 44, 0);
    device.Check(7, 56, 44);
    for (unsigned id : {0u, 254u, 255u, ~0u})
    {
        const unsigned before = device.calls;
        BSRenderState_SetRenderState(id, 45, 0);
        device.Check(before + 1, id, 45);
    }

    ResetAndCheck();
    BSRenderState_SetZWriteEnable(1, 0);
    device.Check(12, 14, 1);
    renderer.pRenderState = nullptr;
    BSRenderState_SetZEnable(false, 1);
    device.Check(12, 14, 1);
    assert(DAT_011ff9d8[0] == 1);
    std::puts("Win32: shader lock map, nested and shared counters, reset, bias and DX9 bridge passed");
}
