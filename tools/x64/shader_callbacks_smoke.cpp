// Production bodies are extracted by test_shader_callbacks.py. The surrounding
// CPU fixture observes the calls that would otherwise talk to a D3D device.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Win32 with assertions required
#endif
#include <cassert>
#include <cstdio>
#include "accumulator_callbacks.h"

class NiShader {};
class NiProperty {};
class BSShaderProperty : public NiProperty {};
class NiPropertyState { public: NiProperty* m_aspProps[7]{}; };
struct Skin { virtual const int* GetRTTI() const { return nullptr; } };
class BSDismemberSkinInstance : public Skin
{
public:
    inline static int ms_kRTTI;
    bool bVisiblePartitions{};
    const int* GetRTTI() const override { return &ms_kRTTI; }
};
class NiGeometry
{
public:
    struct { Skin* m_pObject; } m_spSkinInstance{};
    NiPropertyState m_PropertyState;
    NiShader* m_spShader{};
};
class BSBatchRenderer
{
public:
    struct Node { unsigned short m_item; Node* m_pkNext; } kActivePassIndexList{};
    bool HasListedItemInRange(unsigned, unsigned) const;
};
class BSShaderManager { public: static void SetRenderMode(unsigned); };
class NiAccumulator
{
public:
    const void* m_pkCamera{};
    void FinishAccumulating() { m_pkCamera = nullptr; }
};
class NiRenderer
{
public:
    static NiRenderer* ms_pRenderer;
    NiPropertyState* m_pkCurrProp{};
} renderer;
NiRenderer* NiRenderer::ms_pRenderer = &renderer;

class BSShaderAccumulator : public NiAccumulator
{
public:
    struct Items {
        NiGeometry* elements[4]{};
        int count{};
        void AddTail(NiGeometry* g) { assert(count < 4); elements[count++] = g; }
        void RemoveAll() { count = 0; }
    } m_kItems, *m_kItemsToSortAndRender{};
    struct Pass {
        NiGeometry* geometry{};
        unsigned short m_usShaderPassType = 0x2f5;
        void SetGeometry(NiGeometry* g) { geometry = g; }
    } kAlphaRenderPass;
    int m_iNumItems{}, m_iCurrItem{}, sortCount{};
    NiGeometry** m_ppkItems{};
    void Sort()
    {
        assert(!m_kItemsToSortAndRender);
        ++sortCount;
        m_ppkItems = m_kItems.elements;
        m_iNumItems = m_kItems.count;
    }
    void RenderTiles();
    BSBatchRenderer* pBatchRenderer[2]{};
    unsigned uiBatchRendererCount{};
    int eRenderMode{};
    bool RegisterObject(NiGeometry*);
    bool GetWaterRefractionPassWithinRange(unsigned, unsigned) const;
    void FinishAccumulating();
    void FinishAccumulatingPreResolveDepth();
    void FinishAccumulatingPostResolveDepth();
};

static unsigned ended, draws, resets, pre, post, empty, callback;
static NiGeometry* drawOrder[6];
static void BSBatchRenderer_EndPass() { ++ended; }
static void BSBatchRenderer_RenderPassImmediately(BSShaderAccumulator::Pass* p, unsigned id, bool a, bool b, bool c)
{
    assert(id == 0x2f5 && a && b && c && draws < 6);
    drawOrder[draws++] = p->geometry;
}
struct BSRenderStateManager_bsshaderaccumulator {
    static void SetDepthBufferEnabled(int a, int b) { assert(!a && !b); ++resets; }
};
void Object_DoNothing() { ++empty; }
void fnv_00b65ae0::BSShaderAccumulator_FinishAccumulating_Standard_PreResolveDepth(BSShaderAccumulator*) { ++pre; }
void fnv_00b65c60::BSShaderAccumulator_FinishAccumulating_Standard_PostResolveDepth(BSShaderAccumulator*) { ++post; }
void BSShaderAccumulator_FinishAccumulating_WaterDepth(BSShaderAccumulator*) { callback = 14; }
void RenderAccumulationPasses(BSShaderAccumulator*) { callback = 12; }
#define OBSERVE(method, mode) \
bool method(BSShaderAccumulator* a, NiGeometry* g, NiPropertyState* s, BSShaderProperty* p, NiShader* shader) \
{ \
    assert(a && g && s == &g->m_PropertyState && p == s->m_aspProps[3] && shader == g->m_spShader); \
    callback = mode; \
    return false; \
}
OBSERVE(ProcessCommands, 0)
OBSERVE(BSShaderAccumulator_RegisterObject_ConstAlpha, 8)
OBSERVE(Object_ProcessAndReturnValue_00b64440, 9)
OBSERVE(ThisCall_Ret1, 11)
OBSERVE(AccumulateRenderPasses, 13)
OBSERVE(AddEntriesToAccumulator, 14)

#include "callbacks.inl"

int main()
{
    using namespace ShaderCallbacks;
    BSShaderAccumulator a;
    NiGeometry g[3];
    BSShaderProperty prop;
    NiShader shader;
    for (auto& item : g)
    {
        item.m_spShader = &shader;
        item.m_PropertyState.m_aspProps[3] = &prop;
    }
    // Reset must also clear previously used entries.
    registration[12] = ThisCall_Ret1;
    finish[11] = RenderAccumulationPasses;
    Initialize();
    assert(currentRegistration == ProcessCommands && currentFinish == BSShaderAccumulator_FinishAccumulating_Standard);
    RegisterShaderObject* regs[16]{};
    regs[0] = ProcessCommands;
    regs[8] = BSShaderAccumulator_RegisterObject_ConstAlpha;
    regs[9] = Object_ProcessAndReturnValue_00b64440;
    regs[10] = InsertNodeAtHead;
    regs[11] = ThisCall_Ret1;
    regs[13] = AccumulateRenderPasses;
    regs[14] = AddEntriesToAccumulator;
    FinishShaderPass* end[16]{};
    end[0] = BSShaderAccumulator_FinishAccumulating_Standard;
    end[10] = BSShaderAccumulator_FinishAccumulating_Interface;
    end[12] = RenderAccumulationPasses;
    end[13] = finish[13];
    end[14] = BSShaderAccumulator_FinishAccumulating_WaterDepth;
    assert(end[13] && end[13] != end[0]);
    for (unsigned m = 0; m != 16; ++m)
    {
        BSShaderManager::SetRenderMode(m);
        assert(registration[m] == regs[m] && finish[m] == end[m]);
        assert(DAT_011f91b8 == m);
        assert(currentRegistration == (regs[m] ? regs[m] : regs[0]));
        assert(currentFinish == (end[m] ? end[m] : end[0]));
        a.eRenderMode = m;
        callback = 99;
        BSShaderManager::SetRenderMode(12); // Registration reads the instance's mode.
        assert(a.RegisterObject(g) == (m == 10));
        assert(callback == (m == 10 ? 99 : regs[m] ? m : 0));
        if (m == 10)
        {
            assert(a.RegisterObject(g + 1));
            assert(InsertNodeAtHead(&a, g + 2, nullptr, nullptr, nullptr));
            assert(a.m_kItems.count == 2);
        }
        a.m_pkCamera = &a;
        renderer.m_pkCurrProp = &g->m_PropertyState;
        pre = post = empty = 0;
        callback = 99;
        a.FinishAccumulatingPreResolveDepth();
        assert(post == (!end[m] && m != 0));
        a.FinishAccumulatingPostResolveDepth();
        assert(!a.m_pkCamera && !renderer.m_pkCurrProp);
        assert(pre == (!m || !end[m]) && post == pre && empty == (m == 13));
        if (m == 12 || m == 14)
            assert(callback == m);
    }
    assert(draws == 2 && ended == 2 && resets == 1 && a.sortCount == 1);
    assert(drawOrder[0] == g + 1 && drawOrder[1] == g && !a.m_kItems.count);
    BSShaderAccumulator_FinishAccumulating_Interface(&a);
    assert(a.sortCount == 1);
    BSShaderAccumulator::Items alternate;
    alternate.AddTail(g);
    a.m_kItems.AddTail(g + 1);
    a.m_kItemsToSortAndRender = &alternate;
    NiGeometry* order[] = {g, nullptr, g + 2};
    a.m_ppkItems = order;
    a.m_iNumItems = 3;
    a.RenderTiles();
    assert(draws == 3 && drawOrder[2] == g + 2 && a.m_iCurrItem == 1);
    assert(!alternate.count && a.m_kItems.count == 1 && ended == 4);
    a.eRenderMode = 7;
    BSDismemberSkinInstance skin;
    g->m_spSkinInstance.m_pObject = &skin;
    callback = 99;
    assert(a.RegisterObject(g) && callback == 99);
    skin.bVisiblePartitions = true;
    assert(!a.RegisterObject(g) && callback == 0);
    Skin ordinary;
    g->m_spSkinInstance.m_pObject = &ordinary;
    assert(!a.RegisterObject(g));
    g->m_spShader = nullptr;
    assert(a.RegisterObject(g));
    g->m_spShader = &shader;
    g->m_PropertyState.m_aspProps[3] = nullptr;
    assert(a.RegisterObject(g));
    BSBatchRenderer r[2];
    a.pBatchRenderer[0] = r;
    a.pBatchRenderer[1] = r + 1;
    BSBatchRenderer::Node water{0x2bd, nullptr};
    r[1].kActivePassIndexList = {0x288, &water};
    assert(!a.GetWaterRefractionPassWithinRange(0x288, 0x2ce));
    a.uiBatchRendererCount = 1;
    assert(!a.GetWaterRefractionPassWithinRange(0x288, 0x2ce));
    a.uiBatchRendererCount = 2;
    assert(a.GetWaterRefractionPassWithinRange(0x2bd, 0x2bd));
    assert(!a.GetWaterRefractionPassWithinRange(0x288, 0x2bc));
    assert(!a.GetWaterRefractionPassWithinRange(0x2be, 0x2ce));
    a.eRenderMode = 0;
    pre = post = 0;
    a.FinishAccumulating();
    assert(pre == 1 && post == 1);
    std::puts("Win32 shader callbacks: 16 modes, dispatch filters, interface order and water selection passed");
}
