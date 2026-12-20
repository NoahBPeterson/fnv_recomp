// Exercise the native Win32 controller RTTI chain and viewer text, without rendering.
#ifdef NDEBUG
#error The controller viewer checks require assertions
#endif
#include <cassert>
#include <cfloat>
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <memory>
#include <new>
#include <fnv_x64.h>
#include <fnv_native_pointer_pool.inl>

#define FNV64_NIPOINTER_INLINE_BODIES
#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "NiStream.h"
#include "ni_target_fixture.inl"
#include "NiGeometryRTTI.h"
#include "NiRTTI.h"
#include "NiViewerStrings.h"
#include "NiTPrimitiveArray.h"
#include "NiLookAtController.h"
#include "NiPathController.h"
#include "NiUVController.h"
#include "NiFloatController.h"
#include "NiLightDimmerController.h"
#include "NiLight.h"
#include "NiSceneTypes.h"
#include "NiRollController.h"
#include "NiControllerTypes.h"
#include "NiSingleInterpController.h"
#include "NiMultiTargetTransformController.h"
#include "NiAVObject.h"
#include "NiQuatTransform.h"
#include "NiUpdateData.h"
#include "NiTrackStream.h"
#include "niblendinterpolator_types_NiBlendInterpolator__InterpArrayItem.h"
#include "NiFloatInterpolator.h"
#include "NiFloatKey.h"
#include "fnv_animation_keys.h"
#include "fnv_native_allocator.h"
#include "fnv_native_binary_stream.inl"
#include "fnv_native_stream_bytes.h"
#include "archive_nif_test_stream.inl"
#include "ni_clone_maps_smoke.inl"

extern NiRTTI DAT_011f49e4; // NiTimeController, defined by fnv_native_scene_stream.cpp
int __cdecl NiSprintf(char*, unsigned, const char*, ...);
#include "controller_viewer_bodies.inl"

// Keep the local controller lifetimes, but use the real stream and viewer slots.
NiTimeController::NiTimeController() = default;
NiTimeController::~NiTimeController() = default;
NiInterpController::NiInterpController() throw() = default;
NiInterpController::~NiInterpController() throw() = default;
NiLookAtController::NiLookAtController() = default;
NiLookAtController::~NiLookAtController() = default;
NiPathController::NiPathController() = default;
NiPathController::~NiPathController() = default;
NiFloatController::~NiFloatController() = default;
NiFloatInterpController::NiFloatInterpController() = default;
NiFloatInterpController::~NiFloatInterpController() = default;
NiRollController::NiRollController() = default;
NiRollController::~NiRollController() = default;

// The outer controller lifetime remains local. Tests using AllocateStorage
// explicitly release both arrays; other cases borrow stack arrays.
NiMultiTargetTransformController::NiMultiTargetTransformController()
    : m_pkBlendInterpolators(nullptr), m_ppTargetObjects(nullptr), m_usNumInterps(0) {}
NiMultiTargetTransformController::~NiMultiTargetTransformController() = default;

#define UNTESTED(method) method { std::abort(); }
UNTESTED(NiFile* NiFile::GetFile(const char*, OpenMode, unsigned))
UNTESTED(void NiTimeController::LoadBinary(NiStream&))
UNTESTED(void NiTimeController::LinkObject(NiStream&))
UNTESTED(void NiTimeController::Start(float))
UNTESTED(void NiTimeController::Stop())
UNTESTED(void NiTimeController::Update(NiUpdateData&))
UNTESTED(void NiTimeController::SetTarget(NiObjectNET*))
UNTESTED(NiInterpolator* NiInterpolator::CloneForTimeRange(float, float))
UNTESTED(void NiSingleInterpController::LoadBinary(NiStream&))
UNTESTED(void NiSingleInterpController::LinkObject(NiStream&))
UNTESTED(void NiInterpController::LoadBinary(NiStream&))
UNTESTED(void NiInterpController::LinkObject(NiStream&))
UNTESTED(const char* NiInterpController::GetControllerID() const)
UNTESTED(NiInterpolator* NiInterpController::GetInterpolatorAtIndex(unsigned short))
UNTESTED(void NiInterpController::SetInterpolatorForTarget(NiInterpolator*, unsigned short))
UNTESTED(NiBlendInterpolator* NiInterpController::GetBlendInterpolator(unsigned short, bool, bool, float, unsigned char))
UNTESTED(bool NiInterpController::ControlsTransform(NiInterpolator*, unsigned short) const)
UNTESTED(void NiSingleInterpController::ProcessClone(CloningProcess&))
UNTESTED(bool NiSingleInterpController::TargetIsRequired(NiObjectNET*) const)
UNTESTED(NiObject* NiMultiTargetTransformController::MakeClone(CloningProcess&))
UNTESTED(void NiMultiTargetTransformController::LoadBinary(NiStream&))
UNTESTED(void NiMultiTargetTransformController::LinkObject(NiStream&))
UNTESTED(bool NiMultiTargetTransformController::RegisterStreamables(NiStream&))
UNTESTED(void NiMultiTargetTransformController::SetTarget(NiObjectNET*))
UNTESTED(void NiMultiTargetTransformController::SetInterpolator(NiInterpolator*, unsigned short))
UNTESTED(const char* NiMultiTargetTransformController::GetControllerID() const)
UNTESTED(NiInterpolator* NiMultiTargetTransformController::GetInterpolatorAtIndex(unsigned short))
UNTESTED(void NiMultiTargetTransformController::SetInterpolatorForTarget(NiInterpolator*, unsigned short))
UNTESTED(bool NiMultiTargetTransformController::ControlsTransform(NiInterpolator*, unsigned short) const)
UNTESTED(void NiBlendInterpolator::SaveBinary(NiStream&))
UNTESTED(unsigned char NiBlendInterpolator::AddInterpolatorItem(NiInterpolator*, float, char, float))
UNTESTED(void NiBlendInterpolator::RemoveInterpolatorAt(unsigned char))
UNTESTED(bool NiBlendInterpolator::GrowInterpolatorArray())
#define UNUSED_STREAM(T) \
    UNTESTED(void T::LoadBinary(NiStream&)) \
    UNTESTED(void T::LinkObject(NiStream&)) \
    UNTESTED(bool T::RegisterStreamables(NiStream&)) \
    UNTESTED(void T::SaveBinary(NiStream&)) \
    UNTESTED(bool T::IsEqual(NiObject*) const)
#define UNUSED_ANIMATION(T) \
    UNUSED_STREAM(T) \
    UNTESTED(NiObject* T::MakeClone(CloningProcess&)) \
    UNTESTED(void T::Update(NiUpdateData&))
UNUSED_ANIMATION(NiLookAtController)
UNUSED_ANIMATION(NiPathController)
UNUSED_ANIMATION(NiUVController)
UNUSED_ANIMATION(NiRollController)
UNUSED_STREAM(NiFloatController)
UNUSED_STREAM(NiFloatInterpController)
UNTESTED(const NiRTTI* NiFloatInterpController::GetRTTI() const)
UNTESTED(void NiFloatInterpController::GetViewerStrings(NiViewerStringsArray*))
UNTESTED(NiInterpolator* NiFloatInterpController::GetInterpolatorAtIndex(unsigned short))
UNTESTED(void NiFloatInterpController::SetInterpolatorForTarget(NiInterpolator*, unsigned short))
UNTESTED(NiBlendInterpolator* NiFloatInterpController::GetBlendInterpolator(unsigned short, bool, bool, float, unsigned char))
UNTESTED(bool NiFloatInterpController::ControlsTransform(NiInterpolator*, unsigned short) const)
UNTESTED(void NiFloatInterpController::UpdateFloatValue(float*))
UNTESTED(void NiLookAtController::ProcessClone(CloningProcess&))
UNTESTED(void NiPathController::ProcessClone(CloningProcess&))
UNTESTED(void NiFloatController::ProcessClone(CloningProcess&))
UNTESTED(void NiUVController::SetTarget(NiObjectNET*))
UNTESTED(void NiUVController::OnPreDisplay())
#undef UNUSED_STREAM
#undef UNUSED_ANIMATION
#undef UNTESTED

namespace {
void checkViewer(NiTimeController& controller, const char* title)
{
    NiObject& object = controller;
    NiObjectNET target;
    controller.m_fFrequency = 1.25f;
    controller.m_fPhase = -2.5f;
    controller.m_fLoKeyTime = -8;
    controller.m_fHiKeyTime = 12;
    controller.m_fStartTime = 0.5f;
    controller.m_fLastTime = 3.75f;
    const char* cycles[] = {
        "cycle type = LOOP", "cycle type = REVERSE", "cycle type = CLAMP", "cycle type = UNKNOWN",
    };
    const bool interp = controller.IsKindOfType(&NiControllerTypes::Interp);
    const bool single = controller.IsKindOfType(&NiControllerTypes::SingleInterp);
    const bool multi = controller.IsKindOfType(&NiControllerTypes::MultiTargetTransform);
    const unsigned upper = interp ? 0xa5c0 : 0xa5e0;
    for (unsigned flags = 0; flags < (interp ? 64u : 32u); ++flags) {
        controller.m_uiObjectFlags = static_cast<unsigned short>(flags | upper);
        controller.m_pkTarget = flags & 1 ? &target : nullptr;
        char address[48];
        sprintf_s(address, "m_pkTarget = %p", static_cast<void*>(controller.m_pkTarget));
        const char* expected[] = {
            "--- NiTimeController ---",
            "m_fFrequency = 1.25", "m_fPhase = -2.5", "m_fLoKeyTime = -8", "m_fHiKeyTime = 12",
            "m_fStartTime = 0.5", "m_fLastTime = 3.75", address,
            flags & 1 ? "anim type = APP_INIT" : "anim type = APP_TIME",
            cycles[(flags >> 1) & 3],
            flags & 8 ? "Active = true" : "Active = false",
            flags & 16 ? "Play Backwards = true" : "Play Backwards = false",
            interp ? "--- NiInterpController ---" : title,
            flags & 32 ? "IsManagerControlled = true" : "IsManagerControlled = false",
            multi ? title : "--- NiSingleInterpController ---", "m_usNumInterps = 65534",
        };
        NiViewerStringsArray lines(0, 2);
        object.GetViewerStrings(&lines);
        const unsigned count = multi ? 16 : single ? 15 : interp ? 14 : title ? 13 : 12;
        assert(lines.m_usSize == count && lines.m_usESize == lines.m_usSize);
        for (unsigned i = 0; i < lines.m_usSize; ++i) {
            auto* text = lines.m_pBase[i];
            assert(text && !std::strcmp(text, expected[i]));
            assert(FnvMemory::Size(text) > std::strlen(text));
            _NiFree_00aa10f0(const_cast<char*>(text));
        }
        assert(controller.m_uiObjectFlags == (flags | upper));
    }
    controller.m_pkTarget = nullptr;
}

// The PC base leaves target lookup and track access pure. This fixture only
// exercises the inherited metadata, viewer strings and timing.
struct InterpViewerFixture final : ControllerFixture<NiInterpController>
{
    unsigned short GetTargetCount() const override { std::abort(); }
    const char* GetTargetName(unsigned short) const override { std::abort(); }
    NiInterpolator* GetInterpolator(unsigned short) const override { std::abort(); }
    void SetInterpolator(NiInterpolator*, unsigned short) override { std::abort(); }
    void SetActiveTimeRange(float, float) override { std::abort(); }
    unsigned short GetTargetIndex(const char*) const override { std::abort(); }
    unsigned short GetTargetIndex(const NiFixedString&) const override { std::abort(); }
};

void checkControllers()
{
    ControllerFixture<> base;
    NiLookAtController look;
    NiPathController path;
    NiUVController uv;
    ControllerFixture<NiFloatController> scalar;
    NiRollController roll;
    InterpViewerFixture interp;
    NiSingleInterpController single;
    NiMultiTargetTransformController multi;
    multi.m_usNumInterps = 0xfffe; // viewer reads only the unsigned count, not the arrays
    const struct {
        NiTimeController* object;
        const NiRTTI *type, *parent;
        const char *name, *title;
    } cases[] = {
        {&base, &DAT_011f49e4, &NiObject::ms_RTTI, "NiTimeController", nullptr},
        {&look, &NiLookAtController::ms_RTTI, &DAT_011f49e4, "NiLookAtController", "--- NiLookAtController ---"},
        {&path, &NiPathController::ms_RTTI, &DAT_011f49e4, "NiPathController", "--- NiPathController ---"},
        {&uv, &NiUVController::ms_RTTI, &DAT_011f49e4, "NiUVController", "--- NiUVController ---"},
        {&scalar, &NiFloatController::ms_RTTI, &DAT_011f49e4, "NiFloatController", "--- NiFloatController ---"},
        // A48790 calls the time viewer directly, despite the RTTI parent being Float.
        {&roll, &NiRollController::ms_RTTI, &NiFloatController::ms_RTTI, "NiRollController", "--- NiRollController ---"},
        {&interp, &NiControllerTypes::Interp, &DAT_011f49e4, "NiInterpController", nullptr},
        {&single, &NiControllerTypes::SingleInterp, &NiControllerTypes::Interp, "NiSingleInterpController", nullptr},
        {&multi, &NiControllerTypes::MultiTargetTransform, &NiControllerTypes::Interp,
         "NiMultiTargetTransformController", "--- NiMultiTargetTransformController ---"},
    };
    for (const auto& item : cases) {
        auto* type = item.object->GetRTTI();
        assert(type == item.type && type->m_pkBaseRTTI == item.parent);
        assert(!std::strcmp(type->m_pcName, item.name));
        assert(item.object->GetStreamableRTTI() == type);
        assert(item.object->IsKindOfType(&NiObject::ms_RTTI));
        for (const auto& other : cases) {
            const bool matches = other.type == item.type || other.type == item.parent || other.type == &DAT_011f49e4;
            assert(item.object->DynamicCast(other.type) == (matches ? item.object : nullptr));
        }
        checkViewer(*item.object, item.title);
    }
}

void checkControllerTiming()
{
    unsigned bits;
    std::memcpy(&bits, &NiInterpController::INVALID_TIME, sizeof(bits));
    assert(bits == 0xff7fffff && NiInterpController::INVALID_TIME == -FLT_MAX);

    NiLight target;
    NiPointer<NiInterpolator> sample(new NiFloatInterpolator(0.375f));
    NiLightDimmerController dimmer;
    dimmer.SetInterpolator(sample, 0);
    dimmer.m_pkTarget = &target;
    dimmer.m_fFrequency = 2;
    dimmer.m_fPhase = 0.5f;
    dimmer.m_fLoKeyTime = 0;
    dimmer.m_fHiKeyTime = 7;
    dimmer.m_fStartTime = -FLT_MAX;
    dimmer.m_fLastTime = 3;
    dimmer.m_fWeightedLastTime = 42;
    dimmer.m_fScaledTime = 17;
    sample->m_fLastTime = 19;
    target.revID = 10;
    auto update = [&](float time, unsigned long revision, float expectedTime) {
        UpdateDimmer(&dimmer, nullptr, time);
        assert(target.revID == revision && target.m_fDimmer == 0.375f);
        assert(dimmer.m_fScaledTime == expectedTime && sample->m_fLastTime == expectedTime);
    };

    // Managed updates bypass even the inactive, forced and same-time gates.
    constexpr unsigned short clamp = 0xa504;
    dimmer.m_uiObjectFlags = clamp | 0x20 | 0x40 | 0x80;
    update(3, 11, -FLT_MAX);
    assert(dimmer.m_uiObjectFlags == 0xa5e4 && dimmer.m_fStartTime == -FLT_MAX);
    assert(dimmer.m_fLastTime == 3 && dimmer.m_fWeightedLastTime == 42);
    dimmer.m_uiObjectFlags &= ~0x20;
    update(4, 11, -FLT_MAX); // Force alone cannot activate a controller.
    assert(dimmer.m_uiObjectFlags == 0xa5c4 && dimmer.m_fLastTime == 3);

    dimmer.m_uiObjectFlags = clamp | 0x08 | 0x40;
    dimmer.m_fLastTime = -FLT_MAX;
    update(2, 12, 4.5f);
    assert(dimmer.m_fStartTime == 2 && dimmer.m_fLastTime == 2 && dimmer.m_fWeightedLastTime == 4);
    update(2, 12, 4.5f);
    update(4, 13, 7);
    update(5, 13, 7); // A new raw time still maps to the previous clamped time.
    assert(dimmer.m_fLastTime == 5 && dimmer.m_fWeightedLastTime == 10);
    dimmer.SetForceUpdate(true);
    assert(dimmer.m_uiObjectFlags == 0xa5cc);
    update(5, 14, 7);
    assert(dimmer.m_uiObjectFlags == 0xa54c); // Only force was consumed.
    update(5, 14, 7);
    dimmer.m_uiObjectFlags &= ~0x40;
    dimmer.m_fScaledTime = -3;
    update(6, 15, -3);
    assert(dimmer.m_fLastTime == 5 && dimmer.m_fWeightedLastTime == 10);
}

void checkAdvance(NiInterpController& controller, bool keyed)
{
    for (unsigned short flags : {0xffdf, 0xffff}) {
        controller.m_uiObjectFlags = flags;
        controller.m_fLoKeyTime = 7.f;
        controller.m_fHiKeyTime = 13.f;
        controller.m_fPhase = -2.5f;
        controller.AdvanceControllerTime();
        const bool managed = (flags & 0x20) != 0;
        assert(controller.m_fLoKeyTime == (managed ? 7.f : keyed ? -3.f : 0.f));
        assert(controller.m_fHiKeyTime == (managed ? 13.f : keyed ? 9.f : 0.f));
        assert(controller.m_fPhase == -2.5f && controller.m_uiObjectFlags == flags);
    }
}

void checkChildViewer(NiSingleInterpController& single, NiInterpolator* child, NiFloatData* data)
{
    NiViewerStringsArray lines(0, 2);
    single.GetViewerStrings(&lines);
    assert(lines.m_usSize == 23 && lines.m_usESize == 23);
    char address[48], value[48], track[48];
    sprintf_s(address, "this = %p", static_cast<void*>(child));
    sprintf_s(value, "m_fFloatValue = %g", -FLT_MAX);
    sprintf_s(track, "m_spFloatData = %p", static_cast<void*>(data));
    const char* expected[] = {"--- NiSingleInterpController ---", "--- NiObject ---", address,
                              "m_uiRefCount = 2", "--- NiInterpolator ---", "--- NiKeyBasedInterpolator ---",
                              "--- NiFloatInterpolator ---", value, track};
    for (unsigned i = 0; i < lines.m_usSize; ++i) {
        auto* text = lines.m_pBase[i];
        if (i >= 14)
            assert(text && !std::strcmp(text, expected[i - 14]));
        _NiFree_00aa10f0(const_cast<char*>(text));
    }
}

template<unsigned Size>
struct ControllerOutput final : NiBinaryStream
{
    unsigned char bytes[Size]{};
    unsigned offset = 0;
    template<class T> void expect(T value)
    {
        assert(offset + sizeof(value) <= GetPosition());
        assert(!std::memcmp(bytes + offset, &value, sizeof(value)));
        offset += sizeof(value);
    }
    void expectBase(const NiTimeController& controller, unsigned next, unsigned target)
    {
        expect(next);
        expect(controller.m_uiObjectFlags);
        expect(controller.m_fFrequency);
        expect(controller.m_fPhase);
        expect(controller.m_fLoKeyTime);
        expect(controller.m_fHiKeyTime);
        expect(target);
    }
    ControllerOutput()
    {
        m_pfnWrite = [](NiBinaryStream* stream, const void* source, unsigned n, unsigned* width, unsigned count) {
            auto& output = *static_cast<ControllerOutput*>(stream);
            assert(count == 1 && *width == n && output.GetPosition() + n <= sizeof(output.bytes));
            std::memcpy(output.bytes + output.GetPosition(), source, n);
            return n;
        };
    }
};

void checkSingleStream(NiSingleInterpController& single, NiInterpolator* child, NiFloatData* data)
{
    NiStream stream;
    NiObject& object = single;
    assert(object.RegisterStreamables(stream) && !object.RegisterStreamables(stream));
    assert(stream.m_kObjects.m_uiSize == (child ? 4 : 2));
    assert(stream.GetLoadedObject(0) == &single && stream.GetLoadedObject(1) == single.m_spNext.m_pObject);
    if (child) {
        assert(stream.GetLoadedObject(2) == child && stream.GetLoadedObject(3) == data);
        assert(child->GetRefCount() == 3 && data->GetRefCount() == 3);
    }
    // The target is not recursively registered by the controller.
    assert(stream.RegisterSaveObject(single.m_pkTarget));
    ControllerOutput<30> output;
    stream.m_pkOstr = &output;
    object.SaveBinary(stream);
    stream.m_pkOstr = nullptr;
    assert(output.GetPosition() == sizeof(output.bytes));
    output.expectBase(single, 1u, child ? 4u : 2u);
    output.expect(child ? 2u : 0xffffffffu);
    assert(output.offset == sizeof(output.bytes));
}

void checkInterpControllers()
{
    struct Probe final : NiSingleInterpController
    {
        mutable unsigned calls = 0;
        bool TargetIsRequired(NiObjectNET* target) const override
        {
            ++calls;
            assert(target == m_pkTarget);
            return !target;
        }
    } probe;
    NiObjectNET invalid;
    probe.m_pkTarget = nullptr;
    NiTimeController& check = probe;
    assert(check.TargetIsRequiredType() && probe.calls == 1);
    probe.m_pkTarget = &invalid;
    assert(!check.TargetIsRequiredType() && probe.calls == 2);
    probe.m_pkTarget = nullptr;
    InterpViewerFixture base;
    checkAdvance(base, false);
    NiPointer<NiObjectNET> target(new NiObjectNET);
    NiPointer<NiSingleInterpController> owner(new NiSingleInterpController{});
    NiSingleInterpController& single = *owner;
    NiInterpController& controller = single;
    single.m_pkTarget = target.m_pObject;
    single.m_spNext = new ControllerFixture<>{};
    single.m_fFrequency = 1.25f;
    single.m_fStartTime = 0.f;
    single.m_fLastTime = 3.75f;
    target->SetName(NiFixedString("Torso"));
    const NiFixedString match("Torso"), miss("Head");
    assert(target->m_kName.m_kHandle == match.m_kHandle);
    assert(controller.GetTargetCount() == 1 && !controller.GetTargetName(0));
    assert(!controller.GetTargetName(0xffff) && controller.GetTargetIndex("Head") == 0);
    assert(controller.GetTargetIndex(match) == 0 && controller.GetTargetIndex(miss) == 0xffff);
    // Check the Win32 ABI too: the adjacent C-string overload has a different argument.
    using Count = unsigned short (__thiscall*)(const NiInterpController*);
    using Name = const char* (__thiscall*)(const NiInterpController*, unsigned short);
    using CString = unsigned short (__thiscall*)(const NiInterpController*, const char*);
    using Lookup = unsigned short (__thiscall*)(const NiInterpController*, const NiFixedString&);
    auto** slots = *reinterpret_cast<void***>(&controller);
    assert(reinterpret_cast<Count>(slots[45])(&controller) == 1);
    assert(!reinterpret_cast<Name>(slots[46])(&controller, 0));
    assert(reinterpret_cast<CString>(slots[47])(&controller, "Head") == 0);
    const auto lookup = reinterpret_cast<Lookup>(slots[48]);
    assert(lookup(&controller, match) == 0 && lookup(&controller, miss) == 0xffff);
    checkAdvance(single, false);
    checkSingleStream(single, nullptr, nullptr);
    assert(single.GetRefCount() == 1 && target->GetRefCount() == 1 && single.m_spNext->GetRefCount() == 1);

    // Exercise real NiKeyBasedInterpolator time queries with a non-zero interval.
    const auto mode = NiAnimationKey::LINKEY;
    FnvKeys::RegisterTrack(mode);
    const auto allocate = FnvKeys::View<void* (*)(unsigned)>{FnvKeys::Allocate, 0}[mode];
    const float samples[][2] = {{-3, 4}, {1, 0}, {9, 2}};
    auto* keys = static_cast<TimedAnimationKey*>(allocate(3));
    std::memcpy(keys, samples, sizeof(samples));
    NiPointer<NiFloatData> data(new NiFloatData);
    data->ReplaceAnim(keys, 3, mode);
    NiPointer<NiInterpolator> child(new NiFloatInterpolator(data.m_pObject));
    controller.SetInterpolator(child.m_pObject, 0);
    assert(controller.GetInterpolator(0) == child.m_pObject && child->GetRefCount() == 2);
    checkAdvance(single, true);
    checkChildViewer(single, child.m_pObject, data.m_pObject);
    checkSingleStream(single, child.m_pObject, data.m_pObject);
    assert(child->GetRefCount() == 2 && data->GetRefCount() == 2 && single.GetRefCount() == 1);

    NiSingleInterpController other{};
    NiObjectNET differentTarget;
    other.m_pkTarget = &differentTarget;
    other.m_uiObjectFlags = single.m_uiObjectFlags;
    other.m_fFrequency = single.m_fFrequency;
    other.m_fPhase = single.m_fPhase;
    other.m_fLoKeyTime = single.m_fLoKeyTime;
    other.m_fHiKeyTime = single.m_fHiKeyTime;
    assert(!single.IsEqual(&other) && !other.IsEqual(&single));
    other.SetInterpolator(new NiInterpolator, 0);
    assert(!single.IsEqual(&other)); // child RTTI differs
    other.SetInterpolator(new NiFloatInterpolator(data.m_pObject), 0);
    assert(single.IsEqual(&other) && other.IsEqual(&single));
    other.m_fPhase += 1.f;
    assert(!single.IsEqual(&other));
    other.m_fPhase = single.m_fPhase;
    other.SetInterpolator(nullptr, 0);
    controller.SetInterpolator(nullptr, 0);
    assert(single.IsEqual(&other) && child->GetRefCount() == 1 && data->GetRefCount() == 2);
}

using Multi = NiMultiTargetTransformController;
static_assert(sizeof(Multi) == 0x40 && offsetof(Multi, m_pkBlendInterpolators) == 0x34);
static_assert(offsetof(Multi, m_ppTargetObjects) == 0x38 && offsetof(Multi, m_usNumInterps) == 0x3c);
static_assert(sizeof(NiBlendTransformInterpolator) == 0x30);

#include "blend_transform_smoke.inl"

void checkSelectivePasses()
{
    Multi controller;
    controller.m_uiObjectFlags = 8;
    controller.UpdateInterpolatorsAtTime(1.f, false);
    controller.UpdateInterpolatorsAtTime(2.f, true); // Empty, both arrays null.
    NiAVObject selected, ordinary, last, replacement;
    selected.m_uFlags = last.m_uFlags = 0x8000e;
    ordinary.m_uFlags = 0x8000c;
    NiAVObject* targets[] = {&selected, nullptr, &ordinary, &last};
    TransformSample samples[4];
    NiBlendTransformInterpolator blends[4];
    for (unsigned i = 0; i < 4; ++i) {
        blends[i].m_ucInterpCount = 1;
        blends[i].m_ucSingleIdx = 0;
        blends[i].m_pkSingleInterpolator = &samples[i];
        samples[i].pose.m_fScale = -(2.f + i);
    }
    auto& pose = samples[0].pose;
    pose.m_kTranslate = 4;
    pose.y = -5;
    pose.z = 6;
    pose.m_kRotate = pose.qz = pose.qw = 0;
    pose.qy = 2; // WXYZ, a half turn around X after the real blend normalizes it.
    samples[2].pose.m_kRotate = 1; // X still invalid, as is translation X.
    samples[2].pose.y = 99;
    samples[3].success = false;
    controller.m_ppTargetObjects = targets;
    controller.m_pkBlendInterpolators = blends;
    controller.m_usNumInterps = 4;
    controller.m_fLastTime = 71;
    controller.m_fScaledTime = 72;
    controller.m_fWeightedLastTime = 73;
    auto pass = [&](float time, bool skip, unsigned mask) {
        auto flags = controller.m_uiObjectFlags;
        NiAVObject* before[] = {targets[0], targets[1], targets[2], targets[3]};
        for (auto& sample : samples)
            sample.calls = 0;
        controller.UpdateInterpolatorsAtTime(time, skip);
        assert(controller.m_uiObjectFlags == flags && controller.m_fLastTime == 71);
        assert(controller.m_fScaledTime == 72 && controller.m_fWeightedLastTime == 73);
        for (unsigned i = 0; i < 4; ++i) {
            const bool visited = (mask & (1u << i)) != 0;
            const bool sampled = visited && blends[i].m_ucInterpCount;
            assert((blends[i].m_fLastTime == time) == visited);
            assert(samples[i].calls == unsigned(sampled));
            if (sampled)
                assert(samples[i].sampled == time && samples[i].received == before[i]);
        }
    };
    controller.m_uiObjectFlags = 0xfff7;
    pass(3, false, 0);
    pass(4, true, 0);
    controller.m_uiObjectFlags |= 8;
    const auto untouched = last.m_kLocal;
    // An empty blend fails without clearing a preceding target's valid sample.
    blends[3].m_ucInterpCount = 0;
    pass(5, false, 0x9);
    assert(!std::memcmp(&last.m_kLocal, &untouched, sizeof(untouched)));
    blends[3].m_ucInterpCount = 1;
    pass(5.5f, false, 0x9);
    assert(!std::memcmp(&last.m_kLocal, &untouched, sizeof(untouched))); // Failed child.
    const auto& local = selected.m_kLocal;
    assert(local.m_fScale == 2 && local.m_Translate.x == 4 && local.m_Translate.y == -5 && local.m_Translate.z == 6);
    assert(local.m_Rotate.m_pEntry[0][0] == 1 && local.m_Rotate.m_pEntry[1][1] == -1 &&
           local.m_Rotate.m_pEntry[2][2] == -1);
    auto scaleOnly = local;
    ordinary.m_kLocal = scaleOnly;
    scaleOnly.m_fScale = 4;
    samples[3].success = true;
    pass(-6.25f, true, 0xc);
    assert(!std::memcmp(&ordinary.m_kLocal, &scaleOnly, sizeof(scaleOnly)));
    assert(last.m_kLocal.m_fScale == 5);
    last.m_uFlags &= ~2u;
    pass(7, false, 0x1);
    pass(8, true, 0xc);
    targets[3] = nullptr;
    pass(9, true, 0x4);
    targets[3] = &last;
    last.m_uFlags |= 2;

    // Unlike normal Update, 4F0380 writes the cached target on both paths.
    samples[0].slot = &targets[0];
    samples[3].slot = &targets[3];
    samples[0].replacement = samples[3].replacement = &replacement;
    pose.m_fScale = -FLT_MAX;
    pose.m_kTranslate = 11;
    samples[3].pose.m_fScale = -12;
    pass(10, false, 0x9);
    assert(targets[0] == &replacement && targets[3] == &replacement);
    assert(local.m_Translate.x == 11 && local.m_fScale == 2 && last.m_kLocal.m_fScale == 12);
    assert(!std::memcmp(&replacement.m_kLocal, &untouched, sizeof(untouched)));
    assert(selected.m_uFlags == 0x8000e && ordinary.m_uFlags == 0x8000c && last.m_uFlags == 0x8000e);

    controller.m_usNumInterps = 1;
    samples[0].slot = nullptr;
    targets[0] = &selected;
    pass(11, true, 0x1); // With one target the last-slot rule applies to slot zero.
}

// Only observe the leaf calls. Both controller and blend dispatch use the
// production SetActiveTimeRange bodies, including the cached single child.
struct RangeObserver final : NiInterpolator
{
    unsigned calls = 0;
    void SetActiveTimeRange(float start, float end) override
    {
        assert(start == -5.25f && end == 16.5f);
        ++calls;
    }
};

void checkMultiRanges(NiInterpController& controller, NiBlendTransformInterpolator* blends)
{
    NiPointer<RangeObserver> first(new RangeObserver), last(new RangeObserver), single(new RangeObserver);
    NiBlendInterpolator__InterpArrayItem items[4]{};
    items[0].m_spControllerInterpolator = first.m_pObject;
    items[3].m_spControllerInterpolator = last.m_pObject;
    blends[0].m_pkSingleInterpolator = single.m_pObject;
    blends[0].m_ucInterpCount = 1;
    blends[2].m_pkInterpArray = items;
    blends[2].m_ucArraySize = 4;
    blends[2].m_ucInterpCount = 2;
    for (unsigned short index = 0; index < 4; ++index) {
        assert(controller.GetInterpolator(index) == &blends[index]);
        assert(controller.GetBlendInterpolator(index, true, false, -2.75f, 255) == &blends[index]);
    }
    // PC transform blends inherit NiInterpolator's zero-range query, even
    // when populated. The active-range setter, by contrast, visits children.
    checkAdvance(controller, false);
    controller.SetActiveTimeRange(-5.25f, 16.5f);
    assert(first->calls == 1 && last->calls == 1 && single->calls == 1);
    assert(first->GetRefCount() == 2 && last->GetRefCount() == 2 && single->GetRefCount() == 1);
    blends[0].m_pkSingleInterpolator = nullptr;
    blends[0].m_ucInterpCount = 0;
    blends[2].m_pkInterpArray = nullptr;
    blends[2].m_ucArraySize = blends[2].m_ucInterpCount = 0;
}

void checkMultiSave(Multi& multi)
{
    NiStream stream;
    NiObject& object = multi;
    assert(stream.RegisterSaveObject(multi.m_pkTarget));
    assert(stream.RegisterSaveObject(multi.m_spNext.m_pObject));
    if (multi.m_usNumInterps) {
        assert(stream.RegisterSaveObject(multi.m_ppTargetObjects[2]));
        assert(stream.RegisterSaveObject(multi.m_ppTargetObjects[0]));
    }
    ControllerOutput<44> output;
    stream.m_pkOstr = &output;
    object.SaveBinary(stream);
    stream.m_pkOstr = nullptr;
    output.expectBase(multi, 1u, 0u);
    output.expect(multi.m_usNumInterps);
    if (multi.m_usNumInterps) {
        for (unsigned id : {3u, 0xffffffffu, 2u, 3u})
            output.expect(id);
    }
    assert(output.GetPosition() == (multi.m_usNumInterps ? 44u : 28u));
    assert(output.offset == output.GetPosition());
}

struct ComparedTarget final : NiAVObject
{
    mutable NiObject* compared = nullptr;
    bool IsEqual(NiObject* object) const override
    {
        compared = object;
        return NiAVObject::IsEqual(object);
    }
};

void checkMultiClone()
{
    TestContext context;
    Multi source, dest;
    NiAVObject hit, miss, mappedNull, replacement;
    NiAVObject* targets[] = {&hit, &miss, &mappedNull, nullptr};
    NiBlendTransformInterpolator inputs[4];
    source.m_pkBlendInterpolators = inputs;
    source.m_ppTargetObjects = targets;
    source.m_usNumInterps = 4;
    hit.NiObject::CopyMemberData(&replacement, context);
    mappedNull.NiObject::CopyMemberData(nullptr, context);
    source.m_pkTarget = &hit;
    source.m_uiObjectFlags = 0x80a0;
    source.m_fFrequency = 1.25f;
    source.m_fPhase = -2.5f;
    source.m_fLoKeyTime = -5.f;
    source.m_fHiKeyTime = 8.f;
    source.m_fStartTime = 11.f;
    source.m_fLastTime = 12.f;
    source.m_fWeightedLastTime = 13.f;
    source.m_fScaledTime = 14.f;
    dest.m_fScaledTime = 17.f;

    NiPointer<NiInterpolator> child(new NiFloatInterpolator);
    NiBlendInterpolator& acceptsTransforms = inputs[0];
    assert(acceptsTransforms.InterpolatorIsCorrectType(&inputs[1]));
    assert(!acceptsTransforms.InterpolatorIsCorrectType(child.m_pObject));
    NiBlendInterpolator__InterpArrayItem items[4]{};
    items[1].m_spControllerInterpolator = child.m_pObject;
    for (unsigned i = 0; i < 4; ++i) {
        auto& input = inputs[i];
        input.m_uFlags = 2;
        input.m_ucArraySize = 1;
        input.m_ucInterpCount = i == 1 ? 1 : 0;
        input.m_ucSingleIdx = i == 1 ? 0 : 0xff;
        input.m_cHighPriority = input.m_cNextHighPriority = -128;
        input.m_pkInterpArray = &items[i];
        input.m_pkSingleInterpolator = items[i].m_spControllerInterpolator.m_pObject;
        input.m_fWeightThreshold = 0.125f * i;
        input.m_fSingleTime = 7.f;
    }
    source.CopyMemberData(&dest, context);
    assert(dest.m_pkTarget == &replacement && dest.m_uiObjectFlags == source.m_uiObjectFlags);
    assert(dest.m_fWeightedLastTime == 13.f && dest.m_fScaledTime == 17.f);
    auto* outputs = dest.m_pkBlendInterpolators;
    auto** copies = dest.m_ppTargetObjects;
    assert(dest.m_usNumInterps == 4 && outputs && copies);
    for (unsigned i = 0; i < 4; ++i) {
        auto& input = inputs[i];
        assert(outputs[i].GetRefCount() == 1 && !copies[i]);
        if (i)
            copies[i] = &hit; // distinguish cleared from untouched in ProcessClone
        NiObject* mapped = nullptr;
        assert(input.FindClone(context, mapped) && mapped == &outputs[i]);
        assert(outputs[i].m_fWeightThreshold == input.m_fWeightThreshold);
        assert(outputs[i].m_pkInterpArray != &items[i] && !outputs[i].m_pkSingleInterpolator);
    }
    auto* cloned = outputs[1].m_pkInterpArray[0].m_spControllerInterpolator.m_pObject;
    assert(cloned && cloned != child.m_pObject && cloned->GetRefCount() == 1);
    NiObject& original = source;
    original.ProcessClone(context);
    assert(NiObject::HasProcessedClone(&source, context));
    assert(NiObject::HasProcessedClone(child.m_pObject, context));
    assert(outputs[1].m_pkSingleInterpolator == cloned && cloned->GetRefCount() == 1);
    assert(copies[0] == &replacement && !copies[1] && !copies[2]);
    assert(copies[3] == &hit); // null source leaves destination untouched
    assert(!NiObject::HasProcessedClone(&hit, context) && replacement.GetRefCount() == 0);
    for (unsigned i = 0; i < 4; ++i) {
        assert(NiObject::HasProcessedClone(&inputs[i], context));
        assert(!NiObject::HasProcessedClone(&outputs[i], context));
        inputs[i].m_pkInterpArray = nullptr; // borrowed from the stack; outputs own their copies
    }
    assert(child->GetRefCount() == 2);
    releaseMultiStorage(dest);
    assert(child->GetRefCount() == 2 && !hit.GetRefCount() && !replacement.GetRefCount());
}

void checkMultiController()
{
    NiPointer<NiAVObject> owner(new NiAVObject), hip(new NiAVObject), hand(new NiAVObject);
    const NiFixedString hipName("Hip"), handName("Hand"), absent("Elbow");
    hip->SetName(hipName);
    hand->SetName(handName);
    Multi multi;
    NiInterpController& controller = multi;
    multi.m_pkTarget = owner.m_pObject;
    multi.m_spNext = new ControllerFixture<>{};
    multi.m_fFrequency = 4.25f;
    assert(!controller.GetTargetCount() && controller.GetTargetIndex(hipName) == 0xffff);
    assert(controller.GetTargetIndex("Hip") == 0xffff);
    checkAdvance(controller, false);
    checkMultiSave(multi);

    NiBlendTransformInterpolator blends[4];
    NiAVObject* targets[] = {hip.m_pObject, nullptr, hand.m_pObject, hip.m_pObject};
    multi.m_pkBlendInterpolators = blends;
    multi.m_ppTargetObjects = targets;
    multi.m_usNumInterps = 4;
    assert(controller.GetTargetCount() == 4);
    assert(controller.GetTargetName(2) == handName.m_kHandle);
    assert(controller.GetTargetIndex(hipName) == 0 && controller.GetTargetIndex("Hip") == 0);
    assert(controller.GetTargetIndex(absent) == 0xffff && controller.GetTargetIndex("hand") == 0xffff);
    assert(controller.GetTargetIndex(static_cast<const char*>(nullptr)) == 0xffff);
    // The two PC slots take different argument types and compare by content
    // and identity respectively. Borrow a non-interned buffer for this call.
    char name[] = "Hand";
    using CString = unsigned short (__thiscall*)(const NiInterpController*, const char*);
    using Fixed = unsigned short (__thiscall*)(const NiInterpController*, const NiFixedString&);
    auto** slots = *reinterpret_cast<void***>(&controller);
    assert(reinterpret_cast<CString>(slots[47])(&controller, name) == 2);
    auto lookup = reinterpret_cast<Fixed>(slots[48]);
    assert(lookup(&controller, handName) == 2);
    NiFixedString borrowed;
    auto* original = borrowed.m_kHandle;
    borrowed.m_kHandle = name;
    assert(lookup(&controller, borrowed) == 0xffff);
    borrowed.m_kHandle = original;
    checkMultiRanges(controller, blends);
    checkMultiSave(multi);
    assert(owner->GetRefCount() == 1 && hip->GetRefCount() == 1 && hand->GetRefCount() == 1);

    ComparedTarget copy;
    copy.SetName(handName);
    NiAVObject* others[] = {hip.m_pObject, nullptr, &copy, hip.m_pObject};
    Multi peer;
    peer.m_uiObjectFlags = multi.m_uiObjectFlags;
    peer.m_fFrequency = multi.m_fFrequency;
    peer.m_fPhase = multi.m_fPhase;
    peer.m_fLoKeyTime = multi.m_fLoKeyTime;
    peer.m_fHiKeyTime = multi.m_fHiKeyTime;
    peer.m_pkTarget = hip.m_pObject;
    peer.m_ppTargetObjects = others;
    assert(!controller.IsEqual(&peer)); // count differs
    peer.m_usNumInterps = 4;
    assert(controller.IsEqual(&peer) && copy.compared == hand.m_pObject);
    copy.m_uFlags ^= NiAVObject::APP_CULLED;
    assert(!controller.IsEqual(&peer));
    copy.m_uFlags ^= NiAVObject::APP_CULLED;
    others[1] = &copy;
    assert(!controller.IsEqual(&peer) && !peer.IsEqual(&multi));
    others[1] = nullptr;
    peer.m_fPhase += 1.f;
    assert(!controller.IsEqual(&peer));
}
}

int main()
{
    const auto before = NiRefObject::ms_lObjectCount;
    checkControllers();
    checkControllerTiming();
    checkInterpControllers();
    checkMultiController();
    checkTransformBlendLifetime();
    checkMultiStorage();
    checkMultiClone();
    checkTransformBlendLoad();
    checkMultiUpdate();
    checkSelectivePasses();
    checkWeightedTransforms();
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 controller viewers: 9 RTTI chains, 384 flag cases, bounded cycle text and exact titles passed");
    std::puts("Win32 light dimmer: managed sentinel, active and force gates, repeated and clamped times passed");
    std::puts("Win32 interp controllers: managed ranges, child viewers, target indices, registration, save and equality passed");
    std::puts("Win32 multi-target: borrowed arrays, lookup slots, blend dispatch, save links and equality passed");
    std::puts("Win32 multi-target: transform factory, array allocation, repeated clear, clone and target remapping passed");
    std::puts("Win32 multi-target: transform payloads, selective updates, weighted channels and hemisphere passed");
    std::puts("Win32 bip-node: two selective passes, last target, cached targets and partial transforms passed");
}
