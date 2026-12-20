// Real emitter selectors and interpolation classes, without particle rendering.
#if !defined(_M_IX86) || defined(NDEBUG)
#error The emitter checks require Win32 with assertions enabled
#endif
#include <cassert>
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <memory>
#define FNV64_NIPOINTER_INLINE_BODIES
#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "NiStream.h"
#include <fnv_native_nistream.h>
#include "fnv_native_binary_stream.inl"
#include "fnv_native_stream_bytes.h"
#include "fnv_native_allocator.h"
#include "fnv_startup_scene.h"
#include "NiRTTI.h"
#include "NiControllerTypes.h"
#include "NiStringCompare.h"
#include "NiGeometryRTTI.h"
#include "NiParticleTypes.h"
#include "NiViewerStrings.h"
#include "NiTPrimitiveArray.h"
#include "NiBlendBoolInterpolator.h"
#include "NiBlendFloatInterpolator.h"
#include "niblendinterpolator_types_NiBlendInterpolator__InterpArrayItem.h"
#include "NiBoolDataPointer.inl"
#include "NiBoolTrack.h"
#include "NiTrackStream.h"
#include "NiFloatInterpolator.h"
#include "NiBoolInterpolator.h"
#include "NiFloatKey.h"
#include "NiPSysEmitterCtlr.h"
#include "NiPSysEmitter.h"
#include "NiUpdateData.h"
#include "NiParticleSystem.h"
#include "NiParticlesData.h"
#include "NiTrackRecords.h"
#include "fnv_animation_keys.h"
#include "../../src/bsshader/bsfadenode_viewer.inl"
void* __cdecl _NiMalloc(unsigned);
void __cdecl _NiFree(void*);
extern NiRTTI DAT_011f49e4; // NiTimeController from the scene provider.
#include "emitter_bodies.inl"

// As in blend_stream_smoke, isolate unrelated virtuals and the local
// controller lifetime. Neither selectors nor type checks are substituted.
NiPSysEmitterCtlr::NiPSysEmitterCtlr()
    : m_pkLastBirthRateInterpolator(nullptr), m_fLastScaledTime(-FLT_MAX),
      m_bLastActive(false), m_kParticleAges{} {}
NiPSysEmitterCtlr::~NiPSysEmitterCtlr() { _NiFree(m_kParticleAges.m_pBase); }
NiPSysModifier::NiPSysModifier() = default;
NiPSysEmitter::NiPSysEmitter() = default;
NiPSysEmitter::~NiPSysEmitter() = default;
NiParticles::NiParticles() = default;
NiParticles::~NiParticles() = default;
NiParticleSystem::NiParticleSystem() : m_kModifiers{}, m_fLastTime(0.f) {}
NiParticleSystem::~NiParticleSystem() = default;
NiBoolInterpolator::~NiBoolInterpolator() throw() = default;
UNTESTED(NiFile* NiFile::GetFile(const char*, OpenMode, unsigned))
UNTESTED(NiInterpolator* NiInterpolator::CloneForTimeRange(float, float))
UNTESTED(NiObject* NiBoolInterpolator::MakeClone(CloningProcess&))
UNTESTED(bool NiBoolInterpolator::IsEqual(NiObject*) const)
UNTESTED(void NiBoolInterpolator::Collapse())
UNTESTED(void NiBoolInterpolator::SetActiveTimeRange(float, float))
UNTESTED(NiInterpolator* NiBoolInterpolator::CloneForTimeRange(float, float))
UNTESTED(unsigned char NiBlendInterpolator::AddInterpolatorItem(NiInterpolator*, float, char, float))
UNTESTED(void NiBlendInterpolator::RemoveInterpolatorAt(unsigned char))
UNTESTED(bool NiBlendInterpolator::GrowInterpolatorArray())
#define UNUSED_LINKS(T) \
    UNTESTED(void T::LoadBinary(NiStream&)) \
    UNTESTED(void T::LinkObject(NiStream&))
UNUSED_LINKS(NiTimeController)
UNUSED_LINKS(NiInterpController)
UNUSED_LINKS(NiSingleInterpController)
UNUSED_LINKS(NiPSysModifierCtlr)
UNUSED_LINKS(NiPSysEmitterCtlr)
UNUSED_LINKS(NiPSysModifier)
UNUSED_LINKS(NiPSysEmitter)
UNUSED_LINKS(NiParticleSystem)
#undef UNUSED_LINKS
UNTESTED(bool NiPSysModifier::RegisterStreamables(NiStream&))
UNTESTED(void NiPSysModifier::SaveBinary(NiStream&))
UNTESTED(bool NiPSysModifier::IsEqual(NiObject*) const)
UNTESTED(void NiPSysModifier::ProcessClone(CloningProcess&))
UNTESTED(void NiPSysModifier::Update(float, NiPSysData*))
UNTESTED(void NiPSysModifier::Initialize(NiPSysData*, unsigned short))
UNTESTED(void NiPSysModifier::HandleReset())
UNTESTED(void NiPSysModifier::SetActive(bool))
UNTESTED(void NiPSysModifier::SetTargetSystem(NiParticleSystem*))
UNTESTED(bool NiPSysModifier::IsDeferred() const)
UNTESTED(void NiPSysEmitter::SaveBinary(NiStream&))
UNTESTED(bool NiPSysEmitter::IsEqual(NiObject*) const)
UNTESTED(void NiPSysEmitter::GetViewerStrings(NiViewerStringsArray*))
UNTESTED(void NiPSysEmitter::vf41(float, unsigned short, const float*))
UNTESTED(void NiPSysEmitter::GetPositionAndDirection(NiPoint3&, NiPoint3&))
UNTESTED(void NiSingleInterpController::SetInterpolator(NiInterpolator*, unsigned short))
UNTESTED(bool NiInterpController::RegisterStreamables(NiStream&))
UNTESTED(void NiInterpController::SaveBinary(NiStream&))
UNTESTED(bool NiInterpController::IsEqual(NiObject*) const)
UNTESTED(void NiInterpController::GetViewerStrings(NiViewerStringsArray*))
UNTESTED(void NiPSysModifierCtlr::ProcessClone(CloningProcess&))
UNTESTED(void NiPSysModifierCtlr::GetViewerStrings(NiViewerStringsArray*))
UNTESTED(void NiPSysModifierCtlr::vf59())
UNTESTED(void NiPSysEmitterCtlr::ProcessClone(CloningProcess&))
UNTESTED(void NiPSysEmitterCtlr::GetViewerStrings(NiViewerStringsArray*))
UNTESTED(NiObject* NiPSysEmitterCtlr::MakeClone(CloningProcess&))
UNTESTED(void NiPSysEmitterCtlr::vf60())
UNTESTED(void NiParticles::CalculateConsistency(bool))
UNTESTED(NiObject* NiParticleSystem::MakeClone(CloningProcess&))
UNTESTED(void NiParticleSystem::ProcessClone(CloningProcess&))
UNTESTED(void NiParticleSystem::PostLinkObject(NiStream&))
UNTESTED(bool NiParticleSystem::RegisterStreamables(NiStream&))
UNTESTED(void NiParticleSystem::SaveBinary(NiStream&))
UNTESTED(bool NiParticleSystem::IsEqual(NiObject*) const)
UNTESTED(void NiParticleSystem::SetSelectiveUpdateFlags(bool&, bool, bool&))
UNTESTED(void NiParticleSystem::UpdateDownwardPass(NiUpdateData&, unsigned))
UNTESTED(void NiParticleSystem::UpdateSelectedDownwardPass(NiUpdateData&, unsigned))
UNTESTED(void NiParticleSystem::UpdateRigidDownwardPass(NiUpdateData&, unsigned))
UNTESTED(void NiParticleSystem::UpdateWorldData(NiUpdateData&))
UNTESTED(void NiParticleSystem::UpdateWorldBound())
UNTESTED(void NiParticleSystem::UpdateSystem(float))
UNTESTED(void NiParticleSystem::Update(float))
#undef UNTESTED

namespace {
using Controller = NiPSysEmitterCtlr;
static_assert(sizeof(Controller) == 0x5c && offsetof(Controller, m_spInterpolator) == 0x34);
static_assert(offsetof(Controller, m_spEmitterActiveInterpolator) == 0x40);
static_assert(sizeof(NiBlendInterpolator__InterpArrayItem) == 0x18);
static_assert(offsetof(Controller, m_kParticleAges) == 0x50);

void checkParticleTypes()
{
    using namespace NiParticleTypes;
    NiParticleSystem system;
    NiPSysModifierCtlr modifier;
    Controller emitter;
    const struct {
        const NiRTTI* type;
        const char* name;
        const NiRTTI* parent;
        NiObject* object;
    } types[] = {
        {&System, "NiParticleSystem", &NiGeometryTypes::NiParticles, &system},
        {&MeshSystem, "NiMeshParticleSystem", &System, nullptr},
        {&StripSystem, "BSStripParticleSystem", &System, nullptr},
        {&ModifierController, "NiPSysModifierCtlr", &NiControllerTypes::SingleInterp, &modifier},
        {&EmitterController, "NiPSysEmitterCtlr", &ModifierController, &emitter},
        {&ResetOnLoopController, "NiPSysResetOnLoopCtlr", &DAT_011f49e4, nullptr},
        {&UpdateController, "NiPSysUpdateCtlr", &DAT_011f49e4, nullptr},
    };
    for (const auto& item : types) {
        assert(!std::strcmp(item.type->m_pcName, item.name) && item.type->m_pkBaseRTTI == item.parent);
        auto* object = item.object;
        if (!object)
            continue;
        assert(object->GetRTTI() == item.type && object->GetStreamableRTTI() == item.type);
        assert(object->DynamicCast(item.parent) == object && object->IsKindOfType(&NiObject::ms_RTTI));
        const NiRTTI sameName(item.type->m_pcName, item.parent);
        assert(!object->DynamicCast(&sameName));
        for (const auto& other : types) {
            const bool match = other.type == item.type || other.type == item.parent;
            assert(object->DynamicCast(other.type) == (match ? object : nullptr));
        }
    }
    assert(emitter.IsKindOfType(&NiControllerTypes::SingleInterp));
    assert(emitter.IsKindOfType(&NiControllerTypes::Interp) && emitter.IsKindOfType(&DAT_011f49e4));
    assert(system.IsKindOfType(&NiGeometryTypes::NiGeometry) && !system.IsKindOfType(&DAT_011f49e4));
    assert(system.NiParticles::GetRTTI() == &NiGeometryTypes::NiParticles);
}

void checkParticleViewer()
{
    // NiParticlesData has no isolated constructor. Only its two count fields
    // are read; the system borrows this layout without owning a reference.
    static_assert(offsetof(NiParticlesData, m_usVertices) == 0x08);
    static_assert(offsetof(NiParticlesData, m_usActive) == 0x50);
    alignas(NiParticlesData) unsigned char storage[sizeof(NiParticlesData)]{};
    auto* data = reinterpret_cast<NiParticlesData*>(storage);
    data->m_uiRefCount = 1;
    data->m_usVertices = 65534;
    NiParticleSystem system;
    NiObject& object = system;
    for (bool world : {false, true}) {
        data->m_usActive = world ? 40001 : 0;
        system.m_bFlag = world;
        system.m_kModifiers.m_kItemCount.m_uiCount = world ? 70000 : 0;
        NiViewerStringsArray lines(0, 2);
        system.m_spModelData.m_pObject = data;
        object.GetViewerStrings(&lines);
        system.m_spModelData.m_pObject = nullptr;
        assert(data->m_uiRefCount == 1);
        const char* tail[] = {
            "--- NiParticles ---", "--- NiParticleSystem ---",
            world ? "World Space = true" : "World Space = false",
            world ? "NumMods = 70000" : "NumMods = 0",
            world ? "NumParticles = 40001" : "NumParticles = 0", "MaxParticles = 65534",
        };
        assert(lines.m_usSize >= 6 && lines.m_usSize == lines.m_usESize);
        for (unsigned i = 0; i < 6; ++i)
            assert(!std::strcmp(lines.m_pBase[lines.m_usSize - 6 + i], tail[i]));
        for (unsigned i = 0; i < lines.m_usSize; ++i)
            _NiFree_00aa10f0(const_cast<char*>(lines.m_pBase[i]));
    }
    system.m_kModifiers.m_kItemCount.m_uiCount = 0;
}

// Observe only the final submission, not particle creation or rendering.
struct Emissions final : NiPSysEmitter
{
    unsigned calls = 0;
    unsigned short count = 0;
    float time = 0.f;
    const float* ages = nullptr;
    void vf41(float now, unsigned short n, const float* values) override
    {
        ++calls;
        time = now;
        count = n;
        ages = values;
    }
};

void checkEmission()
{
    Emissions sink;
    Controller emitter;
    emitter.m_pkModifier = &sink;
    auto& ages = emitter.m_kParticleAges;
    emitter.EmitParticles(9.f, 2.f, 1.f, 0.f, 3.f, 0.f);
    emitter.EmitParticles(9.f, 2.f, 1.f, 1.f, 1.f, 5.f);
    emitter.EmitParticles(9.f, 2.f, 1.f, 2.f, 3.f, 5.f);
    emitter.EmitParticles(9.f, 2.f, 1.f, 0.f, 1.f, 5.f);
    assert(!sink.calls && !ages.m_pBase);
    // The valid interval may contain zero whole emissions.
    emitter.EmitParticles(7.f, .125f, 0.f, 0.f, 1.f, 4.f);
    assert(sink.calls == 1 && !sink.count && !sink.ages && sink.time == 7.f);
    // Clip at stop: floor(1.25 * 4) - floor(.375 * 4) = 4, not 3.
    emitter.EmitParticles(8.f, 2.f, .875f, .5f, 1.75f, 4.f);
    assert(sink.calls == 2 && sink.count == 4 && sink.time == 8.f && sink.ages == ages.m_pBase);
    assert(ages.m_uiElementCount == 4 && ages.m_uiAllocatedCapacity == 4);
    for (unsigned i = 0; i < 4; ++i)
        assert(sink.ages[i] == .75f - .25f * i);
    emitter.EmitParticles(12.f, 4.f, 0.f, 0.f, 4.f, 8.f);
    assert(sink.calls == 3 && sink.count == 15 && DAT_011ae75c == 15);
    assert(ages.m_uiElementCount == 16 && ages.m_uiAllocatedCapacity == 15);
    assert(sink.ages == ages.m_pBase && FnvMemory::Size(sink.ages) >= 16 * sizeof(float));
    for (unsigned i = 0; i < 15; ++i)
        assert(sink.ages[i] == 4.f - .125f * (i + 1));
    const auto* allocated = sink.ages;
    emitter.EmitParticles(14.f, 65537.f, 65535.f, 0.f, 65537.f, 1.f);
    assert(sink.calls == 4 && sink.count == 2 && sink.ages == allocated);
    assert(ages.m_uiElementCount == 16 && ages.m_uiAllocatedCapacity == 2);
    assert(sink.ages[0] == 65537.f && sink.ages[1] == 65536.f); // uint16 counter wraps
}

void checkUpdate()
{
    NiParticleSystem target;
    target.m_fLastTime = 20.f;
    Emissions sink;
    sink.m_fLifeSpan = 8.f;
    Controller emitter;
    NiTimeController& dispatch = emitter;
    NiUpdateData update(3.f);
    emitter.m_pkModifier = nullptr;
    emitter.m_pkTarget = nullptr;
    emitter.m_fLastTime = 4.f;
    emitter.m_fLastScaledTime = 2.f;
    emitter.m_fScaledTime = 1.5f;
    emitter.m_uiObjectFlags = Controller::ACTIVE_MASK;
    dispatch.Update(update);
    assert(emitter.m_fLastScaledTime == -FLT_MAX); // rewind precedes the missing-target guard
    emitter.m_pkTarget = &target;
    emitter.m_pkModifier = &sink;
    emitter.m_fLastTime = 2.f;
    emitter.m_fLastScaledTime = 1.f;
    dispatch.Update(update); // no inputs
    emitter.SetInterpolator(new NiFloatInterpolator(4.f), 0);
    dispatch.Update(update); // no active input
    assert(!sink.calls && !emitter.m_pkLastBirthRateInterpolator);
    emitter.SetInterpolator(new NiBoolInterpolator(false), 1);
    dispatch.Update(update);
    auto* rate = emitter.GetBirthRateInterpolator();
    auto* active = emitter.GetActiveInterpolator();
    assert(!sink.calls && emitter.m_pkLastBirthRateInterpolator == rate && emitter.m_fLastScaledTime == 1.f);
    active->SetPoseValue(true);
    dispatch.Update(update);
    assert(sink.calls == 1 && sink.time == 20.5f && sink.count == 2 && emitter.m_fLastScaledTime == 1.5f);
    assert(sink.ages[0] == .25f && sink.ages[1] == 0.f && rate->GetRefCount() == 1);
    emitter.m_fScaledTime = .25f;
    dispatch.Update(update);
    assert(sink.calls == 2 && sink.time == 20.25f && sink.count == 1); // wrap restarts at zero

    NiPointer<NiInterpolator> rates(new NiBlendFloatInterpolator(true, 0.f, 1));
    auto& blend = *static_cast<NiBlendInterpolator*>(rates.m_pObject);
    blend.m_ucInterpCount = 1;
    blend.m_ucSingleIdx = 0;
    blend.m_pkInterpArray[0].m_spControllerInterpolator = new NiFloatInterpolator(2.f);
    blend.m_pkSingleInterpolator = blend.m_pkInterpArray[0].m_spControllerInterpolator.m_pObject;
    blend.m_fSingleTime = 4.f;
    emitter.SetInterpolator(rates.m_pObject, 0);
    emitter.m_uiObjectFlags |= Controller::MANAGERCONTROLLED_MASK;
    dispatch.Update(update);
    assert(sink.calls == 2 && emitter.m_fScaledTime == -FLT_MAX && emitter.m_fLastScaledTime == 4.f);
    assert(emitter.m_bLastActive && emitter.m_pkLastBirthRateInterpolator == blend.m_pkSingleInterpolator);
    assert(active->m_fLastTime == 4.f); // a new managed rate primes the state without emitting
    blend.m_fSingleTime = 5.f;
    dispatch.Update(update);
    assert(sink.calls == 3 && sink.time == 21.f && sink.count == 2 && emitter.m_fLastScaledTime == 5.f);
}

void checkChannels()
{
    NiParticleSystem target;
    Controller emitter;
    NiInterpController& controller = emitter;
    auto** slots = *reinterpret_cast<void***>(&controller);
    using Count = unsigned short (__thiscall*)(const NiInterpController*);
    using Name = const char* (__thiscall*)(const NiInterpController*, unsigned short);
    using Index = unsigned short (__thiscall*)(const NiInterpController*, const char*);
    using Handle = unsigned short (__thiscall*)(const NiInterpController*, const NiFixedString&);
    const auto name = reinterpret_cast<Name>(slots[46]);
    const auto index = reinterpret_cast<Index>(slots[47]);
    const auto handle = reinterpret_cast<Handle>(slots[48]);
    assert(reinterpret_cast<Count>(slots[45])(&controller) == 2);
    assert(!std::strcmp(name(&controller, 0), "BirthRate"));
    assert(!std::strcmp(name(&controller, 1), "EmitterActive"));
    assert(!name(&controller, 2) && !name(&controller, 0xffff));
    assert(index(&controller, "BIRTHrate") == 0 && index(&controller, "emitterACTIVE") == 1);
    assert(NiInterpController::INVALID_INDEX == 0xffff);
    for (const char* miss : {"", "Birth", "EmitterActiveX", "Torch"})
        assert(index(&controller, miss) == NiInterpController::INVALID_INDEX);

    // Slot 48 is inherited and compares the target handle, not channel text.
    target.SetName(NiFixedString("Torch"));
    emitter.m_pkTarget = &target;
    assert(handle(&controller, NiFixedString("Torch")) == 0);
    assert(handle(&controller, NiFixedString("torch")) == 0xffff);
    assert(handle(&controller, NiFixedString("EmitterActive")) == 0xffff);
    emitter.m_pkTarget = nullptr;
}

void checkDirect()
{
    Controller emitter;
    NiInterpController& controller = emitter;
    auto** slots = *reinterpret_cast<void***>(&controller);
    using Lookup = NiInterpolator* (__thiscall*)(const NiInterpController*, unsigned short);
    using Assign = void (__thiscall*)(NiInterpController*, NiInterpolator*, unsigned short);
    using Accepts = bool (__thiscall*)(const NiInterpController*, NiInterpolator*, unsigned short);
    const auto lookup = reinterpret_cast<Lookup>(slots[49]);
    const auto assign = reinterpret_cast<Assign>(slots[50]);
    const auto accepts = reinterpret_cast<Accepts>(slots[57]);
    assert(!controller.GetInterpolator(0) && !controller.GetInterpolator(1) && !emitter.GetBirthRateInterpolator());
    NiPointer<NiInterpolator> rate(controller.GetInterpolatorAtIndex(0)), active(controller.GetInterpolatorAtIndex(1));
    assert(rate && active && !controller.GetInterpolatorAtIndex(2));
    assert(rate->GetRTTI() == &NiFloatInterpolator::ms_RTTI && active->GetRTTI() == &NiBoolInterpolator::ms_RTTI);
    float amount = 3.f;
    bool flag = true;
    assert(rate->UpdateFloat(1.f, nullptr, amount) && amount == 0.f);
    assert(active->UpdateBool(1.f, nullptr, flag) && !flag);
    for (unsigned short channel : {0, 1, 2, 0xffff}) {
        assert(!accepts(&controller, nullptr, channel));
        assert(accepts(&controller, rate.m_pObject, channel) == (channel == 0));
        assert(accepts(&controller, active.m_pObject, channel) == (channel == 1));
    }
    assign(&controller, rate.m_pObject, 0);
    assign(&controller, active.m_pObject, 1);
    assign(&controller, rate.m_pObject, 0);
    assign(&controller, active.m_pObject, 1);
    assign(&controller, nullptr, 2);
    assign(&controller, active.m_pObject, 0xffff);
    assert(lookup(&controller, 0) == rate.m_pObject && lookup(&controller, 1) == active.m_pObject);
    assert(!lookup(&controller, 2) && !lookup(&controller, 0xffff));
    assert(emitter.GetBirthRateInterpolator() == rate.m_pObject && emitter.GetActiveInterpolator() == active.m_pObject);
    assert(rate->GetRefCount() == 2 && active->GetRefCount() == 2);
    emitter.m_uiObjectFlags = 0;
    emitter.m_fLoKeyTime = -5.f;
    emitter.m_fHiKeyTime = 7.f;
    controller.AdvanceControllerTime(); // both production channels are posed
    assert(emitter.m_fLoKeyTime == 0.f && emitter.m_fHiKeyTime == 0.f);
    controller.SetInterpolator(active.m_pObject, 0);
    assert(rate->GetRefCount() == 1 && active->GetRefCount() == 3);
    controller.SetInterpolator(rate.m_pObject, 1);
    assert(!emitter.GetBirthRateInterpolator() && !emitter.GetActiveInterpolator());
    controller.SetInterpolator(nullptr, 0);
    controller.SetInterpolator(nullptr, 1);
    assert(rate->GetRefCount() == 1 && active->GetRefCount() == 1);
}

// Observe child virtual calls while the controller computes and forwards ranges.
struct RangeInput final : NiInterpolator
{
    explicit RangeInput(unsigned& calls) : order(calls) {}
    unsigned& order;
    mutable unsigned read = 0;
    unsigned written = 0;
    float low = 0, high = 0;
    void GetInterpolatorTimeRange(float& start, float& end) const override
    {
        read = ++order;
        start = low;
        end = high;
    }
    void SetActiveTimeRange(float start, float end) override
    {
        written = ++order;
        low = start;
        high = end;
    }
};

void checkRanges()
{
    unsigned order = 0;
    NiPointer<RangeInput> rate(new RangeInput(order)), active(new RangeInput(order));
    Controller emitter;
    NiInterpController& controller = emitter;
    auto** slots = *reinterpret_cast<void***>(&controller);
    using Advance = void (__thiscall*)(NiInterpController*);
    using SetRange = void (__thiscall*)(NiInterpController*, float, float);
    const auto advance = reinterpret_cast<Advance>(slots[51]);
    const auto setRange = reinterpret_cast<SetRange>(slots[56]);
    controller.SetInterpolator(rate.m_pObject, 0);
    controller.SetInterpolator(active.m_pObject, 1);
    auto& lo = emitter.m_fLoKeyTime;
    auto& hi = emitter.m_fHiKeyTime;
    lo = -11.f;
    hi = 23.f;
    emitter.m_uiObjectFlags = 0x20;
    advance(&controller);
    assert(order == 0 && lo == -11.f && hi == 23.f);
    setRange(&controller, -3.5f, 9.f);
    assert(rate->written == 1 && active->written == 2);
    assert(rate->low == -3.5f && active->low == -3.5f && rate->high == 9.f && active->high == 9.f);
    assert(lo == -11.f && hi == 23.f);

    emitter.m_uiObjectFlags = 0;
    auto combine = [&](float a, float b, float c, float d) {
        rate->low = a;
        rate->high = b;
        active->low = c;
        active->high = d;
        order = 0;
        advance(&controller);
        assert(order == 2 && rate->read == 1 && active->read == 2);
    };
    combine(-2, 8, -5, 4);
    assert(lo == -5 && hi == 8);
    combine(-2, 8, 1, 14);
    assert(lo == -2 && hi == 14);
    combine(-0.f, 0.f, 0.f, -0.f);
    assert(lo == 0 && hi == 0 && std::signbit(lo) && !std::signbit(hi));
    const float nan = std::numeric_limits<float>::quiet_NaN();
    combine(nan, 3, -5, nan);
    assert(std::isnan(lo) && hi == 3);
    combine(-4, nan, nan, 6);
    assert(lo == -4 && std::isnan(hi));

    order = 0;
    controller.SetInterpolator(nullptr, 1);
    setRange(&controller, 1, 5);
    assert(order == 1 && rate->low == 1 && rate->high == 5);
    controller.SetInterpolator(nullptr, 0);
    setRange(&controller, 2, 6);
    assert(order == 1);
    controller.SetInterpolator(active.m_pObject, 1);
    setRange(&controller, 3, 7);
    assert(order == 2 && active->low == 3 && active->high == 7);
}

void checkBlends()
{
    Controller emitter;
    NiInterpController& controller = emitter;
    using Factory = NiBlendInterpolator* (__thiscall*)(NiInterpController*, unsigned short, bool, bool, float, unsigned char);
    const auto create = reinterpret_cast<Factory>((*reinterpret_cast<void***>(&controller))[55]);
    assert(!create(&controller, 2, true, true, .75f, 1));
    assert(!create(&controller, 0xffff, false, false, 0.f, 0));
    NiPointer<NiInterpolator> rates(create(&controller, 0, true, false, .25f, 4));
    NiPointer<NiInterpolator> states(create(&controller, 1, false, true, .125f, 4));
    auto* rate = static_cast<NiBlendFloatInterpolator*>(rates.m_pObject);
    auto* active = static_cast<NiBlendBoolInterpolator*>(states.m_pObject);
    assert(rate && rate->GetRTTI() == &NiBlendFloatInterpolator::ms_RTTI);
    assert(active && active->GetRTTI() == &NiBlendBoolInterpolator::ms_RTTI);
    assert(rate->m_uFlags == 1 && rate->m_ucArraySize == 4 && rate->m_fWeightThreshold == .25f);
    assert(active->m_uFlags == 0 && active->m_ucArraySize == 4 && active->m_fWeightThreshold == .125f);
    assert(rate->m_fFloatValue == -FLT_MAX && active->m_bBoolValue == 2);
    controller.SetInterpolator(rates.m_pObject, 0);
    controller.SetInterpolator(states.m_pObject, 1);
    for (unsigned short channel : {0, 1, 2, 0xffff}) {
        assert(controller.ControlsTransform(rates.m_pObject, channel) == (channel == 0));
        assert(controller.ControlsTransform(states.m_pObject, channel) == (channel == 1));
    }
    for (unsigned short channel : {0, 1}) {
        auto* source = controller.GetInterpolator(channel);
        assert(source == (channel ? states.m_pObject : rates.m_pObject) && source->GetRefCount() == 2);
        auto& blend = *static_cast<NiBlendInterpolator*>(source);
        auto selected = [&]() -> NiInterpolator* {
            if (channel)
                return emitter.GetActiveInterpolator();
            return emitter.GetBirthRateInterpolator();
        };
        auto* slots = blend.m_pkInterpArray;
        for (unsigned i = 0; i < 4; ++i)
            slots[i].m_fNormalizedWeight = 0.f; // PC constructor initializes pointers only
        assert(!selected());
        NiPointer<NiInterpolator> first(controller.GetInterpolatorAtIndex(channel));
        NiPointer<NiInterpolator> second(controller.GetInterpolatorAtIndex(channel));
        slots[1].m_spControllerInterpolator = first.m_pObject;
        slots[3].m_spControllerInterpolator = second.m_pObject;
        blend.m_ucInterpCount = 2;
        assert(!selected() && !blend.GetInterpolator(0));
        slots[1].m_fNormalizedWeight = 0.25f;
        slots[3].m_fNormalizedWeight = 0.75f;
        assert(selected() == second.m_pObject); // sparse capacity, not just [0,count)
        slots[1].m_fNormalizedWeight = 0.75f;
        assert(selected() == first.m_pObject); // strict > preserves the first equal weight
        slots[2].m_fNormalizedWeight = 1.f;
        assert(!selected()); // winning slot itself has no child
        slots[2].m_fNormalizedWeight = 0.f;
        slots[1].m_fNormalizedWeight = slots[3].m_fNormalizedWeight = -1.f;
        assert(!selected());
        // Only the exact single-index lookup consults the borrowed shortcut.
        blend.m_ucSingleIdx = 3;
        blend.m_pkSingleInterpolator = first.m_pObject;
        assert(blend.GetInterpolator(3) == second.m_pObject);
        blend.m_ucInterpCount = 1;
        assert(selected() == first.m_pObject && blend.GetInterpolator(3) == first.m_pObject);
        assert(!blend.GetInterpolator(0) && blend.GetInterpolator(1) == first.m_pObject);
        blend.m_ucSingleIdx = 0xff;
        assert(!selected()); // do not pass the invalid sentinel through to GetInterpolator
        assert(first->GetRefCount() == 2 && second->GetRefCount() == 2);
        assert(source->GetRefCount() == 2 && controller.GetInterpolator(channel) == source);
    }
}
}

int main()
{
    assert(FnvMemory::Initialize());
    const auto before = NiRefObject::ms_lObjectCount;
    checkParticleTypes();
    checkParticleViewer();
    checkChannels();
    checkDirect();
    checkRanges();
    checkBlends();
    checkEmission();
    checkUpdate();
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 particles: seven descriptors, virtual getters, parent chains and viewer counts passed");
    std::puts("Win32 emitter slots: channel names, fixed handles, ownership and time ranges passed");
    std::puts("Win32 emitter: direct, absent, sparse blend, ties, cached single and invalid channels passed");
    std::puts("Win32 emission: guards, zero count, clipped ages, cap, growth and uint16 wrap passed");
    std::puts("Win32 emitter update: rewind, missing channels, posed timing, wrap and managed blend passed");
}
