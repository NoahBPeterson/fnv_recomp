// The renderer and COM record the real registration and buffer traffic.
// This fixture never requests a window, driver, or retail game assets.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Requires Win32 and enabled assertions
#endif
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <d3d9.h>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <memory>
#include <fnv_x64.h>
#define FNV64_NITARRAY_INLINE_BODIES
#include <fnv_native_pointer_pool.inl>
#include <fnv_native_allocator.h>
#include "MemoryManager.h"
#include <src/gamebryo2.2/corelibs/niconsolerenderer/nigeometrybufferdata.h>
#include <include/NiGeometryBufferData.h>
#include "NiVBBlock.h"
class NiVBSet { public: void FreeChip(unsigned, unsigned); };
#include <fnv_native_nirtti.inl>
#include <fnv_native_nirefobject.inl>
#include <fnv_native_nistream_group.inl>
#include <fnv_native_niobject.inl>
#include <src/gamebryo2.2/corelibs/nimain/niviewerstrings.cpp>

// Count all declaration allocations and inject failures at every ownership boundary.
static int pending = -1, blocks = 0;
static void* AllocateTest(size_t size)
{
    if (!pending)
        return nullptr;
    if (pending > 0)
        --pending;
    void* ptr = std::malloc(size ? size : 1);
    assert(ptr);
    ++blocks;
    return ptr;
}
void _NiFree_00aa10f0(void* p)
{
    if (p)
        --blocks;
    std::free(p);
}
void* _NiMalloc_00aa1070(unsigned size) { return AllocateTest(size); }
void* FnvMemory::Allocate(size_t size, size_t) noexcept { return AllocateTest(size); }
void FnvMemory::Free(void* ptr) noexcept { _NiFree_00aa10f0(ptr); }
void* NiMemObject::operator new(size_t size)
{
    if (auto* p = AllocateTest(size))
        return p;
    throw std::bad_alloc();
}
void* NiMemObject::operator new[](size_t size) { return NiMemObject::operator new(size); }
void NiMemObject::operator delete(void* p, size_t) { _NiFree_00aa10f0(p); }
void NiMemObject::operator delete[](void* p, size_t) { _NiFree_00aa10f0(p); }
MemoryManager g_memoryManager{};
MemoryManager::ThreadScrapHeapMap::~ThreadScrapHeapMap() = default;
MemoryManager::~MemoryManager() = default;
void* MemoryManager::Allocate(unsigned size) { return AllocateTest(size); }
void MemoryManager::Deallocate(void* p) { _NiFree_00aa10f0(p); }

struct TestDeclaration : COMUnknownInterface
{
    unsigned refs = 0;
    long __stdcall QueryInterface(const void*, void**) override { std::abort(); }
    unsigned long __stdcall AddRef() override { return ++refs; }
    unsigned long __stdcall Release() override { assert(refs); return --refs; }
};

struct TestBuffer
{
    char data[128]{};
    bool failLock = false, failUnlock = false, nullBits = false;
    unsigned locks = 0, unlocks = 0, offset = 0, size = 0, flags = 0;
    HRESULT Lock(unsigned at, unsigned bytes, void** out, unsigned mode)
    {
        assert(at + bytes <= sizeof(data));
        ++locks;
        offset = at;
        size = bytes;
        flags = mode;
        if (failLock) return E_FAIL;
        *out = nullBits ? nullptr : data + at;
        return S_OK;
    }
    HRESULT Unlock() { ++unlocks; return failUnlock ? E_FAIL : S_OK; }
    HRESULT GetDesc(D3DVERTEXBUFFER_DESC* desc)
    {
        desc->Format = D3DFMT_VERTEXDATA;
        desc->Size = sizeof(data);
        return S_OK;
    }
    unsigned refs = 0;
    unsigned Release() { assert(refs); return --refs; }
};

struct TestDevice
{
    unsigned refs = 1, attempts = 0;
    TestDeclaration result;
    D3DVERTEXELEMENT9 captured[32]{};
    bool fail = false;
    void AddRef() { ++refs; }
    void Release() { assert(refs > 1); --refs; }
    HRESULT CreateVertexDeclaration(const D3DVERTEXELEMENT9* input, TestDeclaration** out)
    {
        ++attempts;
        if (fail)
            return E_FAIL;
        for (unsigned i = 0; ; ++i)
        {
            assert(i < 32);
            captured[i] = input[i];
            if (input[i].Stream == 0xff)
                break;
        }
        result.AddRef();
        *out = &result;
        return S_OK;
    }
    TestBuffer vb{};
    unsigned bytes = 0, usage = 0, fvf = 0;
    D3DPOOL pool = D3DPOOL_SCRATCH;
    HRESULT CreateVertexBuffer(unsigned length, unsigned flags, unsigned format, D3DPOOL selected,
                               TestBuffer** output, HANDLE* shared)
    {
        assert(!vb.refs && !shared);
        bytes = length;
        usage = flags;
        fvf = format;
        pool = selected;
        if (fail)
            return E_FAIL;
        *output = &vb;
        ++vb.refs;
        return S_OK;
    }
    HRESULT SetStreamSource(unsigned, TestBuffer*, unsigned, unsigned) { std::abort(); }
    HRESULT SetFVF(unsigned) { std::abort(); }
};

#define IDirect3DDevice9 TestDevice
#define IDirect3DVertexBuffer9 TestBuffer
#define IDirect3DVertexDeclaration9 TestDeclaration
#include "NiGeometryGroup.h"
#include <src/gamebryo2.2/corelibs/niconsolerenderer/nigeometrybufferdata.cpp>
#include "NiUnsharedGeometryGroup.h"
#include "NiDynamicGeometryGroup.h"
#include "nidynamicgeometrygroup_decls.h"
NiGeometryGroup* DAT_0126fa38 = nullptr;
// Only the static group's release path is isolated. The dynamic group
// exercises its real maps, primitive arrays and BSCore pointer pool.
struct NiStaticGeometryGroup { void ReleaseChip(NiGeometryBufferData*, unsigned); };
bool DAT_0126f0d0 = false;
#include <fnv_native_dx9_vertex_buffers.inl>
#include "nishaderregisterstream.h"
class NiRenderer {};
class NiDX9Renderer : public NiRenderer
{
public:
    NiDX9Renderer(TestDevice& device, NiDX9VertexBufferManager& manager)
        : pD3DDevice(&device), vb(&manager) {}
    TestDevice* pD3DDevice;
    NiDX9VertexBufferManager* vb;
    unsigned GetMaxStreams() const { return 2; }
    NiDX9VertexBufferManager* GetVertexBufferManager() const { return vb; }
    bool UsesSoftwareVertexProcessing() const { return true; }
};
#include "declaration_bodies.inl"
#undef IDirect3DVertexDeclaration9
#undef IDirect3DVertexBuffer9
#undef IDirect3DDevice9

void SkinProcessor767::NiSkinInstance_Deform(void*,void*,unsigned,char*,char*,char*,char*,unsigned)
{
    std::abort();
}

// The CPU test records what the packer receives instead of invoking a GPU
// format converter. The declaration owns all offset and mask calculations.
static unsigned conversions;
unsigned int __stdcall ConvertGeometryData(unsigned short count, NiGeometryData*, unsigned,
    E7Skin* skin, E7Descriptor* entry, unsigned stride, void* dst, bool flag, unsigned extra)
{
    assert(count == 2 && skin && stride == 16 && flag && extra == 19);
    assert(entry->semantic == 0 || entry->semantic == 4);
    assert(entry->unk04 == (entry->semantic == 0 ? 0u : 12u));
    ++conversions;
    for (unsigned i = 0; i < count; ++i)
        static_cast<char*>(dst)[i * stride] = static_cast<char>(entry->semantic + 1);
    return 0;
}

NiSkinPartition::Partition::~Partition() = default;
static unsigned freeChips;
void NiVBSet::FreeChip(unsigned block, unsigned chip)
{
    assert(block == 7 && chip == 9);
    ++freeChips;
}

// The real unshared class dispatches its two live virtual methods through the
// real base. The remaining slots are outside this test and must not be called.
NiGeometryGroup::NiGeometryGroup() : m_uiRefCount(0), m_pkD3DDevice(nullptr) {}
NiGeometryGroup::~NiGeometryGroup() = default;
NiUnsharedGeometryGroup::~NiUnsharedGeometryGroup() = default;
void NiDynamicGeometryGroup::Purge() { std::abort(); }
void NiGeometryGroup::Purge() { std::abort(); }
void NiGeometryGroup::vf01(NiScreenTexture*) { std::abort(); }
void NiGeometryGroup::vf02() { std::abort(); }
void NiGeometryGroup::vf03(NiGeometryData*) { std::abort(); }
void NiGeometryGroup::vf04(void*) { std::abort(); }
void NiGeometryGroup::vf05(NiGeometryData*) { std::abort(); }
void NiGeometryGroup::vf08() { std::abort(); }

// Shrink removes streams 2,3; destruction removes 0,1. The group must
// still be able to read both old arrays during every release callback.
struct TestGeometryGroup final : NiGeometryGroup
{
    NiVBChip chips[4];
    NiVBChip** buffers = nullptr;
    unsigned* strides = nullptr;
    const int baseline = blocks;
    unsigned step = 0;

    NiVBChip* CreateChip(NiGeometryBufferData*, unsigned) override { std::abort(); }
    void ReleaseChip(NiGeometryBufferData* data, unsigned stream) override
    {
        constexpr unsigned order[] = {2, 3, 0, 1};
        assert(step < 4 && stream == order[step]);
        const unsigned count = step < 2 ? 4u : 2u;
        assert(data->m_pkOwnerGroup == this && data->m_uiRegisterStreamCount == count);
        assert(blocks == baseline + (step < 2 ? 4 : 2)); // replacement pair allocated before shrink
        assert(data->m_ppkVertexBuffers == buffers && data->m_puiVertexStrides == strides);
        assert(buffers[stream] == &chips[stream] && strides[stream] == 4 * (stream + 1));
        buffers[stream] = nullptr;
        ++step;
    }
};

template <class Interface>
struct TestGeometryResource final : Interface
{
    TestGeometryGroup& group;
    const unsigned releaseStep;
    const int liveArrays;
    unsigned refs = 0;
    TestGeometryResource(TestGeometryGroup& owner, unsigned step, int arrays)
        : group(owner), releaseStep(step), liveArrays(arrays) {}
    long __stdcall QueryInterface(const void*, void**) override { std::abort(); }
    unsigned long __stdcall AddRef() override { return ++refs; }
    unsigned long __stdcall Release() override
    {
        assert(refs == 1 && group.step == releaseStep && blocks == group.baseline + liveArrays);
        ++group.step;
        return --refs;
    }
};

static void GeometryLifetime()
{
    TestGeometryGroup group;
    {
        NiGeometryBufferData first, second;
        group.AddObject(&first);
        group.AddObject(&second);
        assert(first.m_pkOwnerGroup == &group && second.m_pkOwnerGroup == &group && group.m_uiRefCount == 2);
        group.RemoveObject(&first);
        assert(!first.m_pkOwnerGroup && second.m_pkOwnerGroup == &group && group.m_uiRefCount == 1);
        group.RemoveObject(&second);
        assert(!second.m_pkOwnerGroup && !group.m_uiRefCount && !group.step && blocks == group.baseline);
    }
    TestGeometryResource<COMBaseInterface> index(group, 4, 2);
    TestGeometryResource<COMUnknownInterface> decl(group, 5, 0);
    {
        NiGeometryBufferData data;
        assert(!data.m_pkOwnerGroup && !data.m_uiRegisterStreamCount && !data.m_ppkVertexBuffers);
        assert(!data.m_puiVertexStrides && !data.m_pkVertexDeclaration && !data.m_pkIndexBuffer);
        assert(data.m_eRequestType == 4 && !data.m_bIsInitialized && !data.m_uiValue1);
        data.m_pkOwnerGroup = &group;
        for (unsigned count : {2u, 4u})
        {
            data.SetStreamCount(count);
            assert(blocks == group.baseline + 2 && !group.step && data.m_uiRegisterStreamCount == count);
            group.buffers = data.m_ppkVertexBuffers;
            group.strides = data.m_puiVertexStrides;
            for (unsigned i = count - 2; i < count; ++i)
            {
                assert(!group.buffers[i] && !group.strides[i]);
                group.buffers[i] = &group.chips[i];
                group.strides[i] = 4 * (i + 1);
            }
            data.SetStreamCount(count);
            assert(group.buffers == data.m_ppkVertexBuffers && group.strides == data.m_puiVertexStrides);
        }

        data.m_pkIndexBuffer = &index;
        index.AddRef();
        SetVertexDeclaration(&data, 0, &decl);
        SetVertexDeclaration(&data, 0, &decl);
        data.SetStreamCount(2);
        assert(group.step == 2 && blocks == group.baseline + 2 && decl.refs == 1 && index.refs == 1);
        group.buffers = data.m_ppkVertexBuffers;
        group.strides = data.m_puiVertexStrides;
    }
    assert(group.step == 6 && !decl.refs && !index.refs && blocks == group.baseline);
}

using S = NiShaderDeclaration;

static void Declaration(TestDevice& device, NiDX9Renderer& renderer)
{
    const int before = blocks;
    const auto objects = NiRefObject::ms_lObjectCount;
    assert(!NiDX9ShaderDeclaration::Create(nullptr, 4, 2));
    assert(!NiDX9ShaderDeclaration::Create(&renderer, 4, 3));
    for (int failure = 0; failure < 4; ++failure)
    {
        pending = failure;
        assert(!NiDX9ShaderDeclaration::Create(&renderer, 4, 2));
        assert(device.refs == 2 && blocks == before && NiRefObject::ms_lObjectCount == objects);
    }
    pending = -1;
    auto* dx9 = NiDX9ShaderDeclaration::Create(&renderer, 4, 2);
    assert(dx9 && device.refs == 3);
    NiD3DShaderDeclaration* declaration = dx9;
    assert(declaration->GetRTTI() == &S::ms_RTTI);
    assert(S::ms_RTTI.m_pkBaseRTTI == &NiObject::ms_RTTI);
    assert(!declaration->GetSoftwareVertexProcessing());
    declaration->SetSoftwareVertexProcessing(true);
    assert(declaration->GetSoftwareVertexProcessing());
    assert(!declaration->GetD3DDeclaration() && !device.attempts);
    assert(!declaration->SetEntry(4, 0, S::SHADERPARAM_NI_COLOR, S::SPTYPE_FLOAT4, 0));
    assert(!declaration->SetEntry(0, 0, S::SHADERPARAM_NI_COLOR, S::SPTYPE_FLOAT4, 2));
    assert(!declaration->SetEntry(0, 0, S::SHADERPARAM_DATA_ONE, S::SPTYPE_FLOAT4, 0));
    assert(declaration->SetEntry(2, 7, S::SHADERPARAM_NI_TEXCOORD7, S::SPTYPE_FLOAT2, 0));
    assert(declaration->SetEntry(0, 0, S::SHADERPARAM_NI_POSITION, S::SPTYPE_FLOAT3, 0));
    assert(declaration->SetEntry(1, 3, S::SHADERPARAM_NI_BLENDWEIGHT, S::SPTYPE_FLOAT4, 1));
    assert(declaration->SetEntry(3, 4, S::SHADERPARAM_NI_BLENDWEIGHT, S::SPTYPE_FLOAT16_4, 1));

    pending = 0;
    assert(!declaration->GetD3DDeclaration() && !device.attempts);
    pending = -1;
    device.fail = true;
    assert(!declaration->GetD3DDeclaration() && device.attempts == 1);
    device.fail = false;
    TestDeclaration* handle;
    unsigned streams;
    assert(declaration->GenerateVertexParameters(&handle, &streams));
    assert(handle == &device.result && streams == 2);
    assert(device.attempts == 2 && device.result.refs == 1);
    const D3DVERTEXELEMENT9 expected[]{
        {0, 0, D3DDECLTYPE_FLOAT3, 0, D3DDECLUSAGE_POSITION, 0},
        {0, 12, D3DDECLTYPE_FLOAT2, 0, D3DDECLUSAGE_TEXCOORD, 7},
        {1, 0, D3DDECLTYPE_FLOAT3, 0, D3DDECLUSAGE_BLENDWEIGHT, 0},
        {1, 12, D3DDECLTYPE_FLOAT16_4, 0, D3DDECLUSAGE_BLENDWEIGHT, 0},
        D3DDECL_END()
    };
    assert(!std::memcmp(device.captured, expected, sizeof(expected)));
    assert(declaration->GetVertexStride(0) == 20 && declaration->GetVertexStride(1) == 20);
    assert(!declaration->GetVertexStride(2));
    assert(declaration->SetEntry(2, 99, S::SHADERPARAM_NI_TEXCOORD7, S::SPTYPE_FLOAT2, 0));
    assert(declaration->GetD3DDeclaration() == handle && device.attempts == 2);
    assert(!declaration->RemoveEntry(4, 0) && !declaration->RemoveEntry(0, 2));
    assert(!declaration->ClearAllEntries(2));
    assert(declaration->RemoveEntry(2, 0) && !device.result.refs);
    assert(declaration->GetVertexStride(0) == 12 && device.attempts == 3);
    assert(declaration->ClearAllEntries(0) && declaration->ClearAllEntries(1));
    assert(!declaration->GetD3DDeclaration());
    assert(declaration->SetEntryAlt(1, 3, 6, S::SHADERPARAM_EXTRA_DATA_MASK,
        S::SPTYPE_FLOAT1, S::SPUSAGE_COLOR, 1, S::SPTESS_DEFAULT));
    assert(declaration->GetVertexStride(1) == 4 && device.captured[0].Usage == D3DDECLUSAGE_COLOR);
    assert(device.captured[0].UsageIndex == 1 && device.captured[1].Stream == 0xff);
    delete declaration;
    assert(blocks == before && !device.result.refs && device.refs == 2 && NiRefObject::ms_lObjectCount == objects);
}

static void Upload(TestBuffer& buffer, NiDX9VertexBufferManager& manager)
{
    buffer.failLock = true;
    assert(!manager.LockVB(&buffer, 8, 20, 0) && !buffer.unlocks);
    buffer.failLock = false;
    buffer.nullBits = true;
    assert(!manager.LockVB(&buffer, 8, 20, 0) && buffer.unlocks == 1);
    buffer.nullBits = false;
    pending = 0;
    assert(!manager.LockVB(&buffer, 8, 20, 0) && buffer.unlocks == 2);
    pending = -1;
    std::memset(buffer.data, 7, sizeof(buffer.data));
    auto* ptr = manager.LockVB(&buffer, 8, 20, 0);
    assert(ptr && ptr[19] == 7);
    ptr[19] = 9;
    assert(buffer.data[27] == 7 && manager.UnlockVB(&buffer) && buffer.data[27] == 9);
    for (unsigned mode : {D3DLOCK_NOOVERWRITE, D3DLOCK_DISCARD})
    {
        buffer.data[27] = 4;
        assert(manager.LockVB(&buffer, 8, 20, mode) == ptr && ptr[19] == 9);
        buffer.failUnlock = true;
        assert(!manager.UnlockVB(&buffer) && buffer.data[27] == 9);
        buffer.failUnlock = false;
    }
}

static void Pack(TestBuffer& buffer, TestDevice& device, NiDX9Renderer& renderer)
{
    NiSkinPartition::Partition part{};
    part.m_usVertices = 2;
    NiGeometryBufferData data;
    data.SetStreamCount(1);
    unsigned& stride = data.m_puiVertexStrides[0];
    part.m_pkBuffData = &data;
    NiVBChip view;
    view.m_pkVB = &buffer;
    view.m_uiOffset = 16;
    view.m_uiSize = 32;
    auto* chip = &view;
    auto* decl = NiDX9ShaderDeclaration::Create(&renderer, 2, 1);
    assert(decl->SetEntry(0, 0, S::SHADERPARAM_NI_POSITION, S::SPTYPE_FLOAT3, 0));
    assert(decl->SetEntry(1, 5, S::SHADERPARAM_NI_COLOR, S::SPTYPE_UBYTECOLOR, 0));
    decl->SetSoftwareVertexProcessing(true);
    assert(decl->CreateVertexBufferChip(nullptr, nullptr, &part, 5, chip, 0, nullptr, true, 19) == chip);
    assert(buffer.offset == 16 && buffer.size == 32 && buffer.flags == 0);
    assert(conversions == 2 && stride == 16 && data.m_bIsInitialized && device.result.refs == 2);
    assert(buffer.data[16] == 1 && buffer.data[28] == 5 && buffer.data[32] == 1 && buffer.data[44] == 5);
    char destination[32]{};
    const auto locks = buffer.locks;
    assert(decl->CreateVertexBufferChip(nullptr, nullptr, &part, 4, chip, 0, destination, true, 19) == chip);
    assert(conversions == 3 && destination[0] == 0 && destination[12] == 5 && buffer.locks == locks);
    buffer.failLock = true;
    assert(!decl->CreateVertexBufferChip(nullptr, nullptr, &part, 1, chip, 0, nullptr, true, 19));
    assert(conversions == 3);
    buffer.failLock = false;
    buffer.failUnlock = true;
    assert(!decl->CreateVertexBufferChip(nullptr, nullptr, &part, 1, chip, 0, nullptr, true, 19));
    assert(conversions == 4);
    NiUnsharedGeometryGroup group;
    group.m_pkD3DDevice = &device;
    group.m_uiRefCount = 1;
    data.m_uiGroupIndex = 0x102;
    data.m_uiVertexDataSize = 2;
    data.m_pkOwnerGroup = &group;
    NiVBChip*& stored = data.m_ppkVertexBuffers[0];
    const int before = blocks;
    pending = 0;
    assert(!NiDX9VertexBufferManager_AllocateBufferSpace(&data, 0));
    pending = -1;
    assert(!stored && !device.vb.refs && before == blocks);
    assert(device.fvf == 0x102);
    assert(decl->CreateVertexBufferChip(nullptr, nullptr, &part, 1, nullptr, 0, nullptr, true, 19));
    assert(conversions == 6 && device.vb.refs == 1 && stored && stored->m_pkVB == &device.vb);
    // Binding a programmable declaration clears the legacy fixed vertex format.
    assert(device.bytes == 32 && device.usage == 0x18 && !device.fvf && device.pool == D3DPOOL_MANAGED);
    assert(device.vb.data[0] == 1 && device.vb.data[12] == 5 && device.vb.data[28] == 5);
    device.fail = true;
    assert(!NiDX9VertexBufferManager_AllocateBufferSpace(&data, 0));
    device.fail = false;
    assert(!stored && !device.vb.refs && before == blocks);
    DAT_0126f0d0 = true;
    data.m_bIsInitialized = false;
    assert(NiDX9VertexBufferManager_AllocateBufferSpace(&data, 0));
    assert(device.usage == D3DUSAGE_WRITEONLY && device.pool == D3DPOOL_DEFAULT);
    assert(!NiDX9VertexBufferManager_AllocateBufferSpace(&data, 1) && stored);
    data.m_uiPrimitiveCount = 6;
    group.RemoveObject(&data);
    assert(!group.m_uiRefCount && !stored && !device.vb.refs && before == blocks);
    assert(!data.m_pkOwnerGroup && !data.m_uiPrimitiveCount);
    delete decl;
    assert(device.result.refs == 1);
    SetVertexDeclaration(&data, 0, nullptr);
    assert(!device.result.refs);
}

static void SharedChips(TestDevice& device)
{
    NiGeometryBufferData data;
    NiVBChip chip;
    data.SetStreamCount(1);
    NiVBChip*& slot = data.m_ppkVertexBuffers[0];
    slot = &chip;
    const unsigned refs = device.refs;
    auto* set = CreateBufferSetData(64, &device, 0x104, 2);
    assert(set && set->index == 2 && device.refs == refs + 1);
    unsigned start, flags;
    chip.m_pkDynamicSet = set;
    chip.m_pkVB = set->AllocateStream(32, &start, &flags, false, false);
    assert(chip.m_pkVB && start == 0 && flags == D3DLOCK_DISCARD && device.vb.refs == 1);
    assert(device.bytes == 64 && device.fvf == 0x104 && device.usage == 0x208);
    NiDynamicGeometryGroup dynamicGroup;
    dynamicGroup.ReleaseChip(&data, 0);
    assert(!slot && !chip.m_pkVB && device.vb.refs == 1);
    assert(set->AllocateStream(32, &start, &flags, false, false));
    assert(start == 32 && flags == D3DLOCK_NOOVERWRITE);
    assert(set->AllocateStream(16, &start, &flags, false, false));
    assert(start == 0 && flags == D3DLOCK_DISCARD);
    assert(set->AllocateStream(16, &start, &flags, true, false));
    assert(start == 0 && flags == D3DLOCK_DISCARD);
    assert(set->AllocateStream(65, &start, &flags, false, true));
    assert(start == 0 && flags == D3DLOCK_DISCARD && device.bytes == 96 && device.usage == 0x218);
    delete set;
    assert(device.refs == refs && !device.vb.refs);

    // Static ownership is observed through the narrow FreeChip declaration.
    NiVBSet pool;
    NiVBBlock block{};
    block.m_pBuffer = &pool;
    block.m_uiIndex = 7;
    chip.m_uiIndex = 9;
    chip.m_pkBlock = &block;
    chip.m_pkVB = &device.vb;
    slot = &chip;
    NiStaticGeometryGroup staticGroup;
    staticGroup.ReleaseChip(&data, 0);
    staticGroup.ReleaseChip(&data, 0);
    assert(freeChips == 1 && !slot);
}

// Fail a pool allocation before any links or counts are changed. Normal
// inserts and every node return go through BSCore's actual pointer pool.
class FailChipMap final : public NiTPointerMap<unsigned, NiVBChip*>
{
public:
    bool fail = false;
    EntryType* NewItem() override
    {
        if (fail)
            throw std::bad_alloc();
        return NiTPointerMap::NewItem();
    }
};

static void ChipMap()
{
    NiVBChip one, two;
    FailChipMap map;
    assert(map.m_uiHashSize == 37 && !map.m_kItemCount.m_uiCount);
    for (unsigned i = 0; i < map.m_uiHashSize; ++i)
        assert(!map.m_ppkHashTable[i]);
    map.SetAt(4, &one);
    auto* node = map.m_ppkHashTable[4];
    map.fail = true;
    try { map.SetAt(41, &two); assert(false); }
    catch (const std::bad_alloc&) {}
    assert(map.m_ppkHashTable[4] == node && node->m_val == &one && map.m_kItemCount.m_uiCount == 1);
    map.SetAt(4, &two);
    assert(map.m_ppkHashTable[4] == node && node->m_val == &two && map.m_kItemCount.m_uiCount == 1);
    map.fail = false;
    map.SetAt(41, &one);
    map.SetAt(78, &two);
    assert(map.m_kItemCount.m_uiCount == 3 && !map.RemoveAt(115));
    auto* returned = map.m_ppkHashTable[4]->m_pkNext;
    assert(map.RemoveAt(41) && !map.RemoveAt(41) && map.m_kItemCount.m_uiCount == 2);
    NiVBChip* found = &one;
    assert(!map.GetAt(41, found) && found == &one);
    assert(map.GetAt(4, found) && found == &two);
    map.SetAt(115, nullptr);
    assert(map.m_ppkHashTable[4] == returned && map.GetAt(115, found) && !found);
    assert(map.RemoveAt(4) && map.RemoveAt(115));
    assert(map.GetAt(78, found) && found == &two);
    map.RemoveAll();
    map.RemoveAll();
    assert(!map.m_kItemCount.m_uiCount && !map.GetFirstPos());
}

static void DynamicGroup(TestDevice& device)
{
    const int before = blocks;
    const auto refs = device.refs;
    for (int i = 0; i != 3; ++i)
    {
        pending = i;
        assert(!NiDynamicGeometryGroup_Create() && !DAT_0126fa38 && blocks == before);
    }
    pending = -1;
    auto* group = static_cast<NiDynamicGeometryGroup*>(NiDynamicGeometryGroup_Create());
    assert(group && group == NiDynamicGeometryGroup_Create() && blocks == before + 3);
    assert(group->m_kSets.m_uiHashSize == 37 && group->m_kChips.m_uiHashSize == 37);
    group->m_pkD3DDevice = &device;
    NiGeometryBufferData data;
    data.SetStreamCount(1);
    data.m_puiVertexStrides[0] = 16;
    data.m_uiVertexDataSize = 2;
    data.m_uiGroupIndex = 0;
    data.m_bIsInitialized = false;
    data.m_pkOwnerGroup = group;
    for (int i = 0; i != 2; ++i)
    {
        pending = i;
        try { group->CreateChip(&data, 0); assert(false); }
        catch (const std::bad_alloc&) {}
        assert(group->m_kSets.m_kItemCount.m_uiCount == unsigned(i));
        assert(!group->m_kChips.m_kItemCount.m_uiCount);
    }
    pending = -1;
    assert(NiDX9VertexBufferManager_AllocateBufferSpace(&data, 0));
    auto* first = data.m_ppkVertexBuffers[0];
    NiVBChip* lookedUp = nullptr;
    assert(group->m_kChips.GetAt(0x80000010u, lookedUp) && lookedUp == first);
    assert(first->m_uiLockFlags == D3DLOCK_NOOVERWRITE && first->m_uiOffset == 32);
    assert(NiDX9VertexBufferManager_AllocateBufferSpace(&data, 0));
    assert(data.m_ppkVertexBuffers[0] == first && first->m_uiOffset == 64 && first->m_uiSize == 32);
    assert(data.m_uiBufferSize == 4 && device.vb.refs == 1);
    group->ReleaseChip(&data, 0);
    assert(!data.m_ppkVertexBuffers[0]);
    data.m_pkOwnerGroup = nullptr;
    delete group;
    assert(!DAT_0126fa38 && blocks == before + 2 && device.refs == refs && !device.vb.refs);

    // Only the first stream array grew before the second allocation failed.
    // Retrying must grow the chips too, without duplicating or losing either.
    group = static_cast<NiDynamicGeometryGroup*>(NiDynamicGeometryGroup_Create());
    group->m_pkD3DDevice = &device;
    data.SetStreamCount(2);
    data.m_puiVertexStrides[1] = 4;
    auto** slots = data.m_ppkVertexBuffers;
    data.m_pkOwnerGroup = group;
    pending = 1;
    try { group->CreateChip(&data, 0); assert(false); }
    catch (const std::bad_alloc&) {}
    pending = -1;
    assert(group->m_kMultiStreamSets.m_usMaxSize == 2 && !group->m_kMultiStreamChips.m_usMaxSize);
    assert(!group->m_kMultiStreamSets.m_usESize && !group->m_uiNextIndex);
    assert(NiDX9VertexBufferManager_AllocateBufferSpace(&data, 0));
    assert(group->m_kMultiStreamChips.m_usMaxSize == 2 && group->m_uiNextIndex == 1);
    auto& chips = group->m_kMultiStreamChips;
    assert(chips.GetAt(0) == slots[0] && !chips.GetAt(1) && chips.m_usESize == 1);
    auto* original = chips.GetBase();
    pending = 0;
    try { chips.SetSize(3); assert(false); }
    catch (const std::bad_alloc&) {}
    pending = -1;
    assert(chips.GetBase() == original && chips.GetAt(0) == slots[0] && chips.m_usMaxSize == 2);
    group->ReleaseChip(&data, 0);
    assert(!slots[0] && !slots[1]);
    data.m_pkOwnerGroup = nullptr;
    delete group;
    assert(!DAT_0126fa38 && blocks == before + 2 && device.refs == refs && !device.vb.refs);
}

int main()
{
    TestDevice device;
    TestBuffer buffer;
    const int before = blocks;
    {
        NiDX9VertexBufferManager manager(device);
        assert(manager.GetFrameID() == 0);
        manager.EndFrame();
        assert(manager.GetFrameID() == 1);
        manager.DestroyDefaultBuffers();
        assert(manager.GetFrameID() == 1);
        NiDX9Renderer renderer(device, manager);
        Declaration(device, renderer);
        GeometryLifetime();
        Upload(buffer, manager);
        Pack(buffer, device, renderer);
        SharedChips(device);
        ChipMap();
        DynamicGroup(device);
    }
    assert(blocks == before && device.refs == 1);
    std::puts("Win32 DX9 declarations: lifetime, geometry stream/COM release order, layout, vertex packing, chip reuse, map removal and allocation retries passed.");
}
