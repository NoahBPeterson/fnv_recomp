// Test controller loading, linking and UV updates on native scene objects. No renderer or file I/O.
#ifdef NDEBUG
#error The UV controller checks require assertions
#endif
#include <cassert>
#include <cfloat>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <new>

#define FNV64_NIPOINTER_INLINE_BODIES
#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "NiStream.h"
#include "ni_target_fixture.inl"
#include "NiGeometryRTTI.h"
#include "NiRTTI.h"
#include "NiUVController.h"
#include "NiUpdateData.h"
#include "NiGeometry.h"
#include "NiTriShapeData.h"
#include "NiPoint2.h"
#include "NiFloatKey.h"
#include "fnv_native_allocator.h"
#include "fnv_animation_keys.h"
#include "fnv_native_binary_stream.inl"
#include "archive_nif_test_stream.inl"
#include "MemoryManager.h"
#include "NiBSBoneLODController.h"
#include "NiBoneLODController.h"
#include "NiTriBasedGeom.h"
#include "NiSkinInstance.h"
#include "NiSkinData.h"
#include "NiStringExtraData.h"
#include "NiNode.h"
#include "fnv_native_nistream.h"
#include "fnv_native_stream_bytes.h"
#include "NiViewerStrings.h"
#include "NiTPrimitiveArray.h"
#include "MemoryManagerGlobals.h"
#include "fnv_native_pointer_pool.inl"
#include "NiTMapIteration.inl"
#include "NiBoneLODMap.inl"
#include "ni_clone_maps_smoke.inl"
extern NiRTTI DAT_011f49e4;
#include "uv_controller_bodies.inl"

static_assert(sizeof(NiTimeController) == 0x34);
static_assert(sizeof(NiBSBoneLODController) == 0x4c && offsetof(NiBSBoneLODController, m_iLOD) == 0x34);
static_assert(offsetof(NiBSBoneLODController, m_kBoneArray) == 0x3c);
static_assert(offsetof(NiBSBoneLODController::SubObj, high) == 10);
static_assert(sizeof(LinkSet) == 12 && offsetof(LinkSet, capacity) == 4 && offsetof(LinkSet, count) == 8);
static_assert(offsetof(NiTimeController, m_pkTarget) == 0x2c && offsetof(NiTimeController, m_spNext) == 0x30);
static_assert(sizeof(NiUVController) == 0x50 && sizeof(NiUVData) == 0x4c);
static_assert(offsetof(NiUVController, m_uiLastUOffsetIdx) == 0x34);
static_assert(offsetof(NiUVController, m_uiLastUTilingIdx) == 0x38);
static_assert(offsetof(NiUVController, m_uiLastVOffsetIdx) == 0x3c);
static_assert(offsetof(NiUVController, m_uiLastVTilingIdx) == 0x40);
static_assert(offsetof(NiUVController, m_usTextureSet) == 0x44);
static_assert(offsetof(NiUVController, m_spUVData) == 0x48);
static_assert(offsetof(NiUVController, m_bChanged) == 0x4c);
static_assert(offsetof(NiUVData, m_fLastUOffset) == 0x38);
static_assert(offsetof(NiUVData, m_ucUOffsetSize) == 0x48);

#define UNTESTED(method) method { std::abort(); }
UNTESTED(NiFile* NiFile::GetFile(const char*, OpenMode, unsigned))
UNTESTED(void NiTimeController::Update(NiUpdateData&))
UNTESTED(float NiTimeController::ComputeScaledTime(float))
UNTESTED(void NiTimeController::GetViewerStrings(NiViewerStringsArray*))
#undef UNTESTED

namespace {
using Key = NiAnimationKey;
using Getter = const unsigned char* (NiUVController::*)(unsigned&, Key::KeyType&, unsigned char&) const;
constexpr Getter getters[] = {
    &NiUVController::GetUOffsetKeys, &NiUVController::GetVOffsetKeys,
    &NiUVController::GetUTilingKeys, &NiUVController::GetVTilingKeys,
};

void checkGetter(const NiUVController& controller, Getter getter, const unsigned char* expected,
                 unsigned n, Key::KeyType mode, unsigned width)
{
    unsigned count = 0xbeef;
    auto type = Key::NUMKEYTYPES;
    unsigned char stride = 0xff;
    assert((controller.*getter)(count, type, stride) == expected);
    assert(count == n && type == mode && stride == width);
}

// Let the registered float-key implementation allocate its own concrete records.
// Only the common time/value prefix is authored here; tangents start at zero.
struct Sample { float time, value; };
unsigned char* track(Key::KeyType type, std::initializer_list<Sample> samples)
{
    FnvKeys::RegisterTrack(type);
    const auto stride = FnvKeys::registry.sizes[type];
    assert(stride >= sizeof(Sample));
    auto allocate = FnvKeys::View<void* (*)(unsigned)>{FnvKeys::Allocate, 0}[type];
    auto* keys = static_cast<unsigned char*>(allocate(static_cast<unsigned>(samples.size())));
    unsigned i = 0;
    for (const auto& sample : samples)
        std::memcpy(keys + i++ * stride, &sample, sizeof(sample));
    return keys;
}

void setupTracks(NiUVController& controller, NiUVData& data)
{
    data.m_uiNumUOffsetKeys = 3;
    data.m_eUOffsetType = Key::LINKEY;
    data.m_pkUOffsetKeys = track(Key::LINKEY, {{0, 0}, {4, 0.5f}, {6, 0.875f}});
    data.m_ucUOffsetSize = FnvKeys::registry.sizes[Key::LINKEY];

    data.m_uiNumVOffsetKeys = 4;
    data.m_eVOffsetType = Key::BEZKEY;
    data.m_pkVOffsetKeys = track(Key::BEZKEY, {{0, 0}, {1, -0.25f}, {4, -0.25f}, {6, 0.5f}});
    data.m_ucVOffsetSize = FnvKeys::registry.sizes[Key::BEZKEY];

    data.m_uiNumUTilingKeys = 5;
    data.m_eUTilingType = Key::TCBKEY;
    data.m_pkUTilingKeys = track(Key::TCBKEY, {{0, 1}, {1, 2}, {2, 2}, {4, 2}, {6, 4}});
    data.m_ucUTilingSize = FnvKeys::registry.sizes[Key::TCBKEY];

    data.m_uiNumVTilingKeys = 6;
    data.m_eVTilingType = Key::STEPKEY;
    data.m_pkVTilingKeys = track(Key::STEPKEY, {{0, 1}, {1, 1}, {2, 1}, {3, 0.5f}, {4, 1}, {6, 2}});
    data.m_ucVTilingSize = FnvKeys::registry.sizes[Key::STEPKEY];

    checkGetter(controller, getters[0], data.m_pkUOffsetKeys, 3, Key::LINKEY, 8);
    checkGetter(controller, getters[1], data.m_pkVOffsetKeys, 4, Key::BEZKEY, 16);
    checkGetter(controller, getters[2], data.m_pkUTilingKeys, 5, Key::TCBKEY, 28);
    checkGetter(controller, getters[3], data.m_pkVTilingKeys, 6, Key::STEPKEY, 8);
}

struct ControllerInput final : NiBinaryStream
{
    unsigned char bytes[160]; // includes the skin-pair IDs and default geometry links
    unsigned size = 0;

    template<class T> void put(T value)
    {
        assert(size + sizeof(value) <= sizeof(bytes));
        std::memcpy(bytes + size, &value, sizeof(value));
        size += sizeof(value);
    }

    explicit ControllerInput(bool group)
    {
        if (group)
            put(0xffffffffu);
        put(1u);
        put<unsigned short>(0x01bd);
        put(2.5f);
        put(-0.5f);
        put(-3.0f);
        put(7.0f);
        put(0u);
        m_pfnRead = [](NiBinaryStream* io, void* dst, unsigned n, unsigned* width, unsigned count) {
            auto& input = *static_cast<ControllerInput*>(io);
            assert(count == 1 && width && *width == n && input.GetPosition() + n <= input.size);
            std::memcpy(dst, input.bytes + input.GetPosition(), n);
            return n;
        };
    }
};

void checkTimeLifetime()
{
    // Pre-fill so a zero-valued default must come from the constructor.
    alignas(NiTimeController) unsigned char storage[sizeof(NiTimeController)];
    std::memset(storage, 0xa5, sizeof(storage));
    static_assert(sizeof(ControllerFixture<>) == sizeof(NiTimeController));
    auto* controller = ::new (storage) ControllerFixture<>;
    assert(controller->m_uiObjectFlags == 0x4c);
    assert(controller->m_fFrequency == 1.f && controller->m_fPhase == 0.f);
    assert(controller->m_fLoKeyTime == FLT_MAX && controller->m_fHiKeyTime == -FLT_MAX);
    assert(controller->m_fStartTime == -FLT_MAX && controller->m_fLastTime == -FLT_MAX);
    assert(controller->m_fWeightedLastTime == 0.f && controller->m_fScaledTime == -FLT_MAX);
    assert(!controller->m_pkTarget && !controller->m_spNext);

    NiPointer<NiObjectNET> target(new NiObjectNET);
    NiPointer<NiTimeController> next(new ControllerFixture<>);
    next->SetTarget(target.m_pObject);
    assert(target->GetControllers() == next.m_pObject && next->GetRefCount() == 2);
    controller->m_pkTarget = target.m_pObject;
    controller->m_spNext = next;
    assert(target->GetRefCount() == 1 && next->GetRefCount() == 3);
    controller->~ControllerFixture();
    assert(target->GetRefCount() == 1 && next->GetRefCount() == 2);
    assert(target->GetControllers() == next.m_pObject && next->m_pkTarget == target.m_pObject);
    next->SetTarget(nullptr);
    assert(!target->GetControllers() && next->GetRefCount() == 1);
}

void checkTimeStream()
{
    constexpr unsigned short untouched = 0x55aa;
    constexpr struct {
        unsigned version;
        bool group;
        unsigned short flags, saved;
        bool makeMutable;
    } cases[] = {
        {0x05000005, false, 0x004d, 0x036d,    true},
        {0x05000006, true,  0x004d, 0x036d,    true},
        {0x0a000100, true,  0x004d, 0x036d,    true},
        {0x0a000101, true,  0x005d, 0x01bd,    true},
        {0x0a000102, true,  0x005d, 0x01bd,    true},
        {0x0a000103, true,  0x015d, untouched, true},
        {0x0a00010f, true,  0x015d, untouched, true},
        {0x0a000110, true,  0x015d, untouched, false},
        {0x0a01006c, true,  0x015d, untouched, false},
        {0x0a01006d, true,  0x017d, untouched, false},
        {0x0a010071, true,  0x017d, untouched, false},
        {0x0a010072, false, 0x017d, untouched, false},
    };
    for (const auto& item : cases) {
        NiPointer<NiGeometry> target(new NiGeometry);
        target->m_spModelData = new NiTriShapeData;
        auto& mesh = *target->m_spModelData;
        constexpr auto dirty = NiGeometryData::STATIC | 2;
        mesh.m_usDirtyFlags = dirty;
        NiPointer<NiUVController> oldNext(new NiUVController{}), next(new NiUVController{});
        NiPointer<NiUVController> controller(new NiUVController{});
        controller->m_spNext = oldNext.m_pObject;
        controller->m_pkTarget = nullptr;
        ControllerInput input(item.group);
        NiStream stream;
        stream.m_uiNifFileVersion = item.version;
        stream.m_usNiTimeControllerFlags = untouched;
        assert(stream.RegisterSaveObject(target.m_pObject));
        assert(stream.RegisterSaveObject(next.m_pObject));

        // Only the base record is present. Keep virtual geometry dispatch on the UV controller.
        stream.m_pkIstr = &input;
        controller->NiTimeController::LoadBinary(stream);
        stream.m_pkIstr = nullptr;
        assert(input.GetPosition() == input.size && stream.m_kObjects.m_uiSize == 2);
        assert(stream.m_uiLinkIndex == 0 && stream.m_kLinkIDs.m_uiUsed == 2);
        assert(stream.m_kLinkIDs.m_pBase[0] == 1 && stream.m_kLinkIDs.m_pBase[1] == 0);
        assert(controller->m_uiObjectFlags == item.flags && stream.m_usNiTimeControllerFlags == item.saved);
        assert(controller->m_fFrequency == 2.5f && controller->m_fPhase == -0.5f);
        assert(controller->m_fLoKeyTime == -3 && controller->m_fHiKeyTime == 7);
        assert(controller->GetNext() == oldNext.m_pObject && !controller->m_pkTarget);
        assert(oldNext->GetRefCount() == 2 && next->GetRefCount() == 2 && target->GetRefCount() == 2);
        assert(mesh.m_usDirtyFlags == dirty);

        controller->NiTimeController::LinkObject(stream);
        assert(stream.m_uiLinkIndex == 2 && controller->GetNext() == next.m_pObject);
        assert(oldNext->GetRefCount() == 1 && next->GetRefCount() == 3);
        assert(controller->m_pkTarget == target.m_pObject && target->GetRefCount() == 2);
        assert(!target->GetControllers() && controller->GetRefCount() == 1);
        assert(mesh.m_usDirtyFlags == (item.makeMutable ? 2 : dirty));
        controller = nullptr;
        assert(next->GetRefCount() == 2);
    }
}

void checkUVStream()
{
    NiPointer<NiGeometry> target(new NiGeometry);
    target->m_spModelData = new NiTriShapeData;
    NiPointer<NiUVController> next(new NiUVController{}), owner(new NiUVController{});
    NiPointer<NiUVData> old(new NiUVData{}), data(new NiUVData{});
    auto& uv = *owner;
    NiObject& dispatch = uv;
    uv.m_spUVData = old.m_pObject;
    uv.m_uiLastUOffsetIdx = 11;
    uv.m_uiLastUTilingIdx = 12;
    uv.m_uiLastVOffsetIdx = 13;
    uv.m_uiLastVTilingIdx = 14;
    uv.m_fScaledTime = 3.5f;
    uv.m_fLastTime = 8;
    uv.unk46 = 0x5aa5;
    uv.m_bChanged = true;
    NiStream stream;
    assert(stream.RegisterSaveObject(target.m_pObject));
    assert(stream.RegisterSaveObject(next.m_pObject));
    assert(stream.RegisterSaveObject(data.m_pObject));

    // Replace, relink unchanged, clear, leave null and reattach. The UV link is
    // present on both sides of the interpolator and base group format changes.
    constexpr struct {
        unsigned version;
        unsigned short texture;
        unsigned link;
    } cases[] = {
        {0x0a00010f, 0xffff, 2},
        {0x0a000110, 0,      2},
        {0x0a010067, 0x8000, 0xffffffffu},
        {0x0a010068, 0x1234, 0xffffffffu},
        {0x0a010071, 1,      2},
        {0x0a010072, 0xff00, 2},
    };
    unsigned index = 0;
    for (const auto& item : cases) {
        auto* previous = uv.m_spUVData.m_pObject;
        const auto refs = data->GetRefCount();
        auto& mesh = *target->m_spModelData;
        mesh.m_usDirtyFlags = NiGeometryData::STATIC | 2;
        ControllerInput input(item.version < 0x0a010072);
        input.put(item.texture);
        input.put(item.link);
        stream.m_uiNifFileVersion = item.version;
        stream.m_pkIstr = &input;
        dispatch.LoadBinary(stream);
        stream.m_pkIstr = nullptr;
        assert(input.GetPosition() == input.size && uv.m_usTextureSet == item.texture && uv.unk46 == 0x5aa5);
        assert(stream.m_uiLinkIndex == index && stream.m_kLinkIDs.m_uiUsed == index + 3);
        auto* ids = stream.m_kLinkIDs.m_pBase + index;
        assert(ids[0] == 1 && ids[1] == 0 && ids[2] == item.link);
        assert(uv.m_spUVData.m_pObject == previous && data->GetRefCount() == refs);
        assert(old->GetRefCount() == (index ? 1 : 2));

        dispatch.LinkObject(stream);
        index += 3;
        assert(stream.m_uiLinkIndex == index && uv.GetNext() == next.m_pObject && uv.m_pkTarget == target.m_pObject);
        assert(mesh.m_usDirtyFlags == (item.version < 0x0a000110 ? 2 : NiGeometryData::STATIC | 2));
        assert(uv.m_spUVData.m_pObject == (item.link == 2 ? data.m_pObject : nullptr));
        assert(data->GetRefCount() == (item.link == 2 ? 3 : 2) && old->GetRefCount() == 1);
        assert(uv.m_uiLastUOffsetIdx == 11 && uv.m_uiLastUTilingIdx == 12);
        assert(uv.m_uiLastVOffsetIdx == 13 && uv.m_uiLastVTilingIdx == 14);
        assert(uv.m_fLoKeyTime == -3 && uv.m_fHiKeyTime == 7);
        assert(uv.m_fScaledTime == 3.5f && uv.m_fLastTime == 8 && uv.m_bChanged);
    }
    owner = nullptr;
    assert(data->GetRefCount() == 2 && next->GetRefCount() == 2);
}

void checkUVRegistration()
{
    NiPointer<NiGeometry> target(new NiGeometry);
    NiPointer<NiUVController> head(new NiUVController{}), next(new NiUVController{}), tail(new NiUVController{});
    head->m_pkTarget = target.m_pObject;
    head->m_spNext = next.m_pObject;
    next->m_spNext = tail.m_pObject;
    head->m_spUVData = new NiUVData{};
    next->m_spUVData = new NiUVData{};
    assert(!tail->m_spUVData);
    NiObject& dispatch = *head;
    {
        NiStream stream;
        assert(dispatch.RegisterStreamables(stream));
        // The full next chain precedes each controller's UV data. The target is borrowed.
        NiObject* order[] = {head.m_pObject, next.m_pObject, tail.m_pObject,
                             next->m_spUVData.m_pObject, head->m_spUVData.m_pObject};
        assert(stream.m_kObjects.m_uiSize == 5);
        for (unsigned i = 0; i < 5; ++i)
            assert(stream.GetLoadedObject(i) == order[i] && stream.GetLinkIDFromObject(order[i]) == i);
        assert(stream.GetLinkIDFromObject(target.m_pObject) == 0xffffffffu && target->GetRefCount() == 1);
        assert(!dispatch.RegisterStreamables(stream) && !next->RegisterStreamables(stream));
        assert(stream.m_kObjects.m_uiSize == 5);
        assert(head->GetRefCount() == 2 && next->GetRefCount() == 3 && tail->GetRefCount() == 3);
        assert(head->m_spUVData->GetRefCount() == 2 && next->m_spUVData->GetRefCount() == 2);
    }
    assert(head->GetRefCount() == 1 && next->GetRefCount() == 2 && tail->GetRefCount() == 2);
    assert(head->m_spUVData->GetRefCount() == 1 && next->m_spUVData->GetRefCount() == 1);

    // A duplicate child does not make a new parent fail registration.
    NiStream shared;
    assert(tail->RegisterStreamables(shared) && shared.m_kObjects.m_uiSize == 1);
    assert(next->m_spUVData->RegisterStreamables(shared));
    assert(next->RegisterStreamables(shared) && shared.m_kObjects.m_uiSize == 3);
    assert(!next->RegisterStreamables(shared));
}

template<unsigned N> void checkSaved(NiObject& object, NiStream& stream, const unsigned char (&expected)[N])
{
    struct Output final : NiBinaryStream { unsigned char bytes[N]; } output;
    output.m_pfnWrite = [](NiBinaryStream* io, const void* src, unsigned n, unsigned* width, unsigned count) {
        auto& out = *static_cast<Output*>(io);
        assert(count == 1 && width && *width == n && out.GetPosition() + n <= N);
        std::memcpy(out.bytes + out.GetPosition(), src, n);
        return n;
    };
    stream.m_pkOstr = &output;
    object.SaveBinary(stream);
    stream.m_pkOstr = nullptr;
    assert(output.GetPosition() == N && std::memcmp(output.bytes, expected, N) == 0);
}

// Mesh drawing is outside this test; all controller/geometry and skin
// methods exercised below are production implementations.
struct LODMesh final : NiTriBasedGeom
{
    void GetTrianglePoints(unsigned short, NiPoint3**, NiPoint3**, NiPoint3**) override { std::abort(); }
};

void checkGamebryoBoneLOD()
{
    NiPointer<NiNode> a(new NiNode(0)), b(new NiNode(0));
    NiPointer<LODMesh> mesh(new LODMesh);
    NiPointer<NiObject> owner(NiSkinInstance_CreateObject());
    auto* skin = static_cast<NiSkinInstance*>(owner.m_pObject);
    auto* data = new NiSkinData;
    data->m_uiBoneCount = 0;
    data->m_kSkinTransform.ResetToIdentity();
    skin->m_pSkinData = data;
    skin->SetRootParent(a.m_pObject);
    NiPointer<NiObject> obj(NiBoneLODController::CreateObject());
    auto* ctl = static_cast<NiBoneLODController*>(obj.m_pObject);
    assert(obj->GetRTTI() == &NiBoneLODController::ms_RTTI);
    assert(obj->GetRTTI()->m_pkBaseRTTI == &DAT_011f49e4);
    assert(!ctl->TargetIsRequiredType() && ctl->m_iLOD == -1 && !ctl->m_uiNumLODs);
    assert(!ctl->SetLOD(0) && NiBoneLODController::ms_iGlobalLOD == -1);
    ctl->m_uiNumLODs = ~0u;
    assert(!ctl->SetLOD(-2) && ctl->m_iLOD == -1);
    ctl->m_uiNumLODs = 0;
    NiBoneLODController other;
    assert(obj->IsEqual(&other));
    NiStream stream;
    stream.m_uiNifFileVersion = 0x14020007;
    for (NiObject* entry : {static_cast<NiObject*>(a.m_pObject), static_cast<NiObject*>(b.m_pObject),
                            static_cast<NiObject*>(mesh.m_pObject), owner.m_pObject})
        assert(stream.RegisterSaveObject(entry));

    const unsigned body[] = {0,3, 3, 2,0,1, 0, 1,1, 3, 1,2,3, 0, 0, 1,2};
    unsigned char expected[26 + sizeof(body)] = {
        255,255,255,255, 0xbd,1, 0,0,0x20,0x40, 0,0,0,0xbf,
        0,0,0x40,0xc0, 0,0,0xe0,0x40, 255,255,255,255
    };
    std::memcpy(expected + 26, body, sizeof(body));
    ControllerInput input(false);
    input.size = sizeof(expected);
    std::memcpy(input.bytes, expected, sizeof(expected));
    stream.m_pkIstr = &input;
    obj->LoadBinary(stream);
    stream.m_pkIstr = nullptr;
    auto& bones = ctl->m_kBoneArray;
    auto& skins = ctl->m_kSkinArray;
    assert(input.GetPosition() == sizeof(expected) && ctl->m_uiNumLODs == 3 && ctl->m_iLOD == 0);
    assert(bones.m_usSize == 3 && bones.m_usESize == 3 && !bones.GetAt(1)->m_uiUsed);
    assert(skins.m_usSize == 3 && skins.m_usESize == 3 && !skins.GetAt(1)->m_uiUsed);
    auto* pair = skins.GetAt(0)->m_pBase[0];
    assert(!pair->m_spInstance && static_cast<void*>(bones.GetAt(0)->m_pBase[0]) == ctl);
    assert(static_cast<void*>(ctl->m_kSkinSet.m_pBase[0]) == ctl);

    a->m_uFlags = 0x40;
    b->m_uFlags = 0x60;
    mesh->m_uFlags = 0x51;
    obj->LinkObject(stream);
    assert(stream.m_uiLinkIndex == 8);
    assert(bones.GetAt(0)->m_pBase[0] == a.m_pObject && bones.GetAt(2)->m_pBase[0] == b.m_pObject);
    assert(pair->m_pkGeom == mesh.m_pObject && pair->m_spInstance == skin);
    assert(mesh->m_uFlags == 0x51 && a->m_uFlags == 0x40 && skin->GetRefCount() == 3);
    assert(!mesh->m_spSkinInstance && !obj->IsEqual(&other));
    expected[4] = 0x7d; // NiTimeController normalizes the two time flags.
    checkSaved(*obj.m_pObject, stream, expected);
    obj->PostLinkObject(stream);
    assert(mesh->m_uFlags == 0x52 && mesh->m_spSkinInstance == skin && skin->GetRefCount() == 4);
    assert(a->m_uFlags == 0x42 && b->m_uFlags == 0x62 && mesh->GetRefCount() == 2);
    assert(!ctl->SetLOD(-2) && !ctl->SetLOD(0) && !ctl->SetLOD(3));
    assert(ctl->SetLOD(1) && a->m_uFlags == 0x40 && b->m_uFlags == 0x62 && mesh->m_uFlags == 0x51);
    assert(ctl->SetLOD(0) && skin->GetRefCount() == 4);

    NiTimeController& dispatch = *ctl;
    NiUpdateData update(10.f, true, false);
    NiBoneLODController::ms_iGlobalLOD = 3;
    dispatch.Update(update);
    assert(ctl->m_iLOD == 0);
    NiBoneLODController::ms_iGlobalLOD = 4;
    dispatch.Update(update);
    assert(ctl->m_iLOD == 2 && mesh->m_uFlags == 0x51);
    NiBoneLODController::ms_iGlobalLOD = -1;
    dispatch.Update(update);
    assert(ctl->m_iLOD == 2);
    assert(ctl->SetLOD(0));
    NiPointer<NiNode> mapped(new NiNode(0));
    NiPointer<LODMesh> mappedMesh(new LODMesh);
    {
        TestContext process;
        a->NiObject::CopyMemberData(mapped.m_pObject, process);
        mesh->NiObject::CopyMemberData(mappedMesh.m_pObject, process);
        NiPointer<NiObject> copy(obj->MakeClone(process));
        auto* clone = static_cast<NiBoneLODController*>(copy.m_pObject);
        assert(copy && clone->m_iLOD == 0 && clone->m_uiNumLODs == 3 && !clone->m_kBoneArray.GetSize());
        obj->ProcessClone(process);
        auto* first = clone->m_kBoneArray.GetAt(0);
        assert(first != bones.GetAt(0) && first->m_pBase[0] == mapped.m_pObject);
        assert(first->m_pBase[1] == b.m_pObject && b->GetRefCount() == 2);
        auto* clonePair = clone->m_kSkinArray.GetAt(0)->m_pBase[0];
        assert(clonePair != pair && clonePair->m_pkGeom == mappedMesh.m_pObject);
        assert(clonePair->m_spInstance.m_pObject != skin && clonePair->m_spInstance->m_pRootParent == mapped.m_pObject);
        assert(mappedMesh->m_spSkinInstance.m_pObject == clonePair->m_spInstance.m_pObject);
        assert(clone->m_kSkinSet.m_pBase[0] == mappedMesh.m_pObject);
        assert(NiObject::HasProcessedClone(skin, process));
        assert(clone->SetLOD(-1));
        delete clone->m_kBoneArray.GetAt(1);
        clone->m_kBoneArray.SetAt(1, nullptr);
        assert(clone->SetLOD(1) && !(b->m_uFlags & 2));
    }
    assert(skin->GetRefCount() == 4 && mappedMesh->m_spSkinInstance->GetRefCount() == 1);
    {
        NiStream registry;
        assert(obj->RegisterStreamables(registry) && !obj->RegisterStreamables(registry));
        assert(registry.GetLinkIDFromObject(skin) != ~0u && registry.GetLinkIDFromObject(data) != ~0u);
        assert(registry.GetLinkIDFromObject(mesh.m_pObject) == ~0u);
    }
    auto** boneSlots = bones.m_pBase;
    auto** defaults = ctl->m_kSkinSet.m_pBase;
    auto** skinSlots = skins.m_pBase;
    auto* firstBone = bones.GetAt(0);
    auto** boneStorage = firstBone->m_pBase;
    auto* firstSkin = skins.GetAt(0);
    auto** skinStorage = firstSkin->m_pBase;
    assert(FnvMemory::Size(firstBone) && FnvMemory::Size(boneStorage));
    assert(FnvMemory::Size(firstSkin) && FnvMemory::Size(skinStorage) && FnvMemory::Size(pair));
    ctl->ClearEntries();
    ctl->ClearEntries();
    assert(!bones.m_usSize && !bones.m_usESize && !skins.m_usSize && !skins.m_usESize);
    assert(!ctl->m_kSkinSet.m_uiUsed && ctl->m_kSkinSet.m_pBase == defaults);
    assert(boneSlots == bones.m_pBase && !boneSlots[0] && !boneSlots[1] && !boneSlots[2]);
    assert(ctl->m_iLOD == 0 && ctl->m_uiNumLODs == 3 && skin->GetRefCount() == 3);
    assert(!FnvMemory::Size(firstBone) && !FnvMemory::Size(boneStorage));
    assert(!FnvMemory::Size(firstSkin) && !FnvMemory::Size(skinStorage) && !FnvMemory::Size(pair));
    assert(FnvMemory::Size(boneSlots) && FnvMemory::Size(skinSlots) && FnvMemory::Size(defaults));
    obj = nullptr;
    assert(!FnvMemory::Size(ctl) && !FnvMemory::Size(boneSlots));
    assert(!FnvMemory::Size(skinSlots) && !FnvMemory::Size(defaults));
}

void checkBoneLinks()
{
    NiPointer<NiGeometry> a(new NiGeometry), b(new NiGeometry);
    NiPointer<NiBSBoneLODController> controller(new NiBSBoneLODController{});
    controller->m_uiObjectFlags = 0x01bd;
    controller->m_fFrequency = 2.5f;
    controller->m_fPhase = -0.5f;
    controller->m_fLoKeyTime = -3.f;
    controller->m_fHiKeyTime = 7.f;
    controller->m_iLOD = 2;
    controller->m_uiNumLODs = 3;
    auto& array = controller->m_kBoneArray;
    assert(!array.data && !array.capacity && !array.high && !array.used && array.grow == 1);
    array.SetAtGrow(0, new LinkSet);
    array.SetAtGrow(2, new LinkSet);
    assert(array.capacity == 3 && array.high == 3 && !array.data[1] && array.used == 2);
    for (auto* group : {array.data[0], array.data[2]})
    {
        group->Append(nullptr);
        group->Append(nullptr);
    }
    // Keep a non-null spare slot to catch using capacity as the occupied count.
    array.data[0]->Append(a.m_pObject);
    assert(array.data[0]->capacity == 4);
    --array.data[0]->count;
    auto** first = array.data[0]->data;
    auto** last = array.data[2]->data;
    assert(!controller->ProcessEntries_00c53cf0());

    NiObject& dispatch = *controller.m_pObject;
    NiStream stream;
    stream.m_uiNifFileVersion = 0x14020007;
    assert(stream.RegisterSaveObject(a.m_pObject) && stream.RegisterSaveObject(b.m_pObject));
    assert(dispatch.RegisterStreamables(stream) && !dispatch.RegisterStreamables(stream));
    ControllerInput input(false);
    input.size = 0;
    // Two parent links, four occupied bone slots, then a sentinel for the next object.
    for (unsigned id : {~0u, ~0u, 1u, ~0u, 0u, 1u, 0u})
        input.put(id);
    stream.m_pkIstr = &input;
    for (unsigned i = 0; i < 7; ++i)
        stream.ReadLinkID();
    stream.m_pkIstr = nullptr;
    dispatch.LinkObject(stream);
    assert(stream.m_uiLinkIndex == 6 && stream.GetLoadedObject() == a.m_pObject);
    assert(first[0] == b.m_pObject && !first[1] && first[2] == a.m_pObject);
    assert(last[0] == a.m_pObject && last[1] == b.m_pObject);
    assert(controller->ProcessEntries_00c53cf0());
    assert(a->GetRefCount() == 2 && b->GetRefCount() == 2);

    unsigned char expected[66] = {
        255,255,255,255, 0xbd,1, 0,0,0x20,0x40, 0,0,0,0xbf,
        0,0,0x40,0xc0, 0,0,0xe0,0x40, 255,255,255,255
    };
    const unsigned body[]{2, 3, 3, 2, 1, ~0u, 0, 2, 0, 1};
    std::memcpy(expected + 26, body, sizeof(body));
    checkSaved(dispatch, stream, expected);

    NiBSBoneLODController loaded;
    auto& slots = loaded.m_kBoneArray;
    assert(loaded.GetBoneLOD() == -1 && loaded.GetLODCount() == 0 && !loaded.vf45());
    ControllerInput record(false);
    record.size = sizeof(expected);
    std::memcpy(record.bytes, expected, record.size);
    stream.m_pkIstr = &record;
    static_cast<NiObject&>(loaded).LoadBinary(stream);
    stream.m_pkIstr = nullptr;
    assert(record.GetPosition() == record.size && loaded.GetBoneLOD() == 2 && loaded.GetLODCount() == 3);
    assert(slots.high == 3 && slots.used == 3 && slots.capacity == 3);
    assert(slots.data[1] && !slots.data[1]->count && !slots.data[1]->data);
    assert(slots.data[0]->data[0] == &loaded && slots.data[2]->data[1] == &loaded);
    loaded.LinkObject(stream);
    assert(stream.m_uiLinkIndex == 13 && slots.data[0]->data[0] == b.m_pObject);
    assert(!slots.data[0]->data[1] && slots.data[2]->data[0] == a.m_pObject);
    // PC 00a6d5e0 normalizes the base time flags on load. All other bytes,
    // including every group count and link ID, must round-trip unchanged.
    assert(loaded.m_uiObjectFlags == 0x017d);
    expected[4] = 0x7d;
    checkSaved(loaded, stream, expected);
    auto** retained = slots.data;
    loaded.CleanUp();
    loaded.CleanUp();
    assert(slots.data == retained && slots.capacity == 3 && !slots.high && !slots.used);
    assert(!retained[0] && !retained[1] && !retained[2] && loaded.GetBoneLOD() == 2);
    slots.SetAtGrow(2, new LinkSet);
    assert(slots.data == retained && slots.used == 1 && slots.high == 3);
    constexpr unsigned left = 0x15, right = 0x28;
    a->m_uFlags = left;
    b->m_uFlags = right;
    dispatch.PostLinkObject(stream);
    assert(controller->GetBoneLOD() == 2 && controller->GetLODCount() == 3);
    // b occurs in both groups. A later occupied group can set the bit again.
    assert(a->m_uFlags == (left | 2) && b->m_uFlags == (right | 2));
    last[1] = nullptr;
    b->m_uFlags = right | 2;
    assert(!controller->SetBoneLOD(2) && b->m_uFlags == (right | 2));
    assert(!controller->SetBoneLOD(-2) && !controller->SetBoneLOD(3));
    assert(controller->GetBoneLOD() == 2 && b->m_uFlags == (right | 2));
    assert(controller->SetBoneLOD(1)); // a hole never turns the latch on
    assert(a->m_uFlags == left && b->m_uFlags == right);
    assert(controller->SetBoneLOD(0));
    assert(a->m_uFlags == (left | 2) && b->m_uFlags == (right | 2));
    assert(controller->SetBoneLOD(2));
    assert(a->m_uFlags == (left | 2) && b->m_uFlags == right);
    assert(controller->SetBoneLOD(-1));
    assert(a->m_uFlags == left && b->m_uFlags == right);
    controller->m_uiNumLODs = 0;
    assert(!controller->SetBoneLOD(0) && controller->GetBoneLOD() == -1);
    assert(a->GetRefCount() == 2 && b->GetRefCount() == 2);
}

void addBoneString(NiObjectNET* owner, const char* name, const char* payload)
{
    auto* extra = new NiStringExtraData;
    extra->SetName(NiFixedString(name));
    if (payload)
        FnvNif::AssignFixedString(extra->m_kString, NiFixedString(payload));
    assert(owner->AddExtraData(extra));
}

void checkBoneRootSearch()
{
    NiPointer<NiNode> scene(new NiNode(0)), left(new NiNode(0)), right(new NiNode(0));
    NiPointer<NiNode> nested(new NiNode(0)), branch(new NiNode(0));
    NiPointer<NiGeometry> mesh(new NiGeometry);
    const char* marker = "BSBoneLOD#BoneRoot#";
    scene->ReplaceNthObject(1, branch);
    scene->ReplaceNthObject(2, mesh);
    scene->ReplaceNthObject(4, right);
    branch->ReplaceNthObject(0, left);
    left->ReplaceNthObject(1, nested);
    addBoneString(scene, marker, "BSBoneLOD#Bone#1");
    addBoneString(branch, "case", "BSBoneLOD#Boneroot#");
    addBoneString(branch, "none", nullptr);
    addBoneString(mesh, "geometry", marker);
    LinkSet empty;
    NiBSBoneLODController::FindBoneRootNodes(scene, empty);
    assert(!empty.count);

    addBoneString(left, "prefix", "notes: BSBoneLOD#BoneRoot# visible");
    addBoneString(nested, "below", marker);
    addBoneString(right, "first", marker);
    addBoneString(right, "second", marker);
    LinkSet roots;
    NiBSBoneLODController::FindBoneRootNodes(scene, roots);
    assert(roots.count == 2 && roots.data[0] == left.m_pObject && roots.data[1] == right.m_pObject);
    assert(left->GetRefCount() == 2 && right->GetRefCount() == 2);
}

void checkBoneMaps()
{
    NiPointer<NiNode> a(new NiNode(0)), b(new NiNode(0));
    // One bucket forces pointer collisions, regardless of heap addresses.
    NodePointerMap levels(1);
    unsigned out = 71;
    assert(!levels.GetAt(a, out) && out == 71);
    levels.SetAt(a, 5);
    auto* first = levels.m_ppkHashTable[0];
    levels.SetAt(b, 8);
    levels.SetAt(a, 4);
    assert(levels.m_kItemCount.m_uiCount == 2 && levels.m_ppkHashTable[0]->m_pkNext == first);
    assert(levels.GetAt(a, out) && out == 4 && a->GetRefCount() == 1);
    levels.RemoveAll();
    assert(!levels.m_ppkHashTable[0] && !levels.m_kItemCount.m_uiCount);

    UsedLODMap used(37);
    used.SetAt(38, true);
    used.SetAt(1, true);
    used.SetAt(38, false);
    used.SetAt(36, true);
    void* pos = used.GetFirstPos();
    for (unsigned key : {1u, 38u, 36u})
    {
        bool present;
        assert(pos);
        used.GetNext(pos, out, present);
        assert(out == key && present == (key != 38));
    }
    assert(!pos && used.m_kItemCount.m_uiCount == 3);
}

void checkCloneMapResults()
{
    NiPointer<NiNode> source(new NiNode(0)), second(new NiNode(0)), dest(new NiNode(0));
    TestContext process;
    NiObject* found = dest.m_pObject;
    assert(!NiObject::LookupClone(source, process, found) && found == dest.m_pObject);
    source->NiObject::CopyMemberData(nullptr, process);
    second->NiObject::CopyMemberData(dest.m_pObject, process);
    // A mapped null must not trigger MakeClone. Misses leave the output alone.
    assert(NiObject::LookupClone(source, process, found) && !found);
    assert(NiObject::LookupClone(second, process, found) && found == dest.m_pObject);
    assert(!NiObject::LookupClone(nullptr, process, found) && found == dest.m_pObject);
}

void checkBoneScene()
{
    NiPointer<NiNode> root(new NiNode(0)), marked(new NiNode(0)), high(new NiNode(0));
    NiPointer<NiNode> plain(new NiNode(0)), empty(new NiNode(0));
    NiPointer<NiGeometry> mesh(new NiGeometry);
    root->ReplaceNthObject(1, marked);
    root->ReplaceNthObject(3, plain);
    root->ReplaceNthObject(4, mesh);
    marked->ReplaceNthObject(2, high);
    addBoneString(marked, "low", "BSBoneLOD#Bone#0");
    addBoneString(high, "high", "BSBoneLOD#Bone#3tail");
    addBoneString(mesh, "ignore", "BSBoneLOD#Bone#7");
    // Extra data is sorted by key. Set payloads in actual traversal order:
    // the first marker is malformed and still ends this node's search.
    addBoneString(plain, "ignore", nullptr);
    addBoneString(plain, "later", nullptr);
    FnvNif::AssignFixedString(static_cast<NiStringExtraData*>(plain->m_ppkExtra[0])->m_kString,
        NiFixedString("prefixBSBoneLOD#Bone#4"));
    FnvNif::AssignFixedString(static_cast<NiStringExtraData*>(plain->m_ppkExtra[1])->m_kString,
        NiFixedString("BSBoneLOD#Bone#6"));
    assert(!NiBSBoneLODController::ProcessScene(root));
    addBoneString(root, "root", "BSBoneLOD#BoneRoot#");
    assert(NiBSBoneLODController::ProcessScene(root));
    auto* ctl = static_cast<NiBSBoneLODController*>(root->NiObjectNET::GetControllers());
    assert(ctl && ctl->GetRefCount() == 1 && ctl->m_pkTarget == root.m_pObject);
    assert(ctl->GetLODCount() == 4 && ctl->GetBoneLOD() == 0);
    auto& groups = ctl->m_kBoneArray;
    assert(groups.high == 4 && groups.used == 2 && !groups.data[1] && !groups.data[2]);
    assert(groups.data[0]->count == 1 && groups.data[0]->data[0] == marked.m_pObject);
    assert(groups.data[3]->count == 1 && groups.data[3]->data[0] == high.m_pObject);
    assert((marked->m_uFlags & 2) && (high->m_uFlags & 2));

    NodePointerMap levels(37);
    UsedLODMap used(37);
    ctl->CollectMarkedBones(root, levels, used);
    unsigned current = 1, out;
    ctl->BuildBoneMap(root, levels, current);
    assert(current == 3 && levels.m_kItemCount.m_uiCount == 4);
    assert(levels.GetAt(plain, out) && out == 1);
    assert(levels.GetAt(root, out) && out == 3);
    assert(levels.GetAt(marked, out) && out == 0);
    assert(ctl->InitializeData(root) && ctl->GetBoneLOD() == -1);
    assert(!(marked->m_uFlags & 2) && !(high->m_uFlags & 2));
    assert(ctl->InitializeData(empty) && groups.high == 1 && !groups.used && !groups.data[0]);
    assert(marked->GetRefCount() == 2 && high->GetRefCount() == 2);
    root->RemoveController(ctl);
    assert(!root->NiObjectNET::GetControllers());
}

void checkBoneFactory()
{
    assert(NiStream_RegisterObjectLoader_Thunk() == 0);
    auto factory = FnvNif::FindFactory("NiBSBoneLODController");
    assert(factory && factory == &NiBSBoneLODController_CreateObject);
    NiPointer<NiObject> result(factory());
    assert(result && result->GetRTTI() == &NiBSBoneLODController::ms_RTTI);
    auto* controller = static_cast<NiTimeController*>(result.m_pObject);
    NiPointer<NiNode> node(new NiNode(0));
    NiPointer<NiGeometry> mesh(new NiGeometry);
    NiUVController uv{};
    NiTimeController& uvBase = uv;
    assert(!controller->TargetIsRequiredType() && !uvBase.TargetIsRequiredType());
    controller->SetTarget(node.m_pObject);
    uv.m_pkTarget = node.m_pObject;
    assert(controller->TargetIsRequiredType() && !uvBase.TargetIsRequiredType());
    assert(node->m_spControllers == controller && controller->GetRefCount() == 2);
    controller->SetTarget(mesh.m_pObject);
    uv.m_pkTarget = mesh.m_pObject;
    assert(!controller->TargetIsRequiredType() && uvBase.TargetIsRequiredType());
    assert(!node->m_spControllers && mesh->m_spControllers == controller);
    controller->SetTarget(nullptr);
    uv.m_pkTarget = nullptr;
    assert(!mesh->m_spControllers && controller->GetRefCount() == 1);
}

void checkBoneClone()
{
    NiPointer<NiGeometry> a(new NiGeometry), missing(new NiGeometry), cloned(new NiGeometry);
    NiPointer<NiBSBoneLODController> source(new NiBSBoneLODController);
    TestContext process;
    a->NiObject::CopyMemberData(cloned.m_pObject, process);
    source->m_fPhase = 3.25f;
    source->m_fScaledTime = 123.f;
    source->m_uiNumLODs = 4;
    source->m_iLOD = 2;
    auto& groups = source->m_kBoneArray;
    groups.SetAtGrow(0, new LinkSet);
    groups.SetAtGrow(2, new LinkSet);
    groups.SetAtGrow(3, nullptr);
    groups.data[0]->Append(a.m_pObject);
    groups.data[2]->Append(missing.m_pObject);
    groups.data[2]->Append(nullptr);
    groups.data[2]->Append(a.m_pObject);
    a->m_uFlags = 0x40;
    cloned->m_uFlags = 0x50;
    NiObject& object = *source.m_pObject;
    NiPointer<NiObject> copy(object.MakeClone(process));
    NiObject* found = nullptr;
    assert(copy && copy.m_pObject != &object && source->FindClone(process, found) && found == copy.m_pObject);
    assert(copy->GetRTTI() == &NiBSBoneLODController::ms_RTTI);
    assert(copy->GetRTTI()->m_pkBaseRTTI == &DAT_011f49e4);
    auto* dst = static_cast<NiBSBoneLODController*>(found);
    assert(dst->m_iLOD == 2 && dst->m_uiNumLODs == 4 && dst->m_fPhase == 3.25f);
    assert(dst->m_fScaledTime != 123.f && !dst->m_kBoneArray.high);
    object.ProcessClone(process);
    assert(NiObject::HasProcessedClone(&object, process));
    const auto& out = dst->m_kBoneArray;
    assert(out.high == 4 && out.used == 2 && !out.data[1] && !out.data[3]);
    assert(out.data[0] != groups.data[0] && out.data[0]->data[0] == cloned.m_pObject);
    assert(out.data[2]->count == 3 && !out.data[2]->data[0] && !out.data[2]->data[1]);
    assert(out.data[2]->data[2] == cloned.m_pObject && cloned->m_uFlags == 0x52);
    assert(a->m_uFlags == 0x40 && cloned->GetRefCount() == 1 && a->GetRefCount() == 1);
    assert(dst->m_iLOD == 2 && !missing->FindClone(process, found));
    NiViewerStringsArray lines(0, 2);
    const char* expected[]{"--- NiBSBoneLODController ---", "m_iLOD = 2", "m_uiNumLODs = 4"};
    copy->GetViewerStrings(&lines);
    assert(lines.m_usSize == 3 && lines.m_usESize == 3);
    for (unsigned i = 0; i < 3; ++i)
    {
        assert(!std::strcmp(lines.m_pBase[i], expected[i]));
        _NiFree_00aa10f0(const_cast<char*>(lines.m_pBase[i]));
    }
}

void checkBoneEquality()
{
    struct Bone final : NiGeometry
    {
        bool IsEqual(NiObject* other) const override { return other == equivalent; }
        NiObject* equivalent = nullptr;
    };
    NiPointer<Bone> original(new Bone), match(new Bone);
    NiBSBoneLODController a, b;
    NiObject& dispatch = a;
    assert(dispatch.IsEqual(&b));
    ++b.m_uiNumLODs;
    assert(!dispatch.IsEqual(&b));
    ++a.m_uiNumLODs;
    ++b.m_iLOD;
    assert(!dispatch.IsEqual(&b));
    ++a.m_iLOD;
    a.m_kBoneArray.SetAtGrow(1, nullptr);
    assert(!dispatch.IsEqual(&b));
    b.m_kBoneArray.SetAtGrow(1, new LinkSet);
    assert(!dispatch.IsEqual(&b) && !b.IsEqual(&a));
    a.m_kBoneArray.SetAt(1, new LinkSet);
    assert(dispatch.IsEqual(&b));
    a.m_kBoneArray.data[1]->Append(original.m_pObject);
    assert(!dispatch.IsEqual(&b));
    b.m_kBoneArray.data[1]->Append(match.m_pObject);
    assert(!dispatch.IsEqual(&b));
    original->equivalent = match.m_pObject;
    assert(dispatch.IsEqual(&b));
    ++b.m_fPhase;
    assert(!dispatch.IsEqual(&b));
}

void checkUVSave()
{
    struct Skipped final : NiUVController {
        mutable unsigned queries = 0;
        bool IsStreamable() const override { ++queries; return false; }
    };
    NiPointer<NiObjectNET> target(new NiObjectNET);
    NiPointer<NiUVController> uv(new NiUVController{});
    auto* hidden = new Skipped{};
    auto* visible = new NiUVController{};
    hidden->m_spNext = visible;
    hidden->IncRefCount(); // NiObjectNET releases its controller head.
    target->m_spControllers = hidden;
    uv->m_spNext = hidden;
    uv->m_pkTarget = target.m_pObject;
    uv->m_uiObjectFlags = 0x01bd;
    uv->m_fFrequency = 2.5f;
    uv->m_fPhase = -0.5f;
    uv->m_fLoKeyTime = -3;
    uv->m_fHiKeyTime = 7;
    uv->m_usTextureSet = 0xfedc;
    uv->m_spUVData = new NiUVData{};

    NiStream stream;
    stream.m_uiNifFileVersion = 0x0a000100; // Save never emits the legacy group or translates flags.
    assert(target->RegisterStreamables(stream) && uv->RegisterStreamables(stream));
    assert(stream.m_kObjects.m_uiSize == 5 && stream.GetLoadedObject(1) == hidden);
    assert(stream.GetLoadedObject(2) == visible && stream.GetLoadedObject(4) == uv->m_spUVData.m_pObject);
    assert(hidden->queries == 0 && visible->IsStreamable());
    ControllerInput pending(false);
    stream.m_pkIstr = &pending;
    stream.ReadLinkID();
    stream.m_pkIstr = nullptr;

    // A6D730 writes the filtered next ID, flags, timing fields and target.
    // A46070 appends the two-byte texture set and UV data ID, without padding.
    const unsigned char record[32] = {
        2, 0, 0, 0, 0xbd, 1,
        0, 0, 0x20, 0x40, 0, 0, 0, 0xbf, 0, 0, 0x40, 0xc0, 0, 0, 0xe0, 0x40,
        0, 0, 0, 0, 0xdc, 0xfe, 4, 0, 0, 0,
    };
    const unsigned char net[12] = {0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 2, 0, 0, 0};
    checkSaved(*uv, stream, record);
    checkSaved(*target, stream, net);
    assert(hidden->queries == 2 && uv->GetNext() == hidden && hidden->GetNext() == visible);
    assert(target->m_spControllers == hidden && stream.GetLinkIDFromObject(hidden) == 1);
    assert(stream.m_kObjects.m_uiSize == 5 && stream.m_kLinkIDs.m_uiUsed == 1);
    assert(stream.m_uiLinkIndex == 0 && stream.GetLoadedObject() == hidden);
}

void checkControllerTiming()
{
    NiUVController uv{};
    NiTimeController& controller = uv;
    for (unsigned short mode : {0, 1}) {
        controller.m_uiObjectFlags = 0x8040 | mode;
        controller.m_fStartTime = 3;
        controller.m_fLastTime = 4;
        controller.Start(12.5f);
        assert(controller.m_uiObjectFlags == (0x8048 | mode) && controller.m_fLastTime == -FLT_MAX);
        assert(controller.m_fStartTime == (mode ? 12.5f : 3.0f));
        controller.m_fLastTime = 8;
        controller.Stop();
        assert(controller.m_uiObjectFlags == (0x8040 | mode) && controller.m_fLastTime == -FLT_MAX);
        assert(controller.m_fStartTime == (mode ? -FLT_MAX : 3.0f));
    }
}

void checkControllerEquality()
{
    NiObjectNET firstTarget, secondTarget;
    ControllerFixture<> a, b;
    a.m_uiObjectFlags = b.m_uiObjectFlags = 0x48;
    a.m_fFrequency = b.m_fFrequency = 2;
    a.m_fPhase = b.m_fPhase = 3;
    a.m_fLoKeyTime = b.m_fLoKeyTime = 4;
    a.m_fHiKeyTime = b.m_fHiKeyTime = 5;
    a.m_pkTarget = b.m_pkTarget = nullptr;
    a.m_spNext = new ControllerFixture<>;
    assert(a.IsEqual(&b) && !a.IsEqual(nullptr) && !a.IsEqual(&firstTarget));
    a.m_pkTarget = &firstTarget;
    assert(!a.IsEqual(&b) && !b.IsEqual(&a));
    b.m_pkTarget = &secondTarget;
    assert(a.IsEqual(&b) && b.IsEqual(&a));
    b.m_uiObjectFlags ^= 8;
    assert(!a.IsEqual(&b));
    b.m_uiObjectFlags = a.m_uiObjectFlags;
    for (auto* field : {&b.m_fFrequency, &b.m_fPhase, &b.m_fLoKeyTime, &b.m_fHiKeyTime}) {
        *field += 1;
        assert(!a.IsEqual(&b));
        *field -= 1;
    }

    NiUVController x{}, y{};
    x.m_bChanged = true;
    x.m_uiLastVTilingIdx = 5;
    assert(x.IsEqual(&y) && !x.IsEqual(&a));
    x.m_usTextureSet = 1;
    assert(!x.IsEqual(&y));
    y.m_usTextureSet = 1;
    assert(x.IsEqual(&y));
    x.m_spUVData = new NiUVData{};
    assert(!x.IsEqual(&y) && !y.IsEqual(&x));
    y.m_spUVData = new NiUVData{};
    assert(x.IsEqual(&y) && y.IsEqual(&x));
}

// Independent NIF fixture. TCB records have five serialized floats but
// seven floats in memory; the extra two are generated during LoadBinary.
struct UVPayload {
    unsigned uCount = 1, uMode = 1;
    float u[2] = {1, 2};
    unsigned vCount = 2, vMode = 2;
    float v[8] = {0, 2, 3, 4, 1, 3, 4, 5};
    unsigned suCount = 3, suMode = 3;
    float su[15] = {0, 1, 0, 0, 0, 1, 3, 0, 0, 0, 2, 9, 0, 0, 0};
    unsigned svCount = 4, svMode = 5;
    float sv[8] = {0, 1, 1, 3, 2, 5, 3, 7};
};
static_assert(sizeof(UVPayload) == 164);

struct UVBytes final : NiBinaryStream {
    unsigned char bytes[sizeof(UVPayload)]{};
    UVBytes()
    {
        m_pfnRead = [](NiBinaryStream* io, void* dst, unsigned n, unsigned* width, unsigned count) {
            auto& in = *static_cast<UVBytes*>(io);
            assert(count == 1 && *width == 4 && n % 4 == 0 && in.GetPosition() + n <= sizeof(in.bytes));
            std::memcpy(dst, in.bytes + in.GetPosition(), n);
            return n;
        };
        m_pfnWrite = [](NiBinaryStream* io, const void* src, unsigned n, unsigned* width, unsigned count) {
            auto& out = *static_cast<UVBytes*>(io);
            assert(count == 1 && *width == 4 && n % 4 == 0 && out.GetPosition() + n <= sizeof(out.bytes));
            std::memcpy(out.bytes + out.GetPosition(), src, n);
            return n;
        };
    }
};

void checkUVData()
{
    for (auto type : {Key::LINKEY, Key::BEZKEY, Key::TCBKEY, Key::STEPKEY})
        FnvKeys::RegisterTrack(type);

    NiPointer<NiObject> owner(NiUVData::CreateObject());
    assert(owner->GetRTTI() == &NiUVData::ms_RTTI && owner->GetRTTI()->m_pkBaseRTTI == &NiObject::ms_RTTI);
    auto* a = static_cast<NiUVData*>(owner.m_pObject);
    TestContext process;
    assert(owner->MakeClone(process) == a && a->GetRefCount() == 1);
    assert(a->m_fLastUOffset == 0 && a->m_fLastVOffset == 0);
    assert(a->m_fLastUTiling == 1 && a->m_fLastVTiling == 1);
    assert(!a->m_pkUOffsetKeys && !a->m_pkVOffsetKeys && !a->m_pkUTilingKeys && !a->m_pkVTilingKeys);
    NiUVData b;
    assert(a->IsEqual(&b));
    NiStream stream;
    stream.m_uiNifFileVersion = 0x14020007;
    const unsigned char empty[16]{};
    checkSaved(*owner, stream, empty);
    const UVPayload expected{};
    auto load = [&](NiObject& target) {
        UVBytes input;
        std::memcpy(input.bytes, &expected, sizeof(expected));
        stream.m_pkIstr = &input;
        target.LoadBinary(stream);
        stream.m_pkIstr = nullptr;
        assert(input.GetPosition() == sizeof(expected));
    };
    auto save = [&] {
        UVBytes output;
        stream.m_pkOstr = &output;
        owner->SaveBinary(stream);
        stream.m_pkOstr = nullptr;
        assert(output.GetPosition() == sizeof(expected) && !std::memcmp(output.bytes, &expected, sizeof(expected)));
    };
    load(*owner);
    assert(a->m_uiNumUOffsetKeys == 1 && a->m_uiNumVOffsetKeys == 2);
    assert(a->m_uiNumUTilingKeys == 3 && a->m_uiNumVTilingKeys == 4);
    assert(a->m_ucUOffsetSize == 8 && a->m_ucVOffsetSize == 16);
    assert(a->m_ucUTilingSize == 28 && a->m_ucVTilingSize == 8);
    assert(!owner->IsEqual(&b));
    load(b);
    assert(a->IsEqual(&b) && b.IsEqual(a));
    a->m_fLastUOffset = a->m_fLastVOffset = -2;
    a->m_fLastUTiling = a->m_fLastVTiling = 7;
    assert(a->IsEqual(&b));
    UVBytes blank;
    stream.m_pkIstr = &blank;
    auto* original = a->m_pkUOffsetKeys;
    a->LoadBinary(stream);
    stream.m_pkIstr = nullptr;
    assert(blank.GetPosition() == 16 && a->m_pkUOffsetKeys == original && a->IsEqual(&b));
    save();
    for (unsigned offset : {20u, 24u}) {
        // Interior key slopes: (2 + 6) / 2 = 4 at zero tension/continuity/bias.
        auto* field = a->m_pkUTilingKeys + 28 + offset;
        float slope = 0;
        std::memcpy(&slope, field, sizeof(float));
        assert(slope == 4.f);
        const float changed = -1;
        std::memcpy(field, &changed, sizeof(float));
        assert(!owner->IsEqual(&b));
        save(); // Generated tangents must never enter the payload.
        std::memcpy(field, &slope, sizeof(float));
        assert(a->IsEqual(&b));
    }
    NiViewerStringsArray lines(0, 2);
    owner->GetViewerStrings(&lines);
    const char* labels[]{"--- NiUVData ---", "m_uiNumUOffsetKeys = 1", "m_uiNumUTilingKeys = 3",
                         "m_uiNumVOffsetKeys = 2", "m_uiNumVTilingKeys = 4"};
    assert(lines.m_usSize == 8);
    for (unsigned i = 0; i < 8; ++i) {
        if (i >= 3)
            assert(!std::strcmp(lines.m_pBase[i], labels[i - 3]));
        _NiFree_00aa10f0(const_cast<char*>(lines.m_pBase[i]));
    }

    auto* first = original - sizeof(unsigned);
    assert(FnvMemory::Size(first));
    a->ReplaceUOffsetAnim(nullptr, 9, Key::TCBKEY);
    assert(!FnvMemory::Size(first) && !a->m_uiNumUOffsetKeys && !a->m_pkUOffsetKeys);
    assert(!a->m_eUOffsetType && !a->m_ucUOffsetSize && !owner->IsEqual(&b));
    load(*owner);
    assert(a->IsEqual(&b));
    unsigned char* allocations[]{a->m_pkUOffsetKeys - 4, a->m_pkVOffsetKeys - 4,
                                 a->m_pkUTilingKeys - 4, a->m_pkVTilingKeys - 4};
    for (auto* p : allocations)
        assert(FnvMemory::Size(p));
    owner = nullptr;
    for (auto* p : allocations)
        assert(!FnvMemory::Size(p));
}

void checkUVFactoryAndCloning()
{
    NiPointer<NiObject> owner(NiUVController::CreateObject());
    assert(owner && owner->GetRTTI() == &NiUVController::ms_RTTI);
    assert(owner->GetRTTI()->m_pkBaseRTTI == &DAT_011f49e4);
    auto* src = static_cast<NiUVController*>(owner.m_pObject);
    assert(FnvMemory::Size(src) >= sizeof(*src) && src->GetRefCount() == 1);
    assert(!src->m_spUVData && !src->m_bChanged && !src->m_usTextureSet);
    assert(!src->m_uiLastUOffsetIdx && !src->m_uiLastUTilingIdx);
    assert(!src->m_uiLastVOffsetIdx && !src->m_uiLastVTilingIdx);
    src->m_fPhase = 2.5f;
    src->m_usTextureSet = 0xfedf;
    src->m_bChanged = true;
    src->m_fLoKeyTime = -8;
    src->m_fHiKeyTime = 13;
    src->m_uiLastUOffsetIdx = 1;
    src->m_uiLastUTilingIdx = 2;
    src->m_uiLastVOffsetIdx = 3;
    src->m_uiLastVTilingIdx = 4;
    NiPointer<NiUVData> data(new NiUVData{});
    for (bool withData : {false, true}) {
        if (withData) {
            src->m_spUVData = data;
            setupTracks(*src, *data);
        }
        TestContext process;
        NiPointer<NiObject> copy(owner->MakeClone(process));
        NiObject* mapped = nullptr;
        assert(copy && copy.m_pObject != src && copy->GetRTTI() == owner->GetRTTI());
        assert(owner->FindClone(process, mapped) && mapped == copy.m_pObject);
        auto* dest = static_cast<NiUVController*>(mapped);
        assert(dest->m_usTextureSet == 0xfedf && dest->m_fPhase == 2.5f && !dest->m_bChanged);
        assert(dest->m_uiLastUOffsetIdx == (withData ? 0 : 1));
        assert(dest->m_uiLastUTilingIdx == (withData ? 0 : 2));
        assert(dest->m_uiLastVOffsetIdx == (withData ? 0 : 3));
        assert(dest->m_uiLastVTilingIdx == (withData ? 0 : 4));
        assert(dest->m_fLoKeyTime == (withData ? 0 : -8));
        assert(dest->m_fHiKeyTime == (withData ? 6 : 13));
        assert(dest->m_spUVData.m_pObject == src->m_spUVData.m_pObject);
        assert(data->GetRefCount() == (withData ? 3 : 1));
        assert(src->m_bChanged && src->m_uiLastVTilingIdx == 4 && src->m_fLoKeyTime == -8);
        copy = nullptr;
        assert(!FnvMemory::Size(dest) && data->GetRefCount() == (withData ? 2 : 1));
    }
    src->AssignRefObj(data);
    assert(data->GetRefCount() == 2 && src->m_fLoKeyTime == 0 && src->m_fHiKeyTime == 6);
    assert(!src->m_uiLastUOffsetIdx && !src->m_uiLastUTilingIdx);
    assert(!src->m_uiLastVOffsetIdx && !src->m_uiLastVTilingIdx);
    owner = nullptr;
    assert(!FnvMemory::Size(src) && data->GetRefCount() == 1);
}

void checkUV()
{
    NiGeometry target;
    target.m_spModelData = new NiTriShapeData;
    auto& mesh = *target.m_spModelData;
    mesh.m_usDirtyFlags = NiGeometryData::STATIC | 2;
    NiPointer<NiUVController> owner(new NiUVController{});
    auto& controller = *owner;
    NiTimeController& dispatch = controller;
    for (auto getter : getters)
        checkGetter(controller, getter, nullptr, 0, Key::NOINTERP, 0);

    controller.m_spUVData = new NiUVData{};
    auto& data = *controller.m_spUVData;
    data.m_fLastUOffset = data.m_fLastVOffset = 7;
    assert(dispatch.IsGeometryController());
    dispatch.SetTarget(&target);
    assert(target.GetControllers() == &dispatch && dispatch.GetRefCount() == 2);
    assert(mesh.m_usDirtyFlags == 2); // MUTABLE, existing dirt retained.
    assert(data.m_fLastUOffset == 0 && data.m_fLastVOffset == 0);
    assert(data.m_fLastUTiling == 1 && data.m_fLastVTiling == 1);

    // Supply scaled time directly. The inactive and same-time gates must not dirty.
    NiUpdateData update(12, true, false);
    controller.m_fScaledTime = 3.5f;
    controller.m_fLastTime = 11;
    controller.m_uiObjectFlags = 0;
    dispatch.Update(update);
    assert(!controller.m_bChanged);
    controller.m_uiObjectFlags = NiTimeController::ACTIVE_MASK;
    controller.m_fLastTime = 12;
    dispatch.Update(update);
    assert(!controller.m_bChanged);
    controller.m_uiObjectFlags |= NiTimeController::FORCEUDPATE_MASK;
    dispatch.Update(update);
    assert(controller.m_bChanged && controller.m_uiObjectFlags == NiTimeController::ACTIVE_MASK);
    dispatch.Update(update); // A skipped update must not drop work that is already pending.
    assert(controller.m_bChanged);

    setupTracks(controller, data);
    mesh.m_usDataFlags = NiGeometryData::NBT_METHOD_NDL; // No texture set yet.
    dispatch.OnPreDisplay();
    assert(controller.m_bChanged && mesh.m_usDirtyFlags == 2 && data.m_fLastUTiling == 1);
    mesh.m_usDataFlags |= 1;
    controller.m_usTextureSet = 1; // Equal to the available set count is still out of range.
    dispatch.OnPreDisplay();
    assert(controller.m_bChanged && mesh.m_usDirtyFlags == 2 && data.m_fLastUOffset == 0);

    NiPoint2 uv[3];
    uv[0].x = 0; uv[0].y = 1;
    uv[1].x = 0.75f; uv[1].y = 0.25f;
    uv[2].x = 20; uv[2].y = 30;
    mesh.m_pkTexture = uv;
    mesh.m_usVertices = 2;
    controller.m_usTextureSet = 0;
    dispatch.OnPreDisplay();
    assert(!controller.m_bChanged && mesh.m_usDirtyFlags == 10);
    assert(controller.m_uiLastUOffsetIdx == 0 && controller.m_uiLastVOffsetIdx == 1);
    assert(controller.m_uiLastUTilingIdx == 2 && controller.m_uiLastVTilingIdx == 3);
    assert(data.m_fLastUOffset == 0.4375f && data.m_fLastVOffset == -0.25f);
    assert(data.m_fLastUTiling == 2 && data.m_fLastVTiling == 0.5f);
    assert(uv[0].x == -0.9375f && uv[0].y == 0.5f);
    assert(uv[1].x == 0.5625f && uv[1].y == 0.125f);

    // Clean replay must not dirty the mesh. A new unscaled time with the
    // same sample marks it dirty but must not apply the same transform twice.
    mesh.m_usDirtyFlags = 2;
    dispatch.OnPreDisplay();
    assert(mesh.m_usDirtyFlags == 2);
    update.fTime = 13;
    dispatch.Update(update);
    assert(controller.m_bChanged);
    dispatch.OnPreDisplay();
    assert(mesh.m_usDirtyFlags == 10 && !controller.m_bChanged);
    assert(uv[0].x == -0.9375f && uv[0].y == 0.5f);
    assert(uv[1].x == 0.5625f && uv[1].y == 0.125f);

    // Rewind all channels to their neutral first key. Relative tiling must
    // undo the prior offsets as well as the change of scale around (0.5,0.5).
    controller.m_fScaledTime = 0;
    dispatch.Update(update);
    dispatch.OnPreDisplay();
    assert(controller.m_uiLastUOffsetIdx == 0 && controller.m_uiLastVOffsetIdx == 0);
    assert(controller.m_uiLastUTilingIdx == 0 && controller.m_uiLastVTilingIdx == 0);
    assert(uv[0].x == 0 && uv[0].y == 1);
    assert(uv[1].x == 0.75f && uv[1].y == 0.25f);
    assert(uv[2].x == 20 && uv[2].y == 30);

    // The mesh never owns the stack array. With no vertices, sampling still
    // advances the key cursors and cache but must not touch a coordinate.
    mesh.m_pkTexture = nullptr;
    mesh.m_usVertices = 0;
    mesh.m_usDirtyFlags = 0;
    controller.m_fScaledTime = 7;
    dispatch.Update(update);
    dispatch.OnPreDisplay();
    assert(!controller.m_bChanged && mesh.m_usDirtyFlags == 8);
    assert(controller.m_uiLastUOffsetIdx == 2 && controller.m_uiLastVOffsetIdx == 3);
    assert(controller.m_uiLastUTilingIdx == 4 && controller.m_uiLastVTilingIdx == 5);
    assert(data.m_fLastUOffset == 0.875f && data.m_fLastVOffset == 0.5f);
    assert(data.m_fLastUTiling == 4 && data.m_fLastVTiling == 2);

    dispatch.SetTarget(&target);
    assert(data.m_fLastUOffset == 0 && data.m_fLastVOffset == 0);
    assert(data.m_fLastUTiling == 1 && data.m_fLastVTiling == 1);
    assert(dispatch.GetRefCount() == 2 && dispatch.GetNext() == nullptr);
    dispatch.SetTarget(nullptr);
    assert(!target.GetControllers() && !dispatch.m_pkTarget && dispatch.GetRefCount() == 1);
}
}

int main()
{
    const auto before = NiRefObject::ms_lObjectCount;
    checkTimeLifetime();
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 NiTimeController: defaults, borrowed target and next-controller release passed");
    checkTimeStream();
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 NiTimeController: versioned payload, flags, link queue, ownership and geometry fixup passed");
    checkUVData();
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 UV data: 164-byte round trip, TCB tangents, empty tracks, viewer order and cleanup passed");
    checkUVFactoryAndCloning();
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 UV: factory, both clone paths, shared tracks, cache reset and release passed");
    checkUVStream();
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 UV stream: texture set, three deferred links, data replacement, nulls and preserved caches passed");
    checkUVRegistration();
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 UV registration: next chain, UV data order, borrowed target, duplicate visits and ownership passed");
    checkGamebryoBoneLOD();
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 NiBoneLODController: streamed skins, level selection, clone remaps and cleanup passed");
    checkBoneLinks();
    checkBoneEquality();
    checkBoneClone();
    checkBoneFactory();
    checkBoneRootSearch();
    checkBoneMaps();
    checkCloneMapResults();
    checkBoneScene();
    std::puts("Win32 bone maps: collisions, traversal, ProcessScene, sparse levels and reuse passed");
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 BS bone LOD: sparse groups, loader, links, save, post-link, equality and cleanup passed");
    checkUVSave();
    checkControllerTiming();
    checkControllerEquality();
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 UV: filtered save links, exact payload, start/stop and controller equality passed");
    checkUV();
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 UV: four tracks, target ownership, update gates, dirty retry, scale, offsets, rewind and empty mesh passed");
}
