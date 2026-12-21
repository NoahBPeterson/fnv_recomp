// Rebuild the cache records and two typed static maps from their actual units.
// Record scene detachment, bound publication and reference releases.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Run with active Win32 checks
#endif
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cmath>
#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "fnv_native_viewer_strings.inl"
#include "NiViewerStrings.h"
#include "NiGeometryRTTI.h"
#include "NiPoint3.h"
#include "fnv_native_nirtti.inl"
#include "src/bsshader/tallgrassshaderproperty_decls.h"
#include "src/bsshader/tallgrassgroup.h"
#include "fnv_native_nirefobject.inl"
#include "fnv_native_pointer_pool.inl"

static unsigned calls[32], callCount;
namespace FnvStartup
{
extern const NiRTTI NiObjectNETRTTI, NiAVObjectRTTI;
}
class NiObject : public NiRefObject
{
public:
    static const NiRTTI ms_RTTI;
    virtual const NiRTTI* GetRTTI() const { return &ms_RTTI; }
};
class NiAVObject : public NiObject
{
public:
    class NiNode* m_pkParent = nullptr;
    const NiRTTI* GetRTTI() const override { return &FnvStartup::NiAVObjectRTTI; }
    unsigned baseViewerCalls = 0;
    virtual void GetViewerStrings(NiViewerStringsArray* strings)
    {
        assert(!strings->m_usSize);
        ++baseViewerCalls;
    }
};
class NiRenderer;
class NiGeometryData : public NiObject {};
class NiSkinPartition : public NiObject { public: unsigned m_uiPartitions = 0; };
class NiSkinInstance : public NiObject { public: NiPointer<NiObject> m_pkSkinMeshPartition; };
class NiShader : public NiRefObject
{
public:
    virtual const NiRTTI* GetRTTI() const
    {
        static const NiRTTI type("RecordingShader", nullptr);
        return &type;
    }
};
class NiGeometry : public NiAVObject
{
public:
    NiPointer<NiGeometryData> m_spModelData;
    NiPointer<NiSkinInstance> m_spSkinInstance;
    NiShader* m_spShader = nullptr;
    const NiRTTI* GetRTTI() const override;
    void GetViewerStrings(NiViewerStringsArray*) override;
};
class NiTriBasedGeom : public NiGeometry
{
public:
    const NiRTTI* GetRTTI() const override;
    void GetViewerStrings(NiViewerStringsArray*) override;
};
class NiTriShape : public NiTriBasedGeom
{
public:
    const NiRTTI* GetRTTI() const override;
    void GetViewerStrings(NiViewerStringsArray*) override;
};
class NiTriStrips : public NiTriBasedGeom
{
public:
    const NiRTTI* GetRTTI() const override;
    void GetViewerStrings(NiViewerStringsArray*) override;
};
class NiNode : public NiAVObject
{
public:
    NiAVObject* expected = nullptr;
    unsigned id = 0;
    virtual void RemoveObject(NiAVObject* obj)
    {
        assert(obj == expected);
        calls[callCount++] = id;
    }
};
class BSMultiBoundShape : public NiObject {};
class BSMultiBoundAABB : public BSMultiBoundShape
{
public:
    NiPoint3 Center, HalfExtents;
    unsigned updates = 0;
    virtual void SetGridPosition(const NiPoint3& center) { ++updates; Center = center; }
};
class BSMultiBound : public NiObject { public: NiPointer<BSMultiBoundShape> spShape; };
class BSMultiBoundNode : public NiNode { public: NiPointer<BSMultiBound> spMultiBound; };
class Reference : public NiRefObject
{
public:
    explicit Reference(unsigned id) : id(id) {}
    ~Reference() override { calls[callCount++] = id; }
private:
    unsigned id;
};

#include "grass_cache_bodies.inl"

class GroupProperty : public NiAVObject
{
public:
    ~GroupProperty() override { calls[callCount++] = 3; }
};

static void PopulateGrass(const GrassGeometry& item, NiNode& parent)
{
    GrassCacheBase* grass = TallGrassShaderProperty::GetCacheDataMap();
    GrassRecord* first = new GrassRecord;
    assert(first->params.first == 0 && first->params.x == 0 && first->params.scale == 1.0f);
    assert(first->groups.m_pkHead == nullptr && first->groups.m_kItemCount.m_uiCount == 0);
    assert(first->chunks.m_uiHashSize == 101 && !first->chunks.GetCount());
    first->chunks.SetAt(&parent, &parent);
    first->chunks.SetAt(&parent, &parent);
    void* chunk = nullptr;
    assert(first->chunks.GetAt(&parent, chunk) && chunk == &parent && first->chunks.GetCount() == 1);
    first->geometry = item;

    auto* group = new FUN_00bd8f90{};
    auto* node = new NiNode;
    node->expected = new NiAVObject;
    node->id = 1;
    node->m_pkParent = &parent;
    parent.expected = node;
    parent.id = 2;
    group->m_pReferencedObject = node->expected;
    group->m_spNode = node;
    group->geometry = item;
    group->m_spUnk0C = new GroupProperty;
    group->capacity = 3;
    group->count = 2;
    group->m_pUnk14 = MemoryManager::Instance().Allocate(48);
    group->m_pUnk18 = MemoryManager::Instance().Allocate(12);
    std::memset(group->m_pUnk14, 0xaa, 48);
    std::memset(group->m_pUnk18, 0xbb, 12);
    first->groups.AddTail(group);
    first->groups.AddTail(nullptr);
    assert(first->groups.m_pkTail->m_pkPrev == first->groups.m_pkHead);
    assert(first->groups.m_kItemCount.m_uiCount == 2);
    grass->SetAt(3, first);
    grass->SetAt(40, nullptr);
    grass->SetAt(36, new GrassRecord);
    assert(grass->GetCount() == 3);
    DAT_011f9ef4 = 1;
    DAT_011f9ef8 = 7;
}

static void CheckCaches()
{
    using Grass = TallGrassShaderProperty;
    auto* cached = Grass::GetGeometryCacheMap();
    auto* grass = Grass::GetCacheDataMap();
    assert(cached->m_uiHashSize == 37 && !cached->GetCount());
    assert(grass->m_uiHashSize == 37 && !grass->GetCount());
    assert(cached->IsKeysEqual("A", "a"));
    assert(cached->KeyToHashIndex("A") == 65u % 37);
    assert(cached->KeyToHashIndex("f") == cached->KeyToHashIndex("A"));
    assert(cached->KeyToHashIndex("\xff") == UINT_MAX % 37);
    callCount = 0;
    NiNode parent;
    GrassGeometry item = new Grass::GeometryCacheEntry{};
    GrassGeometry retained = new Grass::GeometryCacheEntry{};
    item->geometry = new Reference(4);
    item->field14 = new Reference(5);
    item->field1c = new Reference(6);
    item->field18 = new Reference(7);
    item->field20 = new Reference(8);
    item->data = MemoryManager::Instance().Allocate(96);
    retained->owned = true;
    retained->geometry = new NiRefObject;
    retained->data = MemoryManager::Instance().Allocate(96);
    const auto* ownedData = retained->data;
    char key[] = "A";
    cached->SetAt(key, retained);
    key[0] = 'z';
    GrassGeometry result;
    assert(cached->GetAt("A", result) && result == retained);
    result = nullptr;
    cached->SetAt("A", item);
    cached->SetAt("f", retained);
    cached->SetAt("later", nullptr);
    assert(cached->GetCount() == 3 && retained->m_uiRefCount == 2);
    PopulateGrass(item, parent);
    assert(item->m_uiRefCount == 4);
    Grass::ClearCaches();
    assert(!cached->GetCount() && !grass->GetCount());
    assert(!cached->GetFirstPos() && !grass->GetFirstPos());
    assert(item->m_uiRefCount == 1 && retained->m_uiRefCount == 1);
    assert(!DAT_011f9ef4 && !DAT_011f9ef8 && !item->geometry && !item->data);
    assert(retained->geometry && retained->data == ownedData);
    assert(callCount == 8);
    for (unsigned i = 0; i < 8; ++i)
        assert(calls[i] == i + 1);
    Grass::ClearCaches();
    assert(callCount == 8);
    MemoryManager::Instance().Deallocate(retained->data);
    retained->data = nullptr;
}

static void CheckPoint(const NiPoint3& point, float x, float y, float z)
{
    assert(point.x == x && point.y == y && point.z == z);
}

template<class Mesh>
class RecordingGrass final : public Mesh
{
public:
    explicit RecordingGrass(const NiRTTI* type) : type(type) {}
    const NiRTTI* GetRTTI() const override { return type; }
    void RenderInstances(NiRenderer*) override { assert(false); }
    void RenderInstancesWithRenderer(NiRenderer*) override { assert(false); }
    void SetInstanceBound(GrassSphere sphere) override
    {
        assert(!awaitingCount);
        published = sphere;
        awaitingCount = true;
    }
    void SetInstanceCount(unsigned short value) override
    {
        assert(awaitingCount);
        awaitingCount = false;
        count = value;
        ++updates;
    }
    const NiRTTI* type;
    GrassSphere published{};
    unsigned updates = 0;
    unsigned short count = 0;
    bool awaitingCount = false;
};

template<class Mesh>
static void CheckGroupBound(const NiRTTI* type)
{
    // Descendants of both grass classes must also match the PC RTTI walk.
    const NiRTTI child("recording", type);
    auto* mesh = new RecordingGrass<Mesh>(&child);
    auto* box = new BSMultiBoundAABB;
    auto* node = new BSMultiBoundNode;
    node->expected = mesh;
    node->spMultiBound = new BSMultiBound;
    node->spMultiBound->spShape = box;
    callCount = 0;
    FUN_00bd8f90 group{};
    group.m_spNode = node;
    group.m_pReferencedObject = mesh;
    group.UpdateGroupBound();
    assert(!mesh->updates && !box->updates); // no cache entry
    group.geometry = new TallGrassShaderProperty::GeometryCacheEntry{};
    group.geometry->radiusAdjustment = 1.5f;
    group.capacity = 2;
    group.m_pUnk14 = MemoryManager::Instance().Allocate(32);
    group.m_pUnk18 = MemoryManager::Instance().Allocate(2 * sizeof(void*));
    float positions[][4] = {{2, -3, 7, 999}, {8, 5, 7, -900}};
    assert(!group.PushEntry(nullptr, node) && !group.count);
    assert(group.PushEntry(positions[0], node));
    assert(group.PushEntry(positions[1], box));
    assert(!group.PushEntry(positions[0], mesh) && group.count == 2);
    auto** chunks = static_cast<void**>(group.m_pUnk18);
    assert(chunks[0] == node && chunks[1] == box);
    assert(!std::memcmp(group.m_pUnk14, positions, sizeof(positions)));
    group.UpdateGroupBound();
    assert(mesh->updates == 1 && !mesh->awaitingCount && mesh->count == 2);
    CheckPoint(mesh->published.center, 5, 1, 7);
    assert(mesh->published.radius == 6.5f);
    assert(box->updates == 1);
    CheckPoint(box->Center, 5, 1, 7);
    CheckPoint(box->HalfExtents, 3, 4, 0);

    // An ordinary non-grass mesh gets no grass-only virtual calls. Its
    // multibound box still receives the updated center and half-extents.
    mesh->type = type->m_pkBaseRTTI;
    group.UpdateGroupBound();
    assert(mesh->updates == 1 && box->updates == 2);
    mesh->type = type;
    DAT_011f9ef8 = 7;
    group.Reset();
    assert(DAT_011f9ef8 == 5 && !group.count && !chunks[0] && !chunks[1]);
    const float empty[2][4] = {{0, 0, -10, 0}, {0, 0, -10, 0}};
    assert(!std::memcmp(group.m_pUnk14, empty, sizeof(empty)));
    assert(mesh->updates == 2 && !mesh->count && box->updates == 3);
    CheckPoint(box->Center, 0, 0, 0);
    CheckPoint(box->HalfExtents, 0, 0, 0);
    CheckPoint(mesh->published.center, 0, 0, 0);
    assert(mesh->published.radius == 1.5f);

    // The other caller has a different count field and ignores this sentinel.
    S_00bd6150_Foo distant{};
    BoundDataBlock bounds{};
    bounds.radius = 1.75f;
    float distantPositions[] = {-5, 2, 1, 99, 1000, 500, -2147483648.0f, 1, 1, 10, 1, 33};
    distant.geometry = mesh;
    distant.bounds = &bounds;
    distant.m_uiItemCount = 3;
    distant.m_kFloatData = distantPositions;
    distant.DistantLODGroup_UpdateGroupBound();
    assert(mesh->updates == 3 && mesh->count == 3 && !mesh->awaitingCount);
    CheckPoint(mesh->published.center, -2, 6, 1);
    assert(mesh->published.radius == 6.75f && box->updates == 3);
}

static void CheckMeshViewer(NiGeometry& mesh, const char* title)
{
    NiShader shader;
    for (unsigned flags = 0; flags < 6; ++flags)
    {
        // All shader-present combinations: no skin, skin without a partition, both.
        mesh.m_spShader = flags & 1 ? &shader : nullptr;
        mesh.m_spSkinInstance = flags >= 2 ? new NiSkinInstance : nullptr;
        if (flags >= 4)
        {
            auto* partition = new NiSkinPartition;
            partition->m_uiPartitions = 171;
            mesh.m_spSkinInstance->m_pkSkinMeshPartition = partition;
        }
        NiViewerStringsArray lines(0, 2);
        mesh.GetViewerStrings(&lines);
        assert(mesh.baseViewerCalls == flags + 1);
        unsigned i = 0;
        auto check = [&](const char* expected) {
            assert(i < lines.m_usSize && lines.m_pBase[i]);
            assert(!std::strcmp(lines.m_pBase[i], expected));
            _NiFree_00aa10f0(const_cast<char*>(lines.m_pBase[i++]));
        };
        check("--- NiGeometry ---");
        check("GeomData = 00000000");
        if (flags & 1)
            check("shader = RecordingShader");
        if (flags >= 4)
            check("skin partitions = 171");
        check("--- NiTriBasedGeom ---");
        check(title);
        assert(lines.m_usSize == i && lines.m_usESize == i);
    }
    mesh.m_spShader = nullptr;
    mesh.m_spSkinInstance = nullptr;
}

static void CheckGrassTypes()
{
    NiTriShape shape;
    NiTriStrips strips;
    const auto* shapeType = &NiGeometryTypes::TallGrassTriShape;
    const auto* stripsType = &NiGeometryTypes::TallGrassTriStrips;
    assert(!std::strcmp(shapeType->m_pcName, "TallGrassTriShape"));
    assert(!std::strcmp(stripsType->m_pcName, "TallGrassTriStrips"));
    assert(shapeType->m_pkBaseRTTI == shape.GetRTTI());
    assert(stripsType->m_pkBaseRTTI == strips.GetRTTI());
    const auto* triangles = shape.NiTriBasedGeom::GetRTTI();
    assert(shape.GetRTTI()->m_pkBaseRTTI == triangles && strips.GetRTTI()->m_pkBaseRTTI == triangles);
    assert(triangles->m_pkBaseRTTI == shape.NiGeometry::GetRTTI());
    assert(triangles->m_pkBaseRTTI->m_pkBaseRTTI == &FnvStartup::NiAVObjectRTTI);
    CheckMeshViewer(shape, "--- NiTriShape ---");
    CheckMeshViewer(strips, "--- NiTriStrips ---");
    CheckGroupBound<TallGrassTriShape>(shapeType);
    CheckGroupBound<TallGrassTriStrips>(stripsType);
}

int main()
{
    assert(FnvMemory::Initialize());
    assert(!TallGrassShaderProperty::GetCacheIdentifier());
    DAT_011f9ef4 = 9;
    DAT_011f9ef8 = 11;
    TallGrassShaderProperty::ClearCaches();
    assert(!DAT_011f9ef4 && !DAT_011f9ef8);
    const auto baseline = NiRefObject::ms_lObjectCount;
    for (int cycle = 0; cycle < 3; ++cycle)
    {
        CheckCaches();
        CheckGrassTypes();
        assert(NiRefObject::ms_lObjectCount == baseline);
    }
    std::puts("PASS: Win32 TallGrass caches: 3 cycles, collisions, copied keys, ownership, detach and release order.");
    std::puts("PASS: Win32 grass RTTI, insertion, shape/strip bounds, reset, non-grass and distant LOD.");
    std::puts("PASS: Win32 shape/strip viewer output with optional shader and skin partition fields.");
}
