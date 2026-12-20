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
#include "uv_controller_bodies.inl"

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

// Only this fixture supplies the lifetime of the isolated animation objects.
// No missing game virtual is allowed to satisfy an operation under test.
NiTimeController::NiTimeController() = default;
NiTimeController::~NiTimeController() = default;
NiUVController::~NiUVController() = default;
NiUVData::~NiUVData() = default;

#define UNTESTED(method) method { std::abort(); }
UNTESTED(NiFile* NiFile::GetFile(const char*, OpenMode, unsigned))
UNTESTED(void NiTimeController::ProcessClone(CloningProcess&))
UNTESTED(void NiTimeController::Start(float))
UNTESTED(void NiTimeController::Stop())
UNTESTED(void NiTimeController::Update(NiUpdateData&))
UNTESTED(float NiTimeController::ComputeScaledTime(float))
UNTESTED(void NiTimeController::Unk_2B())
UNTESTED(void NiTimeController::Unk_2C())
UNTESTED(const NiRTTI* NiUVController::GetRTTI() const)
UNTESTED(NiObject* NiUVController::MakeClone(CloningProcess&))
UNTESTED(void NiUVController::SaveBinary(NiStream&))
UNTESTED(bool NiUVController::IsEqual(NiObject*) const)
UNTESTED(void NiUVController::GetViewerStrings(NiViewerStringsArray*))
UNTESTED(const NiRTTI* NiUVData::GetRTTI() const)
UNTESTED(void NiUVData::LoadBinary(NiStream&))
UNTESTED(void NiUVData::SaveBinary(NiStream&))
UNTESTED(bool NiUVData::IsEqual(NiObject*) const)
UNTESTED(void NiUVData::GetViewerStrings(NiViewerStringsArray*))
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

void releaseTracks(NiUVData& data)
{
    constexpr FnvKeys::View<void (*)(void*)> release{FnvKeys::Delete, 0};
    release[data.m_eUOffsetType](data.m_pkUOffsetKeys);
    release[data.m_eVOffsetType](data.m_pkVOffsetKeys);
    release[data.m_eUTilingType](data.m_pkUTilingKeys);
    release[data.m_eVTilingType](data.m_pkVTilingKeys);
    data.m_pkUOffsetKeys = data.m_pkVOffsetKeys = nullptr;
    data.m_pkUTilingKeys = data.m_pkVTilingKeys = nullptr;
}

struct ControllerInput final : NiBinaryStream
{
    unsigned char bytes[36]; // up to 30 bytes of base payload, then texture set and UV link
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
    releaseTracks(data);
}
}

int main()
{
    const auto before = NiRefObject::ms_lObjectCount;
    checkTimeStream();
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 NiTimeController: versioned payload, flags, link queue, ownership and geometry fixup passed");
    checkUVStream();
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 UV stream: texture set, three deferred links, data replacement, nulls and preserved caches passed");
    checkUVRegistration();
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 UV registration: next chain, UV data order, borrowed target, duplicate visits and ownership passed");
    checkUV();
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 UV: four tracks, target ownership, update gates, dirty retry, scale, offsets, rewind and empty mesh passed");
}
