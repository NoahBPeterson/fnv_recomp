// Isolated payload test, not a game-link substitute. NiStream, link IDs,
// ownership and byte transfers come from the native Gamebryo providers.
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <cassert>
#include <algorithm>
#include <cfloat>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <memory>
#include <type_traits>
#include <vector>
#define FNV64_NIPOINTER_INLINE_BODIES
#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "NiStream.h"
#include <fnv_native_nistream.h>
#include "NiRTTI.h"
#include "fnv_startup_scene.h"
#include "niblendinterpolator_types_NiBlendInterpolator.h"
#include "niblendinterpolator_types_NiBlendInterpolator__InterpArrayItem.h"
#include "fnv_native_binary_stream.inl"
#include "fnv_native_stream_bytes.h"
#include "NiAccumItem.h"
#include "NiBlendAccumTransformInterpolator.h"
#include "NiBlendQuaternionInterpolator.h"
#include "NiBlendColorInterpolator.h"
#include "NiBlendPoint3Interpolator.h"
#include "NiBoolDataPointer.inl"
#include "NiTrackStream.h"
#include "NiTrackStorage.h"
#include "NiBoolTrack.h"
#include "NiBlendBoolInterpolator.h"
#include "NiBlendFloatInterpolator.h"
#include "NiBoolTimelineInterpolator.h"
#include "NiFloatInterpolator.h"
#include "NiPathInterpolator.h"
#include "NiPathFrame.h"
#include <fnv_asm_helpers.h>
#include "NiPosData.h"
#include "NiRotData.h"
#include "NiNoInterpKeys.h"
#include "NiTransformKeys.h"
#include "NiFloatKey.h"
#include "fnv_native_allocator.h"
// Use the same registry header as NiNoInterpKeys in the generated include tree.
#include <fnv_native_animation_tracks.inl>
#include "NiViewerStrings.h"
#include "fnv_native_viewer_strings.inl"
#include "NiTPrimitiveArray.h"
#include "NiObjectNET.h"
#include "NiInterpController.h"
#include "NiAnimationKey.h"
#include "ni_clone_maps_smoke.inl"
void* __cdecl NiMalloc(unsigned);
void __cdecl _NiFree(void*);
#include "blend_stream_bodies.inl"

using Item = NiBlendInterpolator__InterpArrayItem;
static_assert(sizeof(Item) == 24 && sizeof(NiBlendInterpolator) == 48);
static_assert(sizeof(NiBlendBoolInterpolator) == 0x34 && offsetof(NiBlendBoolInterpolator, m_bBoolValue) == 0x30);
static_assert(sizeof(NiBlendFloatInterpolator) == 0x34 && offsetof(NiBlendFloatInterpolator, m_fFloatValue) == 0x30);
static_assert(sizeof(NiBlendAccumTransformInterpolator) == 0x58 && sizeof(AccumItem) == 0x68);
static_assert(offsetof(NiBlendAccumTransformInterpolator, m_kAccumulatedTransformValue) == 0x30);
static_assert(offsetof(NiBlendAccumTransformInterpolator, m_pkAccumArray) == 0x50);
static_assert(offsetof(NiBlendAccumTransformInterpolator, m_bReset) == 0x54);
static_assert(sizeof(NiBlendColorInterpolator) == 0x44 && sizeof(NiBlendPoint3Interpolator) == 0x40);
static_assert(sizeof(NiColorA) == 16 && offsetof(NiBlendColorInterpolator, m_kColorValue) == 0x30);
static_assert(offsetof(NiBlendColorInterpolator, m_bValidValue) == 0x40);
static_assert(sizeof(NiPoint3) == 12 && offsetof(NiBlendPoint3Interpolator, m_kPoint3Value) == 0x30);
static_assert(offsetof(NiBlendPoint3Interpolator, m_bValidValue) == 0x3c);

// Fail on out-of-scope virtual calls and attempts to open files.
#define UNTESTED(method) method { std::abort(); }
UNTESTED(NiFile* NiFile::GetFile(const char*, OpenMode, unsigned))
NiBoolInterpolator::~NiBoolInterpolator() throw() = default;
NiBoolTimelineInterpolator::~NiBoolTimelineInterpolator() throw() = default;
UNTESTED(void NiBoolInterpolator::Collapse())
UNTESTED(void NiBoolInterpolator::SetActiveTimeRange(float, float))
UNTESTED(NiInterpolator* NiBoolInterpolator::CloneForTimeRange(float, float))
UNTESTED(const NiRTTI* NiBoolTimelineInterpolator::GetRTTI() const)
UNTESTED(void NiBoolTimelineInterpolator::GetViewerStrings(NiViewerStringsArray*))
#define UNTESTED_BOOL_SLOTS(T) \
    UNTESTED(NiObject* T::MakeClone(CloningProcess&)) \
    UNTESTED(bool T::IsEqual(NiObject*) const)
UNTESTED_BOOL_SLOTS(NiBoolInterpolator)
UNTESTED_BOOL_SLOTS(NiBoolTimelineInterpolator)
#undef UNTESTED_BOOL_SLOTS
UNTESTED(NiObject* NiPathInterpolator::MakeClone(CloningProcess&))
UNTESTED(void NiPathInterpolator::SetActiveTimeRange(float, float))
UNTESTED(NiInterpolator* NiPathInterpolator::CloneForTimeRange(float, float))
#undef UNTESTED

namespace {
// Exercise the shared base implementation without giving its pure type
// check any behavior. Slot 57 is tested only on the concrete classes.
static_assert(std::is_abstract_v<NiBlendInterpolator>);
struct BaseBlend final : NiBlendInterpolator
{
    using NiBlendInterpolator::NiBlendInterpolator;
    bool InterpolatorIsCorrectType(NiInterpolator*) override { std::abort(); }
};
static_assert(sizeof(BaseBlend) == sizeof(NiBlendInterpolator));

void checkBlendTypes()
{
    NiBlendBoolInterpolator boolean(false, 0.f, 0);
    NiBlendFloatInterpolator scalar(false, 0.f, 0);
    NiBlendQuaternionInterpolator rotation(false, 0.f, 0), otherRotation(false, 0.f, 0);
    NiBlendPoint3Interpolator point(false, 0.f, 0), otherPoint(false, 0.f, 0);
    NiBlendColorInterpolator color(false, 0.f, 0), otherColor(false, 0.f, 0);
    NiBlendAccumTransformInterpolator transform;
    NiBoolInterpolator boolChild;
    NiFloatInterpolator floatChild;
    struct TypeCase {
        NiObject* object;
        const NiRTTI* type;
        const NiRTTI* parent;
        const char* name;
    };
    const TypeCase cases[] = {
        {&boolChild, &NiBoolInterpolator::ms_RTTI, &NiKeyBasedInterpolator::ms_RTTI, "NiBoolInterpolator"},
        {&floatChild, &NiFloatInterpolator::ms_RTTI, &NiKeyBasedInterpolator::ms_RTTI, "NiFloatInterpolator"},
        {&boolean, &NiBlendBoolInterpolator::ms_RTTI, &NiBlendInterpolator::ms_RTTI, "NiBlendBoolInterpolator"},
        {&scalar, &NiBlendFloatInterpolator::ms_RTTI, &NiBlendInterpolator::ms_RTTI, "NiBlendFloatInterpolator"},
    };
    using GetType = const NiRTTI* (__thiscall*)(const NiObject*);
    for (const auto& item : cases) {
        auto** slots = *reinterpret_cast<void***>(item.object);
        assert(reinterpret_cast<GetType>(slots[2])(item.object) == item.type);
        assert(item.object->GetRTTI() == item.type && !std::strcmp(item.type->m_pcName, item.name));
        assert(item.type->m_pkBaseRTTI == item.parent && item.parent->m_pkBaseRTTI == &NiInterpolator::ms_RTTI);
        assert(item.object->IsKindOfType(item.parent) && item.object->IsKindOfType(&NiObject::ms_RTTI));
        for (const auto& other : cases) {
            assert(item.object->IsKindOfType(other.type) == (item.type == other.type));
            assert(item.object->DynamicCast(other.parent) == (item.parent == other.parent ? item.object : nullptr));
        }
    }
    NiPathInterpolator path;
    NiInterpolator unsupported;
    NiBlendInterpolator* blends[] = {&boolean, &scalar, &rotation, &point, &color, &transform};
    NiInterpolator* children[] = {&boolChild, &floatChild, &otherRotation, &otherPoint, &otherColor, &path};
    using Supports = bool (__thiscall*)(const NiInterpolator*);
    using Accepts = bool (__thiscall*)(NiBlendInterpolator*, NiInterpolator*);
    for (unsigned i = 0; i < 6; ++i) {
        NiBlendInterpolator& blend = *blends[i];
        const NiInterpolator& value = blend;
        const bool supported[] = {
            value.IsBoolValueSupported(), value.IsFloatValueSupported(), value.IsQuaternionValueSupported(),
            value.IsPoint3ValueSupported(), value.IsColorAValueSupported(), value.IsTransformValueSupported(),
        };
        auto** slots = *reinterpret_cast<void***>(&blend);
        auto accepts = reinterpret_cast<Accepts>(slots[57]);
        assert(!blend.InterpolatorIsCorrectType(&unsupported));
        for (unsigned j = 0; j < 6; ++j) {
            bool matches = i == j;
            assert(supported[j] == matches);
            assert(reinterpret_cast<Supports>(slots[41 + j])(&value) == matches);
            assert(blend.InterpolatorIsCorrectType(blends[j]) == matches);
            assert(accepts(&blend, children[j]) == matches);
        }
    }
}

// Observe the PC child-output addresses and changes made during dispatch,
// while keeping the actual pose, last-time and failure logic in the child.
struct BlendFloatChild final : NiFloatInterpolator
{
    using NiFloatInterpolator::NiFloatInterpolator;
    float* expected = nullptr;
    Item* reweight = nullptr;
    bool UpdateFloat(float time, NiObjectNET* target, float& value) override
    {
        assert(!expected || expected == &value);
        bool ok = NiFloatInterpolator::UpdateFloat(time, target, value);
        if (reweight)
            reweight->m_fNormalizedWeight = 0.25f;
        return ok;
    }
};

struct BlendBoolChild final : NiBoolInterpolator
{
    using NiBoolInterpolator::NiBoolInterpolator;
    bool* expected = nullptr;
    Item* reweight = nullptr;
    bool UpdateBool(float time, NiObjectNET* target, bool& value) override
    {
        assert(!expected || expected == &value);
        bool ok = NiBoolInterpolator::UpdateBool(time, target, value);
        if (reweight)
            reweight->m_fNormalizedWeight = 0.25f;
        return ok;
    }
};

void checkScalarBlendUpdates()
{
    NiBlendFloatInterpolator scalar(true, 0.125f, 5);
    NiBlendBoolInterpolator flag(true, 0.125f, 5);
    assert(scalar.m_fFloatValue == -FLT_MAX && flag.m_bBoolValue == 2);
    NiBlendInterpolator* blends[] = {&scalar, &flag};
    for (auto* blend : blends) {
        assert(blend->m_uFlags == 1 && blend->m_fWeightThreshold == 0.125f);
        assert(blend->m_ucArraySize == 5 && !blend->m_ucInterpCount && blend->m_fLastTime == -FLT_MAX);
        for (unsigned i = 0; i < 5; ++i)
            blend->m_pkInterpArray[i] = Item{};
    }
    using FloatSlot = bool (__thiscall*)(NiInterpolator*, float, NiObjectNET*, float&);
    using BoolSlot = bool (__thiscall*)(NiInterpolator*, float, NiObjectNET*, bool&);
    auto updateFloat = reinterpret_cast<FloatSlot>((*reinterpret_cast<void***>(&scalar))[39]);
    auto updateBool = reinterpret_cast<BoolSlot>((*reinterpret_cast<void***>(&flag))[40]);
    float number = 13.f;
    bool bit = true;
    auto update = [&](float time, bool success) {
        assert(updateFloat(&scalar, time, nullptr, number) == success);
        assert(updateBool(&flag, time, nullptr, bit) == success);
        assert(scalar.m_fLastTime == time && flag.m_fLastTime == time);
    };
    auto result = [&](float value, bool state) {
        assert(number == value && scalar.m_fFloatValue == value);
        assert(bit == state && flag.m_bBoolValue == static_cast<unsigned char>(state));
    };
    scalar.m_fFloatValue = 7.f;
    flag.m_bBoolValue = 0;
    update(1.f, false);
    assert(number == 13.f && bit && scalar.m_fFloatValue == 7.f && flag.m_bBoolValue == 0);

    auto* a = new BlendFloatChild(4.f);
    auto* b = new BlendBoolChild(false);
    a->expected = &scalar.m_fFloatValue;
    b->expected = &bit;
    scalar.m_pkSingleInterpolator = a;
    flag.m_pkSingleInterpolator = b;
    for (auto* blend : blends) {
        blend->m_ucSingleIdx = 1;
        blend->m_ucInterpCount = 1;
        blend->m_pkInterpArray[1].m_spControllerInterpolator = blend->m_pkSingleInterpolator;
        blend->m_uFlags |= 4;
    }
    update(2.f, false); // invalid single time leaves both destination and cache alone
    assert(number == 13.f && bit && scalar.m_fFloatValue == 7.f && flag.m_bBoolValue == 0);
    assert(a->m_fLastTime == -FLT_MAX && b->m_fLastTime == -FLT_MAX);
    scalar.m_fSingleTime = flag.m_fSingleTime = -3.f;
    update(3.f, true);
    result(4.f, false);
    assert(a->m_fLastTime == -3.f && b->m_fLastTime == -3.f);
    a->SetFloatValue(8.f);
    b->SetPoseValue(true);
    update(3.f, true); // no same-time shortcut in the parent
    result(8.f, true);
    assert(scalar.m_uFlags == 5 && flag.m_uFlags == 5);
    a->SetFloatValue(-FLT_MAX);
    b->m_bBoolValue = 2;
    update(4.f, false);
    assert(number == -FLT_MAX && scalar.m_fFloatValue == -FLT_MAX && !bit && flag.m_bBoolValue == 2);

    a->expected = nullptr;
    b->expected = nullptr;
    a->SetFloatValue(4.f);
    b->SetPoseValue(true);
    auto* c = new NiFloatInterpolator(12.f);
    auto* d = new NiBoolInterpolator(false);
    scalar.m_pkInterpArray[4].m_spControllerInterpolator = c;
    flag.m_pkInterpArray[4].m_spControllerInterpolator = d;
    for (auto* blend : blends) {
        blend->m_ucInterpCount = 2;
        blend->m_ucSingleIdx = 0xff;
        blend->m_pkSingleInterpolator = nullptr;
        auto* items = blend->m_pkInterpArray;
        items[1].m_fWeight = items[4].m_fWeight = 1.f;
        items[1].m_fEaseSpinner = items[4].m_fEaseSpinner = 1.f;
        items[1].m_fLastEvaluationTime = 9.f;
        items[4].m_fLastEvaluationTime = 11.f;
        items[2].m_fNormalizedWeight = 0.125f; // empty slot, not a failed child
    }
    update(5.f, true);
    result(8.f, true); // exactly half of the normalized weight votes true
    assert(scalar.m_uFlags == 1 && flag.m_uFlags == 1);
    assert(a->m_fLastTime == 9.f && b->m_fLastTime == 9.f);
    assert(c->m_fLastTime == 11.f && d->m_fLastTime == 11.f);

    // Both helpers reload weights after dispatch and start the denominator
    // at one; successful weights need not sum to one.
    a->reweight = &scalar.m_pkInterpArray[1];
    b->reweight = &flag.m_pkInterpArray[1];
    update(6.f, true);
    result(7.f, false);
    for (auto* blend : blends) {
        blend->m_pkInterpArray[1].m_fNormalizedWeight = 0.5f;
        blend->m_pkInterpArray[4].m_fNormalizedWeight = 0.25f;
    }
    a->SetFloatValue(-FLT_MAX);
    b->m_bBoolValue = 2;
    d->SetPoseValue(true);
    update(7.f, true);
    result(4.f, false); // 12 * .25 / (1 - .25), true weight .25 / .75

    a->reweight = b->reweight = nullptr;
    for (auto* blend : blends) {
        blend->m_pkInterpArray[1].m_fNormalizedWeight = 0.75f;
        blend->m_pkInterpArray[1].m_fLastEvaluationTime = -FLT_MAX;
    }
    a->SetFloatValue(8.f);
    b->SetPoseValue(false);
    update(8.f, true);
    result(12.f, true);
    assert(a->m_fLastTime == 9.f && b->m_fLastTime == 9.f);
    c->SetFloatValue(-FLT_MAX);
    d->m_bBoolValue = 2;
    update(9.f, false);
    assert(number == -FLT_MAX && scalar.m_fFloatValue == -FLT_MAX && !bit && flag.m_bBoolValue == 2);

    for (auto* blend : blends) {
        blend->m_uFlags = 0;
        blend->m_pkInterpArray[1].m_fNormalizedWeight = 1.f;
        blend->m_pkInterpArray[4].m_fNormalizedWeight = -1.f;
    }
    c->SetFloatValue(100.f);
    d->SetPoseValue(true);
    update(10.f, true);
    result(8.f, false);
    assert(a->m_fLastTime == 10.f && b->m_fLastTime == 10.f);
    assert(c->m_fLastTime == 11.f && d->m_fLastTime == 11.f);

    // A36BD0 promotes the second weight to one when it falls below the
    // threshold. Its failure leaves a zero divisor despite a valid first child.
    for (auto* blend : blends) {
        blend->m_uFlags = 4;
        blend->m_fWeightThreshold = 0.3f;
        blend->m_pkInterpArray[1].m_fWeight = 4.f;
    }
    c->SetFloatValue(-FLT_MAX);
    d->m_bBoolValue = 2;
    update(12.f, true);
    assert(std::isinf(number) && number > 0.f && scalar.m_fFloatValue == number);
    assert(bit && flag.m_bBoolValue == 1); // NaN is not below 0.5
}

using Bytes = std::vector<unsigned char>;
template<class T> void put(Bytes& bytes, T value)
{
    const auto* src = reinterpret_cast<const unsigned char*>(&value);
    bytes.insert(bytes.end(), src, src + sizeof(value));
}

struct Payload final : NiBinaryStream
{
    Bytes bytes;
    unsigned limit;
    unsigned scalarReads = 0;
    Payload(const Bytes& record, bool write, unsigned length)
        : bytes(record), limit(length)
    {
        if (write)
            std::memset(bytes.data(), 0xcd, bytes.size());
        bytes.push_back(0xa5);
        m_pfnRead = [](NiBinaryStream* io, void* dst, unsigned n, unsigned* width, unsigned count) {
            auto& p = *static_cast<Payload*>(io);
            unsigned size = p.available(n, width, count);
            if (n == 4 && *width == 4)
                ++p.scalarReads;
            std::memcpy(dst, p.bytes.data() + p.GetPosition(), size);
            return size;
        };
        m_pfnWrite = [](NiBinaryStream* io, const void* src, unsigned n, unsigned* width, unsigned count) {
            auto& p = *static_cast<Payload*>(io);
            unsigned size = p.available(n, width, count);
            std::memcpy(p.bytes.data() + p.GetPosition(), src, size);
            return size;
        };
    }
    unsigned available(unsigned n, unsigned* width, unsigned count)
    {
        assert(count == 1 && width && (*width == 1 || *width == 2 || *width == 4));
        assert(GetPosition() <= limit && n % *width == 0);
        return (std::min)(n, limit - GetPosition());
    }
};

void checkLinkLists()
{
    Bytes record;
    for (unsigned word : {0u, 3u, 7u, 0xffffffffu, 13u, 1u, 42u})
        put(record, word);
    Payload input(record, false, static_cast<unsigned>(record.size()));
    NiStream stream;
    stream.m_pkIstr = &input;
    // A4F6AC needs the immediate count; subsequent LinkObject calls still
    // consume the count blocks and IDs independently, including empty lists.
    assert(stream.ReadMultipleLinkIDs() == 0);
    assert(input.GetPosition() == 4 && stream.m_kLinkIDs.m_uiUsed == 0);
    assert(stream.ReadMultipleLinkIDs() == 3);
    assert(input.GetPosition() == 20);
    stream.ReadLinkArray();
    stream.m_pkIstr = nullptr;
    assert(input.GetPosition() == record.size() && input.bytes.back() == 0xa5);
    assert(stream.m_uiLinkBlockIndex == 0 && stream.m_uiLinkIndex == 0);
    assert(stream.m_kLinkIDBlocks.m_uiUsed == 3);
    for (unsigned count : {0u, 3u, 1u})
        assert(stream.GetLinkID() == count);
    assert(stream.m_uiLinkIndex == 0 && stream.m_kLinkIDs.m_uiUsed == 4);
    unsigned index = 0;
    for (unsigned id : {7u, 0xffffffffu, 13u, 42u})
        assert(stream.m_kLinkIDs.m_pBase[index++] == id);
}

void transfer(NiStream& stream, NiObject& object, const Bytes& record, bool write, unsigned length)
{
    Payload payload(record, write, length);
    auto& port = write ? stream.m_pkOstr : stream.m_pkIstr;
    port = &payload;
    bool failed = false;
    try
    {
        if (write)
            object.SaveBinary(stream);
        else
            object.LoadBinary(stream);
    }
    catch (const std::runtime_error&) { failed = true; }
    port = nullptr;
    assert(failed == (length < record.size()));
    assert(payload.GetPosition() == length && payload.bytes.back() == 0xa5);
    if (write)
        assert(std::memcmp(payload.bytes.data(), record.data(), length) == 0);
}

// PC 0xA37EC0: one active entry, one hole. Slot count and active count
// must not be interchanged. Slot 1 and the trailing link point to ID 0.
Bytes blendPayload(bool managed)
{
    Bytes bytes;
    put<unsigned char>(bytes, managed ? 3 : 2);
    put<unsigned char>(bytes, 2);
    put(bytes, 0.125f);
    if (managed)
        return bytes;
    put<unsigned char>(bytes, 1);
    put<unsigned char>(bytes, 1);
    put<char>(bytes, 7);
    put<char>(bytes, -8);
    for (float f : {2.5f, 3.75f, 4.5f, 0.875f})
        put(bytes, f);
    put(bytes, 0xffffffffu);
    put(bytes, 0.25f);
    put(bytes, 0.f);
    put<char>(bytes, -128);
    put(bytes, 0.5f);
    put(bytes, 0u);
    put(bytes, 0.75f);
    put(bytes, 1.f);
    put<char>(bytes, 7);
    put(bytes, 0.625f);
    put(bytes, 0u);
    return bytes;
}

template<class Blend, class Value>
void checkCachedBlendLifecycle(const char* name, Value Blend::*field, const Value& invalid, const Value& value)
{
    constexpr bool color = std::is_same_v<Blend, NiBlendColorInterpolator>;
    constexpr bool point = std::is_same_v<Blend, NiBlendPoint3Interpolator>;
    auto equal = [](const Value& a, const Value& b) {
        if constexpr (std::is_same_v<Value, NiQuaternion>)
            return QuaternionEqual(a, b);
        else
            return a == b;
    };
    assert(!FnvNif::FindFactory(name));
    assert(NiStream::RegisterObjectLoader(name, Blend::CreateObject) == 0);
    auto factory = FnvNif::FindFactory(name);
    assert(factory == Blend::CreateObject);
    NiPointer<NiObject> owner(factory());
    NiStream::UnregisterObjectLoader(name);
    assert(!FnvNif::FindFactory(name));
    assert(owner && owner->GetRefCount() == 1 && owner->GetRTTI() == &Blend::ms_RTTI);
    auto& source = *static_cast<Blend*>(owner.m_pObject);
    assert(!source.m_uFlags && !source.m_ucArraySize && !source.m_pkInterpArray && !source.m_ucInterpCount);
    assert(source.m_ucSingleIdx == 0xff && !source.m_pkSingleInterpolator && source.m_fWeightThreshold == 0.f);
    assert(source.m_fLastTime == -FLT_MAX && equal(invalid, source.*field));
    if constexpr (color || point) {
        assert(!source.m_bValidValue);
        source.m_bValidValue = 0xa5; // copied verbatim but ignored by equality
    }

    Blend peer(false, 0.f, 0);
    NiInterpolator other;
    assert(!owner->IsEqual(nullptr) && !owner->IsEqual(&other) && owner->IsEqual(&peer));
    source.*field = value;
    assert(!owner->IsEqual(&peer));
    peer.*field = value;
    assert(owner->IsEqual(&peer));
    peer.m_fWeightThreshold = 0.25f;
    assert(!owner->IsEqual(&peer));

    NiStream stream;
    auto* child = new Blend(false, 0.f, 0);
    assert(stream.RegisterSaveObject(child));
    for (bool managed : {false, true}) {
        for (const Value& sample : {invalid, value}) {
            Bytes record = blendPayload(managed);
            if constexpr (color) {
                for (float component : {sample.r, sample.g, sample.b, sample.a})
                    put(record, component);
            } else if constexpr (point) {
                for (float component : {sample.x, sample.y, sample.z})
                    put(record, component);
            } else if constexpr (std::is_same_v<Value, NiQuaternion>) {
                for (float component : {sample.m_fW, sample.m_fX, sample.m_fY, sample.m_fZ})
                    put(record, component);
            } else
                put(record, sample);
            const unsigned length = (managed ? 6u : 64u) + sizeof(Value);
            transfer(stream, source, record, false, length);
            assert(equal(sample, source.*field) && source.m_ucArraySize == 2);
            if constexpr (color || point)
                assert(source.m_bValidValue == (sample == invalid ? 0xa5 : 1));
            assert(source.m_pkSingleInterpolator == (managed ? nullptr : child));
            assert(child->GetRefCount() == (managed ? 1 : 2));
            transfer(stream, source, record, true, length);
        }

        // The non-managed clone copies evaluation times even though the
        // wire record omits them. Managed arrays copy no child state.
        if (!managed)
            for (unsigned i = 0; i < 2; ++i)
                source.m_pkInterpArray[i].m_fLastEvaluationTime = 4.f + i;
        source.m_fLastTime = 11.f;
        if constexpr (color || point)
            source.m_bValidValue = 0xa5;
        TestContext context;
        NiPointer<NiObject> clone(owner->MakeClone(context));
        NiObject* mapped = nullptr;
        assert(owner->FindClone(context, mapped) && mapped == clone.m_pObject);
        assert(clone && clone.m_pObject != owner.m_pObject && clone->GetRTTI() == &Blend::ms_RTTI);
        auto& copy = *static_cast<Blend*>(clone.m_pObject);
        assert(equal(value, copy.*field) && copy.m_fLastTime == -FLT_MAX);
        if constexpr (color || point)
            assert(copy.m_bValidValue == 0xa5);
        assert(copy.m_uFlags == source.m_uFlags && copy.m_fWeightThreshold == 0.125f);
        assert(copy.m_ucArraySize == 2 && copy.m_pkInterpArray != source.m_pkInterpArray);
        assert(copy.m_ucInterpCount == (managed ? 0 : 1) && copy.m_ucSingleIdx == (managed ? 0xff : 1));
        assert(!copy.m_pkSingleInterpolator && !copy.m_pkInterpArray[0].m_spControllerInterpolator);
        auto* nested = copy.m_pkInterpArray[1].m_spControllerInterpolator.m_pObject;
        if (managed) {
            assert(!nested && !child->FindClone(context, mapped));
        } else {
            assert(nested && nested != child && child->FindClone(context, mapped) && mapped == nested);
            assert(copy.m_pkInterpArray[1].m_fLastEvaluationTime == 5.f);
        }
        owner->ProcessClone(context);
        assert(NiObject::HasProcessedClone(owner.m_pObject, context));
        assert(copy.m_pkSingleInterpolator == nested && child->GetRefCount() == (managed ? 1 : 2));
        source.*field = invalid;
        assert(equal(value, copy.*field));
    }
}

void checkScalarBlendObjects()
{
    checkCachedBlendLifecycle("NiBlendBoolInterpolator", &NiBlendBoolInterpolator::m_bBoolValue,
                              NiInterpolator::INVALID_BOOL, static_cast<unsigned char>(0xfe));
    checkCachedBlendLifecycle("NiBlendFloatInterpolator", &NiBlendFloatInterpolator::m_fFloatValue,
                              NiInterpolator::INVALID_FLOAT, -6.25f);

    NiBlendFloatInterpolator left(false, 0.f, 0), right(false, 0.f, 0);
    left.m_fFloatValue = -0.f;
    right.m_fFloatValue = 0.f;
    assert(left.IsEqual(&right));
    NiStream stream;
    Bytes record = blendPayload(true);
    record[1] = 0; // zero slots, so no uninitialized item fields enter equality
    put(record, 0x7fc01234u);
    for (auto* item : {&left, &right}) {
        transfer(stream, *item, record, false, 10);
        assert(std::isnan(item->m_fFloatValue));
        transfer(stream, *item, record, true, 10);
    }
    assert(!left.IsEqual(&right) && !right.IsEqual(&left));

    // Unlike the base payload, the trailing float advances by the callback's
    // actual byte count and does not throw on a short transfer.
    for (unsigned cut = 6; cut < 10; ++cut) {
        Payload out(record, true, cut);
        stream.m_pkOstr = &out;
        left.SaveBinary(stream);
        stream.m_pkOstr = nullptr;
        assert(out.GetPosition() == cut && out.bytes[cut] == 0xcd);
        assert(!std::memcmp(out.bytes.data(), record.data(), cut));
        Payload in(record, false, cut);
        stream.m_pkIstr = &in;
        right.m_fFloatValue = 1.f;
        right.LoadBinary(stream);
        stream.m_pkIstr = nullptr;
        float expected = 1.f;
        std::memcpy(&expected, record.data() + 6, cut - 6);
        assert(in.GetPosition() == cut && !std::memcmp(&right.m_fFloatValue, &expected, sizeof(float)));
    }
}

void checkColorBlend()
{
    const NiColorA first(4.f, 8.f, -4.f, 0.f), second(12.f, -12.f, 6.f, 3.f);
    const NiColorA invalid = NiInterpolator::INVALID_COLOR;
    checkCachedBlendLifecycle("NiBlendColorInterpolator", &NiBlendColorInterpolator::m_kColorValue,
                              invalid, second);

    // A56110 passes the cache directly. A561C0 uses fresh zeroed scratch
    // space and reloads the item's weight after each virtual child call.
    struct Source final : NiInterpolator
    {
        NiColorA sample;
        NiColorA* direct = nullptr;
        Item* reweight = nullptr;
        unsigned calls = 0;
        bool success = true;
        bool IsColorAValueSupported() const override { return true; }
        bool UpdateColorA(float time, NiObjectNET*, NiColorA& value) override
        {
            assert(direct ? &value == direct : value == NiColorA());
            ++calls;
            m_fLastTime = time;
            value = sample;
            if (reweight)
                reweight->m_fNormalizedWeight = 0.25f;
            return success;
        }
    };

    NiBlendColorInterpolator color(true, 0.125f, 5);
    auto* items = color.m_pkInterpArray;
    for (unsigned i = 0; i < 5; ++i)
        items[i] = Item{};
    using ColorSlot = bool (__thiscall*)(NiInterpolator*, float, NiObjectNET*, NiColorA&);
    auto slot = reinterpret_cast<ColorSlot>((*reinterpret_cast<void***>(&color))[36]);
    NiColorA out = first;
    color.m_kColorValue = second;
    color.m_bValidValue = 0xa5;
    color.m_uFlags |= 4;
    auto update = [&](float time, bool ok, unsigned char valid) {
        assert(slot(&color, time, nullptr, out) == ok);
        assert(color.m_fLastTime == time && color.m_bValidValue == valid);
    };
    auto result = [&](const NiColorA& expected) {
        assert(out == expected && color.m_kColorValue == expected);
    };
    update(1.f, false, 0xa5);
    assert(out == first && color.m_kColorValue == second && color.m_uFlags == 5);

    auto* a = new Source;
    a->sample = first;
    a->direct = &color.m_kColorValue;
    items[1].m_spControllerInterpolator = a;
    color.m_pkSingleInterpolator = a;
    color.m_ucSingleIdx = 1;
    color.m_ucInterpCount = 1;
    update(2.f, false, 0xa5);
    assert(!a->calls && out == first && color.m_kColorValue == second);
    color.m_fSingleTime = -3.f;
    update(3.f, true, 0xa5);
    result(first);
    assert(a->calls == 1 && a->m_fLastTime == -3.f && color.m_uFlags == 5);
    a->success = false;
    update(3.f, false, 0xa5); // repeated parent time still dispatches
    result(invalid);
    assert(a->calls == 2);

    a->direct = nullptr;
    a->success = true;
    auto* b = new Source;
    b->sample = second;
    items[4].m_spControllerInterpolator = b;
    color.m_pkSingleInterpolator = nullptr;
    color.m_ucSingleIdx = 0xff;
    color.m_ucInterpCount = 2;
    items[1].m_fWeight = items[4].m_fWeight = 1.f;
    items[1].m_fEaseSpinner = items[4].m_fEaseSpinner = 1.f;
    items[1].m_fLastEvaluationTime = 9.f;
    items[4].m_fLastEvaluationTime = 11.f;
    items[2].m_fNormalizedWeight = 0.125f; // empty slot
    update(4.f, true, 1);
    result(NiColorA(8.f, -2.f, 1.f, 1.5f));
    assert(color.m_uFlags == 1 && a->m_fLastTime == 9.f && b->m_fLastTime == 11.f);
    a->reweight = &items[1];
    update(5.f, true, 1);
    result(NiColorA(7.f, -4.f, 2.f, 1.5f));
    items[1].m_fNormalizedWeight = 0.5f;
    items[4].m_fNormalizedWeight = 0.25f;
    a->success = false;
    update(6.f, true, 1);
    result(NiColorA(4.f, -4.f, 2.f, 1.f)); // second * .25 / (1 - .25)
    a->reweight = nullptr;
    a->success = true;
    items[1].m_fNormalizedWeight = 0.75f;
    items[1].m_fLastEvaluationTime = -FLT_MAX;
    update(7.f, true, 1);
    result(second);
    b->success = false;
    update(8.f, false, 0);
    result(invalid);
    assert(a->calls == 5 && b->calls == 5);

    color.m_uFlags = 0;
    items[1].m_fNormalizedWeight = 1.f;
    items[4].m_fNormalizedWeight = -1.f;
    update(12.f, true, 1);
    result(first);
    assert(a->m_fLastTime == 12.f && b->calls == 5);
    items[4].m_fNormalizedWeight = 1.f;
    update(13.f, true, 1); // failed unit weight leaves a zero divisor
    assert(std::isinf(out.r) && out.r > 0.f && std::isinf(out.b) && out.b < 0.f && std::isnan(out.a));
}

void checkPointBlend()
{
    auto xyz = [](float x, float y, float z) {
        NiPoint3 p;
        p.x = x;
        p.y = y;
        p.z = z;
        return p;
    };
    const NiPoint3 first = xyz(4.f, 0.f, -4.f), second = xyz(5.f, 12.f, -6.f);
    const NiPoint3 invalid = NiInterpolator::INVALID_POINT3;
    checkCachedBlendLifecycle("NiBlendPoint3Interpolator", &NiBlendPoint3Interpolator::m_kPoint3Value,
                              invalid, second);

    struct Source final : NiInterpolator
    {
        NiPoint3 sample;
        NiPoint3* cache;
        Item* reweight = nullptr;
        unsigned calls = 0;
        bool single = false, success = true;
        bool IsPoint3ValueSupported() const override { return true; }
        bool UpdatePoint3(float time, NiObjectNET*, NiPoint3& value) override
        {
            assert((&value == cache) == single); // multi-child scratch is uninitialized
            ++calls;
            m_fLastTime = time;
            value = sample;
            if (reweight)
                reweight->m_fNormalizedWeight = 0.25f;
            return success;
        }
    };
    NiBlendPoint3Interpolator point(true, 0.125f, 5);
    auto* items = point.m_pkInterpArray;
    for (unsigned i = 0; i < 5; ++i)
        items[i] = Item{};
    using PointSlot = bool (__thiscall*)(NiInterpolator*, float, NiObjectNET*, NiPoint3&);
    auto slot = reinterpret_cast<PointSlot>((*reinterpret_cast<void***>(&point))[37]);
    NiPoint3 out = first;
    point.m_kPoint3Value = second;
    point.m_bValidValue = 0xa5;
    point.m_uFlags |= 4;
    auto update = [&](float time, bool ok, unsigned char valid) {
        assert(slot(&point, time, nullptr, out) == ok);
        assert(point.m_fLastTime == time && point.m_bValidValue == valid);
    };
    auto result = [&](const NiPoint3& expected) {
        assert(expected == out && expected == point.m_kPoint3Value);
    };
    update(1.f, false, 0xa5);
    assert(first == out && second == point.m_kPoint3Value && point.m_uFlags == 5);
    auto* a = new Source;
    a->cache = &point.m_kPoint3Value;
    a->single = true;
    a->sample = first;
    items[1].m_spControllerInterpolator = a;
    point.m_pkSingleInterpolator = a;
    point.m_ucSingleIdx = 1;
    point.m_ucInterpCount = 1;
    update(2.f, false, 0xa5);
    assert(!a->calls && first == out && second == point.m_kPoint3Value);
    point.m_fSingleTime = -3.f;
    update(3.f, true, 0xa5);
    result(first);
    assert(a->m_fLastTime == -3.f && point.m_uFlags == 5);
    a->success = false;
    update(3.f, false, 0xa5);
    result(invalid);
    assert(a->calls == 2);

    a->single = false;
    a->success = true;
    auto* b = new Source;
    b->cache = &point.m_kPoint3Value;
    b->sample = second;
    items[4].m_spControllerInterpolator = b;
    point.m_pkSingleInterpolator = nullptr;
    point.m_ucSingleIdx = 0xff;
    point.m_ucInterpCount = 2;
    items[1].m_fWeight = items[4].m_fWeight = 1.f;
    items[1].m_fEaseSpinner = items[4].m_fEaseSpinner = 1.f;
    items[1].m_fLastEvaluationTime = 9.f;
    items[4].m_fLastEvaluationTime = 11.f;
    items[2].m_fNormalizedWeight = 0.125f; // hole
    update(4.f, true, 1);
    result(xyz(4.5f, 6.f, -5.f));
    assert(point.m_uFlags == 1 && a->m_fLastTime == 9.f && b->m_fLastTime == 11.f);
    a->reweight = &items[1];
    update(5.f, true, 1);
    result(xyz(3.5f, 6.f, -4.f));
    items[1].m_fNormalizedWeight = 0.5f;
    items[4].m_fNormalizedWeight = 0.25f;
    a->success = false;
    update(6.f, true, 1);
    // A55DBA stores a float reciprocal before scaling. 1.25 / .75 directly is one ULP lower.
    result(xyz(1.66666675f, 4.f, -2.f));
    a->reweight = nullptr;
    a->success = true;
    items[1].m_fNormalizedWeight = 0.75f;
    items[1].m_fLastEvaluationTime = -FLT_MAX;
    update(7.f, true, 1);
    result(second);
    b->success = false;
    update(8.f, false, 0);
    result(invalid);
    assert(a->calls == 5 && b->calls == 5);
    point.m_uFlags = 0;
    items[1].m_fNormalizedWeight = 1.f;
    items[4].m_fNormalizedWeight = -1.f;
    update(12.f, true, 1);
    result(first);
    assert(a->m_fLastTime == 12.f && b->calls == 5);
    items[4].m_fNormalizedWeight = 1.f;
    update(13.f, true, 1);
    assert(std::isinf(out.x) && out.x > 0.f && std::isnan(out.y) && std::isinf(out.z) && out.z < 0.f);
}

// The derived PC streams append one scalar per component. Only a non-sentinel
// payload sets validity; the loader never clears a previously valid value.
void checkValueBlends()
{
    NiStream stream;
    for (int changed : {-1, 0, 1, 2, 3})
    {
        NiBlendColorInterpolator color(false, 0.f, 0);
        NiBlendPoint3Interpolator point(false, 0.f, 0);
        assert(!color.m_bValidValue && !point.m_bValidValue);
        for (int pass : {0, 1})
        {
            Bytes data = blendPayload(true);
            for (int n = 0; n < 4; ++n)
            {
                put(data, !pass && n == changed ? n + 0.5f : -FLT_MAX);
                if (n == 2)
                {
                    transfer(stream, point, data, false, 18);
                    assert(!std::memcmp(&point.m_kPoint3Value, data.data() + 6, 12));
                    assert(point.m_bValidValue == (changed >= 0 && changed < 3 ? 1 : 0));
                    transfer(stream, point, data, true, 18);
                }
            }
            transfer(stream, color, data, false, 22);
            assert(!std::memcmp(&color.m_kColorValue, data.data() + 6, 16));
            assert(color.m_bValidValue == (changed >= 0 ? 1 : 0));
            transfer(stream, color, data, true, 22);
        }
    }
}

// Use the game's factory bodies and registry, without starting the other
// animation classes. Their 71 entry points are checked in the SDM object.
void checkBaseAnimation()
{
    static_assert(sizeof(NiInterpolator) == 0x0c && sizeof(NiKeyBasedInterpolator) == 0x0c);
    NiInterpolator base, other;
    NiInterpolator* p = &base;
    assert(p->m_fLastTime == -FLT_MAX);
    assert(p->GetRTTI() == &NiInterpolator::ms_RTTI);
    assert(p->GetRTTI()->m_pkBaseRTTI == &NiObject::ms_RTTI);
    assert(NiKeyBasedInterpolator::ms_RTTI.m_pkBaseRTTI == p->GetRTTI());
    assert(!p->IsPoint3ValueSupported() && !p->IsTransformValueSupported() && !p->IsColorAValueSupported());
    assert(!p->IsFloatValueSupported() && !p->IsQuaternionValueSupported() && !p->IsBoolValueSupported());
    assert(!p->IsNiBoolInterpolator() && !p->AlwaysUpdate());
    assert(p->ResolveTargetObject(nullptr) && p->SetUpDependencies());
    p->m_fLastTime = 1.5f;
    bool flag = true;
    float f = 19.f, a = 1.f, b = 2.f;
    assert(!p->UpdateFloat(3.f, nullptr, f) && f == 19.f);
    assert(!p->UpdateBool(4.f, nullptr, flag) && flag);
    p->Collapse();
    p->SetActiveTimeRange(22.f, 44.f);
    p->GetInterpolatorTimeRange(a, b);
    assert(!a && !b && p->m_fLastTime == 1.5f && p->IsEqual(&other) && !p->IsEqual(nullptr));
    NiViewerStringsArray lines(0, 2);
    p->GetViewerStrings(&lines);
    assert(lines.m_usSize == 4 && !std::strcmp(lines.m_pBase[3], "--- NiInterpolator ---"));
    for (unsigned i = 0; i != lines.m_usSize; ++i)
        _NiFree_00aa10f0(const_cast<char*>(lines.m_pBase[i]));

    struct Probe final : NiInterpolator
    {
        NiInterpolator* result = nullptr;
        unsigned calls = 0;
        NiObject* MakeClone(CloningProcess&) override { return result; }
        bool SetUpDependencies() override { ++calls; return false; }
    } source, copy;
    source.result = &copy;
    assert(source.CloneForTimeRange(7.f, 12.f) == &copy);
    assert(!source.calls && copy.calls == 1);
}

void checkChannel(NiKeyBasedInterpolator& item, NiAnimationKey::KeyContent content, bool posed,
                  const void* keys = nullptr, unsigned count = 0,
                  NiAnimationKey::KeyType type = NiAnimationKey::NOINTERP, unsigned char stride = 0)
{
    const bool boolean = content == NiAnimationKey::BOOLKEY;
    assert(item.IsBoolValueSupported() == boolean && item.IsFloatValueSupported() == !boolean);
    assert(item.IsNiBoolInterpolator() == (boolean ? &item : nullptr));
    assert(item.GetKeyChannelCount() == 1);
    for (unsigned short channel : {0, 0xffff})
    {
        assert(item.GetColorKeyCount(channel) == count);
        assert(item.GetKeyType(channel) == type && item.GetKeyContent(channel) == content);
        assert(item.GetChannelKeys(channel) == keys && item.GetColorKeySize(channel) == stride);
        assert(item.GetChannelPosed(channel) == posed);
    }
}

void checkScalarPoses()
{
    NiFloatInterpolator empty(nullptr);
    checkChannel(empty, NiAnimationKey::FLOATKEY, false);
    assert(!empty.m_spFloatData && !empty.m_uiLastIdx && empty.m_fFloatValue == -FLT_MAX);
    float output = 8.f;
    assert(!empty.UpdateFloat(3.f, nullptr, output) && output == 8.f && empty.m_fLastTime == -FLT_MAX);
    for (float pose : {0.f, -3.25f, 42.f}) {
        NiFloatInterpolator scalar(pose);
        NiInterpolator& sampler = scalar;
        assert(!scalar.m_spFloatData && !scalar.m_uiLastIdx && scalar.m_fFloatValue == pose);
        assert(scalar.m_fLastTime == -FLT_MAX);
        checkChannel(scalar, NiAnimationKey::FLOATKEY, true);
        for (float time : {1.f, 1.f, -2.f}) {
            output = -9.f;
            assert(sampler.UpdateFloat(time, nullptr, output) && output == pose && scalar.m_fLastTime == time);
        }
    }
    for (bool pose : {false, true}) {
        NiBoolInterpolator flag(pose);
        NiInterpolator& sampler = flag;
        assert(!flag.m_spBoolData && !flag.m_uiLastIdx && flag.m_bBoolValue == static_cast<unsigned char>(pose));
        checkChannel(flag, NiAnimationKey::BOOLKEY, true);
        bool out = !pose;
        assert(sampler.UpdateBool(2.f, nullptr, out) && out == pose && flag.m_fLastTime == 2.f);
    }
}

void checkFloatSampling()
{
    NiFloatInterpolator item;
    NiInterpolator& sampler = item;
    float value = 9.0f;
    item.m_fLastTime = 3.0f;
    assert(!sampler.UpdateFloat(5, nullptr, value) && value == 9 && item.m_fLastTime == 3);
    assert(!sampler.UpdateFloat(3, nullptr, value) && value == -FLT_MAX);
    assert(NiFloatKey::GetValueAtTime(0, nullptr, NiAnimationKey::NOINTERP, 0, 0) == 0);

    for (auto type : {NiAnimationKey::LINKEY, NiAnimationKey::STEPKEY, NiAnimationKey::BEZKEY, NiAnimationKey::TCBKEY})
    {
        FnvKeys::RegisterTrack(type);
        const auto stride = FnvKeys::registry.sizes[type];
        auto allocate = FnvKeys::FloatOp<void* (*)(unsigned)>(FnvKeys::Allocate, type);
        auto* keys = static_cast<unsigned char*>(allocate(3));
        for (unsigned i = 0; i < 3; ++i)
        {
            float fields[] = {float(1 + 2 * i), float(2 + 4 * i), 0, 0, 0, 0, 0};
            if (stride == 16 || stride == 28)
            {
                fields[stride / 4 - 2] = 2; // incoming
                fields[stride / 4 - 1] = 4; // outgoing
            }
            std::memcpy(keys + i * stride, fields, stride);
        }
        auto* track = new NiFloatData;
        track->ReplaceAnim(reinterpret_cast<TimedAnimationKey*>(keys), 3, type);
        item.m_spFloatData = track;
        item.m_uiLastIdx = 0;
        item.m_fLastTime = -FLT_MAX;
        const float mid = type == NiAnimationKey::STEPKEY ? 2 : type == NiAnimationKey::LINKEY ? 4 : 4.25f;
        assert(NiFloatKey::GetValueAtTime(0, keys, type, 3, stride) == 2);
        assert(NiFloatKey::GetValueAtTime(6, keys, type, 3, stride) == 10);
        assert(NiFloatKey::GetValueAtTime(2, keys, type, 3, stride) == mid);
        assert(sampler.UpdateFloat(2, nullptr, value) && value == mid && item.m_uiLastIdx == 0);
        item.m_fFloatValue = 91;
        assert(sampler.UpdateFloat(2, nullptr, value) && value == 91);
        assert(sampler.UpdateFloat(3, nullptr, value) && value == 6 && item.m_uiLastIdx == 0);
        assert(sampler.UpdateFloat(4, nullptr, value) && value == mid + 4 && item.m_uiLastIdx == 1);
        assert(sampler.UpdateFloat(6, nullptr, value) && value == 10 && item.m_uiLastIdx == 2);
        assert(sampler.UpdateFloat(7, nullptr, value) && value == 10 && item.m_uiLastIdx == 2);
        assert(sampler.UpdateFloat(-FLT_MAX, nullptr, value) && value == 2 && item.m_uiLastIdx == 2);
        assert(NiFloatKey::InterpolatePosition(6, keys, type, 1, item.m_uiLastIdx, stride) == 2);
        assert(item.m_uiLastIdx == 2);
        assert(sampler.UpdateFloat(0, nullptr, value) && item.m_uiLastIdx == 0);
        if (type == NiAnimationKey::LINKEY)
            assert(value == 0); // live samples extrapolate; insertion above clamps to 2.
        assert(sampler.UpdateFloat(4, nullptr, value) && item.m_uiLastIdx == 1);
        NiPointer<NiFloatData> keep(track);
        assert(track->GetRefCount() == 2);
        item.SetFloatValue(-2.5f);
        assert(!item.m_spFloatData && track->GetRefCount() == 1 && track->m_uiNumKeys == 3);
        assert(item.m_uiLastIdx == 1 && item.m_fLastTime == 4.f);
        checkChannel(item, NiAnimationKey::FLOATKEY, true);
        assert(sampler.UpdateFloat(4, nullptr, value) && value == -2.5f);
        assert(sampler.UpdateFloat(5, nullptr, value) && value == -2.5f && item.m_uiLastIdx == 1);
    }
}

void checkScalarViewer(NiObject& object, const char* title, const char* value, const char* field, void* data)
{
    NiViewerStringsArray lines(0, 2);
    object.GetViewerStrings(&lines);
    assert(lines.m_usSize == 8 && lines.m_usESize == 8);
    char address[48];
    sprintf_s(address, "%s = %p", field, data);
    const char* expected[] = {"--- NiInterpolator ---", "--- NiKeyBasedInterpolator ---", title, value, address};
    for (unsigned i = 0; i < lines.m_usSize; ++i) {
        auto* text = lines.m_pBase[i];
        assert(text && FnvMemory::Size(text) > std::strlen(text));
        if (i >= 3)
            assert(!std::strcmp(text, expected[i - 3]));
        _NiFree_00aa10f0(const_cast<char*>(text));
    }
}

void checkFloatStreams()
{
    static_assert(sizeof(NiFloatInterpolator) == 0x18);
    static_assert(offsetof(NiFloatInterpolator, m_fFloatValue) == 0xc);
    static_assert(offsetof(NiFloatInterpolator, m_spFloatData) == 0x10);
    static_assert(offsetof(NiFloatInterpolator, m_uiLastIdx) == 0x14);
    const char* name = "NiFloatInterpolator";
    assert(!FnvNif::FindFactory(name));
    assert(NiStream::RegisterObjectLoader(name, NiFloatInterpolator::CreateObject) == 0);
    auto factory = FnvNif::FindFactory(name);
    assert(factory == NiFloatInterpolator::CreateObject);
    NiPointer<NiObject> owner(factory());
    NiStream::UnregisterObjectLoader(name);
    assert(!FnvNif::FindFactory(name));
    auto* item = static_cast<NiFloatInterpolator*>(owner.m_pObject);
    assert(item && item->m_fFloatValue == -FLT_MAX && !item->m_uiLastIdx);
    assert(owner->GetRTTI() == &NiFloatInterpolator::ms_RTTI);
    checkChannel(*item, NiAnimationKey::FLOATKEY, false);

    NiPointer<NiFloatData> first(new NiFloatData), second(new NiFloatData);
    {
        NiFloatInterpolator temp(first.m_pObject);
        assert(first->GetRefCount() == 2);
    }
    assert(first->GetRefCount() == 1);
    {
        NiStream stream;
        assert(item->RegisterStreamables(stream) && !item->RegisterStreamables(stream));
        assert(stream.RegisterSaveObject(first.m_pObject) && stream.RegisterSaveObject(second.m_pObject));
        const auto cursor = stream.m_uiLinkIndex;
        for (unsigned id : {1u, 1u, 2u, 0xffffffffu, 1u})
        {
            Bytes record;
            put(record, -7.75f);
            put(record, id);
            transfer(stream, *item, record, false, 8);
            item->LinkObject(stream);
            assert(item->m_fFloatValue == -7.75f && cursor == stream.m_uiLinkIndex);
            assert(first->GetRefCount() == 2u + (id == 1) && second->GetRefCount() == 2u + (id == 2));
            checkChannel(*item, NiAnimationKey::FLOATKEY, id == 0xffffffffu);
            transfer(stream, *item, record, true, 8);
        }
    }
    assert(first->GetRefCount() == 2 && second->GetRefCount() == 1);
    {
        NiStream stream;
        assert(item->RegisterStreamables(stream) && !item->RegisterStreamables(stream));
        assert(stream.GetLinkIDFromObject(first.m_pObject) == 1 && first->GetRefCount() == 3);
    }
    item->m_fLastTime = 8.f;
    item->m_uiLastIdx = 37;
    checkScalarViewer(*item, "--- NiFloatInterpolator ---", "m_fFloatValue = -7.75", "m_spFloatData", first.m_pObject);
    {
        TestContext context;
        NiPointer<NiObject> result(owner->MakeClone(context));
        NiObject* mapped = nullptr;
        assert(result.m_pObject != item && item->FindClone(context, mapped) && mapped == result.m_pObject);
        assert(result->GetRTTI() == owner->GetRTTI());
        auto* copy = static_cast<NiFloatInterpolator*>(mapped);
        assert(copy && copy->m_fFloatValue == -7.75f && copy->m_uiLastIdx == 37);
        assert(copy->m_fLastTime == -FLT_MAX && copy->m_spFloatData.m_pObject == first.m_pObject);
        assert(first->GetRefCount() == 3);
        copy->m_uiLastIdx = 0;
        assert(item->m_uiLastIdx == 37);
    }
    assert(first->GetRefCount() == 2);
    item->SetFloatValue(42.f);
    item->Collapse();
    assert(!item->m_spFloatData && first->GetRefCount() == 1 && item->m_fFloatValue == 42.f);
    assert(item->m_uiLastIdx == 37 && item->m_fLastTime == 8.f);
    item->m_spFloatData = first.m_pObject;
    item->Collapse();
    assert(!item->m_spFloatData && item->m_fFloatValue == -FLT_MAX);

    for (auto type : {NiAnimationKey::LINKEY, NiAnimationKey::STEPKEY, NiAnimationKey::BEZKEY, NiAnimationKey::TCBKEY})
    {
        FnvKeys::RegisterTrack(type);
        auto allocate = FnvKeys::FloatOp<void* (*)(unsigned)>(FnvKeys::Allocate, type);
        const auto stride = FnvKeys::registry.sizes[type];
        for (unsigned n : {1u, 2u, 3u})
        {
            auto* keys = static_cast<unsigned char*>(allocate(n));
            for (unsigned i = 0; i < n; ++i)
            {
                const float fields[] = {float(i), i == 2 ? 0.f : 9.f};
                std::memcpy(keys + i * stride, fields, sizeof(fields));
            }
            first->ReplaceAnim(reinterpret_cast<TimedAnimationKey*>(keys), n, type);
            item->m_spFloatData = first.m_pObject;
            checkChannel(*item, NiAnimationKey::FLOATKEY, false, keys, n, type, stride);
            // Metadata is read from the attached data even if its count is zero.
            first->m_uiNumKeys = 0;
            checkChannel(*item, NiAnimationKey::FLOATKEY, false, keys, 0, type, stride);
            first->m_uiNumKeys = n;
            float start = -1.f, end = -1.f;
            item->GetInterpolatorTimeRange(start, end);
            assert(start == 0.f && end == float(n - 1));
            item->Collapse();
            const bool fixed = n == 1 || (n == 2 && (type == NiAnimationKey::LINKEY || type == NiAnimationKey::STEPKEY));
            assert(first->GetRefCount() == (fixed ? 1u : 2u));
            assert(item->m_spFloatData.m_pObject == (fixed ? nullptr : first.m_pObject));
            assert(item->m_fFloatValue == (fixed ? 9.f : -FLT_MAX));
            assert(item->GetChannelPosed(0) == fixed);
            assert(item->m_uiLastIdx == 37 && item->m_fLastTime == 8.f);
            item->SetFloatValue(-FLT_MAX);
        }
    }
}

#include "path_stream_smoke.inl"
#include "rot_data_smoke.inl"
#include "pos_data_smoke.inl"
#include "blend_clone_smoke.inl"
#include "blend_equal_smoke.inl"
#include "blend_weights_smoke.inl"
#include "blend_viewer_smoke.inl"

void checkBoolUpdates()
{
    const auto saved = FnvKeys::registry;
    FnvKeys::Set(35, FnvKeys::Interpolate, NiTrackSampling::InterpolateStepBool);
    FnvKeys::registry.sizes[35] = sizeof(TrackBoolKey);
    {
        NiPointer<NiObject> a(NiBoolInterpolator::CreateObject());
        NiPointer<NiObject> b(NiBoolTimelineInterpolator::CreateObject());
        auto& ordinary = *static_cast<NiBoolInterpolator*>(a.m_pObject);
        auto& timeline = *static_cast<NiBoolTimelineInterpolator*>(b.m_pObject);
        auto update = [](NiInterpolator& item, float time, bool expected) {
            bool out = !expected;
            assert(item.UpdateBool(time, nullptr, out) && out == expected);
        };
        bool initial = true;
        assert(!timeline.UpdateBool(0.f, nullptr, initial) && !initial);
        auto* keys = static_cast<TrackBoolKey*>(NiTrackSampling::AllocateStepBool(6));
        const unsigned char values[] = {0, 1, 0, 0, 1, 0xfe};
        for (unsigned i = 0; i < 6; ++i)
            keys[i] = {float(i), values[i]};
        ordinary.SetAnimationKeys(keys, NiAnimationKey::STEPKEY, 6);
        timeline.m_spBoolData = ordinary.m_spBoolData;
        assert(ordinary.m_spBoolData->GetRefCount() == 2);
        update(ordinary, .25f, false);
        update(timeline, .25f, false);
        update(ordinary, 2.25f, false);
        update(timeline, 2.25f, true); // Skipped the pulse at index 1.
        assert(timeline.m_uiPreviousIdx == 0 && timeline.m_uiLastIdx == 2 && !timeline.m_bPreviousValue);
        update(timeline, 2.25f, true); // Same-time cache keeps the pulse.
        update(timeline, 3.25f, false);
        update(timeline, .25f, true); // Wrap past index 4.
        update(timeline, .5f, false);
        update(ordinary, 5.f, true);
        update(timeline, 5.f, true);
        assert(ordinary.m_bBoolValue == 1 && timeline.m_bBoolValue == 1 && timeline.m_bPreviousValue == 0xfe);
        for (NiKeyBasedInterpolator* item : {&ordinary, static_cast<NiBoolInterpolator*>(&timeline)})
        {
            checkChannel(*item, NiAnimationKey::BOOLKEY, false, keys, 6, NiAnimationKey::STEPKEY, sizeof(TrackBoolKey));
            float start = -1.f, end = -1.f;
            item->GetInterpolatorTimeRange(start, end);
            assert(start == 0.f && end == 5.f);
            ordinary.m_spBoolData->m_uiNumKeys = 0;
            checkChannel(*item, NiAnimationKey::BOOLKEY, false, keys, 0, NiAnimationKey::STEPKEY, sizeof(TrackBoolKey));
            ordinary.m_spBoolData->m_uiNumKeys = 6;
        }
        const auto last = ordinary.m_uiLastIdx;
        assert(last && ordinary.m_fLastTime == 5.f);
        ordinary.SetPoseValue(false);
        assert(!ordinary.m_spBoolData && timeline.m_spBoolData->GetRefCount() == 1);
        assert(ordinary.m_uiLastIdx == last && ordinary.m_fLastTime == 5.f);
        checkChannel(ordinary, NiAnimationKey::BOOLKEY, true);
        update(ordinary, 5.f, false);
        ordinary.SetPoseValue(true);
        update(ordinary, 6.f, true);
    }
    FnvKeys::registry = saved;
}

void checkBoolDataFactories()
{
    for (const char* name : {"NiBoolData", "NiVisData"}) {
        assert(!FnvNif::FindFactory(name));
        assert(!NiStream::RegisterObjectLoader(name, NiBoolData::CreateObject));
    }
    const auto create = FnvNif::FindFactory("NiVisData");
    assert(create == NiBoolData::CreateObject && create == FnvNif::FindFactory("NiBoolData"));
    {
        NiPointer<NiObject> track(create());
        NiViewerStringsArray lines(0, 2);
        track->GetViewerStrings(&lines);
        assert(lines.m_usSize == 5 && !std::strcmp(lines.m_pBase[3], "--- NiBoolData ---"));
        assert(!std::strcmp(lines.m_pBase[4], "m_uiNumKeys = 0"));
        for (unsigned i = 0; i != lines.m_usSize; ++i)
            _NiFree_00aa10f0(const_cast<char*>(lines.m_pBase[i]));
    }
    NiStream::UnregisterObjectLoader("NiVisData");
    assert(!FnvNif::FindFactory("NiVisData") && FnvNif::FindFactory("NiBoolData") == create);
    NiStream::UnregisterObjectLoader("NiBoolData");

    // Legacy emitter transfer: count and interpolation mode occupy different arguments.
    const auto saved = FnvKeys::registry;
    FnvKeys::registry.sizes[35] = sizeof(TrackBoolKey);
    FnvKeys::Set(35, FnvKeys::Delete, NiStepPosKey_DeleteArray);
    {
        NiPointer<NiObject> owner(NiBoolInterpolator::CreateObject());
        auto* interp = static_cast<NiBoolInterpolator*>(owner.m_pObject);
        interp->m_uiLastIdx = 9;
        interp->SetAnimationKeys(nullptr, 0, 0);
        assert(!interp->m_spBoolData && interp->m_uiLastIdx == 9);
        auto* keys = static_cast<unsigned char*>(NiTrackSampling::AllocateStepBool(2));
        interp->SetAnimationKeys(keys, NiAnimationKey::STEPKEY, 2);
        auto* data = interp->m_spBoolData.m_pObject;
        assert(data && data->GetRefCount() == 1 && !interp->m_uiLastIdx);
        assert(data->m_uiNumKeys == 2 && data->m_eType == NiAnimationKey::STEPKEY);
        assert(static_cast<void*>(data->m_pkKeys) == keys && data->m_ucKeySize == sizeof(TrackBoolKey));
        auto* block = keys - sizeof(unsigned);
        assert(FnvMemory::Size(block));
        interp->m_uiLastIdx = 1;
        interp->SetAnimationKeys(nullptr, 0, 0);
        assert(interp->m_spBoolData.m_pObject == data && interp->m_uiLastIdx == 1);
        assert(!data->m_uiNumKeys && !data->m_pkKeys && !data->m_ucKeySize && !FnvMemory::Size(block));
    }
    FnvKeys::registry = saved;
}

void checkBoolFactories()
{
    const char* baseName = "NiBoolInterpolator";
    const char* lineName = "NiBoolTimelineInterpolator";
    assert(!FnvNif::FindFactory(baseName) && !FnvNif::FindFactory(lineName));
    assert(NiStream::RegisterObjectLoader(baseName, NiBoolInterpolator::CreateObject) == 0);
    assert(NiStream::RegisterObjectLoader(lineName, NiBoolTimelineInterpolator::CreateObject) == 0);
    auto baseFactory = FnvNif::FindFactory(baseName);
    auto lineFactory = FnvNif::FindFactory(lineName);
    assert(baseFactory == NiBoolInterpolator::CreateObject && lineFactory == NiBoolTimelineInterpolator::CreateObject);
    const auto before = NiRefObject::ms_lObjectCount;
    {
        NiPointer<NiObject> a(baseFactory()), b(lineFactory());
        auto* base = static_cast<NiBoolInterpolator*>(a.m_pObject);
        auto* line = static_cast<NiBoolTimelineInterpolator*>(b.m_pObject);
        assert(base && line && base != line);
        assert(a->GetRTTI() == &NiBoolInterpolator::ms_RTTI);
        assert(!base->m_spBoolData && !line->m_spBoolData);
        assert(base->m_bBoolValue == 2 && line->m_bBoolValue == 2);
        assert(!line->m_uiPreviousIdx && !line->m_bPreviousValue);
    }
    assert(NiRefObject::ms_lObjectCount == before);
    NiStream::UnregisterObjectLoader(lineName);
    NiStream::UnregisterObjectLoader(baseName);
    assert(!FnvNif::FindFactory(baseName) && !FnvNif::FindFactory(lineName));
}

// Only the object byte and its link ID are streamed. Registration rejects
// a duplicate parent, not a child already registered through another parent.
void checkBoolStreams()
{
    static_assert(sizeof(NiBoolInterpolator) == 0x18 && sizeof(NiBoolTimelineInterpolator) == 0x20);
    static_assert(offsetof(NiBoolInterpolator, m_bBoolValue) == 0x0c);
    static_assert(offsetof(NiBoolInterpolator, m_spBoolData) == 0x10);
    static_assert(offsetof(NiBoolTimelineInterpolator, m_uiPreviousIdx) == 0x18);
    NiStream stream;
    auto* first = new NiBoolData;
    auto* second = new NiBoolData;
    auto* base = new NiBoolInterpolator(first);
    auto* line = new NiBoolTimelineInterpolator(first);
    assert(base->m_bBoolValue == 2 && line->m_bBoolValue == 2);
    assert(!line->m_uiPreviousIdx && !line->m_bPreviousValue && first->GetRefCount() == 2);
    assert(base->RegisterStreamables(stream) && first->GetRefCount() == 3);
    assert(line->RegisterStreamables(stream) && !line->RegisterStreamables(stream));
    assert(stream.RegisterSaveObject(second));
    assert(stream.GetLinkIDFromObject(first) == 1 && stream.GetLinkIDFromObject(second) == 3);
    line->m_uiPreviousIdx = 17;
    line->m_bPreviousValue = true;
    for (NiBoolInterpolator* item : {base, static_cast<NiBoolInterpolator*>(line)})
    {
        const unsigned owners = first->GetRefCount();
        const auto index = stream.m_uiLinkIndex;
        for (unsigned id : {1u, 3u, 3u, 0xffffffffu})
        {
            for (unsigned char value : {0, 1, 2, 0xfe})
            {
                Bytes record{value};
                put(record, id);
                transfer(stream, *item, record, false, 5);
                item->LinkObject(stream);
                assert(stream.m_uiLinkIndex == index && item->m_bBoolValue == value);
                assert(item->m_spBoolData.m_pObject == (id == 1 ? first : id == 3 ? second : nullptr));
                assert(first->GetRefCount() == owners - (id != 1));
                assert(second->GetRefCount() == 1u + (id == 3));
                if (item == base) {
                    char text[40];
                    sprintf_s(text, "m_bBoolValue = %u", static_cast<unsigned>(value));
                    checkScalarViewer(*item, "--- NiBoolInterpolator ---", text, "m_spBoolData", item->m_spBoolData.m_pObject);
                }
                checkChannel(*item, NiAnimationKey::BOOLKEY, id == 0xffffffffu && value != 2);
                transfer(stream, *item, record, true, 5);
            }
        }
    }
    assert(first->GetRefCount() == 1 && second->GetRefCount() == 1);
    assert(line->m_uiPreviousIdx == 17 && line->m_bPreviousValue);
    NiBlendBoolInterpolator blend(false, 0.f, 0);
    for (unsigned char value : {0, 1, 2})
    {
        Bytes record = blendPayload(true);
        put(record, value);
        transfer(stream, blend, record, false, 7);
        assert(blend.m_bBoolValue == value);
        transfer(stream, blend, record, true, 7);
    }
}

void checkBlendRegistration()
{
    // Count slot visits independently of NiStream's duplicate-ID suppression.
    struct Child final : NiFloatInterpolator {
        unsigned visits = 0;
        bool RegisterStreamables(NiStream& stream) override
        {
            ++visits;
            return NiFloatInterpolator::RegisterStreamables(stream);
        }
    };
    for (bool managed : {false, true}) {
        NiPointer<NiObject> owner(new NiBlendFloatInterpolator(managed, 0.f, 255));
        auto& blend = *static_cast<NiBlendFloatInterpolator*>(owner.m_pObject);
        blend.m_uFlags |= 2;
        blend.m_ucInterpCount = 3;
        auto* repeated = new Child;
        auto* last = new Child;
        auto* data = new NiFloatData;
        last->m_spFloatData = data;
        blend.m_pkInterpArray[0].m_spControllerInterpolator = repeated;
        blend.m_pkInterpArray[2].m_spControllerInterpolator = repeated;
        blend.m_pkInterpArray[254].m_spControllerInterpolator = last;
        {
            NiStream stream;
            assert(owner->RegisterStreamables(stream));
            assert(!owner->RegisterStreamables(stream)); // no second traversal
            assert(stream.GetLinkIDFromObject(owner.m_pObject) == 0);
            assert(stream.GetLinkIDFromObject(repeated) == (managed ? 0xffffffffu : 1u));
            assert(stream.GetLinkIDFromObject(last) == (managed ? 0xffffffffu : 2u));
            assert(stream.GetLinkIDFromObject(data) == (managed ? 0xffffffffu : 3u));
            assert(repeated->visits == (managed ? 0u : 2u) && last->visits == (managed ? 0u : 1u));
            assert(repeated->GetRefCount() == (managed ? 2u : 3u) && data->GetRefCount() == (managed ? 1u : 2u));
        }
        assert(owner->GetRefCount() == 1 && repeated->GetRefCount() == 2);
        assert(last->GetRefCount() == 1 && data->GetRefCount() == 1);
    }

    // Point3 inherits the same recursive registration and the empty link slot.
    NiPointer<NiObject> point(new NiBlendPoint3Interpolator(false, 0.f, 2));
    auto& parent = *static_cast<NiBlendPoint3Interpolator*>(point.m_pObject);
    auto* nested = new NiBlendPoint3Interpolator(false, 0.f, 0);
    parent.m_ucInterpCount = parent.m_ucSingleIdx = 1;
    parent.m_pkInterpArray[1].m_spControllerInterpolator = nested;
    parent.m_pkSingleInterpolator = nested;
    NiStream stream;
    assert(point->RegisterStreamables(stream) && stream.GetLinkIDFromObject(nested) == 1);
    const auto cursor = stream.m_uiLinkIndex;
    point->LinkObject(stream);
    assert(stream.m_uiLinkIndex == cursor && parent.m_pkSingleInterpolator == nested);
}

void checkBlend(bool managed)
{
    NiStream stream;
    auto* linked = new NiInterpolator;
    assert(stream.RegisterSaveObject(linked) && linked->GetRefCount() == 1);
    auto record = blendPayload(managed);
    const unsigned length = record.size();
    assert(length == (managed ? 6u : 64u));
    BaseBlend blend(false, 0.f, 1);
    auto* previous = blend.m_pkInterpArray;
    for (unsigned cut = 0; cut < length; ++cut)
    {
        transfer(stream, blend, record, false, cut);
        assert(blend.m_pkInterpArray == previous && blend.m_ucArraySize == 1);
        assert(linked->GetRefCount() == 1);
    }
    transfer(stream, blend, record, false, length);
    assert(blend.m_ucArraySize == 2 && blend.m_fWeightThreshold == 0.125f);
    assert(blend.m_uFlags == (managed ? 3 : 2));
    auto* slots = blend.m_pkInterpArray;
    assert(slots && !slots[0].m_spControllerInterpolator.m_pObject);
    if (managed)
    {
        assert(!slots[1].m_spControllerInterpolator.m_pObject && !blend.m_pkSingleInterpolator);
        assert(!blend.m_ucInterpCount && blend.m_ucSingleIdx == 0xff);
    }
    else
    {
        assert(blend.m_ucInterpCount == 1 && blend.m_ucSingleIdx == 1);
        assert(blend.m_cHighPriority == 7 && blend.m_cNextHighPriority == -8);
        assert(blend.m_fSingleTime == 2.5f && blend.m_fHighSumOfWeights == 3.75f);
        assert(blend.m_fNextHighSumOfWeights == 4.5f && blend.m_fHighEaseSpinner == 0.875f);
        assert(slots[0].m_cPriority == -128 && slots[0].m_fWeight == 0.25f);
        assert(slots[1].m_spControllerInterpolator.m_pObject == linked);
        assert(slots[1].m_fWeight == 0.75f && slots[1].m_fNormalizedWeight == 1.f);
        assert(slots[1].m_fEaseSpinner == 0.625f && slots[1].m_cPriority == 7);
        assert(blend.m_pkSingleInterpolator == linked && linked->GetRefCount() == 2);
        slots[1].m_fLastEvaluationTime = 123.f;
    }
    for (unsigned cut = 0; cut <= length; ++cut)
        transfer(stream, blend, record, true, cut);

    if (!managed)
    {
        // One object is registered (ID 0). Try corrupting either the live
        // item link or the borrowed link, after the slot has taken a reference.
        for (unsigned offset : {43u, 60u})
        {
            Bytes invalid = record;
            invalid[offset] = 1;
            Payload payload(invalid, false, length);
            stream.m_pkIstr = &payload;
            try
            {
                blend.LoadBinary(stream);
                std::abort();
            }
            catch (const std::runtime_error&) {}
            stream.m_pkIstr = nullptr;
            assert(payload.GetPosition() == offset + 4);
            assert(blend.m_pkInterpArray == slots && linked->GetRefCount() == 2);
        }
    }

    // Replacing an existing array must drop its owned link, not the borrowed one.
    record = blendPayload(true);
    record[0] |= 4;
    transfer(stream, blend, record, false, record.size());
    assert(blend.m_uFlags == 3 && !blend.m_pkSingleInterpolator && linked->GetRefCount() == 1);
}

void checkLegacy()
{
    NiStream stream;
    stream.m_uiNifFileVersion = 0x0a01006d;
    BaseBlend blend(false, 0.f, 0);
    Bytes record;
    put(record, 0u); // Old NiObject group ID.
    put<unsigned short>(record, 1);
    put<unsigned short>(record, 4); // Legacy growth increment.
    put(record, 0xffffffffu);
    put(record, 0.125f);
    put(record, 0.25f);
    put(record, INT_MIN);
    put(record, 0.5f);
    put<unsigned char>(record, 0);
    put(record, 0.75f);
    put<unsigned char>(record, 1);
    put<unsigned short>(record, 0);
    put<unsigned short>(record, 0xffff);
    put(record, 0xffffffffu);
    put(record, 8.f);
    put(record, INT_MIN);
    put(record, -13);
    transfer(stream, blend, record, false, record.size());
    assert(blend.m_ucArraySize == 1 && blend.m_ucSingleIdx == 0xff);
    assert(blend.m_pkInterpArray[0].m_cPriority == -128);
    assert(blend.m_uFlags == 2 && blend.m_fWeightThreshold == 0.75f);
    assert(blend.m_cHighPriority == -128 && blend.m_cNextHighPriority == -13);
    assert(blend.m_fSingleTime == 8.f);
}

NiQuatTransform makeTransform(float x, float y = 0.f, float z = 0.f,
                              NiQuaternion rotation = NiQuaternion::IDENTITY, float scale = 1.f)
{
    NiQuatTransform t;
    t.m_kTranslate = x;
    t.y = y;
    t.z = z;
    t.m_kRotate = rotation.m_fW;
    t.qy = rotation.m_fX;
    t.qz = rotation.m_fY;
    t.qw = rotation.m_fZ;
    t.m_fScale = scale;
    return t;
}

void checkTransformMath()
{
    // A38830 rotates by the unnormalized left operand and scales by the product.
    const auto left = makeTransform(1, 2, 3, NiQuaternion(1, 0, 0, 1), 2);
    auto right = makeTransform(1, 0, 0, NiQuaternion(0, 1, 0, 0), 3);
    auto hier = left.HierApply(right);
    const auto ordinary = left * right;
    for (const auto& result : {hier, ordinary}) {
        assert(result.m_fScale == 6 && result.m_kRotate == 0 && result.qw == 0);
        assert(std::fabs(result.qy - std::sqrt(0.5f)) < 1e-6f);
        assert(std::fabs(result.qz - std::sqrt(0.5f)) < 1e-6f);
    }
    assert(hier.m_kTranslate == -5 && hier.y == 14 && hier.z == 3);
    assert(ordinary.m_kTranslate == 2 && ordinary.y == 2 && ordinary.z == 3);
    NiQuatTransform inverse;
    left.HierInvert(inverse);
    assert(inverse == makeTransform(-1.5f, 2, -1.5f, NiQuaternion(1, 0, 0, -1), 0.5f));
    left.Invert(inverse);
    assert(inverse == makeTransform(-1, -2, -3, NiQuaternion(1, 0, 0, -1), 0.5f));

    right.qy = -FLT_MAX; // Rotation validity is X, not W.
    hier = left.HierApply(right);
    assert(hier.m_kTranslate == 7 && hier.y == 2 && hier.z == 3 && hier.m_fScale == 6 && hier.qy == -FLT_MAX);
    right.m_fScale = -FLT_MAX;
    hier = left.HierApply(right);
    assert(hier.m_kTranslate == 2 && hier.y == 2 && hier.z == 3 && hier.m_fScale == -FLT_MAX && hier.qy == -FLT_MAX);
    right.m_kTranslate = -FLT_MAX;
    assert(right.IsInvalid() && left.HierApply(right).IsInvalid() && (left * right).IsInvalid());
    for (bool hierarchical : {false, true}) {
        inverse = makeTransform(1, 2, 3, NiQuaternion(4, 5, 6, 7), 8);
        if (hierarchical)
            right.HierInvert(inverse);
        else
            right.Invert(inverse);
        assert(inverse == makeTransform(-FLT_MAX, 2, 3, NiQuaternion(4, -FLT_MAX, 6, 7), -FLT_MAX));
    }
}

void checkAccumulatedClear()
{
    const NiQuaternion rotation(4, 5, 6, 7);
    const auto full = makeTransform(1, 2, 3, rotation, -8);
    NiQuatTransform value;
    assert(!value.IsTranslateXNotNegatedConstant());
    value.SetTranslate(NiPoint3(1, 2, 3));
    value.SetRotate(rotation);
    value.SetScale(-8);
    assert(value == full && value.IsTranslateXNotNegatedConstant());
    value.SetRotateValid(false);
    assert(value == makeTransform(1, 2, 3, NiQuaternion(4, -FLT_MAX, 6, 7), -8));
    value.SetScaleValid(false);
    assert(value == makeTransform(1, 2, 3, NiQuaternion(4, -FLT_MAX, 6, 7), -FLT_MAX));
    value.SetTranslateValid(false);
    assert(!value.IsTranslateXNotNegatedConstant() && value.IsInvalid());
    value.SetTranslateValid(true);
    value.SetRotateValid(true);
    value.SetScaleValid(true);
    assert(value == makeTransform(-FLT_MAX, 2, 3, NiQuaternion(4, -FLT_MAX, 6, 7), -FLT_MAX));

    using Blend = NiBlendAccumTransformInterpolator;
    Blend blend(true, 0.25f, 2);
    for (unsigned count = 0; count <= 2; ++count) {
        if (count)
            assert(blend.AddInterpolatorItem(new Blend, 1, 0, 1) == count - 1);
        auto* slots = blend.m_pkAccumArray;
        slots[0].time = 7;
        slots[0].value = full;
        slots[1].accum = full;
        slots[1].rotation.m_pEntry[1][0] = -3;
        unsigned char before[2 * sizeof(AccumItem)];
        std::memcpy(before, slots, sizeof(before));
        blend.m_bReset = false;
        blend.m_kAccumulatedTransformValue = full;
        const auto flags = blend.m_uFlags;
        blend.ClearAccumulatedTransform();
        assert(blend.m_bReset && blend.m_ucInterpCount == count && blend.m_uFlags == flags);
        assert(blend.m_kAccumulatedTransformValue == (count == 1 ? NiQuatTransform() : makeTransform(0)));
        assert(blend.m_pkAccumArray == slots && !std::memcmp(slots, before, sizeof(before)));
    }
}

void checkPathUpdate()
{
    const NiQuaternion seed(4, 5, 6, 7);
    const auto original = makeTransform(1, 2, 3, seed, 8);
    auto value = original;
    NiPathInterpolator empty;
    NiInterpolator& cached = empty;
    empty.m_fLastTime = 7;
    assert(!cached.UpdateTransform(5, nullptr, value) && value == original);
    assert(!cached.UpdateTransform(7, nullptr, value));
    assert(value == makeTransform(-FLT_MAX, 2, 3, NiQuaternion(4, -FLT_MAX, 6, 7), -FLT_MAX));
    empty.m_kPosition = NiPoint3(9, 10, 11);
    empty.m_kRotation = NiQuaternion(12, 13, 14, 15);
    value = original;
    assert(cached.UpdateTransform(7, nullptr, value) && value == makeTransform(9, 10, 11, seed, 8));
    empty.m_uFlags |= 0x20;
    assert(cached.UpdateTransform(7, nullptr, value) && value == makeTransform(9, 10, 11, empty.m_kRotation, 8));
    assert(empty.m_uFlags == 0x23 && empty.m_fLastTime == 7 && empty.m_fZValue == -FLT_MAX);

    const auto saved = FnvKeys::registry;
    constexpr auto linear = NiAnimationKey::LINKEY;
    constexpr unsigned slot = NiAnimationKey::POSKEY * FnvKeys::Modes + linear;
    FnvKeys::registry.sizes[slot] = sizeof(PositionKeyInterpolator);
    FnvKeys::Set(slot, FnvKeys::Interpolate, NiLinPosKey_Interpolate);
    FnvKeys::Set(slot, FnvKeys::Derivative1, NiLinPosKey_InterpolateD1);
    FnvKeys::Set(slot, FnvKeys::Derivative2, NiNoInterp::Position);
    FnvKeys::RegisterTrack(linear);
    {
        PositionKeyInterpolator points[2]{};
        points[0].m_fTime = 0;
        points[1].m_fTime = 1;
        points[0].m_kPositionValue = NiPoint3(0, 2, 3);
        points[1].m_kPositionValue = NiPoint3(8, 2, 3);
        NiPointer<NiPosData> position(new NiPosData{});
        position->SetKeys(points, 2, linear);
        NiPointer<NiFloatData> percent(new NiFloatData);
        auto allocate = FnvKeys::FloatOp<void* (*)(unsigned)>(FnvKeys::Allocate, linear);
        auto* keys = static_cast<TimedAnimationKey*>(allocate(2));
        const float fields[] = {0, 0, 4, 1};
        std::memcpy(keys, fields, sizeof(fields));
        percent->ReplaceAnim(keys, 2, linear);
        NiPathInterpolator path(position.m_pObject, percent.m_pObject);
        NiInterpolator& live = path;
        path.m_fLastTime = 9;
        path.m_uFlags |= 0x20;
        value = original;
        assert(live.UpdateTransform(2, nullptr, value) && value == makeTransform(4, 2, 3, NiQuaternion::IDENTITY, 8));
        assert(path.m_fLastTime == 9 && path.m_fZValue == 2 && path.m_uFlags == 0x23);
        // A3F126 checks +08, but A3F2E4 stores +58. A repeat still samples this path.
        points[1].m_kPositionValue.x = 16;
        assert(live.UpdateTransform(2, nullptr, value) && value.m_kTranslate == 8);
        assert(path.m_kPosition.x == 8 && path.m_fLastTime == 9 && path.m_fZValue == 2);
        position->SetKeys(nullptr, 0, NiAnimationKey::NOINTERP);
    }
    FnvKeys::registry = saved;
}

void checkAccumulatedUpdates()
{
    // The child records sample order; all accumulation and cycle logic is production code.
    struct Track final : NiInterpolator {
        explicit Track(float speed) : speed(speed) {}
        float speed;
        std::vector<float> samples;
        bool IsTransformValueSupported() const override { return true; }
        void GetInterpolatorTimeRange(float& begin, float& end) const override { begin = 0; end = 8; }
        bool UpdateTransform(float time, NiObjectNET*, NiQuatTransform& value) override
        {
            samples.push_back(time);
            value = makeTransform(time * speed);
            return true;
        }
        void expect(std::initializer_list<float> times)
        {
            assert(samples == std::vector<float>(times));
            samples.clear();
        }
    };
    using Blend = NiBlendAccumTransformInterpolator;
    using Update = bool (__thiscall*)(Blend*, float, NiObjectNET*, NiQuatTransform&);
    using Add = unsigned char (__thiscall*)(Blend*, NiInterpolator*, float, char, float);
    using Remove = void (__thiscall*)(Blend*, unsigned char);
    using GetValue = bool (__thiscall*)(Blend*, NiQuatTransform*);
    NiPointer<Track> a(new Track(1)), b(new Track(3));
    Blend blend;
    auto** table = *reinterpret_cast<void***>(&blend);
    auto update = reinterpret_cast<Update>(table[35]);
    auto add = reinterpret_cast<Add>(table[55]);
    auto remove = reinterpret_cast<Remove>(table[56]);
    auto get = reinterpret_cast<GetValue>(table[59]);
    auto output = makeTransform(-10);
    auto check = [&](float time, float position) {
        assert(update(&blend, time, nullptr, output));
        assert(blend.m_fLastTime == time && output == makeTransform(position));
        NiQuatTransform cached;
        assert(get(&blend, &cached) && cached == output);
    };
    assert(!get(&blend, &output) && !update(&blend, 1, nullptr, output));
    assert(output == makeTransform(-10) && blend.m_fLastTime == 1);
    Blend::ms_ucArrayGrowBy = 0;
    assert(add(&blend, a, 1, 2, 1) == 0xff && !blend.m_bReset && a->m_uiRefCount == 1);
    Blend::ms_ucArrayGrowBy = 2;
    assert(add(&blend, a, 1, 2, 1) == 0 && blend.m_ucArraySize == 4 && blend.m_bReset);
    assert(blend.m_pkSingleInterpolator == a.m_pObject && a->m_uiRefCount == 2);
    check(2, 0);
    assert(!blend.m_bReset && blend.m_kAccumulatedTransformValue == makeTransform(-2));
    check(2, 0);
    check(6, 4);
    a->expect({2, 6});
    check(1, 7);
    a->expect({0, 8, 1});
    assert(blend.m_pkAccumArray[0].accum == makeTransform(8));
    check(0, 14);
    a->expect({0}); // Cached cycle.
    check(1, 15);
    a->expect({1});

    assert(add(&blend, b, 3, 2, 1) == 1 && b->m_uiRefCount == 2);
    assert(blend.m_ucInterpCount == 2 && blend.m_ucSingleIdx == 0xff && !blend.m_pkSingleInterpolator);
    assert(blend.m_kAccumulatedTransformValue == makeTransform(15));
    for (unsigned i : {0u, 1u}) {
        auto& state = blend.m_pkAccumArray[i];
        assert(state.time == -FLT_MAX && state.value.IsInvalid() && state.accum.IsInvalid());
    }
    check(3, 15);
    assert(blend.m_pkInterpArray[0].m_fNormalizedWeight == 0.25f);
    assert(blend.m_pkInterpArray[1].m_fNormalizedWeight == 0.75f);
    check(5, 20);
    check(5, 20);
    a->expect({3, 3, 5});
    b->expect({3, 3, 5});
    check(1, 30);
    a->expect({8, 0, 1});
    b->expect({8, 0, 1});
    assert(blend.m_pkAccumArray[0].accum == makeTransform(4));
    assert(blend.m_pkAccumArray[1].accum == makeTransform(12));

    remove(&blend, 0);
    assert(blend.m_bReset && a->m_uiRefCount == 1 && b->m_uiRefCount == 2);
    assert(blend.m_ucSingleIdx == 1 && blend.m_pkSingleInterpolator == b.m_pObject);
    const auto& state = blend.m_pkAccumArray[1];
    assert(state.time == -FLT_MAX && state.value.IsInvalid() && state.accum.IsInvalid());
    check(3, 30);
    check(4, 33);
    b->expect({3, 4});
    remove(&blend, 1);
    assert(b->m_uiRefCount == 1 && !blend.m_pkSingleInterpolator && !blend.m_ucInterpCount);
    assert(get(&blend, &output) && output == makeTransform(33));

    Blend managed(true, 0.f, 2);
    assert(add(&managed, a, 1, 0, 1) == 0);
    assert(!update(&managed, 100, nullptr, output) && output == makeTransform(33));
    assert(managed.m_fLastTime == 100 && managed.m_bReset);
    a->expect({});
    managed.m_fSingleTime = 4;
    assert(update(&managed, 101, nullptr, output) && output == makeTransform(0));
    a->expect({4});
    assert(add(&managed, b, 1, 0, 1) == 1);
    managed.m_pkInterpArray[0].m_fLastEvaluationTime = 2;
    assert(update(&managed, 102, nullptr, output) && output == makeTransform(0));
    managed.m_pkInterpArray[0].m_fLastEvaluationTime = 5;
    assert(update(&managed, 103, nullptr, output) && output == makeTransform(3));
    assert(managed.m_pkAccumArray[1].time == -FLT_MAX && managed.m_fLastTime == 103);
    a->expect({2, 2, 5});
    b->expect({});

    // Single samples apply the parent's rotation and scale. Multi-track deltas
    // are already rotated into the reference frame and must only be added.
    Blend turned;
    const NiQuaternion halfTurn(0, 0, 0, 1);
    turned.m_kAccumulatedTransformValue = makeTransform(10, 0, 0, halfTurn, 2);
    assert(add(&turned, a, 1, 0, 1) == 0);
    assert(update(&turned, 0, nullptr, output) && output == makeTransform(10, 0, 0, halfTurn, 2));
    assert(update(&turned, 1, nullptr, output) && output == makeTransform(8, 0, 0, halfTurn, 2));
    assert(get(&turned, &output) && output == makeTransform(8, 0, 0, halfTurn, 2));
    assert(add(&turned, b, 1, 0, 1) == 1 && turned.m_kAccumulatedTransformValue == output);
    assert(update(&turned, 2, nullptr, output) && output == makeTransform(8, 0, 0, halfTurn, 2));
    assert(update(&turned, 3, nullptr, output) && output == makeTransform(6, 0, 0, halfTurn, 2));
}

void checkAccumulatedObject()
{
    using Blend = NiBlendAccumTransformInterpolator;
    const char* name = "NiBlendAccumTransformInterpolator";
    assert(!FnvNif::FindFactory(name) && !NiStream::RegisterObjectLoader(name, Blend::CreateObject));
    auto factory = FnvNif::FindFactory(name);
    assert(factory == Blend::CreateObject);
    NiPointer<NiObject> owner(factory());
    NiStream::UnregisterObjectLoader(name);
    assert(!FnvNif::FindFactory(name));
    assert(owner && owner->GetRefCount() == 1 && owner->GetRTTI() == &Blend::ms_RTTI);
    assert(Blend::ms_RTTI.m_pkBaseRTTI == &NiBlendInterpolator::ms_RTTI);
    auto& blend = *static_cast<Blend*>(owner.m_pObject);
    assert(!blend.m_uFlags && !blend.m_ucArraySize && !blend.m_pkInterpArray && !blend.m_pkAccumArray);
    assert(!blend.m_bReset && blend.m_kAccumulatedTransformValue == NiQuatTransform());
    Blend peer;
    NiInterpolator other;
    assert(!owner->IsEqual(nullptr) && !owner->IsEqual(&other) && owner->IsEqual(&peer));
    peer.m_bReset = true;
    assert(owner->IsEqual(&peer));
    for (auto field : {&NiQuatTransform::m_kTranslate, &NiQuatTransform::y, &NiQuatTransform::z,
                       &NiQuatTransform::m_kRotate, &NiQuatTransform::qy, &NiQuatTransform::qz,
                       &NiQuatTransform::qw, &NiQuatTransform::m_fScale}) {
        peer.m_kAccumulatedTransformValue.*field = 2.f;
        assert(!owner->IsEqual(&peer));
        peer.m_kAccumulatedTransformValue.*field = -FLT_MAX;
    }
    peer.m_fWeightThreshold = 0.125f;
    assert(!owner->IsEqual(&peer));

    using ViewerSlot = void (__thiscall*)(NiObject*, NiViewerStringsArray*);
    auto viewer = reinterpret_cast<ViewerSlot>((*reinterpret_cast<void***>(&blend))[24]);
    auto& value = blend.m_kAccumulatedTransformValue;
    for (unsigned mask = 0; mask < 8; ++mask) {
        value.m_kTranslate = mask & 1 ? 2.f : -FLT_MAX;
        value.y = -1.5f;
        value.z = 4.f;
        value.m_kRotate = 0.5f;
        value.qy = mask & 2 ? 0.25f : -FLT_MAX; // A38D38 tests X, not W
        value.qz = -0.75f;
        value.qw = 1.f;
        value.m_fScale = mask & 4 ? 1.25f : -FLT_MAX;
        NiViewerStringsArray lines(0, 2);
        viewer(&blend, &lines);
        unsigned index = 16;
        auto line = [&](const char* expected) {
            assert(index < lines.m_usSize && !std::strcmp(lines.m_pBase[index++], expected));
        };
        line("--- NiBlendAccumTransformInterpolator ---");
        line("--- NiQuatTransform ---");
        if (mask & 1)
            line("m_kTranslate = (2,-1.5,4)");
        if (mask & 2)
            line("m_kRotate: (w=0.5,x=0.25,y=-0.75,z=1)");
        if (mask & 4)
            line("m_fScale = 1.25");
        assert(index == lines.m_usSize && index == lines.m_usESize);
        for (unsigned i = 0; i < lines.m_usSize; ++i)
            _NiFree_00aa10f0(const_cast<char*>(lines.m_pBase[i]));
    }

    Blend sized(true, 0.25f, 2), same(true, 0.25f, 2);
    assert(sized.m_uFlags == 1 && sized.m_fWeightThreshold == 0.25f && sized.m_ucArraySize == 2);
    assert(sized.m_pkInterpArray && sized.m_pkAccumArray && !sized.m_bReset);
    auto pristine = [](const AccumItem& item) {
        assert(item.time == -FLT_MAX && item.value == NiQuatTransform() && item.accum == NiQuatTransform());
        for (unsigned row = 0; row < 3; ++row)
            for (unsigned col = 0; col < 3; ++col)
                assert(item.rotation.m_pEntry[row][col] == (row == col ? 1.f : 0.f));
    };
    for (unsigned i = 0; i < 2; ++i) {
        pristine(sized.m_pkAccumArray[i]);
        sized.m_pkInterpArray[i] = Item{};
        same.m_pkInterpArray[i] = Item{};
    }
    sized.m_pkAccumArray[0].time = 6.5f;
    sized.m_pkAccumArray[0].accum.m_fScale = 3.5f;
    sized.m_pkAccumArray[1].value.qw = 0.75f;
    sized.m_pkAccumArray[1].rotation.m_pEntry[2][1] = 7.f;
    sized.m_bReset = true;
    assert(sized.IsEqual(&same)); // no per-slot accumulation or reset-byte comparison
    using GrowSlot = bool (__thiscall*)(NiBlendInterpolator*);
    auto grow = reinterpret_cast<GrowSlot>((*reinterpret_cast<void***>(&sized))[58]);
    auto* oldItems = sized.m_pkInterpArray;
    auto* oldAccum = sized.m_pkAccumArray;
    unsigned char saved[2 * sizeof(AccumItem)];
    std::memcpy(saved, oldAccum, sizeof(saved));
    assert(Blend::ms_ucArrayGrowBy == 2);
    Blend::ms_ucArrayGrowBy = 0;
    assert(!grow(&sized) && sized.m_pkInterpArray == oldItems && sized.m_pkAccumArray == oldAccum);
    Blend::ms_ucArrayGrowBy = 2;
    assert(grow(&sized) && sized.m_ucArraySize == 4 && sized.m_bReset);
    assert(sized.m_pkInterpArray != oldItems && sized.m_pkAccumArray != oldAccum);
    assert(!std::memcmp(saved, sized.m_pkAccumArray, sizeof(saved)));
    pristine(sized.m_pkAccumArray[2]);
    pristine(sized.m_pkAccumArray[3]);
}

void checkAccumulated(bool managed)
{
    NiStream stream;
    auto* linked = new NiInterpolator;
    assert(stream.RegisterSaveObject(linked));
    Bytes record = blendPayload(managed);
    const unsigned baseSize = record.size();
    // Two transforms and a 3x3 matrix per allocated slot, even for the
    // manager-controlled variant. A final transform follows both slots.
    for (unsigned i = 1; i <= 58; ++i)
        put(record, static_cast<float>(i));
    const unsigned length = record.size();
    assert(length == baseSize + 2 * 100 + 32);
    NiBlendAccumTransformInterpolator blend;
    transfer(stream, blend, record, false, length);
    assert(blend.m_ucArraySize == 2 && blend.m_pkAccumArray);
    auto& first = blend.m_pkAccumArray[0];
    auto& second = blend.m_pkAccumArray[1];
    assert(first.time == -FLT_MAX && second.time == -FLT_MAX);
    assert(first.value.m_kTranslate == 1.f && first.value.m_fScale == 8.f);
    assert(first.accum.m_kTranslate == 9.f && first.accum.qw == 15.f);
    assert(first.rotation.m_pEntry[1][0] == 20.f && first.rotation.m_pEntry[0][1] == 18.f);
    assert(second.value.m_kTranslate == 26.f && second.accum.m_fScale == 41.f);
    assert(second.rotation.m_pEntry[2][2] == 50.f);
    assert(blend.m_kAccumulatedTransformValue.m_kTranslate == 51.f);
    assert(blend.m_kAccumulatedTransformValue.m_fScale == 58.f);
    first.time = 42.f;
    second.time = -9.5f;
    blend.m_bReset = true;
    transfer(stream, blend, record, true, length);
    {
        // Unlike the wire payload, A3A450 copies all 26 dwords including
        // transient time, even when base clone skips managed children.
        if (!managed)
            for (unsigned i = 0; i < 2; ++i)
                blend.m_pkInterpArray[i].m_fLastEvaluationTime = 7.f + i;
        TestContext context;
        NiObject& source = blend;
        NiPointer<NiObject> clone(source.MakeClone(context));
        NiObject* mapped = nullptr;
        assert(clone && source.FindClone(context, mapped) && mapped == clone.m_pObject);
        assert(clone->GetRTTI() == &NiBlendAccumTransformInterpolator::ms_RTTI);
        auto& copy = *static_cast<NiBlendAccumTransformInterpolator*>(clone.m_pObject);
        assert(copy.m_ucArraySize == 2 && copy.m_uFlags == blend.m_uFlags);
        assert(copy.m_pkInterpArray != blend.m_pkInterpArray && copy.m_pkAccumArray != blend.m_pkAccumArray);
        assert(!std::memcmp(copy.m_pkAccumArray, blend.m_pkAccumArray, 2 * sizeof(AccumItem)));
        assert(copy.m_kAccumulatedTransformValue == blend.m_kAccumulatedTransformValue);
        assert(!copy.m_bReset && blend.m_bReset);
        assert(copy.m_ucInterpCount == (managed ? 0 : 1));
        source.ProcessClone(context);
        assert(copy.m_pkSingleInterpolator == (managed ? nullptr : linked));
        copy.m_pkAccumArray[0].time = 0.f;
        copy.m_pkAccumArray[1].rotation.m_pEntry[2][2] = -3.f;
        assert(first.time == 42.f && second.rotation.m_pEntry[2][2] == 50.f);
    }
    for (unsigned cut = 0; cut < length; ++cut)
    {
        const unsigned refs = linked->GetRefCount();
        {
            NiBlendAccumTransformInterpolator truncated;
            transfer(stream, truncated, record, false, cut);
            assert(!truncated.m_pkAccumArray);
        }
        assert(linked->GetRefCount() == refs);
        transfer(stream, blend, record, true, cut);
    }
}

void checkTransform()
{
    NiStream stream;
    NiQuatTransform xform;
    assert(xform.m_kTranslate == -FLT_MAX && xform.qy == -FLT_MAX && xform.m_fScale == -FLT_MAX);
    Bytes data, expected;
    for (float f : {1.e-8f, 2.f, 3.f, 1.e-8f, -1.e-8f, -0.f, 2.e-8f, 1.f})
        put(data, f);
    for (float f : {1.e-8f, 2.f, 3.f, 0.f, 0.f, -0.f, 2.e-8f, 1.f})
        put(expected, f);
    Payload input(data, false, 32), output(expected, true, 32);
    stream.m_pkIstr = &input;
    xform.LoadBinary(stream);
    assert(input.GetPosition() == 32);
    stream.m_pkOstr = &output;
    xform.SaveBinary(&stream);
    assert(output.GetPosition() == 32 && std::memcmp(output.bytes.data(), expected.data(), 32) == 0);
    assert(xform.m_kRotate == 0.f && xform.qy == 0.f && std::signbit(xform.qz) && xform.qw == 2.e-8f);
    stream.m_pkOstr = nullptr;
    stream.m_uiNifFileVersion = 0x0a01006d;
    data.insert(data.end(), {0, 0, 0});
    Payload old(data, false, 35);
    stream.m_pkIstr = &old;
    xform.LoadBinary(stream);
    assert(old.GetPosition() == 35 && xform.m_kTranslate == -FLT_MAX && xform.qy == -FLT_MAX);
    assert(xform.m_fScale == -FLT_MAX && xform.y == 2.f && xform.m_kRotate == 1.e-8f);
    stream.m_pkIstr = nullptr;
}

void checkQuaternionBlendObject()
{
    static_assert(sizeof(NiBlendQuaternionInterpolator) == 0x40);
    static_assert(offsetof(NiBlendQuaternionInterpolator, m_kQuaternionValue) == 0x30);
    const NiQuaternion value(2.f, -3.5f, 4.25f, -5.f);
    checkCachedBlendLifecycle("NiBlendQuaternionInterpolator", &NiBlendQuaternionInterpolator::m_kQuaternionValue,
                              NiInterpolator::INVALID_QUATERNION, value);
    NiBlendQuaternionInterpolator blend, peer;
    assert(QuaternionEqual(blend.m_kQuaternionValue, NiInterpolator::INVALID_QUATERNION));
    blend.m_kQuaternionValue = value;
    for (float NiQuaternion::* field : {&NiQuaternion::m_fW, &NiQuaternion::m_fX,
                                        &NiQuaternion::m_fY, &NiQuaternion::m_fZ}) {
        peer.m_kQuaternionValue = value;
        peer.m_kQuaternionValue.*field += 0.5f;
        assert(!blend.IsEqual(&peer));
    }
    using ViewerSlot = void (__thiscall*)(NiObject*, NiViewerStringsArray*);
    auto viewer = reinterpret_cast<ViewerSlot>((*reinterpret_cast<void***>(&blend))[24]);
    NiViewerStringsArray lines(0, 2);
    viewer(&blend, &lines);
    assert(lines.m_usSize == 18 && lines.m_usESize == 18);
    assert(!std::strcmp(lines.m_pBase[4], "--- NiBlendInterpolator ---"));
    assert(!std::strcmp(lines.m_pBase[16], "--- NiBlendQuaternionInterpolator ---"));
    assert(!std::strcmp(lines.m_pBase[17], "m_kQuaternionValue: (w=2,x=-3.5,y=4.25,z=-5)"));
    for (unsigned i = 0; i < lines.m_usSize; ++i)
        _NiFree_00aa10f0(const_cast<char*>(lines.m_pBase[i]));

    // A554C0 reads WXYZ unchanged. A554E0 snaps the cache before writing.
    NiStream stream;
    Bytes raw = blendPayload(true);
    raw[1] = 0;
    Bytes snapped = raw;
    for (float f : {1.e-8f, -1.e-8f, -0.f, 2.e-8f})
        put(raw, f);
    for (float f : {0.f, 0.f, -0.f, 2.e-8f})
        put(snapped, f);
    for (unsigned n = 0; n <= 16; ++n) {
        Payload in(raw, false, 6 + n);
        stream.m_pkIstr = &in;
        blend.m_kQuaternionValue = value;
        blend.LoadBinary(stream);
        stream.m_pkIstr = nullptr;
        assert(in.GetPosition() == 6 + n && in.scalarReads == 5); // threshold + all four, even on short input
        unsigned char expected[16];
        std::memcpy(expected, &value, 16);
        std::memcpy(expected, raw.data() + 6, n);
        assert(!std::memcmp(&blend.m_kQuaternionValue, expected, 16));
    }
    transfer(stream, blend, snapped, true, 22);
    assert(!std::memcmp(&blend.m_kQuaternionValue, snapped.data() + 6, 16));
}

void checkQuaternionBlendUpdates()
{
    // Observe only the external sample callback. The parent dispatch, time
    // selection, weighting and normalization all come from the PC providers.
    struct Source final : NiInterpolator
    {
        unsigned calls = 0;
        float sampled = 0.f;
        bool valid = true, direct = false;
        NiQuaternion sample;
        NiQuaternion* cache;
        Item* reweight = nullptr;
        bool IsQuaternionValueSupported() const override { return true; }
        bool UpdateQuaternion(float time, NiObjectNET*, NiQuaternion& value) override
        {
            assert((&value == cache) == direct);
            ++calls;
            sampled = time;
            value = sample;
            if (reweight)
                reweight->m_fNormalizedWeight = 0.25f;
            return valid;
        }
    };
    NiBlendQuaternionInterpolator blend(false, 0.125f, 6);
    auto* items = blend.m_pkInterpArray;
    for (unsigned i = 0; i < 6; ++i)
        items[i] = Item{};
    auto attach = [&](unsigned i, const NiQuaternion& sample, float time) {
        auto* child = new Source;
        child->sample = sample;
        child->cache = &blend.m_kQuaternionValue;
        items[i].m_spControllerInterpolator = child;
        items[i].m_fWeight = items[i].m_fEaseSpinner = 1.f;
        items[i].m_fLastEvaluationTime = time;
        ++blend.m_ucInterpCount;
        return child;
    };
    const NiQuaternion invalid(-FLT_MAX, -FLT_MAX, -FLT_MAX, -FLT_MAX);
    const NiQuaternion expected(1.f, 2.f, 3.f, 4.f);
    assert(QuaternionEqual(invalid, NiInterpolator::INVALID_QUATERNION));
    for (float NiQuaternion::*field : {&NiQuaternion::m_fW, &NiQuaternion::m_fX,
                                       &NiQuaternion::m_fY, &NiQuaternion::m_fZ})
    {
        NiQuaternion different = invalid;
        different.*field = 1.f;
        assert(!QuaternionEqual(different, invalid));
    }
    NiQuaternion out = expected;
    using RotationSlot = bool (__thiscall*)(NiInterpolator*, float, NiObjectNET*, NiQuaternion&);
    auto slot = reinterpret_cast<RotationSlot>((*reinterpret_cast<void***>(&blend))[38]);
    auto update = [&](float time, bool ok) {
        assert(slot(&blend, time, nullptr, out) == ok);
        assert(blend.m_fLastTime == time);
    };
    blend.m_uFlags |= 4;
    update(1.f, false);
    assert(QuaternionEqual(out, expected) && QuaternionEqual(blend.m_kQuaternionValue, invalid));
    auto* a = attach(1, expected, 11.f);
    a->direct = true;
    blend.m_pkSingleInterpolator = a;
    blend.m_ucSingleIdx = 1;
    auto check = [&](float time, bool ok) {
        update(time, ok);
        assert(QuaternionEqual(out, ok ? expected : invalid));
        assert(QuaternionEqual(blend.m_kQuaternionValue, out));
    };
    check(3.f, true);
    assert(a->calls == 1 && a->sampled == 3.f);
    check(-FLT_MAX, false);
    assert(a->calls == 1 && blend.m_uFlags == 4);
    blend.m_uFlags |= 1;
    blend.m_fSingleTime = 7.f;
    check(4.f, true);
    assert(a->calls == 2 && a->sampled == 7.f);
    a->valid = false;
    check(4.f, false);
    assert(a->calls == 3);
    blend.m_fSingleTime = -FLT_MAX;
    check(6.f, false);
    assert(a->calls == 3 && blend.m_uFlags == 5);
    blend.m_pkSingleInterpolator = nullptr;
    blend.m_ucSingleIdx = 0xff;
    a->direct = false;
    a->valid = true;
    a->sample = NiQuaternion(1.f, 0.f, 0.f, 0.f);
    auto* b = attach(3, NiQuaternion(-1.f, 0.f, 0.f, 0.f), 13.f);
    update(7.f, true);
    assert(QuaternionEqual(out, a->sample) && QuaternionEqual(out, blend.m_kQuaternionValue));
    assert(a->sampled == 11.f && b->sampled == 13.f && blend.m_uFlags == 1);
    assert(items[1].m_fNormalizedWeight == 0.5f && items[3].m_fNormalizedWeight == 0.5f);

    // Orthogonal W, X, Y at equal weights: normalize W+X, multiply that unit
    // result by the two accumulated weights, add Y, then normalize again.
    auto* c = attach(5, NiQuaternion(0.f, 0.f, 1.f, 0.f), 15.f);
    a->reweight = &items[1];
    b->sample = NiQuaternion(0.f, 1.f, 0.f, 0.f);
    items[3].m_fNormalizedWeight = items[5].m_fNormalizedWeight = 0.25f;
    update(8.f, true);
    assert(c->sampled == 15.f && QuaternionEqual(out, blend.m_kQuaternionValue));
    assert(std::fabs(out.m_fW - std::sqrt(0.4f)) < 1.e-6f &&
           std::fabs(out.m_fX - std::sqrt(0.4f)) < 1.e-6f &&
           std::fabs(out.m_fY - std::sqrt(0.2f)) < 1.e-6f && out.m_fZ == 0.f);
    a->reweight = nullptr;
    items[1].m_fLastEvaluationTime = -FLT_MAX;
    b->valid = false;
    c->sample = NiQuaternion(0.f, 0.f, 0.f, -2.f);
    update(9.f, true);
    assert(QuaternionEqual(out, NiQuaternion(0.f, 0.f, 0.f, -1.f)));
    c->valid = false;
    check(10.f, false);
    assert(a->calls == 5 && b->calls == 4 && c->calls == 3);

    blend.m_uFlags = 0;
    items[3].m_fNormalizedWeight = 0.f;
    items[5].m_fNormalizedWeight = -1.f;
    a->sample = NiQuaternion(0.f, 0.f, 0.f, 0.f);
    update(19.f, true); // A38560 does not special-case zero length
    assert(a->sampled == 19.f && b->calls == 4 && c->calls == 3);
    assert(std::isnan(out.m_fW) && std::isnan(out.m_fX) && std::isnan(out.m_fY) && std::isnan(out.m_fZ));
}

void checkRotation()
{
    const float half = std::sqrt(0.5f);
    NiQuaternion q(half, 0.f, 0.f, half);
    NiMatrix3 a, b;
    q.ToRotationMatrix(a);
    q.ToRotationMatrix(&b);
    // Matrix columns are the transformed X, Y and Z basis vectors.
    const float expected[3][3] = {{0, -1, 0}, {1, 0, 0}, {0, 0, 1}};
    for (unsigned r = 0; r < 3; ++r)
        for (unsigned c = 0; c < 3; ++c)
        {
            assert(a.m_pEntry[r][c] == b.m_pEntry[r][c]);
            assert(std::fabs(a.m_pEntry[r][c] - expected[r][c]) < 1.e-6f);
        }
}
}

int main()
{
    const auto before = NiRefObject::ms_lObjectCount;
    checkBaseAnimation();
    std::puts("Win32 interpolator: descriptor, viewer, unchanged output, ranges and clone setup passed");
    checkFloatStreams();
    checkLinkLists();
    std::puts("Win32 link lists: immediate counts, deferred blocks and IDs passed");
    checkPosDataStreams();
    std::puts("Win32 position data: factory, streams, equality and cleanup passed");
    checkRotDataStreams();
    std::puts("Win32 rotation data: factory, linear, STEP and Euler streams, equality and cleanup passed");
    checkPathStreams();
    checkPathUpdate();
    std::puts("Win32 path: two deferred links, 24-byte record, percent timing and ownership passed");
    checkScalarPoses();
    checkFloatSampling();
    std::puts("Win32 float: factory, 8-byte payload, channel metadata and pose changes passed");
    checkBoolUpdates();
    std::puts("Win32 Boolean virtuals: skipped pulses, wrap, raw samples and same-time cache passed");
    checkBoolDataFactories();
    checkBoolFactories();
    std::puts("Win32 Boolean factories: register, instantiate, defaults, release and unregister passed");
    checkBoolStreams();
    std::puts("Win32 Boolean blend and timeline: raw byte, references, channel metadata, pose and link cursor passed");
    checkValueBlends();
    std::puts("Win32 XYZ/RGBA blend: sentinel, per-channel validity and exact virtual round trips passed");
    checkBlendTypes();
    std::puts("Win32 blend types: four scalar RTTI chains, six value support slots and slot 57 child compatibility passed");
    checkBlendRegistration();
    std::puts("Win32 blend registration: sparse children, duplicate IDs, managed suppression and Point3 links passed");
    checkBlendViewer();
    std::puts("Win32 blend viewer: live manager lookup, sequence precedence, sparse children and ownership passed");
    checkDerivedBlendViewers();
    std::puts("Win32 blend viewer slot 24: unsigned Boolean, float, Point3 and RGBA text passed");
    checkBlend(false);
    checkBlend(true);
    checkBlendCloning();
    std::puts("Win32 blend clones: sparse, managed, repeated children, single remapping and ownership passed");
    checkBlendGrowth();
    checkBlendEquality();
    checkValueBlendEquality();
    std::puts("Win32 blend equality: slot values, single identity, XYZ/RGBA RTTI and 0-4-6 growth passed");
    checkBlendWeights();
    std::puts("Win32 blend weights: lifetime, time lookup, priorities, thresholds, ties and cached sums passed");
    checkScalarBlendUpdates();
    std::puts("Win32 scalar blends: virtual updates, single time, weighted failures and Boolean ties passed");
    checkScalarBlendObjects();
    std::puts("Win32 scalar blend objects: factories, stream bytes, NaN equality and clone ownership passed");
    checkColorBlend();
    std::puts("Win32 color blend: factory, RGBA streams, clone byte, slot 36 and sparse weights passed");
    checkPointBlend();
    std::puts("Win32 Point3 blend: factory, XYZ streams, clone byte, slot 37 and reciprocal scaling passed");
    checkLegacy();
    checkTransformMath();
    checkAccumulatedClear();
    checkAccumulatedUpdates();
    std::puts("Win32 transforms: channel validity, clear for zero through two children and path cache passed");
    std::puts("Win32 accumulated blend: hierarchical and plain transforms, add/remove, rewind and managed updates passed");
    checkAccumulatedObject();
    checkAccumulated(false);
    checkAccumulated(true);
    checkTransform();
    checkRotation();
    checkQuaternionBlendObject();
    checkQuaternionBlendUpdates();
    std::puts("Win32 quaternion: factory, WXYZ streams, clone, viewer, slot 38 and iterative hemisphere blend passed");
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 blend: rich, managed, legacy, short transfers and link ownership passed");
    std::puts("Win32 accumulated blend: factory, viewer masks, growth, equality, 104-byte clone and both streams passed");
}
