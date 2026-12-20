// Isolated Win32 controller streams on native scene objects. No game files or renderer.
#ifdef NDEBUG
#error The path controller checks require assertions
#endif
#include <cassert>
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
#include "NiGeometry.h"
#include "NiGeometryData.h"
#include "NiLookAtController.h"
#include "NiPathController.h"
#include "NiPathFrame.h"
#include "NiNoInterpKeys.h"
#include "NiTrackStream.h"
#include "NiFloatData.h"
#include "fnv_native_allocator.h"
#include "fnv_native_binary_stream.inl"
#include "archive_nif_test_stream.inl"

#include "path_controller_bodies.inl"

static_assert(sizeof(NiLookAtController) == 0x3c && offsetof(NiLookAtController, m_uFlags) == 0x34);
static_assert(sizeof(NiLookAtController::m_uFlags) == 2 && offsetof(NiLookAtController, m_pkLookAt) == 0x38);
static_assert(sizeof(NiPathController) == 0x64 && offsetof(NiPathController, m_usFlags) == 0x34);
static_assert(offsetof(NiPathController, m_spPathData) == 0x40 && offsetof(NiPathController, m_spPctData) == 0x44);
static_assert(offsetof(NiPathController, bankAngle) == 0x50 && offsetof(NiPathController, smoothing) == 0x54);
static_assert(offsetof(NiPathController, axis) == 0x58 && offsetof(NiPathController, bankDirection) == 0x60);

// Supply isolated lifetimes only. Every stream, link and comparison below
// dispatches to its production implementation. Unexpected virtuals abort.
NiTimeController::NiTimeController() = default;
NiTimeController::~NiTimeController() = default;
NiLookAtController::NiLookAtController() = default;
NiLookAtController::~NiLookAtController() = default;
NiPathController::NiPathController() = default;
NiPathController::~NiPathController() = default;

#define UNTESTED(method) method { std::abort(); }
UNTESTED(NiFile* NiFile::GetFile(const char*, OpenMode, unsigned))
UNTESTED(void NiTimeController::Start(float))
UNTESTED(void NiTimeController::Stop())
UNTESTED(void NiTimeController::SetTarget(NiObjectNET*))
UNTESTED(float NiTimeController::ComputeScaledTime(float))
UNTESTED(void NiTimeController::GetViewerStrings(NiViewerStringsArray*))
UNTESTED(void NiTimeController::Update(NiUpdateData&))
UNTESTED(void NiTimeController::ProcessClone(CloningProcess&))
UNTESTED(void NiPosData::LoadBinary(NiStream&))
UNTESTED(void NiPosData::SaveBinary(NiStream&))
UNTESTED(void NiPosData::GetViewerStrings(NiViewerStringsArray*))
#define UNUSED_CONTROLLER(T) \
    UNTESTED(const NiRTTI* T::GetRTTI() const) \
    UNTESTED(NiObject* T::MakeClone(CloningProcess&)) \
    UNTESTED(void T::GetViewerStrings(NiViewerStringsArray*)) \
    UNTESTED(void T::ProcessClone(CloningProcess&)) \
    UNTESTED(void T::Update(NiUpdateData&))
UNUSED_CONTROLLER(NiLookAtController)
UNUSED_CONTROLLER(NiPathController)
#undef UNUSED_CONTROLLER
#undef UNTESTED

namespace {
struct Look final : NiLookAtController {
    const NiRTTI* GetRTTI() const override {
        static const NiRTTI type("Look", NiTimeController::GetRTTI());
        return &type;
    }
};
struct Path final : NiPathController {
    const NiRTTI* GetRTTI() const override {
        static const NiRTTI type("Path", NiTimeController::GetRTTI());
        return &type;
    }
};

constexpr unsigned noLink = 0xffffffffu;
constexpr unsigned modern = 0x14020007;
constexpr unsigned short explicitFlags = 0x95a2;
struct Version {
    unsigned number;
    unsigned short base, look, path;
};
// Serialized base flags 0xA8A5. Before 10.0.1.1 the low nibble stays in
// place as the rest shift left. The next format still embeds derived flags.
constexpr Version versions[] = {
    {0x0a000100, 0x0045, 0x008a, 0x028a},
    {0x0a000101, 0x0045, 0x0045, 0x0545},
    {0x0a000102, 0x0045, explicitFlags, explicitFlags},
    {0x0a000103, 0xa845, explicitFlags, explicitFlags},
    {modern,     0xa865, explicitFlags, explicitFlags},
};

struct Record {
    unsigned char bytes[54]; // at most 30 bytes of base fields and 24 bytes for a path
    unsigned size = 0;

    template<class T> void put(T value) {
        assert(size + sizeof(value) <= sizeof(bytes));
        std::memcpy(bytes + size, &value, sizeof(value));
        size += sizeof(value);
    }
    Record() = default;
    Record(unsigned version, unsigned short base, unsigned short derived)
    {
        if (version < 0x0a010072)
            put(noLink); // group
        put(1u); // next
        put(base);
        put(2.5f);
        put(-0.5f);
        put(-3.0f);
        put(7.0f);
        put(0u); // target
        if (version >= 0x0a000102)
            put(derived);
    }
    void pathFields(unsigned path, unsigned percent)
    {
        put(-0x1234567);
        put(-0.75f);
        put(0.125f);
        put<short>(-257);
        put(path);
        put(percent);
    }
};

struct Wire final : NiBinaryStream {
    Record& record;
    explicit Wire(Record& data) : record(data)
    {
        m_pfnRead = [](NiBinaryStream* io, void* dst, unsigned n, unsigned* width, unsigned count) {
            auto& r = static_cast<Wire*>(io)->record;
            assert(count == 1 && width && *width == n && io->GetPosition() + n <= r.size);
            std::memcpy(dst, r.bytes + io->GetPosition(), n);
            return n;
        };
        m_pfnWrite = [](NiBinaryStream* io, const void* src, unsigned n, unsigned* width, unsigned count) {
            auto& r = static_cast<Wire*>(io)->record;
            assert(count == 1 && width && *width == n && io->GetPosition() == r.size);
            assert(r.size + n <= sizeof(r.bytes));
            std::memcpy(r.bytes + r.size, src, n);
            r.size += n;
            return n;
        };
    }
};

struct Scene {
    NiPointer<NiAVObject> target{new NiAVObject}, look{new NiAVObject};
    NiPointer<NiTimeController> next{new ControllerFixture<>};
    NiPointer<NiPosData> position{new NiPosData};
    NiPointer<NiFloatData> percent{new NiFloatData};
    NiStream stream;

    Scene()
    {
        assert(stream.RegisterSaveObject(target.m_pObject));   // 0
        assert(stream.RegisterSaveObject(next.m_pObject));     // 1
        assert(stream.RegisterSaveObject(position.m_pObject)); // 2
        assert(stream.RegisterSaveObject(percent.m_pObject));  // 3
        assert(stream.RegisterSaveObject(look.m_pObject));     // 4
    }
    void load(NiTimeController& object, Record& record, unsigned version, unsigned short flags,
              std::initializer_list<unsigned> ids)
    {
        const auto start = stream.m_uiLinkIndex;
        stream.m_uiNifFileVersion = version;
        Wire input(record);
        stream.m_pkIstr = &input;
        object.LoadBinary(stream);
        stream.m_pkIstr = nullptr;
        assert(input.GetPosition() == record.size && object.m_uiObjectFlags == flags);
        assert(object.m_fFrequency == 2.5f && object.m_fPhase == -0.5f);
        assert(object.m_fLoKeyTime == -3 && object.m_fHiKeyTime == 7);
        assert(stream.m_uiLinkIndex == start && stream.m_kLinkIDs.m_uiUsed == start + ids.size());
        auto i = start;
        for (auto id : ids)
            assert(stream.m_kLinkIDs.m_pBase[i++] == id);
    }
    void link(NiTimeController& object)
    {
        object.LinkObject(stream);
        assert(stream.m_uiLinkIndex == stream.m_kLinkIDs.m_uiUsed);
        assert(object.GetNext() == next.m_pObject && object.m_pkTarget == target.m_pObject);
        assert(target->GetRefCount() == 2 && !target->GetControllers());
    }
    Record save(NiObject& object, const Record& expected)
    {
        Record result{};
        Wire output(result);
        stream.m_pkOstr = &output;
        object.SaveBinary(stream);
        stream.m_pkOstr = nullptr;
        assert(output.GetPosition() == expected.size && result.size == expected.size);
        assert(!std::memcmp(result.bytes, expected.bytes, expected.size));
        return result;
    }
};

void checkLookAt(const Version& v)
{
    Scene scene;
    NiPointer<Look> object(new Look{});
    object->m_pkLookAt = scene.target.m_pObject;
    Record record(v.number, 0xa8a5, explicitFlags);
    record.put(4u);
    scene.load(*object, record, v.number, v.base, {1, 0, 4});
    assert(object->m_pkLookAt == scene.target.m_pObject && object->m_uFlags == v.look);
    scene.link(*object);
    assert(object->m_pkLookAt == scene.look.m_pObject && scene.look->GetRefCount() == 2);
    Record expected(modern, v.base, v.look);
    expected.put(4u);
    auto saved = scene.save(*object, expected);
    assert(saved.size == 32);
    Look restored{};
    scene.load(restored, saved, modern, v.base, {1, 0, 4});
    scene.link(restored);
    assert(restored.m_uFlags == v.look && restored.IsEqual(object.m_pObject));
    restored.m_uFlags ^= 1;
    assert(restored.IsEqual(object.m_pObject)); // A4C890 ignores the derived flags.
    restored.m_pkLookAt = nullptr;
    assert(!restored.IsEqual(object.m_pObject) && scene.look->GetRefCount() == 2);

    NiStream registered;
    assert(object->RegisterStreamables(registered) && !object->RegisterStreamables(registered));
    assert(registered.m_kObjects.m_uiSize == 3 && registered.GetLoadedObject(0) == object.m_pObject);
    assert(registered.GetLoadedObject(1) == scene.next.m_pObject && registered.GetLoadedObject(2) == scene.look.m_pObject);
    assert(scene.look->GetRefCount() == 3);
    Record empty(modern, v.base, 0);
    empty.put(noLink);
    scene.load(*object, empty, modern, v.base, {1, 0, noLink});
    scene.link(*object);
    assert(!object->m_pkLookAt && scene.look->GetRefCount() == 3);
    scene.save(*object, empty);
}

void checkPath(const Version& v)
{
    Scene scene;
    NiPointer<NiPosData> oldPath(new NiPosData);
    NiPointer<NiFloatData> oldPercent(new NiFloatData);
    NiPointer<Path> object(new Path{});
    object->m_spPathData = oldPath.m_pObject;
    object->m_spPctData = oldPercent.m_pObject;
    object->maxCurvature = 9;
    Record record(v.number, 0xa8a5, explicitFlags);
    record.pathFields(2, 3);
    scene.load(*object, record, v.number, v.base, {1, 0, 2, 3});
    assert(object->m_usFlags == v.path && object->bankDirection == -0x1234567);
    assert(object->bankAngle == -0.75f && object->smoothing == 0.125f && object->axis == -257);
    assert(oldPath->GetRefCount() == 2 && oldPercent->GetRefCount() == 2);
    assert(scene.position->GetRefCount() == 2 && scene.percent->GetRefCount() == 2);
    scene.link(*object);
    assert(oldPath->GetRefCount() == 1 && oldPercent->GetRefCount() == 1);
    assert(object->m_spPathData.m_pObject == scene.position.m_pObject);
    assert(object->m_spPctData.m_pObject == scene.percent.m_pObject);
    assert(scene.position->GetRefCount() == 3 && scene.percent->GetRefCount() == 3);
    assert(object->m_usFlags == (v.path | 1) && object->maxCurvature == 9);
    Record expected(modern, v.base, v.path | 1);
    expected.pathFields(2, 3);
    auto saved = scene.save(*object, expected);
    assert(saved.size == 50);
    {
        Path restored{};
        scene.load(restored, saved, modern, v.base, {1, 0, 2, 3});
        scene.link(restored);
        assert(restored.m_usFlags == (v.path | 1) && restored.IsEqual(object.m_pObject));
        restored.m_usFlags ^= 0xff80; // Only the low seven bits participate.
        assert(restored.IsEqual(object.m_pObject));
        restored.m_usFlags ^= 0x40;
        assert(!restored.IsEqual(object.m_pObject));
        restored.m_usFlags = object->m_usFlags;
        restored.bankDirection = 1;
        assert(!restored.IsEqual(object.m_pObject));

        NiStream registered;
        assert(object->RegisterStreamables(registered) && !object->RegisterStreamables(registered));
        assert(registered.m_kObjects.m_uiSize == 4 && registered.GetLoadedObject(0) == object.m_pObject);
        assert(registered.GetLoadedObject(1) == scene.next.m_pObject);
        assert(registered.GetLoadedObject(2) == scene.position.m_pObject);
        assert(registered.GetLoadedObject(3) == scene.percent.m_pObject);
        assert(scene.position->GetRefCount() == 5 && scene.percent->GetRefCount() == 5);
    }
    Record empty(modern, v.base, 1);
    empty.pathFields(noLink, noLink);
    scene.load(*object, empty, modern, v.base, {1, 0, noLink, noLink});
    assert(scene.position->GetRefCount() == 3 && scene.percent->GetRefCount() == 3);
    scene.link(*object);
    assert(!object->m_spPathData && !object->m_spPctData);
    assert(scene.position->GetRefCount() == 2 && scene.percent->GetRefCount() == 2);
    PositionKeyInterpolator sentinel{};
    auto* keys = &sentinel;
    unsigned count = 99;
    int type = -1;
    unsigned char stride = 0xff;
    object->GetPathKeyData(keys, count, type, stride);
    assert(!keys && !count && type == NiAnimationKey::NOINTERP && !stride);
    scene.save(*object, empty);
}

void checkConstantVelocity()
{
    // Use the production linear derivative and curvature callbacks, exactly
    // two keys, and a segment with an independently known length.
    const auto backup = FnvKeys::registry;
    constexpr unsigned slot = NiAnimationKey::POSKEY * FnvKeys::Modes + NiAnimationKey::LINKEY;
    FnvKeys::registry.sizes[slot] = sizeof(PositionKeyInterpolator);
    NiNoInterp::Set(slot, FnvKeys::Derivative1, NiLinPosKey_InterpolateD1);
    NiNoInterp::Set(slot, FnvKeys::Curvature, NiNoInterp::Curvature);
    PositionKeyInterpolator keys[2]{};
    keys[0].m_fTime = 0;
    keys[0].m_kPositionValue.x = keys[0].m_kPositionValue.y = keys[0].m_kPositionValue.z = 0;
    keys[1].m_fTime = 1;
    keys[1].m_kPositionValue.x = 3;
    keys[1].m_kPositionValue.y = 4;
    keys[1].m_kPositionValue.z = 0;
    Scene scene;
    scene.position->SetKeys(keys, 2, NiAnimationKey::LINKEY);
    Path object{};
    object.m_fTotalPathLength = -1;
    object.m_pfPathLengths = nullptr;
    object.maxCurvature = 7;
    Record record(modern, 0x45, 0x10);
    record.pathFields(2, 3);
    scene.load(object, record, modern, 0x45, {1, 0, 2, 3});
    scene.link(object);
    assert(object.m_usFlags == 0x10 && object.maxCurvature == 0);
    PositionKeyInterpolator* linked = nullptr;
    unsigned count = 0;
    int type = -1;
    unsigned char stride = 0;
    object.GetPathKeyData(linked, count, type, stride);
    assert(linked == keys && count == 2 && type == NiAnimationKey::LINKEY && stride == sizeof(*keys));
    assert(object.m_pfPathLengths && object.m_pfPathLengths[0] == 0);
    assert(std::fabs(object.m_fTotalPathLength - 5.0f) < 1e-5f);
    assert(object.m_pfPathLengths[1] == object.m_fTotalPathLength);
    scene.save(object, record);
    _NiFree_00aa10f0(object.m_pfPathLengths);
    object.m_pfPathLengths = nullptr;
    scene.position->SetKeys(nullptr, 0, NiAnimationKey::NOINTERP);
    FnvKeys::registry = backup;
}
}

int main()
{
    const auto before = NiRefObject::ms_lObjectCount;
    for (const auto& version : versions) {
        checkLookAt(version);
        checkPath(version);
        assert(NiRefObject::ms_lObjectCount == before);
    }
    checkConstantVelocity();
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 path and look-at: legacy flags, typed links, exact saves, registration, equality and path length passed");
}
