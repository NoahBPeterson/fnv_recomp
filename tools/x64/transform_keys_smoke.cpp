// Track storage, queries, hand-off and rotation accumulation. No animation playback.
#if !defined(_M_IX86) || defined(NDEBUG)
#error Requires Win32 with assertions enabled
#endif
#include <cassert>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <memory>
#include <mutex>
#include <vector>
#define FNV64_NIPOINTER_INLINE_BODIES
#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "NiStream.h"
#include <fnv_native_nistream.h>
#include "NiRTTI.h"
#include "fnv_startup_scene.h"
#include "fnv_native_binary_stream.inl"
#include "fnv_native_stream_bytes.h"
#include "NiMatrix3.h"
#include "NiQuaternion.h"
#include "NiBSplineBasisData.h"
#include "NiBSplineData.h"
#include "NiBSplineCompTransformInterpolator.h"
#include "NiBSplineCompFloatInterpolator.h"
#include "NiBSplineCompPoint3Interpolator.h"
#include "NiBSplineCompColorInterpolator.h"
#include "NiColorData.h"
#include "NiColorInterpolator.h"
#include "NiPosData.h"
#include "NiPoint3Interpolator.h"
#include "NiFloatInterpolator.h"
#include "NiBlendFloatInterpolator.h"
#include "NiBlendColorInterpolator.h"
#include "NiBlendPoint3Interpolator.h"
#include "niblendinterpolator_types_NiBlendInterpolator__InterpArrayItem.h"
#include "NiFloatKey.h"
#include "NiLookAtInterpolator.h"
#include "NiColorExtraDataController.h"
#include "NiFloatsExtraData.h"
#include "NiFloatsExtraDataController.h"
#include "NiFloatsExtraDataPoint3Controller.h"
#include "NiGeometry.h"
#include "NiGeometryData.h"
#include "NiAdditionalGeometryData.h"
#include "fnv_native_viewer_strings.inl"
#include <fnv_asm_helpers.h>
#include "NiTransformKeys.h"
#include "NiTrackSampling.h"
#include "NiTrackStorage.h"
#include "NiBoolTrack.h"
#include "NiTrackStream.h"
#include "NiBoolDataPointer.inl"
#include "NiNoInterpKeys.h"
#include "NiPositionCallbacks.h"
#include "NiPayloadCallbacks.h"
#include "NiTransformData.h"
#include "NiTransformInterpolator.h"
#include "NiTransformController.h"
#include "NiMultiTargetTransformController.h"
#include "NiNode.h"
#include "bsmultitargettreadtransfcontroller_decls.h"
#include "BSBlendTreadTransfInterpolator.h"
#include "BSTreadTransfInterpolator.h"
#include "fnv_native_allocator.h"
#include "NiUpdateData.h"
#include "NiMorphData.h"
#include "NiGeomMorpherController.h"
#include "NiGeomMorpherUpdateTask.h"
#include "NiParallelUpdateQueue.h"
#include "NiTriShapeData.h"
#include "NiGeometryRTTI.h"
#include "NiStringCompare.h"
#include "MemoryManagerGlobals.h"
#include "NiViewerStrings.h"
#include "NiControllerTypes.h"
#include <fnv_float_track.h>
#include "../../src/bsshader/bsfadenode_viewer.inl"
#include "ni_clone_maps_smoke.inl"
// Exercise only the link methods on their common, typed controller storage.
struct PointLightLink : NiSingleInterpController { void LinkObject(NiStream&) override; };
struct PointMaterialLink : NiSingleInterpController { void LinkObject(NiStream&) override; };
// Only the child slots are touched by the setters; no LookAt vtable is required.
struct LegacyLookSlots {
    unsigned char prefix[0x38];
    decltype(NiLookAtInterpolator::m_aspInterpolators) m_aspInterpolators;
    void SetTranslateInterpolator(NiInterpolator*);
    void SetRollInterpolator(NiInterpolator*);
    void SetScaleInterpolator(NiInterpolator*);
};
static_assert(sizeof(LegacyLookSlots) == sizeof(NiLookAtInterpolator));
static_assert(offsetof(LegacyLookSlots, m_aspInterpolators) == offsetof(NiLookAtInterpolator, m_aspInterpolators));
#include "transform_bodies.inl"
#include "key_stream_smoke.inl"
#include "bspline_smoke.inl"
#include "bool_data_stream_smoke.inl"
#define TEST_TRANSFORM_CONTROLLER
#include "extra_controller_smoke.inl"
#undef TEST_TRANSFORM_CONTROLLER
#include "color_data_stream_smoke.inl"
#include "point_data_stream_smoke.inl"
#include "legacy_track_smoke.inl"
#include "step_bool_smoke.inl"

static_assert(sizeof(NiTransformData) == 0x2c && sizeof(NiTransformInterpolator) == 0x48);
static_assert(offsetof(NiTransformInterpolator, m_spData) == 0x2c);
static_assert(offsetof(NiTransformInterpolator, m_usLastTransIdx) == 0x30);
static_assert(offsetof(NiTransformInterpolator, m_usLastRotIdx) == 0x32);
static_assert(offsetof(NiTransformInterpolator, m_usLastScaleIdx) == 0x34);
static_assert(offsetof(NiTransformInterpolator, bPose) == 0x44);
static_assert(offsetof(NiTransformData, m_usNumRotKeys) == 8);
static_assert(offsetof(NiTransformData, m_usNumPosKeys) == 10);
static_assert(offsetof(NiTransformData, m_usNumScaleKeys) == 12);
static_assert(offsetof(NiTransformData, m_pkRotationKeys) == 0x20);
static_assert(offsetof(NiTransformData, m_pkPositionKeys) == 0x24);
static_assert(offsetof(NiTransformData, m_pkScaleKeyArray) == 0x28);
static_assert(sizeof(NiQuaternion) == 16 && offsetof(NiQuaternion, m_fW) == 0);
static_assert(offsetof(NiQuaternion, m_fX) == 4 && offsetof(NiQuaternion, m_fY) == 8 &&
              offsetof(NiQuaternion, m_fZ) == 12);

// As in blend_stream_smoke, abort on entry into any untested virtual or file I/O.
#define UNTESTED(method) method { std::abort(); }
UNTESTED(NiFile* NiFile::GetFile(const char*, OpenMode, unsigned))
UNTESTED(NiBlendInterpolator* NiTransformController::GetBlendInterpolator(unsigned short, bool, bool, float, unsigned char))
#undef UNTESTED

namespace {
using Key = NiAnimationKey;
using Track = NiTransformInterpolator;

void CheckBits(const NiQuaternion& got, const NiQuaternion& expected)
{
    assert(std::memcmp(&got, &expected, sizeof(got)) == 0);
}

void __cdecl RegistrationMarker() {}

template<class Function>
Function CallbackAt(unsigned slot, FnvKeys::Operation op, Function expected)
{
    const auto result = FnvKeys::View<Function>{op, slot}[0];
    assert(result == expected);
    return result;
}

void CheckNoInterp()
{
    const auto saved = FnvKeys::registry;
    auto& table = FnvKeys::registry;
    table = {};
    for (auto& size : table.sizes)
        size = 0xcd;
    for (auto& handlers : table.functions)
        for (auto& handler : handlers)
            handler = RegistrationMarker;

    using EqualFn = bool (__cdecl*)(const void*, const void*);
    struct Case {
        unsigned content, stride, floats;
        int (__cdecl* load)();
        EqualFn equal, forward;
    };
    const Case cases[] = {
        {Key::FLOATKEY, 8, 2, RegisterFloatKeyOps, NiNoInterp::EqualFloat, Runtime_AreRecordsEqual_Thunk},
        {Key::POSKEY, 16, 4, NiPosKey_RegisterLoader, NiNoInterp::EqualPosition, Object_AreDataEqual_Thunk},
        {Key::ROTKEY, 20, 5, CrtCallbackStatus_UpdateState_00a28cb0,
            NiNoInterp::EqualRotation, Object_ForwardCall_00a2d680},
        {Key::COLORKEY, 20, 5, CrtCallbackStatus_FillMemory_00a299f0,
            NiNoInterp::EqualColor, Object_CompareHelpers_Thunk},
        {Key::BOOLKEY, 8, 1, NiBoolKey_RegisterLoader, NiNoInterp::EqualBool, NiBoolKey_Equal_ForwardCall_00a2cc30},
    };
    NiStream stream;
    bool used[FnvKeys::Entries]{};
    for (const auto& test : cases) {
        const unsigned slot = test.content * FnvKeys::Modes;
        used[slot] = true;
        assert(test.load() == 1);
        assert(table.registered[slot] && table.sizes[slot] == test.stride);
        assert(!table.functions[FnvKeys::Insert][slot]);
        const auto equal = CallbackAt(slot, FnvKeys::Equal, test.equal);
        float a[6]{}, b[6]{};
        for (unsigned i = 0; i < test.floats; ++i) {
            b[i] = -0.0f;
            assert(equal(a, b) && test.forward(a, b));
            b[i] = 2.f;
            assert(!equal(a, b) && !test.forward(a, b));
            b[i] = a[i] = std::numeric_limits<float>::quiet_NaN();
            assert(!equal(a, b) && !test.forward(a, b));
            b[i] = a[i] = 0;
        }
        auto* bytes = reinterpret_cast<unsigned char*>(b);
        bytes[test.stride] = 0xab;
        if (test.content == Key::BOOLKEY) {
            bytes[5] = 0xef;
            assert(equal(a, b));
            bytes[4] = 1;
            assert(!equal(a, b) && !test.forward(a, b));
            bytes[4] = 0;
        }
        assert(equal(a, b) && test.forward(a, b));
        assert(!CallbackAt(slot, FnvKeys::Create, NiNoInterp::Create)(stream, 2));
        assert(!CallbackAt(slot, FnvKeys::Allocate, NiNoInterp::Allocate)(2));
        CallbackAt(slot, FnvKeys::Save, NiNoInterp::Save)(stream, b, 1);
        CallbackAt(slot, FnvKeys::Copy, NiNoInterp::Copy)(b, a);
        CallbackAt(slot, FnvKeys::Delete, NiNoInterp::Delete)(b);
        if (test.content == Key::ROTKEY)
            CallbackAt(slot, FnvKeys::Fill, NiTrackSampling::FillRotations);
        else if (test.content == Key::COLORKEY)
            assert(!table.functions[FnvKeys::Fill][slot]);
        else
            CallbackAt(slot, FnvKeys::Fill, NiNoInterp::Fill)(b, 1, test.stride);
        assert(bytes[test.stride] == 0xab && equal(a, b));
        if (test.content == Key::POSKEY || test.content == Key::BOOLKEY) {
            assert(CallbackAt(slot, FnvKeys::Curvature, NiNoInterp::Curvature)(a, 1) == 0.f);
            for (auto op : {FnvKeys::Interpolate, FnvKeys::Derivative1, FnvKeys::Derivative2}) {
                const bool position = test.content == Key::POSKEY;
                const unsigned length = position ? 12 : 1;
                std::memset(b, 0xab, sizeof b);
                CallbackAt(slot, op, position ? NiNoInterp::Position : NiNoInterp::Boolean)(1, nullptr, nullptr, b);
                assert(!std::memcmp(b, a, length) && bytes[length] == 0xab);
            }
        } else {
            for (auto op : {FnvKeys::Derivative1, FnvKeys::Derivative2, FnvKeys::Curvature})
                assert(!table.functions[op][slot]);
            if (test.content == Key::ROTKEY) {
                NiQuaternion result{2, 3, 4, 5};
                CallbackAt(slot, FnvKeys::Interpolate, NiNoInterp::Rotation)(1, nullptr, nullptr, &result);
                CheckBits(result, {1, 0, 0, 0});
            } else if (test.content == Key::COLORKEY) {
                CallbackAt(slot, FnvKeys::Interpolate, NiNoInterp::Color)(1, nullptr, nullptr, b);
                assert(!b[0] && !b[1] && !b[2] && b[3] == 1.f);
            } else {
                b[0] = 9.f;
                CallbackAt(slot, FnvKeys::Interpolate, NiNoInterp::Float)(1, nullptr, nullptr, b);
                assert(b[0] == 9.f);
            }
        }
        table.functions[FnvKeys::Equal][slot] = RegistrationMarker;
        table.sizes[slot] = 123;
        assert(test.load() == 0 && table.sizes[slot] == 123);
        assert(table.functions[FnvKeys::Equal][slot] == RegistrationMarker);
    }
    for (unsigned slot = 0; slot < FnvKeys::Entries; ++slot) {
        if (used[slot])
            continue;
        assert(table.sizes[slot] == 0xcd && !table.registered[slot]);
        for (auto& handlers : table.functions)
            assert(handlers[slot] == RegistrationMarker);
    }
    FnvKeys::registry = saved;
}

void CheckRotation(const NiQuaternion& got, const NiQuaternion& expected)
{
    // q and -q encode the same orientation, but not the same cached sample.
    assert(std::fabs(got.m_fW - expected.m_fW) < 1.e-6f);
    assert(std::fabs(got.m_fX - expected.m_fX) < 1.e-6f);
    assert(std::fabs(got.m_fY - expected.m_fY) < 1.e-6f);
    assert(std::fabs(got.m_fZ - expected.m_fZ) < 1.e-6f);
}

void CheckPayloadSamples()
{
    const auto saved = FnvKeys::registry;
    FnvKeys::Set(13, FnvKeys::Interpolate, NiLinRotKey_Interpolate);
    FnvKeys::Set(14, FnvKeys::Interpolate, NiBezRotKey_Interpolate);
    FnvKeys::Set(15, FnvKeys::Interpolate, NiTCBRotKey_Interpolate);
    FnvKeys::Set(17, FnvKeys::Interpolate, NiStepRotKey_Interpolate);

    // Values from the PC counter-warp polynomial and approximate inverse
    // square root. At an exact endpoint Slerp still runs FastNormalize.
    BasicRotationKey linear[] = {{2, {1,0,0,0}}, {6, {.6f,.8f,0,0}}, {8, {0,1,0,0}}};
    auto sample = [&](float time, Key::KeyType mode) {
        return NiTrackSampling::Rotation(time, linear, mode, 3, sizeof(linear[0]));
    };
    CheckBits(sample(1, Key::LINKEY), {1,0,0,0});
    CheckBits(sample(9, Key::LINKEY), {0,1,0,0});
    CheckRotation(sample(2, Key::LINKEY), {.99963713f,0,0,0});
    CheckRotation(sample(3, Key::LINKEY), {.97315764f,.22986726f,0,0});
    CheckRotation(sample(5, Key::LINKEY), {.76778841f,.64060575f,0,0});
    CheckRotation(sample(6, Key::LINKEY), {.59978229f,.79970974f,0,0});
    unsigned cursor = 1;
    CheckRotation(TimedRotationKey::InterpolatePosition(3, reinterpret_cast<TimedRotationKey*>(linear),
                  Key::LINKEY, 3, cursor, sizeof(linear[0])), {.97315764f,.22986726f,0,0});
    assert(!cursor);
    CheckBits(sample(5, Key::STEPKEY), {1,0,0,0});
    CheckBits(sample(6, Key::STEPKEY), {.6f,.8f,0,0});
    // Negative dot: sign correction belongs to track preparation, not Slerp.
    NiQuaternion raw;
    raw.Slerp(.5f, {1,0,0,0}, {-.6f,-.8f,0,0});
    CheckRotation(raw, {.43420583f,-.86841172f,0,0});

    BezierRotationKey bez[] = {{2,{1,0,0,0},{.8f,0,.6f,0}}, {6,{.6f,.8f,0,0},{.6f,0,0,.8f}}};
    TCBRotationKey tcb[] = {{2,{1,0,0,0},0,0,0,{.8f,0,.6f,0, 0,1,0,0}},
                            {6,{.6f,.8f,0,0},0,0,0,{0,0,1,0, .6f,0,0,.8f}}};
    auto checkControls = [&](float time, const NiQuaternion& expected) {
        CheckRotation(NiTrackSampling::Rotation(time, bez, Key::BEZKEY, 2, sizeof(bez[0])), expected);
        CheckRotation(NiTrackSampling::Rotation(time, tcb, Key::TCBKEY, 2, sizeof(tcb[0])), expected);
    };
    checkControls(3, {.96430391f,.14943892f,.19469869f,.09606203f});
    checkControls(5, {.84747458f,.44252184f,.07857219f,.28311160f});

    // The color callbacks operate on RGBA, without quaternion normalization.
    const TrackColorKey c[] = {{2,{0,1,2,3}}, {6,{4,5,6,7}}};
    const auto* first = reinterpret_cast<const char*>(&c[0]);
    const auto* second = reinterpret_cast<const char*>(&c[1]);
    float rgba[4];
    NiLinColorKey_Interpolate(.25f, first, second, rgba);
    for (unsigned i = 0; i < 4; ++i)
        assert(rgba[i] == i + 1.f);
    NiStepColorKey_Interpolate(.999f, first, second, rgba);
    assert(!std::memcmp(c[0].color, rgba, sizeof(rgba)));
    NiStepColorKey_Interpolate(1.f, first, second, rgba);
    assert(!std::memcmp(c[1].color, rgba, sizeof(rgba)));
    FnvKeys::registry = saved;
}

void CheckLoadedControls()
{
    using namespace NiTrackSampling;
    using KeyStreamSmoke::Format;
    // Q(a) is a rotation about Z with half-angle a. Products add angles,
    // so the control angles can be checked without using the code under test.
    auto q = [](float a) { return NiQuaternion(std::cos(a), 0.f, 0.f, std::sin(a)); };
    auto check = [&](const float* v, float a) { CheckRotation(KeyQuaternion(v), q(a)); };
    const float wire[][8] = {
        {2, 1,0,0,0},
        {4, std::cos(.4f),0,0,std::sin(.4f), .25f,.5f,-.25f},
        {7, std::cos(.7f),0,0,std::sin(.7f)}
    };
    const auto saved = FnvKeys::registry;
    NiStream stream;
    for (bool tcb : {false, true}) {
        const auto mode = tcb ? Key::TCBKEY : Key::BEZKEY;
        const unsigned slot = Key::ROTKEY * FnvKeys::Modes + mode;
        const auto fill = tcb ? FillTCBRotation : FillBezierRotation;
        FnvKeys::Set(slot, FnvKeys::Interpolate, tcb ? NiTCBRotKey_Interpolate : NiBezRotKey_Interpolate);
        const Format format = tcb ?
            Format{LoadTCBRotation, SaveTCBRotation, sizeof(TCBRotationKey), 32, true} :
            Format{LoadBezierRotation, SaveBezierRotation, sizeof(BezierRotationKey), 20, true};
        KeyStreamSmoke::Payload input(format, false), output(format, false);
        stream.m_pkIstr = &input;
        stream.m_pkOstr = &output;
        for (unsigned i = 0; i < 3; ++i)
            std::memcpy(input.bytes + i * format.wire, wire[i], format.wire);
        auto* data = format.load(stream, 3);
        input.Check(format, 3);
        const auto stride = static_cast<unsigned char>(format.stride);
        auto* scratch = static_cast<unsigned char*>(data) + format.wire;
        std::memset(scratch, 0x5a, stride - format.wire);
        fill(nullptr, 0, stride);
        fill(data, 1, stride);
        for (unsigned i = 0; i < stride - format.wire; ++i)
            assert(scratch[i] == 0x5a);
        fill(data, 3, stride);
        const auto sample = Rotation(2.5f, data, mode, 3, stride);
        if (tcb) {
            auto* keys = static_cast<TCBRotationKey*>(data);
            check(keys[0].controls, -.2f);
            check(keys[1].controls, .345625f);
            check(keys[1].controls + 4, .4396875f);
            check(keys[2].controls + 4, .85f);
            CheckRotation(sample, {.99864745f,0,0,.04745473f});
        } else {
            auto* keys = static_cast<BezierRotationKey*>(data);
            check(keys[0].intermediate, -.1f);
            check(keys[1].intermediate, .425f);
            check(keys[2].intermediate, .775f);
            CheckRotation(sample, {.99689364f,0,0,.07426725f});
        }
        format.save(stream, data, 3);
        output.Check(format, 3);
        assert(!std::memcmp(input.bytes, output.bytes, 3 * format.wire));
        stream.m_pkIstr = nullptr;
        stream.m_pkOstr = nullptr;
        NiStepPosKey_DeleteArray(data);
    }
    // The exponential ignores W. Its near-zero-sine fallback also applies near pi.
    CheckBits(NiQuaternion::Exp({99,0,0,0}), {1,0,0,0});
    const auto edge = NiQuaternion::Exp({99,kQuaternionPi,0,0});
    assert(edge.m_fX == kQuaternionPi);
    FnvKeys::registry = saved;
}

void CheckAccumulation()
{
    const auto& identity = NiQuaternion::IDENTITY;
    CheckBits(identity, {1, 0, 0, 0});
    const NiQuaternion sample(1, 2, 3, 4), previous(5, 6, 7, 8);
    CheckBits(sample * previous, {-60, 12, 30, 24});
    CheckBits(previous * sample, {-60, 20, 14, 32});
    CheckBits(NiQuaternion::UnitInverse(sample), {1, -2, -3, -4});
    CheckBits(sample.ScaleFourComponents(-2), {-2, -4, -6, -8});
    CheckBits(AccumulateRotation(sample, previous, nullptr), sample);
    const NiQuaternion zeros(-0.f, +0.f, -0.f, +0.f);
    CheckBits(NiQuaternion::UnitInverse(zeros), {-0.f, -0.f, +0.f, -0.f});
    CheckBits(zeros.Negate(), {+0.f, -0.f, +0.f, -0.f});
    CheckBits(zeros.ScaleFourComponents(-2), {+0.f, -0.f, +0.f, -0.f});
    CheckBits(AccumulateRotation(zeros, previous, nullptr), zeros);

    NiQuaternion unit(-2, 2, -2, 2);
    unit.MakeUnitLength();
    CheckBits(unit, {-.5f, .5f, -.5f, .5f});
    NiQuaternion degenerate = zeros;
    degenerate.MakeUnitLength();
    assert(std::isnan(degenerate.m_fW) && std::isnan(degenerate.m_fX));
    assert(std::isnan(degenerate.m_fY) && std::isnan(degenerate.m_fZ));

    // Positive trace, each negative-trace major diagonal, then an exact
    // three-way tie at trace zero (X wins, so the scalar must be negative).
    constexpr float h = .7071067812f, c = -.875f, s = .4841229183f, axis = .9682458366f;
    const struct {
        float rows[3][3];
        NiQuaternion expected;
    } rotations[] = {
        {{{0,-1,0}, {1,0,0}, {0,0,1}}, {h,0,0,h}},
        {{{1,0,0}, {0,c,-s}, {0,s,c}}, {.25f,axis,0,0}},
        {{{c,0,s}, {0,1,0}, {-s,0,c}}, {.25f,0,axis,0}},
        {{{c,-s,0}, {s,c,0}, {0,0,1}}, {.25f,0,0,axis}},
        {{{0,0,1}, {-1,0,0}, {0,-1,0}}, {-.5f,.5f,-.5f,.5f}},
    };
    NiMatrix3 local;
    for (const auto& rotation : rotations) {
        std::memcpy(local.m_pEntry, rotation.rows, sizeof(rotation.rows));
        NiQuaternion converted = sample;
        converted.FromRotationMatrix(local);
        CheckRotation(converted, rotation.expected);
        CheckRotation(AccumulateRotation(identity, identity, &local), rotation.expected);
    }
    // Z quarter turn applied to sample * conjugate(previous). Before final
    // normalization the result is proportional to (54, 8, 8, 86).
    std::memcpy(local.m_pEntry, rotations[0].rows, sizeof(rotations[0].rows));
    CheckRotation(AccumulateRotation(sample, previous, &local),
                  {.528498198f, .078296029f, .078296029f, .841682315f});
    CheckRotation(AccumulateRotation({2,0,2,0}, {1,1,0,0}, &local), {0,-h,0,h});
}

void CheckReferenceRotation()
{
    NiQuatTransform accumulated, source;
    accumulated.m_kTranslate = 3;
    accumulated.y = 4;
    accumulated.z = 5;
    accumulated.m_fScale = 6;
    SetRotation(accumulated, {7,8,9,10});
    CheckBits(TransformRotation(accumulated), {7,8,9,10});
    assert(accumulated.m_kRotate == 7 && accumulated.qy == 8 && accumulated.qz == 9 && accumulated.qw == 10);
    assert(accumulated.m_kTranslate == 3 && accumulated.y == 4 && accumulated.z == 5 && accumulated.m_fScale == 6);

    auto check = [&](const float (&expected)[3][3]) {
        NiMatrix3 matrix;
        std::memset(matrix.m_pEntry, 0xff, sizeof(matrix.m_pEntry));
        SetReferenceRotation(accumulated, source, matrix);
        for (unsigned row = 0; row < 3; ++row)
            for (unsigned col = 0; col < 3; ++col)
                assert(std::fabs(matrix.m_pEntry[row][col] - expected[row][col]) < 1.e-6f);
    };
    // Only qy (+0x10, quaternion X) controls each identity fallback.
    accumulated.qy = -FLT_MAX;
    check({{1,0,0}, {0,1,0}, {0,0,1}});
    constexpr float h = .7071067812f;
    SetRotation(source, {h,h,0,0});
    check({{1,0,0}, {0,0,1}, {0,-1,0}});
    SetRotation(accumulated, {h,0,h,0});
    check({{0,-1,0}, {0,0,1}, {-1,0,0}}); // Y(+90) * X(-90)
    source.qy = -FLT_MAX;
    check({{0,0,1}, {0,1,0}, {-1,0,0}});
    // This path converts the raw product, without MakeUnitLength.
    SetRotation(accumulated, {2,1,0,0});
    check({{1,0,0}, {0,-1,-4}, {0,4,-1}});
}

void CheckInsertIndex()
{
    // Only the first four bytes of each record are a timestamp.
    unsigned char bytes[4 * 13]{};
    const float times[] = {-1, 2, 2, 8};
    for (unsigned i = 0; i < 4; ++i)
        std::memcpy(bytes + 13 * i, times + i, sizeof(float));
    unsigned index = 99;
    assert(Key::FindKeyIndex(3, nullptr, 0, index, 13) && index == 0);
    assert(Key::FindKeyIndex(-2, bytes, 4, index, 13) && index == 0);
    assert(!Key::FindKeyIndex(-1, bytes, 4, index, 13) && index == 0);
    assert(!Key::FindKeyIndex(2, bytes, 4, index, 13) && index == 1);
    assert(Key::FindKeyIndex(3, bytes, 4, index, 13) && index == 3);
    assert(!Key::FindKeyIndex(8, bytes, 4, index, 13) && index == 3);
    assert(Key::FindKeyIndex(9, bytes, 4, index, 13) && index == 4);
    assert(!Key::FindKeyIndex(std::numeric_limits<float>::quiet_NaN(), bytes, 4, index, 13) && index == 0);
}

// Interpolation dispatch is under test. Record the inputs but never dereference
// a fourth key when the original helper runs past the last logical interval.
struct Invocation {
    unsigned count;
    float time;
    const void* lower;
    const void* upper;
} invocation{};
const void* sampledBlock;

void CheckCall(float time, const void* lower, const void* upper)
{
    assert(invocation.count == 1 && invocation.time == time);
    assert(invocation.lower == lower && invocation.upper == upper);
    invocation = {};
}

void __cdecl RecordPosition(float t, const Key* a, const Key* b, void* output)
{
    assert(!sampledBlock || FnvMemory::Size(sampledBlock));
    invocation = {invocation.count + 1, t, a, b};
    auto* point = static_cast<NiPoint3*>(output);
    point->x = 31;
    point->y = 32;
    point->z = 33;
}

constexpr NiQuaternion recordedRotation(41, 42, 43, 44);
void __cdecl RecordRotation(float t, const TimedRotationKey* a, const TimedRotationKey* b, NiQuaternion* output)
{
    assert(!sampledBlock || FnvMemory::Size(sampledBlock));
    invocation = {invocation.count + 1, t, a, b};
    std::memcpy(output, &recordedRotation, sizeof(*output));
}

template<class Prefix, unsigned Extra>
struct PaddedKey {
    Prefix key;
    unsigned trailing[Extra];
};

void CheckSamples()
{
    using Position = PaddedKey<PositionKeyInterpolator, 6>;
    using Rotation = PaddedKey<TimedRotationKey, 4>;
    Position positions[4]{};
    Rotation rotations[4]{};
    constexpr unsigned char pStride = sizeof(Position), rStride = sizeof(Rotation);
    static_assert(pStride == 40 && rStride == 36);
    const float times[] = {2, 6, 14, 30};
    for (unsigned i = 0; i < 4; ++i) {
        positions[i].key.m_fTime = rotations[i].key.m_fTime = times[i];
        auto& p = positions[i].key.m_kPositionValue;
        p.x = times[i];
        p.y = times[i] + 1;
        p.z = times[i] + 2;
        auto& q = rotations[i].key.m_kRotationValue;
        q.m_fW = times[i] + 3;
        q.m_fX = times[i] + 4;
        q.m_fY = times[i] + 5;
        q.m_fZ = times[i] + 6;
    }
    const auto saved = FnvKeys::registry;
    constexpr auto euler = FnvKeys::Modes * Key::ROTKEY + Key::EULERKEY;
    FnvKeys::Set(FnvKeys::Modes * Key::POSKEY + Key::BEZKEY, FnvKeys::Interpolate, &RecordPosition);
    FnvKeys::Set(FnvKeys::Modes * Key::ROTKEY + Key::TCBKEY, FnvKeys::Interpolate, &RecordRotation);
    FnvKeys::Set(euler, FnvKeys::Interpolate, &RecordRotation);

    auto checkPoint = [](const NiPoint3& p, float x) {
        assert(p.x == x && p.y == x + 1 && p.z == x + 2);
    };
    const auto zero = NiTrackSampling::Position(4, nullptr, Key::BEZKEY, 0, pStride);
    assert(zero.x == 0 && zero.y == 0 && zero.z == 0);
    CheckBits(NiTrackSampling::Rotation(4, nullptr, Key::TCBKEY, 0, rStride), NiQuaternion::IDENTITY);
    auto clamped = [&](float time, unsigned count, unsigned i) {
        checkPoint(NiTrackSampling::Position(time, positions, Key::BEZKEY, count, pStride), times[i]);
        CheckBits(NiTrackSampling::Rotation(time, rotations, Key::TCBKEY, count, rStride),
                  rotations[i].key.m_kRotationValue);
        assert(!invocation.count);
    };
    clamped(1, 3, 0);
    clamped(15, 3, 2);
    clamped(2, 1, 0);
    auto coupled = [&](float time, float t, unsigned lower) {
        checkPoint(NiTrackSampling::Position(time, positions, Key::BEZKEY, 3, pStride), 31);
        CheckCall(t, &positions[lower].key, &positions[lower + 1].key);
        CheckBits(NiTrackSampling::Rotation(time, rotations, Key::TCBKEY, 3, rStride), recordedRotation);
        CheckCall(t, &rotations[lower].key, &rotations[lower + 1].key);
    };
    coupled(2, 0, 0);
    coupled(6, 1, 0);
    coupled(8, .25f, 1);
    coupled(14, 1, 1);

    unsigned pi = 99, ri = 99;
    auto first = [&](float time, unsigned count) {
        checkPoint(PositionKeyInterpolator::InterpolatePosition(
            time, &positions[0].key, Key::BEZKEY, count, pi, pStride), 2);
        CheckBits(TimedRotationKey::InterpolatePosition(
            time, &rotations[0].key, Key::TCBKEY, count, ri, rStride), rotations[0].key.m_kRotationValue);
        assert(pi == 99 && ri == 99 && !invocation.count);
    };
    first(-FLT_MAX, 3);
    first(9, 1);
    auto eulerSample = [&](float time, unsigned count) {
        CheckBits(TimedRotationKey::InterpolatePosition(time, &rotations[0].key, Key::EULERKEY, count, ri, rStride),
                  recordedRotation);
        CheckCall(time, &rotations[0].key, nullptr);
        assert(ri == 99);
    };
    eulerSample(-FLT_MAX, 3);
    eulerSample(34.5f, 1);
    eulerSample(7.5f, 3);
    // A one-key Euler track dispatches at its timestamp but the default
    // wrapper still clamps earlier/later samples to the stored orientation.
    for (float time : {1.f, 3.f})
        CheckBits(NiTrackSampling::Rotation(time, rotations, Key::EULERKEY, 1, rStride),
                  rotations[0].key.m_kRotationValue);
    assert(!invocation.count);
    CheckBits(NiTrackSampling::Rotation(2, rotations, Key::EULERKEY, 1, rStride), recordedRotation);
    CheckCall(2, &rotations[0].key, nullptr);

    pi = ri = 0;
    auto inner = [&](float time, float t, unsigned lower) {
        checkPoint(PositionKeyInterpolator::InterpolatePosition(
            time, &positions[0].key, Key::BEZKEY, 3, pi, pStride), 31);
        CheckCall(t, &positions[lower].key, &positions[lower + 1].key);
        CheckBits(TimedRotationKey::InterpolatePosition(
            time, &rotations[0].key, Key::TCBKEY, 3, ri, rStride), recordedRotation);
        CheckCall(t, &rotations[lower].key, &rotations[lower + 1].key);
        assert(pi == lower && ri == lower);
    };
    inner(8, .25f, 1);
    inner(6, 0, 1); // Cached lower wins an exact tie.
    inner(3, .25f, 0);
    inner(1, -.25f, 0);
    inner(21, std::numeric_limits<float>::infinity(), 2);
    inner(21, -.5f, 2); // Cached last: the next time is initialized to zero.
    inner(10, .5f, 1);
    FnvKeys::registry = saved;
}

void CheckFillRotations()
{
    using Rotation = PaddedKey<TimedRotationKey, 4>;
    Rotation keys[5]{};
    const NiQuaternion values[] = {
        {4, 2, 0, 0}, {-.75f, 1, -0.f, +0.f}, {-2, .5f, 2, 3}, {0, 0, 3, -2}, {-2, 3, -4, 5},
    };
    for (unsigned i = 0; i < 5; ++i) {
        keys[i].key.m_fTime = i + .5f;
        std::memcpy(&keys[i].key.m_kRotationValue, &values[i], sizeof(NiQuaternion));
        for (auto& guard : keys[i].trailing)
            guard = 0xdecafbad;
    }
    NiTrackSampling::FillRotations(keys, 4, sizeof(Rotation));
    // Clamping the first W early would make the first dot positive. The next
    // key must compare against the negated second value. The last dot is zero.
    CheckBits(keys[0].key.m_kRotationValue, {1, 2, 0, 0});
    CheckBits(keys[1].key.m_kRotationValue, {.75f, -1, +0.f, -0.f});
    CheckBits(keys[2].key.m_kRotationValue, {1, -.5f, -2, -3});
    CheckBits(keys[3].key.m_kRotationValue, values[3]);
    CheckBits(keys[4].key.m_kRotationValue, values[4]);
    NiTrackSampling::FillRotations(keys + 4, 1, sizeof(Rotation));
    CheckBits(keys[4].key.m_kRotationValue, {-1, 3, -4, 5});
    for (unsigned i = 0; i < 5; ++i) {
        assert(keys[i].key.m_fTime == i + .5f);
        for (auto guard : keys[i].trailing)
            assert(guard == 0xdecafbad);
    }
}

template<class T>
struct InsertTrack {
    NiTrackSampling::InsertCallback insert;
    void* data = nullptr;
    unsigned count = 0;

    T& operator[](unsigned i) const { return static_cast<T*>(data)[i]; }
    unsigned char* prefix() const { return data ? static_cast<unsigned char*>(data) - sizeof(unsigned) : nullptr; }
    void add(float time)
    {
        const auto old = prefix();
        const unsigned n = count;
        sampledBlock = old;
        assert(insert(time, &data, &count));
        sampledBlock = nullptr;
        assert(count == n + 1 && prefix() && !FnvMemory::Size(old));
        assert(FnvMemory::Size(prefix()) >= sizeof(unsigned) + sizeof(T) * count);
        assert(*reinterpret_cast<const unsigned*>(prefix()) == count);
    }
    void duplicate(float time)
    {
        const auto original = data;
        const unsigned n = count;
        unsigned char snapshot[4 * sizeof(T) + sizeof(unsigned)];
        assert(n <= 4);
        std::memcpy(snapshot, prefix(), n * sizeof(T) + sizeof(unsigned));
        assert(!insert(time, &data, &count));
        assert(count == n && data == original && !invocation.count);
        assert(!std::memcmp(snapshot, prefix(), n * sizeof(T) + sizeof(unsigned)));
    }
    ~InsertTrack()
    {
        const auto old = prefix();
        NiStepPosKey_DeleteArray(data); // PC A2A600, shared by numeric key tracks.
        assert(!FnvMemory::Size(old));
    }
};

template<class T>
void CheckVector(const T& point, float x, float y, float z)
{
    assert(point.x == x && point.y == y && point.z == z);
}

void CheckSimpleInsertions(Key::KeyType mode, NiTrackSampling::InsertCallback position,
                           NiTrackSampling::InsertCallback rotation)
{
    const auto saved = FnvKeys::registry;
    FnvKeys::Set(FnvKeys::Modes * Key::POSKEY + mode, FnvKeys::Interpolate, &RecordPosition);
    FnvKeys::Set(FnvKeys::Modes * Key::ROTKEY + mode, FnvKeys::Interpolate, &RecordRotation);
    InsertTrack<LinearPositionKey> p{position};
    InsertTrack<BasicRotationKey> r{rotation};
    static_assert(sizeof(LinearPositionKey) == 16 && sizeof(BasicRotationKey) == 20);
    p.add(6);
    r.add(6);
    CheckVector(p[0].pos, 0, 0, 0);
    assert(!std::memcmp(r[0].rotation, &NiQuaternion::IDENTITY, 16));
    p[0].pos = {1, 2, 3};
    const NiQuaternion left(.75f, 1, 0, 0), end(.25f, 2, 3, 4);
    std::memcpy(r[0].rotation, &left, 16);
    p.add(2);
    r.add(2);
    p.add(14);
    r.add(14);
    assert(!invocation.count);
    for (unsigned i = 0; i < 3; ++i) {
        CheckVector(p[i].pos, 1, 2, 3);
        assert(!std::memcmp(r[i].rotation, &left, 16));
    }
    p[0].pos = {-7, -8, -9};
    p[2].pos = {7, 8, 9};
    std::memcpy(r[2].rotation, &end, 16);
    const auto p1 = &p[1], p2 = &p[2];
    p.add(8);
    CheckCall(.25f, p1, p2);
    const auto r1 = &r[1], r2 = &r[2];
    r.add(8);
    CheckCall(.25f, r1, r2);
    constexpr float times[] = {2, 6, 8, 14};
    for (unsigned i = 0; i < 4; ++i)
        assert(p[i].time == times[i] && r[i].time == times[i]);
    CheckVector(p[0].pos, -7, -8, -9);
    CheckVector(p[1].pos, 1, 2, 3);
    CheckVector(p[2].pos, 31, 32, 33);
    CheckVector(p[3].pos, 7, 8, 9);
    const NiQuaternion filled(1, 42, 43, 44); // Sample W=41 is clamped after the insert.
    assert(!std::memcmp(r[0].rotation, &left, 16) && !std::memcmp(r[1].rotation, &left, 16));
    assert(!std::memcmp(r[2].rotation, &filled, 16) && !std::memcmp(r[3].rotation, &end, 16));
    p.duplicate(8);
    r.duplicate(8);
    FnvKeys::registry = saved;
}

void CheckPositionTangents()
{
    static_assert(sizeof(BezierPositionKey) == 64 && sizeof(TCBPositionKey) == 76);
    BezierPositionKey bez[3]{};
    bez[0].time = 2;
    bez[1].time = 4;
    bez[2].time = 10;
    bez[0].pos = {2, 4, 6};
    bez[1].pos = {5, 1, 2};
    bez[2].pos = {-3, 0, 9};
    bez[0].out = {1, -2, 3};
    bez[1].in = {3, -1, 4};
    bez[1].out = {-1, 2, 3};
    bez[2].in = {2, 4, -2};
    for (auto& value : bez[2].extra)
        value = 123.f;
    NiTrackSampling::FillBezierPosition(bez, 3, sizeof(BezierPositionKey));
    constexpr float coefficients[][6] = {{4,-4,-22,-2,3,15}, {-24,-11,17,17,8,-13}};
    for (unsigned i = 0; i < 6; ++i) {
        assert(bez[0].extra[i] == coefficients[0][i] && bez[1].extra[i] == coefficients[1][i]);
        assert(bez[2].extra[i] == 123.f);
    }

    const auto saved = FnvKeys::registry;
    FnvKeys::Set(FnvKeys::Modes * Key::POSKEY + Key::TCBKEY, FnvKeys::Interpolate, &RecordPosition);
    InsertTrack<TCBPositionKey> t{NiTrackSampling::InsertTCBPosition};
    t.add(2);
    CheckVector(t[0].value, 0, 0, 0);
    t[0].value = {23, 40, 29};
    t.add(10);
    CheckVector(t[1].value, 23, 40, 29);
    t[1].value = {55, 40, 21};
    t[1].tension = .5f;
    const auto a = &t[0], b = &t[1];
    t.add(4);
    CheckCall(.25f, a, b);
    assert(t[0].time == 2 && t[1].time == 4 && t[2].time == 10);
    CheckVector(t[1].value, 31, 32, 33);
    assert(!t[1].tension && !t[1].continuity && !t[1].bias && t[2].tension == .5f);
    CheckVector(t[1].inTangent, 8, 0, -2);
    CheckVector(t[1].outTangent, 24, 0, -6);
    t.duplicate(4);

    // The middle key's incoming and outgoing tangent weights differ; its
    // two adjacent durations have a 1:3 ratio. Endpoint durations are unit.
    t[1].tension = t[1].continuity = t[1].bias = .5f;
    t[2].quadratic = {17, 18, 19};
    NiTrackSampling::FillTCBPosition(t.data, t.count, sizeof(TCBPositionKey));
    CheckVector(t[0].outTangent, 8, -8, 4);
    CheckVector(t[1].inTangent, 3, 0, -.75f);
    CheckVector(t[1].outTangent, 9, -6, 2.25f);
    CheckVector(t[2].inTangent, 12, 4, -6);
    CheckVector(t[0].quadratic, 5, -8, 4.75f);
    CheckVector(t[0].cubic, -5, 8, -4.75f);
    CheckVector(t[1].quadratic, 42, 32, -34.5f);
    CheckVector(t[1].cubic, -27, -18, 20.25f);
    CheckVector(t[2].quadratic, 17, 18, 19);
    FnvKeys::registry = saved;
}

void CheckSequences()
{
    constexpr unsigned eulerSlot = Key::ROTKEY * FnvKeys::Modes + Key::EULERKEY;
    FnvKeys::RegisterTrack(Key::LINKEY);
    FnvKeys::RegisterTrack(Key::STEPKEY);
    FnvKeys::RegisterTrack(Key::TCBKEY);
    FnvKeys::RegisterTrack(eulerSlot);
    const FnvKeys::View<void* (*)(unsigned)> allocate{FnvKeys::Allocate, 0};
    const FnvKeys::View<void (*)(void*)> release{FnvKeys::Delete, 0};
    const auto block = [](const void* track) {
        return static_cast<const unsigned char*>(track) - sizeof(unsigned);
    };

    // Guarantee uses the original array if its only timestamp is the start;
    // otherwise both endpoints are inserted through the scalar key registry.
    void* data = allocate[Key::LINKEY](1);
    unsigned count = 1;
    auto* original = static_cast<FnvKeys::Linear*>(data);
    original[0] = {4, 9};
    Key::GuaranteeKeyAtStartAndEnd(Key::FLOATKEY, Key::LINKEY, data, count, 4, 8);
    assert(data == original && count == 1 && original[0].value == 9);
    Key::GuaranteeKeyAtStartAndEnd(Key::FLOATKEY, Key::LINKEY, data, count, 2, 8);
    assert(count == 3);
    auto* linear = static_cast<FnvKeys::Linear*>(data);
    assert(linear[0].time == 2 && linear[1].time == 4 && linear[2].time == 8);
    assert(linear[0].value == 9 && linear[1].value == 9 && linear[2].value == 9);
    linear[0].value = 1;
    linear[2].value = 17;
    Key::GuaranteeKeyAtStartAndEnd(Key::FLOATKEY, Key::LINKEY, data, count, 3, 7);
    assert(count == 5);
    linear = static_cast<FnvKeys::Linear*>(data);
    assert(linear[1].time == 3 && linear[1].value == 5);
    assert(linear[3].time == 7 && linear[3].value == 15);

    unsigned copied = 0;
    void* result = nullptr;
    Key::CopySequence(Key::FLOATKEY, Key::LINKEY, data, count, 3, 7, result, copied);
    assert(copied == 3 && result && result != data);
    auto* slice = static_cast<FnvKeys::Linear*>(result);
    assert(slice[0].time == 0 && slice[0].value == 5);
    assert(slice[1].time == 1 && slice[1].value == 9);
    assert(slice[2].time == 4 && slice[2].value == 15);
    slice[1].value = -7;
    assert(linear[2].time == 4 && linear[2].value == 9);
    release[Key::LINKEY](result);
    result = nullptr;
    Key::CopySequence(Key::FLOATKEY, Key::LINKEY, data, count, 4, 4, result, copied);
    assert(copied == 1 && static_cast<FnvKeys::Linear*>(result)->time == 0);
    release[Key::LINKEY](result);
    result = nullptr;
    // The time base is the requested start, not the first retained key.
    Key::CopySequence(Key::FLOATKEY, Key::LINKEY, data, count, 3.5f, 6, result, copied);
    assert(copied == 1 && static_cast<FnvKeys::Linear*>(result)->time == .5f);
    release[Key::LINKEY](result);
    result = nullptr;
    Key::CopySequence(Key::FLOATKEY, Key::LINKEY, data, count, 5, 6, result, copied);
    assert(!copied && !result);
    release[Key::LINKEY](data);

    // Exercise a non-scalar row; the dispatcher must use content as well as mode.
    const auto saved = FnvKeys::registry;
    constexpr unsigned posSlot = Key::POSKEY * FnvKeys::Modes + Key::STEPKEY;
    FnvKeys::Set(posSlot, FnvKeys::Insert, &NiTrackSampling::InsertStepPosition);
    data = nullptr;
    count = 0;
    Key::GuaranteeKeyAtStartAndEnd(Key::POSKEY, Key::STEPKEY, data, count, 5, 8);
    assert(count == 2 && data);
    auto* points = static_cast<LinearPositionKey*>(data);
    assert(points[0].time == 5 && points[1].time == 8);
    CheckVector(points[0].pos, 0, 0, 0);
    CheckVector(points[1].pos, 0, 0, 0);
    NiStepPosKey_DeleteArray(data);
    FnvKeys::registry = saved;

    // One Euler key can carry three independently allocated scalar tracks.
    // SetChannelValues owns the replacements and must first drop the old ones.
    data = allocate[eulerSlot](1);
    count = 1;
    auto& source = *static_cast<FnvKeys::EulerKey*>(data);
    const auto outerBlock = block(data);
    void* discarded = allocate[Key::STEPKEY](2);
    const auto discardedBlock = block(discarded);
    source.SetChannelValues(nullptr, 0, Key::NOINTERP, discarded, 2, Key::STEPKEY, nullptr, 0, Key::NOINTERP);
    assert(source.keys[1] == discarded && source.strides[1] == 8);
    auto* x = static_cast<FnvKeys::Linear*>(allocate[Key::LINKEY](2));
    // Two successive exact midpoints avoid rounding a 2/3 fraction in the second insert.
    x[0] = {-5, -14};
    x[1] = {11, 18};
    auto* z = static_cast<FnvKeys::TCB*>(allocate[Key::TCBKEY](1));
    z[0] = {3, 7, .25f, -.5f, .125f, 10, 11};
    source.SetChannelValues(x, 2, Key::LINKEY, nullptr, 0, Key::STEPKEY, z, 1, Key::TCBKEY);
    assert(!FnvMemory::Size(discardedBlock));
    assert(source.strides[0] == 8 && !source.strides[1] && source.strides[2] == 28);
    for (unsigned i = 0; i < 3; ++i) {
        assert(!source.last[i]);
        source.last[i] = i + 7;
        source.strides[i] = 0xff;
    }
    Key::GuaranteeKeyAtStartAndEnd(Key::ROTKEY, Key::EULERKEY, data, count, 3, 7);
    assert(count == 1 && data == &source);
    assert(source.counts[0] == 4 && source.counts[1] == 0 && source.counts[2] == 1);
    assert(!source.keys[1] && source.keys[2] == z);
    // Guarantee refreshes the size from the type even for the empty channel.
    assert(source.strides[0] == 8 && source.strides[1] == 8 && source.strides[2] == 28);
    for (auto cursor : source.last)
        assert(cursor == 0);
    x = static_cast<FnvKeys::Linear*>(source.keys[0]);
    assert(x[1].time == 3 && x[1].value == 2 && x[2].time == 7 && x[2].value == 10);
    source.last[0] = 1;
    Key::CopySequence(Key::ROTKEY, Key::EULERKEY, data, count, 3, 7, result, copied);
    assert(copied == 1 && result && result != data);
    auto& dest = *static_cast<FnvKeys::EulerKey*>(result);
    assert(dest.counts[0] == 2 && !dest.counts[1] && dest.counts[2] == 1);
    assert(dest.types[0] == Key::LINKEY && dest.types[1] == Key::STEPKEY && dest.types[2] == Key::TCBKEY);
    assert(dest.strides[0] == 8 && !dest.strides[1] && dest.strides[2] == 28);
    assert(!dest.last[0] && !dest.last[1] && !dest.last[2] && source.last[0] == 1);
    assert(dest.keys[0] != x && !dest.keys[1] && dest.keys[2] != z);
    auto* dx = static_cast<FnvKeys::Linear*>(dest.keys[0]);
    auto* dz = static_cast<FnvKeys::TCB*>(dest.keys[2]);
    assert(dx[0].time == 0 && dx[0].value == 2 && dx[1].time == 4 && dx[1].value == 10);
    assert(dz->time == 0 && z->time == 3 && dz->value == 7 && dz->in == 10 && dz->out == 11);
    assert(dz->tension == .25f && dz->continuity == -.5f && dz->bias == .125f);
    const auto oldX = block(dx), oldZ = block(dz);
    const FnvKeys::View<void (*)(void*, const void*)> copy{FnvKeys::Copy, 0};
    copy[eulerSlot](result, result);
    assert(!FnvMemory::Size(oldX) && !FnvMemory::Size(oldZ));
    const auto newX = block(dest.keys[0]), newZ = block(dest.keys[2]);
    assert(FnvMemory::Size(newX) && FnvMemory::Size(newZ));
    assert(static_cast<FnvKeys::Linear*>(dest.keys[0])[1].value == 10);
    assert(static_cast<FnvKeys::TCB*>(dest.keys[2])->out == 11);
    dest.last[0] = 1;
    dest.ClearFloatKeys();
    dest.ClearFloatKeys();
    assert(!FnvMemory::Size(newX) && !FnvMemory::Size(newZ));
    for (unsigned i = 0; i < 3; ++i)
        assert(!dest.keys[i] && !dest.counts[i] && !dest.types[i]);
    assert(dest.strides[0] == 8 && dest.last[0] == 1); // CleanUp leaves these fields alone.
    release[eulerSlot](result);
    result = nullptr;
    Key::CopySequence(Key::ROTKEY, Key::EULERKEY, data, count, 12, 13, result, copied);
    assert(result && copied == 1);
    auto& empty = *static_cast<FnvKeys::EulerKey*>(result);
    for (unsigned i = 0; i < 3; ++i) {
        assert(!empty.keys[i] && !empty.counts[i] && !empty.strides[i] && !empty.last[i]);
        assert(empty.types[i] == source.types[i]);
    }
    release[eulerSlot](result);
    const auto xBlock = block(x), zBlock = block(z);
    assert(FnvMemory::Size(xBlock) && FnvMemory::Size(zBlock));
    release[eulerSlot](data);
    assert(!FnvMemory::Size(xBlock) && !FnvMemory::Size(zBlock) && !FnvMemory::Size(outerBlock));
}

void CheckCurveEquality()
{
    struct Case {
        bool (__cdecl* equal)(const void*, const void*);
        unsigned lanes, stride;
    };
    // PC comparisons at 00A27BD0/00A2AE90/00A28EA0/00A2BDE0.
    const Case cases[] = {
        {NiTrackSampling::EqualBezierPosition, 10, sizeof(BezierPositionKey)},
        {NiTrackSampling::EqualTCBPosition, 19, sizeof(TCBPositionKey)},
        {NiTrackSampling::EqualBezierRotation, 9, sizeof(BezierRotationKey)},
        {NiTrackSampling::EqualTCBRotation, 16, sizeof(TCBRotationKey)},
    };
    for (const auto& test : cases) {
        float a[20]{}, b[20]{};
        assert(test.stride / sizeof(float) < 20 && test.lanes * sizeof(float) <= test.stride);
        for (unsigned i = 0; i <= test.stride / sizeof(float); ++i) {
            b[i] = -0.f;
            assert(test.equal(a, b));
            b[i] = 7.f;
            const bool ignored = i >= test.lanes;
            assert(test.equal(a, b) == ignored && test.equal(b, a) == ignored);
            a[i] = b[i] = std::numeric_limits<float>::quiet_NaN();
            assert(test.equal(a, b) == ignored);
            a[i] = b[i] = 0.f;
        }
    }
}

void CheckRecordCopies()
{
    using namespace NiTrackSampling;
    struct Mode {
        Key::KeyContent content;
        Key::KeyType mode;
        unsigned char stride;
        void* (__cdecl* allocate)(unsigned);
        void (__cdecl* copy)(void*, const void*);
    };
    // PC record sizes, not the serialized widths. CopySequence must retain
    // derived curves/controls and rebase only the timestamp of each key.
    const Mode modes[] = {
        {Key::POSKEY, Key::LINKEY, 16, AllocateBasicPosition, CopyBasicPosition},
        {Key::POSKEY, Key::BEZKEY, 64, AllocateBezierPosition, CopyBezierPosition},
        {Key::POSKEY, Key::TCBKEY, 76, AllocateTCBPosition, CopyTCBPosition},
        {Key::POSKEY, Key::STEPKEY, 16, AllocateBasicPosition, CopyBasicPosition},
        {Key::ROTKEY, Key::LINKEY, 20, AllocateBasicRotation, CopyFourComponentKey},
        {Key::ROTKEY, Key::BEZKEY, 36, AllocateBezierRotation, CopyBezierRotation},
        {Key::ROTKEY, Key::TCBKEY, 64, AllocateTCBRotation, CopyTCBRotation},
        {Key::ROTKEY, Key::STEPKEY, 20, AllocateBasicRotation, CopyFourComponentKey},
        {Key::COLORKEY, Key::LINKEY, 20, AllocateLinearColor, CopyFourComponentKey},
        {Key::COLORKEY, Key::STEPKEY, 20, AllocateStepColor, CopyFourComponentKey},
        {Key::BOOLKEY, Key::STEPKEY, 8, AllocateStepBool, CopyStepBool},
    };
    const auto saved = FnvKeys::registry;
    for (const auto& m : modes) {
        const unsigned slot = m.content * FnvKeys::Modes + m.mode;
        FnvKeys::Set(slot, FnvKeys::Allocate, m.allocate);
        FnvKeys::Set(slot, FnvKeys::Copy, m.copy);
        FnvKeys::registry.sizes[slot] = m.stride;
        const auto checkedBlock = [&](void* data, unsigned count) {
            assert(data);
            auto* prefix = static_cast<unsigned char*>(data) - sizeof(unsigned);
            assert(FnvMemory::Size(prefix) >= sizeof(unsigned) + count * m.stride);
            assert(*reinterpret_cast<const unsigned*>(prefix) == count);
            return prefix;
        };
        void* empty = m.allocate(0);
        const auto emptyBlock = checkedBlock(empty, 0);
        NiStepPosKey_DeleteArray(empty);
        assert(!FnvMemory::Size(emptyBlock));
        assert(!m.allocate(UINT_MAX)); // Rejected before count * stride wraps.

        auto* src = static_cast<unsigned char*>(m.allocate(4));
        const auto sourceBlock = checkedBlock(src, 4);
        const bool isBool = m.content == Key::BOOLKEY;
        constexpr float times[] = {-3, 2.5f, 6, 12};
        for (unsigned i = 0; i < 4; ++i) {
            auto* row = src + m.stride * i;
            // Do not inspect the timestamp or uninitialized tangent fields.
            if (m.content == Key::ROTKEY || m.content == Key::COLORKEY) {
                constexpr unsigned char zero[16]{};
                assert(!std::memcmp(row + 4, zero, 16));
            }
            std::memcpy(row, times + i, 4);
            for (unsigned j = 4; j < m.stride; j += 4) {
                const float marker = 100.f * i + j;
                std::memcpy(row + j, &marker, 4);
            }
            if (isBool) {
                row[4] = static_cast<unsigned char>(i & 1);
                std::memset(row + 5, 0xaa, 3);
            }
        }
        unsigned char before[4 * 76];
        std::memcpy(before, src, 4 * m.stride);
        // Guard both neighbors and the boolean alignment bytes. These pads
        // cannot be checked in newly allocated CopySequence output.
        auto* guarded = static_cast<unsigned char*>(m.allocate(3));
        const auto guardBlock = checkedBlock(guarded, 3);
        std::memset(guarded, 0x5a, 3 * m.stride);
        m.copy(guarded + m.stride, src + 2 * m.stride);
        const unsigned copiedBytes = isBool ? 5 : m.stride;
        assert(!std::memcmp(guarded + m.stride, src + 2 * m.stride, copiedBytes));
        for (unsigned i = 0; i < 3u * m.stride; ++i)
            if (i < m.stride || i >= m.stride + copiedBytes)
                assert(guarded[i] == 0x5a);
        NiStepPosKey_DeleteArray(guarded);
        assert(!FnvMemory::Size(guardBlock));

        void* result = nullptr;
        unsigned count = ~0u;
        Key::CopySequence(m.content, m.mode, src, 4, 2.5f, 6, result, count);
        assert(count == 2 && result != src);
        const auto resultBlock = checkedBlock(result, 2);
        for (unsigned i = 0; i < count; ++i) {
            const auto* row = static_cast<const unsigned char*>(result) + i * m.stride;
            float relative;
            std::memcpy(&relative, row, 4);
            assert(relative == (i ? 3.5f : 0.f));
            assert(!std::memcmp(row + 4, src + (i + 1) * m.stride + 4, copiedBytes - 4));
        }
        NiStepPosKey_DeleteArray(result);
        assert(!FnvMemory::Size(resultBlock) && FnvMemory::Size(sourceBlock));
        assert(!std::memcmp(before, src, 4 * m.stride));
        NiStepPosKey_DeleteArray(src);
        assert(!FnvMemory::Size(sourceBlock));
    }
    FnvKeys::registry = saved;
}

// Observe pre-release state and fail if retention of the replacement came first.
// PC 00a3f7b0 resolves the ID before LinkObject; 00a40360 shares the
// data object but leaves the fresh clone's pose and time caches alone.
void CheckControllerRecord(unsigned version, bool present)
{
    const bool legacy = version < 0x0a010068;
    NiPointer<NiObject> owner(NiTransformController::CreateObject());
    auto* controller = static_cast<NiTransformController*>(owner.m_pObject);
    assert(controller->GetRTTI() == &NiControllerTypes::Transform && controller->IsTransformController());
    assert(!controller->GetControllerID() && !controller->m_spInterpolator.m_pObject);
    assert(controller->m_uiObjectFlags == 0x4c && !controller->m_pkTarget);
    NiPointer<NiInterpolator> old(new Track(nullptr)), direct(new Track(nullptr));
    NiPointer<NiTransformData> data(new NiTransformData);
    NiStream stream;
    if (legacy && present) {
        const float scale[]{0.f,-4.f,3.f,-4.f};
        auto* keys = FnvKeys::FloatOp<void* (*)(unsigned)>(FnvKeys::Allocate, Key::LINKEY)(2);
        std::memcpy(keys, scale, sizeof(scale));
        data->ReplaceScaleAnim(static_cast<TimedAnimationKey*>(keys), 2, Key::LINKEY);
    }
    if (present)
        assert(stream.RegisterSaveObject(legacy ? static_cast<NiObject*>(data.m_pObject) : direct.m_pObject));
    SplineTransfer bytes;
    const auto put = [&](auto value) { bytes.Append(&value, sizeof(value)); };
    if (version < 0x0a010072)
        put(~0u);
    put(~0u);
    put(static_cast<unsigned short>(0x4c));
    put(2.f);
    put(.5f);
    put(0.f);
    put(3.f);
    put(~0u);
    if (!legacy && version < 0x0a01006d)
        put(static_cast<unsigned char>(1));
    put(present ? 0u : ~0u);
    stream.m_uiNifFileVersion = version;
    stream.m_pkIstr = &bytes;
    controller->SetInterpolator(old.m_pObject, 0);
    owner->LoadBinary(stream);
    stream.m_pkIstr = nullptr;
    assert(bytes.GetPosition() == bytes.used);
    assert(stream.m_kLinkIDs.m_uiUsed == (legacy ? 3u : 2u) && !stream.m_uiLinkIndex);
    assert(controller->m_spInterpolator.m_pObject == (legacy ? old.m_pObject : present ? direct.m_pObject : nullptr));
    assert(old->GetRefCount() == (legacy ? 2u : 1u));
    owner->LinkObject(stream);
    assert(stream.m_uiLinkIndex == (legacy ? 3u : 2u) && old->GetRefCount() == 1);
    auto* result = static_cast<Track*>(controller->m_spInterpolator.m_pObject);
    assert(!controller->m_pkTarget && !controller->m_spNext.m_pObject);
    if (legacy) {
        assert(result && result != old.m_pObject && result != direct.m_pObject);
        assert(result->GetRefCount() == 1 && result->GetRTTI() == &Track::ms_RTTI);
        assert(!result->m_spData.m_pObject && !data->m_usNumScaleKeys);
        assert(result->m_kTransformValue.m_fScale == (present ? -4.f : -FLT_MAX));
    } else {
        assert(result == (present ? direct.m_pObject : nullptr));
        if (version == 0x14020007) {
            SplineTransfer saved;
            stream.m_pkOstr = &saved;
            owner->SaveBinary(stream);
            stream.m_pkOstr = nullptr;
            assert(saved.used == 30 && !std::memcmp(bytes.bytes, saved.bytes, saved.used));
        }
    }
}

using TreadController = BSMultiTargetTreadTransfController;

void CheckTreadBlend()
{
    using Blend = BSBlendTreadTransfInterpolator;
    NiPointer<NiObject> owner(Blend::CreateObject());
    auto& blend = *static_cast<Blend*>(owner.m_pObject);
    assert(blend.GetRTTI() == &Blend::ms_RTTI);
    assert(blend.GetRTTI()->m_pkBaseRTTI == &NiBlendInterpolator::ms_RTTI);
    assert(!std::strcmp(blend.GetRTTI()->m_pcName, "BSBlendTreadTransfInterpolator"));
    assert(!blend.IsTransformValueSupported() && !blend.m_uFlags && !blend.m_ucArraySize);
    assert(!blend.m_ucInterpCount && blend.m_ucSingleIdx == 0xff && !blend.m_pkInterpArray);
    assert(!blend.m_pkSingleInterpolator && blend.m_fSingleTime == Blend::INVALID_TIME);
    assert(blend.m_fWeightThreshold == 0.f && blend.fCurrLerp == 0.f);
    NiQuatTransform value;
    value.m_fScale = 9.f;
    assert(!blend.UpdateTransform(5.f, nullptr, value) && value.m_fScale == 9.f && blend.m_fLastTime == 5.f);
    Track transform(value);
    assert(blend.InterpolatorIsCorrectType(&transform) && !blend.InterpolatorIsCorrectType(&blend));
    blend.m_uFlags = 1;
    blend.m_fWeightThreshold = 0.25f;
    blend.fCurrLerp = 0.875f;
    TestContext clones;
    NiPointer<NiObject> cloned(owner->MakeClone(clones));
    auto* other = static_cast<Blend*>(cloned.m_pObject);
    assert(other != &blend && other->GetRTTI() == &Blend::ms_RTTI);
    assert(other->m_uFlags == 1 && other->m_fWeightThreshold == .25f && other->fCurrLerp == .875f);
    assert(!other->m_pkSingleInterpolator && !other->m_ucInterpCount);

    value.m_kTranslate = 1.f;
    value.qy = 2.f;
    value.z = 3.f;
    assert(!blend.UpdateSingleInterpolator(7.f, nullptr, value)); // manager-controlled, invalid sample time
    assert(value.m_kTranslate == -FLT_MAX && value.qy == -FLT_MAX && value.m_fScale == -FLT_MAX && value.z == 3.f);
    for (float phase : {0.f, 1.f, 1.25f, -0.125f})
    {
        blend.fCurrLerp = phase;
        assert(blend.UpdateAccumulatedTransform(8.f, nullptr, value));
        assert(blend.fCurrLerp == (phase > 1.f ? .25f : (phase < 0.f ? .875f : phase)));
    }

    TreadController controller(2, 5);
    assert(controller.blendCount == 2 && controller.targetCount == 5);
    for (unsigned short i = 0; i < 2; ++i)
    {
        auto* entry = &controller.entries[i];
        assert(controller.GetInterpolator(i) == entry && entry->GetRefCount() == 1);
        assert(entry->GetRTTI() == &Blend::ms_RTTI && entry->fCurrLerp == 0.f);
    }
    for (unsigned short i = 0; i < 5; ++i)
    {
        auto* record = controller.targets[i];
        assert(record && !record->blendIndex && !record->link && !record->target);
    }
    TestContext copied;
    NiPointer<NiObject> clone(controller.MakeClone(copied));
    const auto* empty = static_cast<const TreadController*>(clone.m_pObject);
    assert(empty->GetRTTI() == &NiControllerTypes::MultiTargetTread);
    assert(!empty->entries && !empty->targets && !empty->blendCount && !empty->targetCount);
}

void CheckTreadUpdate()
{
    NiAVObject active, skipped, other;
    TreadController::TargetLink link{};
    link.start.m_kTranslate = 1.f;
    link.start.y = -8.f;
    link.start.z = 4.f;
    link.end.m_kTranslate = 9.f;
    link.end.y = 4.f;
    link.end.z = -4.f;
    link.start.m_kRotate = link.end.m_kRotate = 1.f;
    link.start.qy = link.start.qz = link.start.qw = 0.f;
    link.end.qy = link.end.qz = link.end.qw = 0.f;

    TreadController controller(2, 4);
    controller.SetTargetEntry(0, &active, 0, &link);
    controller.SetTargetEntry(1, &skipped, 0, &link);
    controller.SetTargetEntry(2, &other, 1, &link);
    active.m_uFlags |= 2;
    other.m_uFlags |= 2;
    skipped.m_uFlags &= ~2u;
    active.m_kLocal.m_fScale = 6.f;
    active.m_kLocal.m_Translate.x = skipped.m_kLocal.m_Translate.x = other.m_kLocal.m_Translate.x = 99.f;
    auto& blend = controller.entries[0];
    // Manager-controlled children with no evaluation times contribute no phase delta.
    blend.m_uFlags |= 1;
    blend.fCurrLerp = .25f;
    assert(blend.AddInterpolatorItem(new Track(nullptr), 1.f, 0, 1.f) == 0);
    assert(blend.AddInterpolatorItem(new Track(nullptr), 1.f, 0, 1.f) == 1);
    NiUpdateData update(5.f);
    controller.m_uiObjectFlags &= ~NiTimeController::ACTIVE_MASK;
    controller.Update(update);
    assert(active.m_kLocal.m_Translate.x == 99.f && blend.m_fLastTime != 5.f);
    controller.m_uiObjectFlags |= NiTimeController::ACTIVE_MASK;
    controller.Update(update);
    assert(blend.m_fLastTime == 5.f && blend.fCurrLerp == .25f);
    const auto& local = active.m_kLocal;
    assert(local.m_Translate.x == 3.f && local.m_Translate.y == -5.f && local.m_Translate.z == 2.f);
    assert(local.m_Rotate.m_pEntry[0][0] == 1.f && local.m_Rotate.m_pEntry[2][2] == 1.f);
    assert(local.m_fScale == 6.f && skipped.m_kLocal.m_Translate.x == 99.f && other.m_kLocal.m_Translate.x == 99.f);
}

void CheckTargetRemoval()
{
    NiPointer<NiNode> root(new NiNode(1)), parent(new NiNode(1)), child(new NiNode(1));
    NiPointer<NiAVObject> leaf(new NiAVObject), outside(new NiAVObject);
    parent->AttachChildInAvailableSlot(child.m_pObject, true);
    child->AttachChildInAvailableSlot(leaf.m_pObject, true);
    const unsigned refs = leaf->GetRefCount();
    NiPointer<NiMultiTargetTransformController> ordinary(new NiMultiTargetTransformController(5));
    TreadController::TargetLink links[5]{};
    NiPointer<NiObject> owner(TreadController::CreateObject());
    auto* tread = static_cast<TreadController*>(owner.m_pObject);
    assert(!tread->entries && !tread->targets && !tread->blendCount && !tread->targetCount);
    tread->AllocateStorage(2, 5);
    NiInterpController& dispatch = *tread;
    assert(dispatch.GetTargetCount() == 2);
    assert(dispatch.GetBlendInterpolator(1, true, true, 0.f, 3) == &tread->entries[1]);
    assert(!dispatch.GetInterpolatorAtIndex(1));
    dispatch.SetInterpolator(nullptr, 1);
    dispatch.SetInterpolatorForTarget(nullptr, 1);
    assert(dispatch.GetInterpolator(1) == &tread->entries[1]);
    NiAVObject* nodes[]{parent.m_pObject, child.m_pObject, leaf.m_pObject, outside.m_pObject, leaf.m_pObject};
    leaf->m_uFlags = 0x1021u;
    for (unsigned short i = 0; i < 5; ++i)
    {
        ordinary->SetInterpolatorTarget(i, nodes[i]);
        assert(tread->AddInterpolatorTarget(nodes[i], i % 2, &links[i]) == i);
    }
    assert(leaf->m_uFlags == 0x10a1u);
    assert(tread->AddInterpolatorTarget(root.m_pObject, 1, nullptr) == NiInterpController::INVALID_INDEX);
    assert(ordinary->FindTarget(root.m_pObject) == NiInterpController::INVALID_INDEX);
    assert(tread->FindTarget(root.m_pObject) == NiInterpController::INVALID_INDEX);
    NiFixedString leafName("TreadLeaf"), outsideName("TreadOutside");
    leaf->SetName(leafName);
    outside->SetName(outsideName);
    assert(dispatch.GetTargetName(2) == leafName.m_kHandle);
    // Earlier nodes need names as well: the PC comparison skips null targets, not unnamed targets.
    parent->SetName(NiFixedString("Parent"));
    child->SetName(NiFixedString("Child"));
    assert(dispatch.GetTargetIndex("TreadLeaf") == 2);
    assert(dispatch.GetTargetIndex(leafName) == NiInterpController::INVALID_INDEX);
    assert(dispatch.GetTargetIndex(static_cast<const char*>(nullptr)) == NiInterpController::INVALID_INDEX);
    ordinary->m_spNext = tread;
    root->m_spControllers = ordinary.m_pObject;
    root->RemoveControlledTargets(parent.m_pObject);
    root->m_spControllers = nullptr;
    ordinary->m_spNext = nullptr;
    for (unsigned short i = 0; i < 5; ++i)
    {
        NiAVObject* expected = i < 3 ? nullptr : nodes[i];
        assert(ordinary->m_ppTargetObjects[i] == expected);
        assert(tread->targets[i]->target == expected && tread->targets[i]->blendIndex == i % 2 && tread->targets[i]->link == &links[i]);
    }
    assert(ordinary->FindTarget(leaf.m_pObject) == 4 && tread->FindTarget(leaf.m_pObject) == 4);
    assert(ordinary->FindTarget(nullptr) == 0 && tread->FindTarget(nullptr) == 0);
    assert(tread->AddInterpolatorTarget(child.m_pObject, 1, &links[3]) == 0);
    tread->SetTargetEntry(0, leaf.m_pObject, 0, &links[4]);
    assert(tread->targets[0]->target == leaf.m_pObject && !tread->targets[0]->blendIndex && tread->targets[0]->link == &links[4]);
    assert(dispatch.GetTargetIndex(leafName) == 0);
    owner = static_cast<NiObject*>(nullptr);
    assert(leaf->GetRefCount() == refs && leaf->m_uFlags == 0x10a1u);
    leaf->SetSelectiveUpdateTransformsOverride(false);
    assert(leaf->m_uFlags == 0x1021u);
}

void CheckMultiTargetController()
{
    using Multi = NiMultiTargetTransformController;
    NiPointer<NiAVObject> root(new NiAVObject), first(new NiAVObject), second(new NiAVObject);
    NiAVObject replacement;
    root->m_kLocal.m_fScale = 2.f;
    first->m_kLocal.m_fScale = 3.f;
    auto& local = second->m_kLocal;
    NiQuaternion(0, 1, 0, 0).ToRotationMatrix(local.m_Rotate);
    local.m_fScale = 7.f;
    local.m_Translate.x = 8.f;
    local.m_Translate.y = -3.f;
    local.m_Translate.z = 5.f;
    for (unsigned short count : {0, 4}) {
        NiStream stream;
        assert(stream.RegisterSaveObject(root.m_pObject));
        assert(stream.RegisterSaveObject(first.m_pObject));
        assert(stream.RegisterSaveObject(second.m_pObject));
        const auto refs = second->GetRefCount();
        SplineTransfer input;
        const auto put = [&](auto value) { input.Append(&value, sizeof(value)); };
        put(~0u); // Next controller.
        put(static_cast<unsigned short>(0x4c));
        put(2.f); put(.5f); put(0.f); put(3.f);
        put(0u); // Root.
        put(count);
        if (count)
            for (unsigned id : {1u, ~0u, 2u, 1u})
                put(id);
        stream.m_uiNifFileVersion = 0x14020007;
        NiPointer<NiObject> owner(Multi::CreateObject());
        auto& multi = *static_cast<Multi*>(owner.m_pObject);
        NiInterpController& dispatch = multi;
        assert(multi.GetRTTI() == &NiControllerTypes::MultiTargetTransform);
        assert(!dispatch.GetControllerID() && !dispatch.IsTransformController());
        assert(!multi.m_usNumInterps && !multi.m_ppTargetObjects && !multi.m_pkBlendInterpolators);
        stream.m_pkIstr = &input;
        owner->LoadBinary(stream);
        stream.m_pkIstr = nullptr;
        assert(input.GetPosition() == input.used && stream.m_kLinkIDs.m_uiUsed == 2);
        assert(!multi.m_pkTarget && dispatch.GetTargetCount() == count);
        owner->LinkObject(stream);
        assert(multi.m_pkTarget == root.m_pObject && stream.m_uiLinkIndex == 2);
        SplineTransfer output;
        stream.m_pkOstr = &output;
        owner->SaveBinary(stream);
        stream.m_pkOstr = nullptr;
        assert(input.used == 28u + 4u * count && input.used == output.used);
        assert(!std::memcmp(input.bytes, output.bytes, input.used));
        if (!count)
            continue;
        assert(!multi.m_ppTargetObjects[1] && multi.m_ppTargetObjects[2] == second.m_pObject);
        assert(multi.m_ppTargetObjects[0] == first.m_pObject && multi.m_ppTargetObjects[3] == first.m_pObject);
        NiPointer<NiInterpolator> pose(dispatch.GetInterpolatorAtIndex(2));
        const auto& result = static_cast<Track*>(pose.m_pObject)->m_kTransformValue;
        assert(result.m_kTranslate == 8.f && result.y == -3.f && result.z == 5.f && result.m_fScale == 7.f);
        CheckRotation(TransformRotation(result), {0, 1, 0, 0});
        NiPointer<NiInterpolator> point(new NiPoint3Interpolator);
        assert(dispatch.ControlsTransform(pose.m_pObject, 2) && !dispatch.ControlsTransform(point.m_pObject, 2));
        auto* embedded = &multi.m_pkBlendInterpolators[2];
        assert(dispatch.GetInterpolator(2) == embedded && embedded->GetRefCount() == 1);
        dispatch.SetInterpolator(pose.m_pObject, 2);
        dispatch.SetInterpolatorForTarget(pose.m_pObject, 2);
        assert(dispatch.GetInterpolator(2) == embedded && pose->GetRefCount() == 1 && !embedded->m_ucInterpCount);
        TestContext clones;
        second->NiObject::CopyMemberData(&replacement, clones);
        NiPointer<NiObject> cloned(owner->MakeClone(clones));
        auto* copy = static_cast<Multi*>(cloned.m_pObject);
        assert(copy->m_usNumInterps == 4 && copy->m_pkBlendInterpolators != multi.m_pkBlendInterpolators);
        assert(copy->m_ppTargetObjects != multi.m_ppTargetObjects && !copy->m_ppTargetObjects[2]);
        owner->ProcessClone(clones);
        assert(!copy->m_ppTargetObjects[0] && !copy->m_ppTargetObjects[1] && !copy->m_ppTargetObjects[3]);
        assert(copy->m_ppTargetObjects[2] == &replacement && !replacement.GetRefCount());
        assert(second->GetRefCount() == refs);
    }
    assert(second->GetRefCount() == 1 && first->GetRefCount() == 1 && root->GetRefCount() == 1);
}

void CheckTransformUpdates()
{
    NiAVObject target, replacement;
    NiObjectNET nonScene;
    NiPointer<NiObject> owner(NiTransformController::CreateObject());
    auto& controller = *static_cast<NiTransformController*>(owner.m_pObject);
    NiInterpController& dispatch = controller;
    assert(!dispatch.TargetIsRequiredType() && !controller.TargetIsRequired(&nonScene));
    controller.m_pkTarget = &target;
    assert(dispatch.TargetIsRequiredType() && !controller.TargetIsRequired(nullptr));

    auto& local = target.m_kLocal;
    NiQuaternion(0,1,0,0).ToRotationMatrix(local.m_Rotate);
    local.m_Translate.x = 7;
    local.m_Translate.y = -4;
    local.m_Translate.z = 2;
    local.m_fScale = -3;
    NiPointer<NiInterpolator> pose(dispatch.GetInterpolatorAtIndex(0xffff));
    auto* track = static_cast<Track*>(pose.m_pObject);
    assert(track->GetRTTI() == &Track::ms_RTTI && dispatch.ControlsTransform(track, 7));
    assert(!track->bPose && !track->m_spData.m_pObject && !controller.m_spInterpolator.m_pObject);
    auto& sample = track->m_kTransformValue;
    assert(sample.m_kTranslate == 7 && sample.y == -4 && sample.z == 2 && sample.m_fScale == -3);
    CheckRotation(TransformRotation(sample), {0,1,0,0});
    NiPointer<NiInterpolator> other(new NiPoint3Interpolator);
    assert(!dispatch.ControlsTransform(other.m_pObject, 0));
    controller.SetInterpolator(other.m_pObject, 0);
    local.m_Translate.y = 12;
    dispatch.SetInterpolatorForTarget(track, 88);
    assert(sample.y == 12 && controller.m_spInterpolator == other && !track->bPose);
    controller.SetInterpolator(track, 0);
    assert(track->GetRefCount() == 2 && other->GetRefCount() == 1);
    local.m_Translate.y = 0;
    local.m_fScale = 9;
    NiUpdateData update(5.f);
    controller.m_uiObjectFlags = NiTimeController::ACTIVE_MASK;
    controller.m_fScaledTime = 3.f;
    dispatch.Update(update);
    assert(local.m_Translate.y == 12 && local.m_fScale == 3 && track->m_fLastTime == 3.f);
    assert(local.m_Rotate.m_pEntry[1][1] == -1 && local.m_Rotate.m_pEntry[2][2] == -1);
    {
        TestContext clones;
        NiPointer<NiObject> copy(controller.MakeClone(clones));
        auto* clone = static_cast<NiTransformController*>(copy.m_pObject);
        assert(clone != &controller && !clone->m_pkTarget && clone->m_fScaledTime == -FLT_MAX);
        assert(clone->m_spInterpolator.m_pObject && clone->m_spInterpolator.m_pObject != track);
        assert(!controller.IsEqual(clone));
        clone->m_pkTarget = &target;
        assert(controller.IsEqual(clone));
        static_cast<Track*>(clone->m_spInterpolator.m_pObject)->m_kTransformValue.z += 1;
        assert(!controller.IsEqual(clone));
    }
    struct Probe final : Track {
        Probe() : Track(nullptr) {}
        bool always = false, succeed = false;
        unsigned calls = 0;
        NiTransformController* controller = nullptr;
        NiAVObject* nextTarget = nullptr;
        bool AlwaysUpdate() const override { return always; }
        bool UpdateTransform(float t, NiObjectNET* borrowed, NiQuatTransform& out) override {
            assert(borrowed == controller->m_pkTarget && t == controller->m_fScaledTime);
            const NiQuatTransform invalid;
            assert(!std::memcmp(&out, &invalid, sizeof(out)));
            ++calls;
            out.y = 77;             // Invalid X: leave translation intact.
            out.m_kRotate = 1;      // Invalid quaternion X: leave rotation intact.
            out.m_fScale = -6;
            if (nextTarget)
                controller->m_pkTarget = nextTarget;
            return succeed;
        }
    };
    NiPointer<Probe> probe(new Probe);
    probe->controller = &controller;
    controller.SetInterpolator(probe.m_pObject, 0);
    assert(track->GetRefCount() == 1);
    controller.m_uiObjectFlags = 0;
    dispatch.Update(update);
    assert(!probe->calls);
    probe->always = true;
    const auto original = local;
    dispatch.Update(update);
    assert(probe->calls == 1 && !std::memcmp(&original, &local, sizeof(original)));
    probe->succeed = true;
    dispatch.Update(update);
    assert(probe->calls == 2 && local.m_fScale == 6);
    assert(!std::memcmp(&original, &local, offsetof(NiTransform, m_fScale)));
    controller.m_uiObjectFlags = NiTimeController::MANAGERCONTROLLED_MASK;
    probe->always = false;
    probe->nextTarget = &replacement;
    local.m_fScale = 8;
    dispatch.Update(update);
    assert(probe->calls == 3 && controller.m_fScaledTime == -FLT_MAX);
    assert(replacement.m_kLocal.m_fScale == 6 && local.m_fScale == 8);
    owner = static_cast<NiObject*>(nullptr);
    assert(probe->GetRefCount() == 1);
}

void CheckPoseChannels()
{
    for (auto kind : {Key::ROTKEY, Key::POSKEY}) {
        const unsigned slot = kind * FnvKeys::Modes + Key::LINKEY;
        FnvKeys::registry.sizes[slot] = kind == Key::ROTKEY ? 20 : 16;
        FnvKeys::Set(slot, FnvKeys::Delete, NiStepPosKey_DeleteArray);
    }
    for (unsigned mask = 0; mask < 8; ++mask) {
        auto* data = new NiTransformData;
        Track sampled(data);
        data->ReplaceRotAnim(static_cast<TimedRotationKey*>(NiTrackSampling::AllocateBasicRotation(1)), 1, Key::LINKEY);
        data->ReplacePosAnim(static_cast<PositionKeyInterpolator*>(NiTrackSampling::AllocateBasicPosition(1)), 1, Key::LINKEY);
        auto* scale = FnvKeys::FloatOp<void* (*)(unsigned)>(FnvKeys::Allocate, Key::LINKEY)(1);
        data->ReplaceScaleAnim(static_cast<TimedAnimationKey*>(scale), 1, Key::LINKEY);
        sampled.m_usLastTransIdx = 9;
        sampled.m_usLastRotIdx = 7;
        sampled.m_usLastScaleIdx = 5;
        sampled.m_fLastTime = 2;
        sampled.bPose = true;
        NiQuatTransform pose;
        pose.m_kRotate = 1;
        pose.y = 6;
        pose.z = 4;
        if (mask & 1) pose.m_kTranslate = -3;
        if (mask & 2) pose.qy = pose.qz = pose.qw = 0;
        if (mask & 4) pose.m_fScale = -4;
        sampled.SetPoseValue(pose);
        assert(sampled.m_spData.m_pObject == data && data->GetRefCount() == 1);
        assert(data->m_usNumPosKeys == !(mask & 1) && data->m_usNumRotKeys == !(mask & 2));
        assert(data->m_usNumScaleKeys == !(mask & 4));
        assert(sampled.m_kTransformValue.m_kRotate == (mask & 2 ? 1.f : -FLT_MAX));
        assert(sampled.m_kTransformValue.y == (mask & 1 ? 6.f : -FLT_MAX));
        assert(sampled.m_kTransformValue.m_fScale == pose.m_fScale);
        assert(sampled.m_usLastTransIdx == 9 && sampled.m_usLastRotIdx == 7 && sampled.m_usLastScaleIdx == 5);
        assert(sampled.bPose && sampled.m_fLastTime == 2);
    }
}

void CheckTransformController()
{
    static_assert(sizeof(NiTransformController) == 0x38);
    static_assert(offsetof(NiTransformController, m_pkTarget) == 0x2c);
    static_assert(offsetof(NiTransformController, m_spInterpolator) == 0x34);
    const auto original = FnvKeys::registry;
    FnvKeys::RegisterTrack(Key::LINKEY);
    for (unsigned version : {0x0a010067u, 0x0a010068u, 0x14020007u})
        for (bool present : {false, true})
            CheckControllerRecord(version, present);
    CheckTransformUpdates();
    CheckPoseChannels();
    FnvKeys::registry = original;
    std::puts("Win32 transform controller: six versioned records, eight pose masks, updates, clones and saved links passed");
}

void CheckTransformLifecycle()
{
    for (bool withData : {false, true}) {
        NiPointer<NiObject> source(Track::CreateObject()), loaded(Track::CreateObject());
        auto* src = static_cast<Track*>(source.m_pObject);
        auto* dst = static_cast<Track*>(loaded.m_pObject);
        assert(source->GetRTTI() == &Track::ms_RTTI && dst->IsTransformValueSupported());
        assert(!TransformIsValid(src->m_kTransformValue) && !src->bPose);
        assert(!src->m_spData.m_pObject && !src->m_usLastTransIdx && !src->m_usLastRotIdx && !src->m_usLastScaleIdx);
        // Compare through the child virtual even when both objects share it.
        struct Child final : NiTransformData {
            bool equal = true;
            bool IsEqual(NiObject* other) const override { return equal && this == other; }
        };
        auto* data = withData ? new Child{} : nullptr;
        src->SetTransformData(data);
        NiStream stream;
        stream.m_uiNifFileVersion = 0x14020007;
        assert(source->RegisterStreamables(stream) && !source->RegisterStreamables(stream));
        assert(stream.m_kObjects.m_uiSize == 1 + unsigned(withData));
        const unsigned id = withData ? 1 : ~0u, next = 0;
        const float pose[] = {8.f, -2.f, 3.f, .5f, -.5f, .5f, -.5f, 1.25f};
        SplineTransfer input, output;
        input.Append(pose, sizeof(pose));
        input.Append(&id, 4);
        input.Append(&next, 4);
        stream.m_pkIstr = &input;
        stream.m_pkOstr = &output;
        dst->m_usLastTransIdx = 7;
        dst->m_usLastRotIdx = 4;
        dst->m_usLastScaleIdx = 5;
        loaded->LoadBinary(stream);
        assert(dst->m_spData.m_pObject == data && dst->bPose == !withData);
        assert(!std::memcmp(&dst->m_kTransformValue, pose, sizeof(pose)));
        assert(!std::memcmp(&dst->m_origTranslate, pose, 12));
        assert(input.GetPosition() == 36 && !stream.m_kLinkIDs.m_uiUsed);
        stream.ReadLinkID();
        loaded->LinkObject(stream);
        assert(!stream.m_uiLinkIndex && stream.GetLoadedObject() == src);
        loaded->SaveBinary(stream);
        assert(output.used == 36 && output.calls == 9 && !std::memcmp(output.bytes, input.bytes, 36));
        stream.m_pkIstr = stream.m_pkOstr = nullptr;

        TestContext cloning;
        dst->m_fLastTime = 1.5f;
        const unsigned refs = data ? data->GetRefCount() : 0;
        {
            NiPointer<NiObject> copy(loaded->MakeClone(cloning));
            auto* clone = static_cast<Track*>(copy.m_pObject);
            NiObject* found = nullptr;
            assert(NiObject::LookupClone(dst, cloning, found) && found == clone && clone != dst);
            assert(clone->m_spData.m_pObject == data && !clone->bPose && clone->m_fLastTime == -FLT_MAX);
            assert(clone->m_usLastTransIdx == 7 && clone->m_usLastRotIdx == 4 && clone->m_usLastScaleIdx == 5);
            assert(!std::memcmp(&clone->m_origTranslate, pose, 12));
            assert(loaded->IsEqual(clone));
            clone->m_kTransformValue.z += 1;
            assert(!loaded->IsEqual(clone));
            clone->m_kTransformValue.z -= 1;
            if (data) {
                assert(data->GetRefCount() == refs + 1);
                data->equal = false;
                assert(!loaded->IsEqual(clone));
                data->equal = true;
                clone->SetTransformData(nullptr);
                assert(!loaded->IsEqual(clone) && !copy->IsEqual(dst));
            }
        }
        if (data)
            assert(data->GetRefCount() == refs);
    }

    for (unsigned mask = 0; mask < 8; ++mask) {
        NiPointer<NiObject> track(Track::CreateObject());
        const float pose[] = {1,2,3,4,5,6,7,8};
        const unsigned char valid[] = {bool(mask & 1), bool(mask & 2), bool(mask & 4)};
        const unsigned none = ~0u;
        SplineTransfer input;
        input.Append(&none, 4); // base group
        input.Append(pose, sizeof(pose));
        input.Append(valid, 3);
        input.Append(&none, 4);
        NiStream stream;
        stream.m_uiNifFileVersion = 0x0a01006d;
        stream.m_pkIstr = &input;
        track->LoadBinary(stream);
        assert(static_cast<Track*>(track.m_pObject)->bPose == (mask != 0));
        assert(input.GetPosition() == 43);
        stream.m_pkIstr = nullptr;
    }
    std::puts("Win32 transform factory: immediate links, 36-byte stream, 8 legacy masks and shared clones passed");
}

unsigned destroyed;
struct ObservedData final : NiTransformData {
    const Track* owner = nullptr;
    const NiTransformData* replacement = nullptr;
    ~ObservedData() override
    {
        assert(GetRefCount() == 0);
        if (owner)
            assert(owner->m_spData.m_pObject == this);
        if (replacement)
            assert(replacement->GetRefCount() == 0);
        ++destroyed;
    }
};

void CheckChannel(const Track& track, unsigned short channel, const void* keys, unsigned count,
                  Key::KeyType type, unsigned char stride)
{
    const NiKeyBasedInterpolator& base = track;
    assert(base.GetKeyChannelCount() == 3);
    assert(base.GetKeyContent(channel) == (channel == 0 ? Key::POSKEY : channel == 1 ? Key::ROTKEY :
                                           channel == 2 ? Key::FLOATKEY : Key::NUMKEYCONTENTS));
    assert(base.GetKeyType(channel) == type);
    if (count || channel >= 3)
        assert(!base.GetChannelPosed(channel));
    assert(base.GetColorKeyCount(channel) == count);
    assert(base.GetColorKeySize(channel) == stride);
    assert(base.GetChannelKeys(channel) == keys);
    if (channel > 2)
        return;
    unsigned n = ~0u;
    Key::KeyType mode = Key::NUMKEYTYPES;
    unsigned char size = 0xff;
    const void* result;
    if (channel == 0)
        result = track.GetPosData(n, mode, size);
    else if (channel == 1)
        result = track.GetRotData(n, mode, size);
    else
        result = track.GetScaleData(n, mode, size);
    assert(result == keys && n == count && mode == type && size == stride);
    if (channel == 1 && track.m_spData.m_pObject)
    {
        n = ~0u;
        mode = Key::NUMKEYTYPES;
        size = 0xff;
        assert(track.m_spData.m_pObject->GetRotAnim(n, mode, size) == keys);
        assert(n == count && mode == type && size == stride);
    }
}

void Empty(const Track& track, unsigned short channel)
{
    CheckChannel(track, channel, nullptr, 0, Key::NOINTERP, 0);
}

void Assign(Track& track, NiTransformData* data)
{
    track.m_usLastTransIdx = 13;
    track.m_usLastRotIdx = 25;
    track.m_usLastScaleIdx = 37;
    track.m_fLastTime = 123.f;
    track.m_kTransformValue.m_fScale = 7.f;
    track.bPose = true;
    track.SetTransformData(data);
    assert(track.m_spData.m_pObject == data);
    assert(!track.m_usLastTransIdx && !track.m_usLastRotIdx && !track.m_usLastScaleIdx);
    assert(track.m_fLastTime == 123.f && track.m_kTransformValue.m_fScale == 7.f && track.bPose);
}

void CheckOwnership()
{
    auto* a = new ObservedData{};
    auto* b = new ObservedData{};
    {
        Track track(a);
        assert(track.m_fLastTime == -FLT_MAX && !track.bPose);
        assert(a->GetRefCount() == 1 && b->GetRefCount() == 0);
        Assign(track, a);
        assert(a->GetRefCount() == 1 && destroyed == 0);
        a->owner = &track;
        a->replacement = b;
        Assign(track, b);
        assert(destroyed == 1 && b->GetRefCount() == 1);
        {
            Track second(b);
            assert(b->GetRefCount() == 2);
            Assign(track, nullptr);
            Assign(track, nullptr);
            assert(b->GetRefCount() == 1 && destroyed == 1);
        }
        assert(destroyed == 2);
        auto* c = new ObservedData{};
        c->owner = &track;
        Assign(track, c);
        Assign(track, nullptr);
        assert(destroyed == 3);
    }
}

void CheckStorage()
{
    NiQuatTransform value;
    value.m_kTranslate = -FLT_MAX;
    value.m_kRotate = 1.f;
    value.qy = -FLT_MAX;
    value.m_fScale = 2.f;
    Track track(value);
    assert(!track.bPose && track.m_kTransformValue.m_fScale == 2.f);
    for (unsigned short i = 0; i < 4; ++i)
        Empty(track, i);
    const NiKeyBasedInterpolator& base = track;
    assert(!base.GetChannelPosed(0) && !base.GetChannelPosed(1) && base.GetChannelPosed(2));
    track.m_kTransformValue.m_kTranslate = 0.f;
    track.m_kTransformValue.m_kRotate = -FLT_MAX;
    track.m_kTransformValue.qy = 0.f;
    auto* data = new ObservedData{};
    Assign(track, data);
    assert(base.GetChannelPosed(0) && base.GetChannelPosed(1) && base.GetChannelPosed(2));
    for (unsigned short i = 0; i < 3; ++i)
        Empty(track, i);

    // The scalar row comes from real callback registration. Supply just the
    // independent position stride, as no position loader runs in this test.
    FnvKeys::RegisterTrack(Key::LINKEY);
    FnvKeys::RegisterTrack(Key::TCBKEY);
    FnvKeys::registry.sizes[FnvKeys::Modes * Key::POSKEY + Key::LINKEY] = sizeof(PositionKeyInterpolator);
    auto* position = new PositionKeyInterpolator[3]{};
    position[2].m_fTime = 3.25f;
    TimedRotationKey rotation[2]{};
    rotation[1].m_fTime = 4.25f;
    auto allocate = FnvKeys::FloatOp<void* (*)(unsigned)>(FnvKeys::Allocate, Key::TCBKEY);
    auto* scale = static_cast<TimedAnimationKey*>(allocate(4));
    auto* allocation = reinterpret_cast<unsigned char*>(scale) - sizeof(unsigned);
    assert(FnvMemory::Size(allocation) >= 4 + 4 * 28);
    data->m_usNumRotKeys = 2;
    data->m_pkRotationKeys = rotation;
    data->m_eRotationKeyType = Key::STEPKEY;
    data->m_ucRotSize = sizeof(TimedRotationKey);
    data->SetPositionKeyStorage(position, 3, Key::LINKEY);
    data->SetScaleKeyStorage(scale, 4, Key::TCBKEY);
    CheckChannel(track, 0, position, 3, Key::LINKEY, 16);
    CheckChannel(track, 1, rotation, 2, Key::STEPKEY, 20);
    CheckChannel(track, 2, scale, 4, Key::TCBKEY, 28);
    Empty(track, 3);
    Empty(track, 0xffff);
    assert(data->GetRefCount() == 1);

    // The PC tests count before truncating it to a WORD. Zero stored count
    // alone does not make a non-null track's accessor clear type or stride.
    data->SetPositionKeyStorage(position, 0x10000, Key::LINKEY);
    data->SetScaleKeyStorage(scale, 0x10004, Key::TCBKEY);
    CheckChannel(track, 0, position, 0, Key::LINKEY, 16);
    CheckChannel(track, 2, scale, 4, Key::TCBKEY, 28);
    data->SetPositionKeyStorage(position, 0, Key::LINKEY);
    data->SetScaleKeyStorage(nullptr, 4, Key::TCBKEY);
    Empty(track, 0);
    Empty(track, 2);
    assert(FnvMemory::Size(position) && FnvMemory::Size(allocation));
    data->SetPositionKeyStorage(position, 3, Key::LINKEY);
    data->SetScaleKeyStorage(scale, 4, Key::TCBKEY);
    data->SetPositionKeyStorage(nullptr, 3, Key::LINKEY);
    data->SetScaleKeyStorage(scale, 0, Key::TCBKEY);
    Empty(track, 0);
    Empty(track, 2);
    CheckChannel(track, 1, rotation, 2, Key::STEPKEY, 20);

    // Assign to a new owner first, then detach as in A426E2/A426F0.
    data->SetPositionKeyStorage(position, 3, Key::LINKEY);
    data->SetScaleKeyStorage(scale, 4, Key::TCBKEY);
    NiTransformData receiver{};
    {
        NiFloatData scalar;
        receiver.SetPositionKeyStorage(position, 3, Key::LINKEY);
        scalar.ReplaceAnim(scale, 4, Key::TCBKEY);
        data->SetPositionKeyStorage(nullptr, 0, Key::NOINTERP);
        data->SetScaleKeyStorage(nullptr, 0, Key::NOINTERP);
        assert(scalar.m_pkKeys == scale && FnvMemory::Size(allocation));
        assert(receiver.m_pkPositionKeys == position && FnvMemory::Size(position));
        assert(receiver.m_pkPositionKeys[2].m_fTime == 3.25f);
        assert(data->m_pkRotationKeys[1].m_fTime == 4.25f);
    }
    assert(!FnvMemory::Size(allocation));
    receiver.SetPositionKeyStorage(nullptr, 0, Key::NOINTERP);
    delete[] position;
    data->m_pkRotationKeys = nullptr;
    Assign(track, nullptr);
    assert(destroyed == 4);
}
}

#include "morph_controller_smoke.inl"

int main()
{
    assert(FnvMemory::Initialize());
    const auto before = NiRefObject::ms_lObjectCount;
    CheckKeyStreams();
    CheckColorDataStreams();
    CheckPointDataStreams();
    CheckLegacyTracks();
    {
        const auto saved = FnvKeys::registry;
        FnvKeys::registry = {};
        assert(NiBoolKey_RegisterLoader() == 1);
        assert(Object_ComputeValue_00a2ce20() == 1);
        assert(Object_ComputeValue_00a2ce20() == 0);
        assert(FnvKeys::registry.registered[35] && FnvKeys::registry.sizes[35] == sizeof(TrackBoolKey));
        CheckStepBool();
        CheckBoolDataStreams();
        FnvKeys::registry = saved;
    }
    CheckNoInterp();
    CheckOwnership();
    CheckStorage();
    CheckAccumulation();
    CheckReferenceRotation();
    CheckInsertIndex();
    CheckSamples();
    CheckPayloadSamples();
    CheckLoadedControls();
    CheckSplineBasis();
    CheckSplineValues();
    CheckSplineObjects();
    CheckSplineTransforms();
    CheckSplineTransformStreams();
    CheckTransformLifecycle();
    CheckTransformController();
    CheckTreadBlend();
    CheckTreadUpdate();
    std::puts("Win32 tread: factory, clone, phase, target filtering, pose and scale preservation passed");
    CheckTargetRemoval();
    std::puts("Win32 target removal: controller chain, nested nodes, first match, borrowed links and slot reuse passed");
    CheckMultiTargetController();
    std::puts("Win32 multi-target: factory, indexed poses, zero and four-target streams and clone remapping passed");
    CheckMorphController();
    CheckSplineFloats();
    CheckSplinePoints();
    CheckSplineColors();
    std::puts("Win32 cubic B-splines: basis cache, sampling, factories, cloning, streams and release passed");
    CheckFillRotations();
    CheckSimpleInsertions(Key::LINKEY, NiTrackSampling::InsertLinearPosition, NiTrackSampling::InsertLinearRotation);
    CheckSimpleInsertions(Key::STEPKEY, NiTrackSampling::InsertStepPosition, NiTrackSampling::InsertStepRotation);
    CheckPositionTangents();
    CheckSequences();
    CheckCurveEquality();
    CheckRecordCopies();
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 transform keys: five NOINTERP registrations, four curve comparisons, lifetime, Slerp/Squad, RGBA, rotation, sampling, insertion, curves, Euler, 11 stream modes, versioned NiBoolData and STEP sampling/insertion passed");
}
