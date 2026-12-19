// Instrument CPU callbacks only. No shader compilation, device or GPU needed.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Win32 with active checks required
#endif
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <d3d9.h>
#include <cassert>
#include <cstdio>
#include <initializer_list>
#include "bsbatchrenderer_pass_state.h"

namespace BSShaderManager {
enum RenderPassType : unsigned {};
}

enum Event { Restore, Stop, MipBias, SetPass, Configure63, Configure62, SavedStates,
             ADT, ADT4, ZEnable, Shaders };
static Event events[16];
static unsigned count;
static BSShader* retiring;
static unsigned retiringPass;
static BSShader* incoming;
static unsigned incomingPass;
static unsigned sampler;
static bool redirectOnRestore;
static short DAT_011ae63c;
namespace BSStageState { static void* textures[16]; }
static unsigned values[16];

static void Record(Event event)
{
    assert(count < 16);
    events[count++] = event;
}

static void Check(std::initializer_list<Event> expected)
{
    assert(count == expected.size());
    unsigned i = 0;
    for (auto event : expected)
        assert(events[i++] == event);
    count = 0;
}

static void Active(BSShader* shader, unsigned pass)
{
    assert(BSBatchPass::currentShader == shader && BSBatchPass::currentPass == pass);
}

static void Configuring(BSShader* shader, unsigned pass)
{
    Active(nullptr, 0);
    assert(shader == incoming && pass == incomingPass && DAT_011ae63c == -1);
    for (auto* texture : BSStageState::textures)
        assert(!texture);
}

class NiD3DShader {};
class BSShader : public NiD3DShader
{
public:
    void RestoreTechnique(unsigned pass)
    {
        Active(this, pass);
        assert(retiring == this && retiringPass == pass);
        Record(Restore);
        if (redirectOnRestore)
        {
            BSBatchPass::currentShader = incoming;
            BSBatchPass::currentPass = 0x230;
            BSBatchPass::firstPass = false;
        }
    }
    void StopMultiPass()
    {
        assert(!BSBatchPass::firstPass);
        Active(this, redirectOnRestore ? 0x230 : retiringPass);
        Record(Stop);
    }
    void SetRenderPass(unsigned pass)
    {
        Active(nullptr, 0);
        assert(this == incoming && pass == incomingPass && DAT_011ae63c == -1);
        // 0xb99390 clears these after SetRenderPass, before any setup callback.
        for (unsigned i = 0; i < 16; ++i)
            assert(BSStageState::textures[i] == &values[i]);
        Record(SetPass);
    }
    void Func_63(unsigned pass) { Configuring(this, pass); Record(Configure63); }
    void Func_62(unsigned pass) { Configuring(this, pass); Record(Configure62); }
    void RestoreSavedStates(unsigned pass) { Configuring(this, pass); Record(SavedStates); }
    void SetShaders(BSShaderManager::RenderPassType pass)
    {
        Configuring(this, pass);
        Record(Shaders);
    }
};
void BSBatchPass::SetupADT(NiD3DShader& shader)
{
    Configuring(static_cast<BSShader*>(&shader), incomingPass);
    Record(ADT);
}
void BSBatchPass::SetupADT4(NiD3DShader& shader)
{
    Configuring(static_cast<BSShader*>(&shader), incomingPass);
    Record(ADT4);
}
static void __cdecl BSRenderState_SetZEnable(bool enabled, int save)
{
    assert(enabled && save == 0);
    Record(ZEnable);
}

struct Device
{
    void SetSamplerState(unsigned stage, D3DSAMPLERSTATETYPE type, DWORD value)
    {
        Active(redirectOnRestore ? incoming : retiring, redirectOnRestore ? 0x230 : retiringPass);
        assert(stage == sampler && type == 8 && value == 0);
        Record(MipBias);
    }
};
struct NiRenderer { static inline NiRenderer* ms_pRenderer = nullptr; };
struct NiDX9Renderer : NiRenderer { Device* pD3DDevice; };
#include "pass_state_bodies.inl"

static void Begin(BSShader& shader, unsigned pass, std::initializer_list<Event> expected)
{
    retiring = BSBatchPass::currentShader;
    retiringPass = BSBatchPass::currentPass;
    incoming = &shader;
    incomingPass = pass;
    DAT_011ae63c = 71;
    for (unsigned i = 0; i < 16; ++i)
        BSStageState::textures[i] = &values[i];
    SetShaderPass(pass, &shader);
    Check(expected);
    Active(&shader, pass);
    assert(BSBatchPass::firstPass);
}

static void End(std::initializer_list<Event> expected)
{
    retiring = BSBatchPass::currentShader;
    retiringPass = BSBatchPass::currentPass;
    const bool previous = BSBatchPass::firstPass;
    BSBatchRenderer_EndPass();
    Check(expected);
    Active(nullptr, 0);
    assert(BSBatchPass::firstPass == (redirectOnRestore ? false : previous));
}

int main()
{
    using namespace BSBatchPass;
    Active(nullptr, 0);
    assert(firstPass);
    End({});
    currentPass = 0xfe; // Nonzero pass with no active shader must not touch a device.
    firstPass = false;
    End({});
    BSShader a, b;
    Begin(a, 0x120, {SetPass, Configure63, Configure62, SavedStates, Shaders});
    End({Restore});
    Begin(b, 0x121, {SetPass, Configure63, Configure62, SavedStates, Shaders});
    firstPass = false;
    End({Restore, Stop});
    Device device;
    NiDX9Renderer renderer;
    renderer.pD3DDevice = &device;
    NiRenderer::ms_pRenderer = &renderer;
    for (unsigned pass : {0xfeu, 0x10bu, 0x230u})
    {
        sampler = pass == 0x230 ? 2 : 7;
        Begin(a, pass, {SetPass, Configure63, Configure62, SavedStates, Shaders});
        End({Restore, MipBias});
        End({});
        Begin(a, pass, {SetPass, Configure63, Configure62, SavedStates, Shaders});
        firstPass = false;
        Begin(b, 0x110, {Restore, Stop, MipBias, SetPass, Configure63, Configure62, SavedStates, Shaders});
        End({Restore});
    }

    // 0xb988e0 reloads firstPass, currentShader and currentPass after callbacks.
    Begin(a, 0x120, {SetPass, Configure63, Configure62, SavedStates, Shaders});
    incoming = &b;
    redirectOnRestore = true;
    sampler = 2;
    End({Restore, Stop, MipBias});
    redirectOnRestore = false;

    // Jump table at 0xb994b0: only the first two ADT cases re-enable Z.
    Begin(a, 0xfc, {SetPass, ADT, ZEnable, Shaders});
    Begin(b, 0xfd, {Restore, SetPass, ADT, ZEnable, Shaders});
    Begin(a, 0x102, {Restore, SetPass, ADT, Shaders});
    Begin(b, 0xca, {Restore, SetPass, ADT4, Shaders});
    Begin(b, 0xd1, {Restore, SetPass, ADT4, Shaders});
    End({Restore});
    NiRenderer::ms_pRenderer = nullptr;
    std::puts("Win32 pass state: null, ordinary, multipass, three sampler resets, "
              "five special setups, refreshed callbacks and transition order passed");
}
