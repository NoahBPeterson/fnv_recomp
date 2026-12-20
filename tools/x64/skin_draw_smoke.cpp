// Exercise the Win32 production bodies against recording vtables, without opening D3D.
#define NOMINMAX
#include <d3d9.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "BSBatchRenderer.h"
#include "NiDX9Renderer.h"
#include "BSShader.h"
#include "NiGeometryGroup.h"
#include "NiD3DGeometryGroupManager.h"
#include "NiGeometrySubmission.h"
#include "NiGeometryBufferData.h"
#include "BSDismemberSkinInstance.h"
#include "NiGeometry.h"
#include "NiGeometryBound.inl"
#include "fnv_native_allocator.h"
#include "fnv_native_nirtti.inl"

NiRenderer* NiRenderer::ms_pRenderer = nullptr;
const NiRTTI BSDismemberSkinInstance::ms_kRTTI("BSDismemberSkinInstance", nullptr);
namespace BSBatchPass { bool firstPass = true; }
#include "skin_draw_bodies.inl"

namespace {
using Part = NiSkinPartition::Partition;
using Buffer = NiGeometryBufferData;

// The fixture only needs Win32 layouts and the specific slots used in the retail path.
// No other engine constructors, vtables, DLLs or game data are required.
template<class T, unsigned N = 1>
struct Storage
{
    alignas(T) unsigned char bytes[N * sizeof(T)]{};
    T* get(void** slots = nullptr)
    {
        if (slots)
            std::memcpy(bytes, &slots, sizeof(slots));
        return reinterpret_cast<T*>(bytes);
    }
};
void* groupSlots[3]{}, *skinSlots[3]{}, *shaderSlots[69]{}, *deviceSlots[83]{};
void** device = deviceSlots;
Storage<NiDX9Renderer> rendererStorage;
Storage<NiGeometryGroup> groupStorage;
Storage<NiGeometry> geometryStorage;
Storage<NiGeometryData> dataStorage;
Storage<BSShader> shaderStorage;
Storage<BSDismemberSkinInstance> skinStorage;
Storage<NiSkinPartition> meshStorage;
Storage<Part, 4> partsStorage;
Storage<Buffer> bufferStorage;
Storage<BSBatchPass::RenderPass> passStorage;
auto* renderer = rendererStorage.get();
auto* group = groupStorage.get(groupSlots);
auto* geometry = geometryStorage.get();
auto* data = dataStorage.get();
auto* shader = shaderStorage.get(shaderSlots);
auto* skin = skinStorage.get(skinSlots);
auto* mesh = meshStorage.get();
auto* parts = partsStorage.get();
auto* buffer = bufferStorage.get();
auto* pass = passStorage.get();
const NiRTTI* descriptor = &BSDismemberSkinInstance::ms_kRTTI;
unsigned collected, generic, events[64], used;
int reject = -1;

void record(unsigned event)
{
    assert(used < 64);
    events[used++] = event;
}

void expect(std::initializer_list<unsigned> expected)
{
    assert(used == expected.size());
    unsigned i = 0;
    for (auto value : expected)
        assert(events[i++] == value);
    used = 0;
}

const NiRTTI* __fastcall rtti(NiSkinInstance* owner, void*)
{
    assert(owner == skin);
    return descriptor;
}

void __fastcall collect(NiGeometryGroup* owner, void*, NiGeometryData* model,
                        NiSkinInstance* instance, Part* part)
{
    assert(owner == group && model == data && instance == skin);
    if (part)
    {
        assert(part == parts + collected && !part->m_pkBuffData);
        part->m_pkBuffData = buffer;
        ++collected;
    }
    else
    {
        assert(!model->m_pkBuffData);
        model->m_pkBuffData = buffer;
        ++generic;
    }
}

void checkState(BSShader* self, const NiPropertyState* properties)
{
    assert(self == shader && properties == &geometry->m_PropertyState);
    assert(renderer->m_pkCurrProp == properties && renderer->m_pkCurrEffects == nullptr);
}

template<unsigned Slot>
void __fastcall state(BSShader* self, void*, NiPropertyState* properties)
{
    checkState(self, properties);
    record(Slot);
}

void __fastcall pre(BSShader* self, void* ignored, NiPropertyState* properties, bool best)
{
    assert(best == pass->m_bIsBest);
    state<34>(self, ignored, properties);
}

unsigned __fastcall setup(BSShader* self, void*, NiGeometry* geo, const NiSkinInstance* instance,
    const Part* part, Buffer* input, const NiPropertyState* properties,
    const NiDynamicEffectState* effects, const NiTransform& world, const NiBound& bound)
{
    checkState(self, properties);
    assert(geo == geometry && instance == skin && input == buffer && effects == nullptr);
    assert(&world == &geo->m_kWorld && &bound == &DAT_011f4288);
    record(250 + (part - parts));
    return 0;
}
Buffer* __fastcall prepare(BSShader* self, void*, NiGeometry* geo, const Part* part,
                           Buffer* input, const NiPropertyState* properties)
{
    checkState(self, properties);
    assert(geo == geometry && input == buffer);
    record(270 + (part - parts));
    return (part - parts) == reject ? nullptr : input;
}

HRESULT __stdcall draw(IDirect3DDevice9* self, D3DPRIMITIVETYPE type, INT base,
                       UINT minimum, UINT vertices, UINT start, UINT count)
{
    assert(self == renderer->pD3DDevice && base == -3 && !minimum);
    assert(vertices >= 10 && vertices < 14);
    if (buffer->m_pusIndexData)
    {
        assert(type == D3DPT_TRIANGLESTRIP);
        assert((start == 0 && count == 2) || (start == 4 && count == 5));
    }
    else
        assert(type == D3DPT_TRIANGLELIST && !start && count == 9);
    record((start ? 830 : 820) + (vertices - 10));
    return D3D_OK;
}
} // namespace

static void testBoneBuffer()
{
    assert(FnvMemory::Initialize());
    auto& buffer = skin->m_pBoneMatrices;
    auto& bytes = skin->m_uiBoneMatrixBytes;
    skin->m_iFrameID = 17;
    skin->m_uiCachedBones = 2;
    skin->m_uiRegisterRows = 3;
    skin->unk2C = 0x55aa;
    ReserveBoneMatrices(buffer, bytes, 0, 3);
    assert(!buffer && !bytes);
    ReserveBoneMatrices(buffer, bytes, 2, 3);
    assert(buffer && !(reinterpret_cast<uintptr_t>(buffer) & 15));
    assert(bytes == 96 && FnvMemory::Size(buffer) >= 96);
    ReserveBoneMatrices(buffer, bytes, 2, 4);
    assert(buffer && !(reinterpret_cast<uintptr_t>(buffer) & 15));
    assert(bytes == 128 && FnvMemory::Size(buffer) >= 128);
    void* retained = buffer;
    static_cast<float*>(buffer)[31] = 37.0f;
    ReserveBoneMatrices(buffer, bytes, 2, 4);
    ReserveBoneMatrices(buffer, bytes, 2, 3);
    assert(buffer == retained && bytes == 128 && static_cast<float*>(buffer)[31] == 37.0f);
    for (int attempt = 0; attempt < 2; ++attempt) {
        renderer->NiDX9Renderer::PurgeSkinInstance(skin);
        assert(!buffer && !bytes && !FnvMemory::Size(retained));
        assert(skin->m_iFrameID == 17 && skin->m_uiCachedBones == 2);
        assert(skin->m_uiRegisterRows == 3 && skin->unk2C == 0x55aa);
    }
    std::puts("PASS Win32 skin cache: aligned growth, reuse, repeated purge and neighboring fields");
}

int main()
{
    testBoneBuffer();
    using fnv_00b99110::BSBatchRenderer_RenderPassImmediately_Skinned;
    auto render = BSBatchRenderer_RenderPassImmediately_Skinned;
    groupSlots[2] = reinterpret_cast<void*>(collect);
    skinSlots[2] = reinterpret_cast<void*>(rtti);
    deviceSlots[82] = reinterpret_cast<void*>(draw);
    shaderSlots[25] = reinterpret_cast<void*>(setup);
    shaderSlots[27] = reinterpret_cast<void*>(prepare);
    shaderSlots[30] = reinterpret_cast<void*>(state<30>);
    shaderSlots[31] = reinterpret_cast<void*>(state<31>);
    shaderSlots[32] = reinterpret_cast<void*>(state<32>);
    shaderSlots[33] = reinterpret_cast<void*>(state<33>);
    shaderSlots[34] = reinterpret_cast<void*>(pre);
    shaderSlots[35] = reinterpret_cast<void*>(state<35>);
    shaderSlots[68] = reinterpret_cast<void*>(state<68>);
    NiRenderer::ms_pRenderer = renderer;
    renderer->pD3DDevice = reinterpret_cast<IDirect3DDevice9*>(&device);
    renderer->pUnsharedGeometryGroup = group;
    pass->m_pShaderGeometry = geometry;
    pass->m_bIsBest = true;
    pass->m_usShaderPassType = 1;
    geometry->m_spModelData.m_pObject = data;
    geometry->m_spShader = shader;
    geometry->m_spSkinInstance.m_pObject = skin;
    skin->m_pkSkinMeshPartition.m_pObject = mesh;
    BSDismemberSkinInstance::Partition flags[4]{};
    skin->pPartitionDataArray = flags;
    flags[1].enabled = flags[2].enabled = flags[3].enabled = 1;
    flags[1].b1 = flags[3].b1 = 1;
    mesh->m_pkPartitions = parts;
    mesh->m_uiPartitions = 4;
    for (unsigned i = 0; i < 4; ++i)
    {
        parts[i].m_usVertices = static_cast<unsigned short>(10 + i);
        parts[i].m_usStrips = 2;
    }
    const unsigned short lengths[2] = {4, 7};
    buffer->m_uiBufferSize = static_cast<unsigned>(-3);
    buffer->m_uiMaximumIndex = 2;
    buffer->m_pusIndexData = lengths;
    buffer->m_uiIndexArrayCount = 9;

    // Events: 25x transform, 27x prepare, 82x/83x indexed runs (x=partition).
    // State events are the shader slot numbers. Partition 2 shares 1's transform.
    data->m_usDirtyFlags = 0xffff;
    render(pass, true, true, true);
    expect({251,30,31,32,33,34,271,821,831,272,822,832,253,273,823,833,35});
    assert(collected == 4 && !generic && data->m_usDirtyFlags == 0xf000);
    Storage<NiD3DGeometryGroupManager> manager;
    manager.get()->m_bHWSkinning = true;
    assert(!NiD3DGeometryGroupManager_AddObjectToGroup(manager.get(), 0, group, data, skin));
    manager.get()->m_bHWSkinning = false;
    assert(NiD3DGeometryGroupManager_AddObjectToGroup(manager.get(), 0, group, data, skin));
    assert(!NiD3DGeometryGroupManager_AddObjectToGroup(manager.get(), 0, group, data, skin));
    assert(generic == 1);

    // Continuation failure exits before clearing flags and post-render setup.
    reject = 2;
    data->m_usDirtyFlags = 0x1234;
    pass->m_usShaderPassType = 4;
    render(pass, true, true, false);
    expect({251,30,31,32,271,821,831,272});
    assert(data->m_usDirtyFlags == 0x1234);
    reject = -1;

    // Same name but not the same RTTI: all partitions start their own group.
    NiRTTI other("BSDismemberSkinInstance", nullptr);
    descriptor = &other;
    pass->m_usShaderPassType = 0x1c4;
    for (unsigned i = 0; i < 4; ++i)
        parts[i].m_usStrips = 0;
    buffer->m_uiMaximumIndex = 1;
    buffer->m_pusIndexData = nullptr;
    render(pass, true, true, true);
    expect({250,30,31,68,34,270,820,251,271,821,252,272,822,253,273,823,35});
    assert(!BSBatchPass::firstPass && data->m_usDirtyFlags == 0x1000);
    render(pass, true, true, false);
    expect({250,30,31,270,820,251,271,821,252,272,822,253,273,823,35});
    assert(collected == 4);

    // Even without a draw, the PC clears the low dirty bits and posts setup.
    descriptor = &BSDismemberSkinInstance::ms_kRTTI;
    flags[1].enabled = flags[2].enabled = flags[3].enabled = 0;
    data->m_usDirtyFlags = 0x807f;
    render(pass, true, true, true);
    expect({35});
    assert(data->m_usDirtyFlags == 0x8000);
    mesh->m_uiPartitions = 0;
    mesh->m_pkPartitions = nullptr;
    render(pass, true, true, true);
    expect({35});
    assert(collected == 4 && generic == 1);
    std::puts("PASS Win32 skin draw: collection, RTTI, transforms, pass state, strip and list arguments");
}
