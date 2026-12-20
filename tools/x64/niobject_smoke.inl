// Exercise the compiled object libraries with the same stream and heap as the menu check.
#include "NiLODData.h"
#include "NiRangeLODData.h"
#include "NiLODNode.h"
#include "NiScreenLODData.h"
#include "NiSortAdjustNode.h"
#include "fnv_native_nistream.h"
#include "NiRTTI.h"
#include "NiSceneTypes.h"
#include "NiRenderer.h"
#include "NiPointLight.h"
#include "NiAmbientLight.h"
#include "NiDirectionalLight.h"
#include "NiSwitchNode.h"
#include <fnv_native_stream_bytes.h>
#include "NiTriBasedGeom.h"
#include "NiDefaultBound.h"
#include "NiViewerStrings.h"
#include "NiUpdateData.h"
// The menu test already supplies its own outer Menu. Exercise the actual
// Caravan methods on the two pointer windows they use, without constructing
// an unrelated menu hierarchy or loading UI assets.
struct CaravanMenu {
    unsigned char prefix[0x198];
    NiAVObject* tracks[6][7];
    unsigned char between[0xe6c - 0x240];
    NiAVObject* markers[2];
    void SelectWholeTrack(int);
    void DeselectWholeTrack(int);
    void DeselectTrackCard();
};
static_assert(offsetof(CaravanMenu, tracks) == 0x198, "Win32 Caravan rows");
static_assert(offsetof(CaravanMenu, markers) == 0xe6c, "Win32 Caravan markers");
#include "caravan_track_bodies.inl"
#include "queued_children.inl"
#include "NiBillboardNode.h"
#include "NiSourceCubeMap.h"
#include "NiSkinBoneData.h"
#include "NiGeometryRTTI.h"
#include "NiTriShapeData.h"
#include "NiTriStripsData.h"
#include "NiGeometryPrecache.h"
#include "NiGeometryTransform.h"
#include "NiGeometryStream.h"
#include "NiGeometryWorld.h"
#include "BSDismemberSkinInstance.h"
#include "NiSkinData.h"
#include "NiSkinPartition.h"
#include "FnvLimbBones.h"
#include "NiMessageCallback.h"
#include "NiObjectGroup.h"
#include "NiFixedString.h"
#include "NiTPrimitiveArray.h"
#include "NiBound.h"
#include "NiPlane.h"
#include "NiPoint3Sqrt.h"
#include "NiProcessorSpecificCode.h"
#include <cmath>
#include "NiAlphaProperty.h"
#include "NiPropertyState.h"
#include "NiVertexColorProperty.h"
#include "NiSpecularProperty.h"
#include "NiZBufferProperty.h"
#include "RecursiveSpinLock.h"
#include "NiTexturingProperty.h"
#include "NiExtraData.h"
#include "fnv_native_extradata.h"
#include <fnv_native_billboard_flags.h>
#include "nirefobject_queue.h"
#include <climits>
#include <limits>
#include <atomic>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include "ni_controller_smoke.inl"
#include "ni_node_update_smoke.inl"
#include "ni_temp_node_smoke.inl"
#include "ni_culling_smoke.inl"
#include "ni_ordered_stream_smoke.inl"
#include "ni_fade_viewer_smoke.inl"
#include "ni_matrix_smoke.inl"

void NiGlobalStringTable_FreeUnusedStrings();
void NiTexturingProperty__SDMShutdown();
char* __fastcall NiPlane_GetViewerString(const NiPlane*, void*, const char*);

namespace {
static_assert(sizeof(NiRefObject) == 8 && offsetof(NiRefObject, m_uiRefCount) == 4);
static_assert(offsetof(ScrapHeapTaskQueue, lock) == 4);
static_assert(sizeof(NiObject) == 8 && sizeof(NiLODData) == 8);
static_assert(std::is_abstract_v<NiLODData>);
static_assert(offsetof(NiStream, m_kGroups) == 0xc8 && offsetof(NiStream, m_pkIstr) == 0x24c);

struct ConstructionFailure final : NiMemObject
{
    explicit ConstructionFailure(void*& block) { block = this; throw 1; }
};

void checkMemory()
{
    auto* early = _NiMalloc_00aa1070(0);
    assert(early && FnvMemory::Size(early) >= 1);
    assert(FnvMemory::Initialize());
    _NiFree_00aa10f0(early);
    assert(!FnvMemory::Size(early));
    _NiFree_00aa10f0(nullptr);
    assert(!_NiMalloc_00aa1070(UINT_MAX));

    // Cover the failure path of new-expressions in the font and shader callers.
    void* failed = nullptr;
    try {
        new ConstructionFailure(failed);
        std::abort();
    } catch (int) {
        assert(failed && !FnvMemory::Size(failed));
    }
    auto* array = NiMemObject::operator new[](49);
    assert(FnvMemory::Size(array) >= 49);
    NiMemObject::operator delete[](array, 49);
    assert(!FnvMemory::Size(array));
}

void checkViewerText(const void* text, const char* expected)
{
    assert(text && FnvMemory::Size(text) > std::strlen(expected));
    assert(!std::strcmp(static_cast<const char*>(text), expected));
    _NiFree_00aa10f0(const_cast<void*>(text));
    assert(!FnvMemory::Size(text));
}

void checkPointMath()
{
    assert(NiPoint3::ZERO.x == 0 && NiPoint3::ZERO.y == 0 && NiPoint3::ZERO.z == 0);
    // These triples are copied verbatim to camera, renderer and particle data.
    // In particular all six unused coordinates must be positive zero.
    static_assert(sizeof(NiPoint3) == 3 * sizeof(float), "PC NiPoint3 layout");
    const NiPoint3* const axes[] = {&NiPoint3::UNIT_X, &NiPoint3::UNIT_Y, &NiPoint3::UNIT_Z};
    for (unsigned int axis = 0; axis < 3; ++axis)
    {
        float expected[3] = {};
        expected[axis] = 1.0f;
        assert(!std::memcmp(axes[axis], expected, sizeof(expected)));
        const NiPoint3 cross = axes[(axis + 1) % 3]->CrossProduct(*axes[(axis + 2) % 3]);
        assert(!std::memcmp(&cross, expected, sizeof(expected)));
    }
    const float ones[3] = {1, 1, 1};
    assert(!std::memcmp(&NiPoint3::UNIT_ALL, ones, sizeof(ones)));
    // Both Win32 receivers reach 00439090 (exact comparison, no epsilon).
    NiPoint3 testPoint(0, 0, 0);
    const NiPoint3& readOnly = testPoint;
    const NiPoint3 minusZero(-0.f, 0.f, -0.f);
    assert(!(testPoint != minusZero) && !(readOnly != minusZero));
    for (auto axis : axes)
        assert(testPoint != *axis && readOnly != *axis);
    testPoint.y = (std::numeric_limits<float>::min)();
    assert(testPoint != minusZero && readOnly != minusZero);
    testPoint.y = std::numeric_limits<float>::quiet_NaN();
    assert(testPoint != testPoint && readOnly != testPoint);

    const auto scaled = NiPoint3::UNIT_X.ApplyScaled(-2.5f);
    const float negativeX[3] = {-2.5f, -0.0f, -0.0f};
    assert(!std::memcmp(&scaled, negativeX, sizeof(scaled)));
    NiPlane plane;
    assert(plane.m_kNormal == 0 && plane.y == 0 && plane.z == 0 && plane.m_fConstant == 0);
    NiPoint3 point;
    point.x = plane.m_kNormal = -1.5f;
    point.y = plane.y = 2.f;
    point.z = plane.z = 3.f;
    plane.m_fConstant = 7.25f;
    checkViewerText(point.GetViewerString_00a59af0("xyz"), "xyz = (-1.5,2,3)");
    // 00457990 measures only; 00457910 returns that length and normalizes.
    const NiPoint3 original(3, -4, 0);
    assert(original.ComputeMagnitude() == 5);
    NiPoint3 mutableVector = original;
    mutableVector.z = 12;
    const NiPoint3 unchanged = mutableVector;
    assert(mutableVector.ComputeMagnitude() == 13);
    assert(!std::memcmp(&mutableVector, &unchanged, sizeof(unchanged)));
    assert(NiPoint3::ZERO.ComputeMagnitude() == 0);
    NiPoint3 withLength = original;
    assert(withLength.UnitizeGetLength() == 5);
    assert(withLength.x == 0.6f && withLength.y == -0.8f && withLength.z == 0);
    NiPoint3 withoutLength = original;
    withoutLength.Unitize_004a0c10();
    assert(!std::memcmp(&withoutLength, &withLength, sizeof(NiPoint3)));
    const float cutoff = 1.0e-6f;
    for (float x : {0.0f, std::nextafter(cutoff, 0.0f), cutoff, std::nextafter(cutoff, 1.0f)})
    {
        NiPoint3 axis(x, 0, 0);
        const float length = axis.UnitizeGetLength();
        assert(length == (x > cutoff ? x : 0.0f));
        assert(axis.x == (x > cutoff ? x * (1.0f / x) : 0.0f) && !axis.y && !axis.z);
    }
    std::puts("Win32 point normalization: magnitude, mutation, zero and adjacent cutoff values passed");
    checkViewerText(NiPlane_GetViewerString(&plane, nullptr, "plane"), "(-1.5,2,3), 7.25");
    // 004b3800 preserves area; 0053d1a0 normalizes the same oriented axis.
    NiPoint3 a, b;
    a.x = 3; a.y = a.z = 0;
    b.y = 4; b.x = b.z = 0;
    const auto raw = a.Cross(b);
    const auto unit = a.CrossProduct(b);
    assert(raw.x == 0 && raw.y == 0 && raw.z == 12);
    assert(unit.x == 0 && unit.y == 0 && unit.z == 1);
    assert(b.Cross(a).z == -12 && b.CrossProduct(a).z == -1);
    assert(a.Cross(a).z == 0 && a.CrossProduct(a).z == 0);
    a.x = 1; b.y = 1e-6f;
    assert(a.Cross(b).z == b.y && a.CrossProduct(b).z == 0);
    b.y *= 2;
    assert(a.CrossProduct(b).z == 1);
    // These two large products round to the same single-precision value.
    // Rounding after their difference instead preserves a unit component.
    a.x = 4097; a.y = 4096; b.x = 4098; b.y = 4097;
    assert(a.Cross(b).z == 1 && a.CrossProduct(b).z == 1);

    assert(!NiPoint3_ms_pSqrtTable);
    for (int cycle = 0; cycle < 3; ++cycle) {
        NiPoint3::InitializePoint3();
        auto* table = NiPoint3_ms_pSqrtTable;
        assert(table && FnvMemory::Size(table) >= 0x400);
        NiPoint3::InitializePoint3();
        assert(NiPoint3_ms_pSqrtTable == table);
        for (unsigned i = 0; i < 256; ++i) {
            const double interval = 1.0 + (i % 128) / 128.0;
            const float root = static_cast<float>(std::sqrt(i < 128 ? interval : 2 * interval));
            unsigned bits;
            std::memcpy(&bits, &root, sizeof(bits));
            assert(table[i] == (bits & 0x7fffff));
        }
        assert(NiPoint3Sqrt::Length(0, 0, 0) == 0);
        assert(NiPoint3Sqrt::InverseLength(0, 0, 0) == 0);
        assert(NiPoint3Sqrt::Length(3, -4, 0) == 5);
        assert(NiPoint3Sqrt::Length(0.25f, 0, 0.25f) == std::sqrt(0.125f));
        assert(NiPoint3Sqrt::InverseLength(0, 0.25f, 0) == 4);
        NiPoint3::ShutdownPoint3();
        assert(!NiPoint3_ms_pSqrtTable && !FnvMemory::Size(table));
    }
}

void checkSceneTypeIdentity()
{
    // 00653290/006532c0: one virtual query, then walk the descriptor chain.
    struct Query final : NiObject
    {
        mutable unsigned calls = 0;
        const NiRTTI* type = nullptr;
        const NiRTTI* GetRTTI() const override { ++calls; return type; }
    } query;
    NiObject* object = &query;
    auto expect = [&](const NiRTTI* wanted, bool match) {
        query.calls = 0;
        assert(object->IsKindOfType(wanted) == match && query.calls == 1);
        assert(object->DynamicCast(wanted) == (match ? object : nullptr) && query.calls == 2);
    };
    const NiRTTI sameText("NiPointLight", &NiSceneTypes::Light);
    expect(nullptr, false);
    expect(&NiObject::ms_RTTI, false);
    query.type = &NiTexturingProperty::ms_RTTI;
    assert(!std::strcmp(query.type->m_pcName, "NiTexturingProperty"));
    expect(&NiTexturingProperty::ms_RTTI, true);
    expect(&NiProperty::ms_RTTI, true);
    expect(&FnvStartup::NiObjectNETRTTI, true);
    expect(&NiObject::ms_RTTI, true);
    expect(&FnvStartup::NiAVObjectRTTI, false);
    query.type = &NiSceneTypes::PointLight;
    expect(&sameText, false);
    expect(nullptr, false);
    expect(&NiSceneTypes::PointLight, true);
    expect(&NiSceneTypes::AmbientLight, false);
    expect(&NiSceneTypes::Light, true);
    expect(&NiSceneTypes::DynamicEffect, true);
    expect(&FnvStartup::NiAVObjectRTTI, true);
    expect(&FnvStartup::NiObjectNETRTTI, true);
    expect(&NiObject::ms_RTTI, true);
    expect(&NiNode::ms_kRTTI, false);
    query.type = &NiSceneTypes::AmbientLight;
    expect(&NiSceneTypes::Light, true);
    expect(&NiSceneTypes::PointLight, false);
    expect(&NiSceneTypes::DirectionalLight, false);
    query.type = &NiSceneTypes::DirectionalLight;
    expect(&NiSceneTypes::DirectionalLight, true);
    expect(&NiSceneTypes::Light, true);
    expect(&NiSceneTypes::DynamicEffect, true);
    expect(&NiSceneTypes::PointLight, false);
    expect(&NiSceneTypes::AmbientLight, false);
    assert(std::strcmp(NiSceneTypes::DirectionalLight.m_pcName, "NiDirectionalLight") == 0);
    query.type = &NiSceneTypes::SpotLight;
    assert(object->GetRTTI() != &NiSceneTypes::PointLight);
    expect(&NiSceneTypes::SpotLight, true);
    expect(&NiSceneTypes::PointLight, true);
    expect(&NiSceneTypes::Light, true);
    expect(&NiSceneTypes::DirectionalLight, false);
    query.type = &NiSceneTypes::PointLight;
    expect(&NiSceneTypes::SpotLight, false);
    query.type = &NiBillboardNode::ms_kRTTI;
    expect(&NiNode::ms_kRTTI, true);
    expect(&NiSceneTypes::SwitchNode, false);
    query.type = &NiSceneTypes::SwitchNode;
    expect(&NiNode::ms_kRTTI, true);
    expect(&NiBillboardNode::ms_kRTTI, false);
    query.type = &NiSourceCubeMap::ms_RTTI;
    expect(&NiSourceTexture::ms_RTTI, true);
    expect(&NiTexture::ms_RTTI, true);
    expect(&FnvStartup::NiObjectNETRTTI, true);
    expect(&FnvStartup::NiAVObjectRTTI, false);
    query.type = &NiTexture::ms_RTTI;
    expect(&NiSourceTexture::ms_RTTI, false);
    query.type = &DAT_011f36ac;
    expect(&NiObject::ms_RTTI, true);
    expect(&FnvStartup::NiObjectNETRTTI, false);

    // Real data descriptors, queried through the same dynamic lookup as the renderer.
    assert(!std::strcmp(NiTriShapeData::ms_kRTTI.m_pcName, "NiTriShapeData"));
    assert(!std::strcmp(NiTriStripsData::ms_kRTTI.m_pcName, "NiTriStripsData"));
    assert(!std::strcmp(NiTriBasedGeomData::ms_kRTTI.m_pcName, "NiTriBasedGeomData"));
    assert(!std::strcmp(NiGeometryData::ms_kRTTI.m_pcName, "NiGeometryData"));
    for (const auto* type : {&NiTriShapeData::ms_kRTTI, &NiTriStripsData::ms_kRTTI})
    {
        query.type = type;
        expect(&NiTriShapeData::ms_kRTTI, type == &NiTriShapeData::ms_kRTTI);
        expect(&NiTriStripsData::ms_kRTTI, type == &NiTriStripsData::ms_kRTTI);
        expect(&NiTriBasedGeomData::ms_kRTTI, true);
        expect(&NiGeometryData::ms_kRTTI, true);
        expect(&NiObject::ms_RTTI, true);
        expect(&NiGeometryTypes::NiGeometry, false);
        expect(&NiGeometryTypes::NiTriShape, false);
        expect(&NiGeometryTypes::NiTriStrips, false);
    }
    query.type = &NiGeometryTypes::NiTriShape;
    expect(&NiTriShapeData::ms_kRTTI, false);
    ApplyPacketUpdate(nullptr, nullptr, nullptr);
    std::puts("Win32 mesh RTTI: geometry and data descriptors, both parent chains and null precache passed");

    NiNode node(0);
    NiObject* base = &node;
    assert(base->GetRTTI() == &NiNode::ms_kRTTI);
    assert(base->DynamicCast(&FnvStartup::NiObjectNETRTTI) == base);
    assert(!base->DynamicCast(&NiSceneTypes::Light));
    assert(!base->m_uiRefCount && !object->m_uiRefCount);
}

void checkSkinBones()
{
    assert(EqualSkinBones(nullptr, nullptr, 0));
    NiAVObject identity;
    SkinBoneData a[2]{}, b[2]{};
    for (auto* bones : {a, b})
        for (int i = 0; i < 2; ++i)
            bones[i].m_kSkinToBoneTransform.value = identity.m_kLocal;
    assert(EqualSkinBones(a, b, 2));
    SkinBoneVertData aw[2]{{1, 0.25f}, {42, 0.75f}};
    SkinBoneVertData bw[2]{{1, 0.25f}, {42, 0.75f}};
    reinterpret_cast<unsigned char*>(&bw[1])[2] = 0x5a; // ignored padding
    a[1].m_pkVertexWeights = aw;
    b[1].m_pkVertexWeights = bw;
    a[1].m_usVertexWeightCount = 2;
    assert(!EqualSkinBones(a, b, 2));
    b[1].m_usVertexWeightCount = 2;
    auto& bound = b[1].m_kBound;
    bound.y = -0.0f;
    assert(EqualSkinBones(a, b, 2));
    auto& transform = b[1].m_kSkinToBoneTransform.value;
    for (auto* value : {&bound.m_kCenter, &bound.y, &bound.z, &bound.m_fRadius,
                        &transform.m_Rotate.m_pEntry[1][2], &transform.m_Translate.z,
                        &transform.m_fScale, &bw[1].m_fWeight}) {
        const float saved = *value;
        *value += 3.0f;
        assert(EqualSkinBones(a, b, 1) && !EqualSkinBones(a, b, 2));
        *value = saved;
    }
    bw[1].m_usBoneIndex = 43;
    assert(!EqualSkinBones(a, b, 2));
    bw[1].m_usBoneIndex = 42;
    assert(EqualSkinBones(a, b, 2));
    aw[1].m_fWeight = std::numeric_limits<float>::quiet_NaN();
    assert(!EqualSkinBones(a, a, 2));

    SkinBoneData storage[3]{};
    for (unsigned i : {0u, 2u})
    {
        auto& bone = storage[i];
        bone.m_usVertexWeightCount = static_cast<unsigned short>(i + 1);
        bone.m_pkVertexWeights = static_cast<SkinBoneVertData*>(
            g_memoryManager.Allocate(sizeof(SkinBoneVertData) * (i + 1)));
        assert(bone.m_pkVertexWeights);
        bone.m_kBound.m_fRadius = 2.5f;
    }
    FreeSkinVertexWeights(nullptr, 3);
    FreeSkinVertexWeights(storage, 2);
    assert(!storage[0].m_pkVertexWeights && !storage[1].m_pkVertexWeights && storage[2].m_pkVertexWeights);
    FreeSkinVertexWeights(storage, 3);
    FreeSkinVertexWeights(storage, 3);
    assert(!storage[2].m_pkVertexWeights && storage[2].m_usVertexWeightCount == 3);
    assert(storage[0].m_usVertexWeightCount == 1 && storage[0].m_kBound.m_fRadius == 2.5f);
}

void checkLocalTranslationAndScale()
{
    BSFadeNode node;
    NiAVObject& object = node;
    object.m_kLocal.m_Rotate.m_pEntry[2][2] = -2.0f;
    object.m_kLocal.m_fScale = 0.125f;
    object.m_kWorld.m_Translate.z = 31.0f;
    const auto flags = object.m_uFlags;
    const auto world = object.m_kWorld;
    auto expected = object.m_kLocal;
    auto check = [&] {
        assert(!std::memcmp(&object.m_kLocal, &expected, sizeof(expected)));
        assert(!std::memcmp(&object.m_kWorld, &world, sizeof(world)));
        assert(object.m_uFlags == flags);
    };

    NiPoint3 position;
    position.x = -0.0f;
    position.y = 2.5f;
    position.z = -11.25f;
    expected.m_Translate = position;
    object.NiAVObject_SetTranslate(position);
    check();
    position.x = 14.0f;
    position.y = -7.5f;
    position.z = 0.0f;
    expected.m_Translate = position;
    object.NiAVObject_SetTranslate(&position);
    check();
    object.NiAVObject_SetTranslate(&object.m_kLocal.m_Translate);
    check();

    object.m_kLocal.m_fScale = expected.m_fScale = -3.5f;
    assert(object.GetLocalScale() == -3.5f);
    check();

    // Use exact float bits so the sign of zero and the quiet NaN payload
    // are checked along with every unrelated byte of both transforms.
    const unsigned samples[] = {
        0u, 0x80000000u, 0x3fa00000u, 0xc0200000u, 0xff800000u,
        0x7f800000u, 0xffc12345u, 0x7fc12345u
    };
    for (unsigned bits : samples)
    {
        float input;
        std::memcpy(&input, &bits, sizeof(input));
        const unsigned magnitude = bits & 0x7fffffffu;
        std::memcpy(&expected.m_fScale, &magnitude, sizeof(magnitude));
        object.NiAVObject_SetScale(input);
        const float output = object.GetLocalScale();
        assert(!std::memcmp(&output, &magnitude, sizeof(output)));
        check();
    }
}

void checkNodeOverrides()
{
    const auto live = NiRefObject::ms_lObjectCount;
    {
        BSFadeNode left, right;
        const NiObject* object = &left;
        right.fCurrentFade = 0.75f;
        right.iFrameCounter = 73;
        assert(object->IsEqual(&right)); // No fade-specific tests at 00b4df20.
        right.m_kLocal.m_Translate.x = 2.0f;
        assert(!object->IsEqual(&right));
    }
    {
        BSOrderedNode left(0), right(0);
        const NiObject* object = &left;
        left.staticBound = right.staticBound = false;
        left.bound = {};
        right.bound = {};
        right.bound.m_fRadius = 8.0f;
        assert(object->IsEqual(&right)); // Inactive bounds are ignored.
        right.staticBound = true;
        assert(!object->IsEqual(&right) && !right.IsEqual(&left));
        left.staticBound = true;
        assert(!object->IsEqual(&right));
        right.bound.m_fRadius = -0.0f;
        assert(object->IsEqual(&right));
        for (auto* field : {&right.bound.m_kCenter, &right.bound.y, &right.bound.z, &right.bound.m_fRadius}) {
            *field = 3.0f;
            assert(!object->IsEqual(&right));
            *field = 0.0f;
        }
        right.m_uFlags ^= NiAVObject::APP_CULLED;
        assert(!object->IsEqual(&right));
    }
    assert(NiRefObject::ms_lObjectCount == live);
}

void checkSceneEquality()
{
    const auto live = NiRefObject::ms_lObjectCount;
    {
        NiAVObject left, right;
        const NiObject* object = &left;
        assert(object->IsEqual(&right) && !object->IsEqual(nullptr));
        right.m_uFlags ^= ~unsigned(NiAVObject::APP_CULLED);
        right.m_kWorld.m_fScale = 7.0f;
        assert(object->IsEqual(&right));
        right.m_uFlags ^= NiAVObject::APP_CULLED;
        assert(!object->IsEqual(&right));
        right.m_uFlags ^= NiAVObject::APP_CULLED;
        right.m_kLocal.m_Translate.x = -0.0f;
        assert(object->IsEqual(&right));
        for (auto& row : right.m_kLocal.m_Rotate.m_pEntry)
            for (float& value : row) {
                const float saved = value;
                value += 2.0f;
                assert(!object->IsEqual(&right));
                value = saved;
            }
        for (auto* value : {&right.m_kLocal.m_Translate.x, &right.m_kLocal.m_Translate.y,
                            &right.m_kLocal.m_Translate.z, &right.m_kLocal.m_fScale}) {
            const float saved = *value;
            *value = 5.0f;
            assert(!object->IsEqual(&right));
            *value = saved;
        }
        left.m_kLocal.m_fScale = std::numeric_limits<float>::quiet_NaN();
        assert(!object->IsEqual(&left));
        left.m_kLocal.m_fScale = 1.0f;
        assert(object->IsEqual(&right));

        struct TrackingAlpha final : NiAlphaProperty
        {
            mutable unsigned calls = 0;
            bool accept = true;
            bool IsEqual(NiObject* rhs) const override
            {
                ++calls;
                return accept && this == rhs;
            }
        };
        auto* first = new TrackingAlpha;
        auto* second = new TrackingAlpha;
        left.AttachProperty(static_cast<NiObject*>(first));
        assert(!object->IsEqual(&right));
        right.AttachProperty(static_cast<NiObject*>(first));
        const auto refs = first->m_uiRefCount;
        assert(object->IsEqual(&right) && first->calls == 1);
        first->accept = false;
        assert(!object->IsEqual(&right) && first->calls == 2 && first->m_uiRefCount == refs);
        first->accept = true;
        left.AttachProperty(static_cast<NiObject*>(second));
        right.AttachProperty(static_cast<NiObject*>(second));
        assert(object->IsEqual(&right) && second->calls == 1);
        NiAVObject reversed;
        reversed.AttachProperty(static_cast<NiObject*>(second));
        reversed.AttachProperty(static_cast<NiObject*>(first));
        assert(!object->IsEqual(&reversed) && second->calls == 2);
        left.m_kPropertyList.m_pkHead->m_element = nullptr;
        assert(!object->IsEqual(&right) && !right.IsEqual(&left));
        right.m_kPropertyList.m_pkHead->m_element = nullptr;
        assert(object->IsEqual(&right));
    }
    {
        NiNode left(4), right(8);
        const NiObject* object = &left;
        assert(object->IsEqual(&right)); // Capacity is not logical size.
        left.ReplaceNthObject(3, new NiNode(0));
        right.ReplaceNthObject(3, new NiNode(0));
        assert(object->IsEqual(&right));
        left.ReplaceNthObject(0, new NiAVObject);
        right.ReplaceNthObject(1, new NiAVObject);
        assert(left.m_kChildren.m_usESize == right.m_kChildren.m_usESize);
        assert(left.NiAVObject::IsEqual(&right) && !object->IsEqual(&right));
        right.ReplaceNthObject(1, nullptr);
        right.ReplaceNthObject(0, new NiAVObject);
        assert(object->IsEqual(&right));
        auto* child = static_cast<NiNode*>(right.m_kChildren.m_pBase[3].m_pObject);
        child->ReplaceNthObject(1, nullptr);
        assert(!object->IsEqual(&right));
        static_cast<NiNode*>(left.m_kChildren.m_pBase[3].m_pObject)->ReplaceNthObject(1, nullptr);
        assert(object->IsEqual(&right));
        child->m_kLocal.m_Translate.z = 1.0f;
        assert(!object->IsEqual(&right));
    }
    assert(NiRefObject::ms_lObjectCount == live);
}

void checkLegacySceneLoadFlags()
{
    const auto live = NiRefObject::ms_lObjectCount;
    {
        NiStream stream;
        auto* root = new NiNode(4);
        auto* branch = new NiNode(1);
        auto* leaf = new NiAVObject;
        auto* other = new NiNode(0);
        auto* notLoaded = new NiNode(0);
        NiNode separateParent(1);
        auto* attached = new NiNode(0);
        separateParent.AddObjectAt(0, attached);
        root->AddObjectAt(3, branch);
        branch->AddObjectAt(0, leaf);
        // Only the link-ID table participates, and only its parentless
        // scene objects start recursion. Only child index 3 is populated.
        stream.InsertObject(notLoaded);
        assert(stream.RegisterSaveObject(new NiObject));
        assert(stream.RegisterSaveObject(attached));
        assert(stream.RegisterSaveObject(root));
        assert(stream.RegisterSaveObject(other));
        assert(stream.RegisterSaveObject(new NiObject));
        stream.m_uiLoad = 0;
        stream.ChangeObject(nullptr);
        root->m_uFlags = 0x55aa0011u;
        branch->m_uFlags = 0x80000010u;
        leaf->m_uFlags = 0x20u;
        attached->m_uFlags = other->m_uFlags = notLoaded->m_uFlags = 0x10u;
        const auto rootRefs = root->m_uiRefCount;
        stream.m_uiNifFileVersion = 0x0401000cu;
        stream.SetSelectiveUpdateFlagsForOldVersions();
        assert(root->m_uFlags == 0x55aa0011u && branch->m_uFlags == 0x80000010u);
        assert(leaf->m_uFlags == 0x20u && other->m_uFlags == 0x10u);
        stream.m_uiNifFileVersion = 0x0401000bu;
        stream.SetSelectiveUpdateFlagsForOldVersions();
        assert(root->m_uFlags == 0x55aa000fu && branch->m_uFlags == 0x8000000eu);
        assert(leaf->m_uFlags == 0x2eu && other->m_uFlags == 0xeu);
        assert(notLoaded->m_uFlags == 0x10u && attached->m_uFlags == 0x10u);
        assert(root->m_uiRefCount == rootRefs && branch->m_pkParent == root);
    }
    assert(NiRefObject::ms_lObjectCount == live);
}

void checkSceneHandles()
{
    // These distinct strings collide in the game's 513-bucket table.
    const auto live = NiRefObject::ms_lObjectCount;
    char* first;
    char* second;
    {
        NiPointer<NiNode> node(new NiNode(0));
        NiObjectNET* object = node.m_pObject;
        NiAVObject* scene = node.m_pObject;
        assert(object->m_uiRefCount == 1);
        object->IncRefCount();
        scene->IncRefCount();
        node->IncRefCount();
        assert(object->m_uiRefCount == 4);
        node->DecRefCount();
        scene->DecRefCount();
        object->DecRefCount();
        assert(object->m_uiRefCount == 1);

        node->SetName(NiFixedString("Key-6"));
        first = NiGlobalStringTable::GetRealBufferStart(object->m_kName.m_kHandle);
        scene->SetName(NiFixedString("Key-6"));
        object->SetName(object->m_kName);
        NiGlobalStringTable_FreeUnusedStrings();
        assert(FnvMemory::Size(first) && !std::strcmp(object->m_kName.m_kHandle, "Key-6"));
        object->SetName(NiFixedString("Key-40"));
        second = NiGlobalStringTable::GetRealBufferStart(object->m_kName.m_kHandle);
        assert(first != second);
        NiGlobalStringTable_FreeUnusedStrings();
        assert(!FnvMemory::Size(first) && FnvMemory::Size(second));
        assert(!std::strcmp(object->m_kName.m_kHandle, "Key-40"));
    }
    NiGlobalStringTable_FreeUnusedStrings();
    assert(!FnvMemory::Size(second) && NiRefObject::ms_lObjectCount == live);
}

void checkViewerStrings()
{
    NiBound sphere;
    sphere.m_kCenter.x = -3.5f;
    sphere.m_kCenter.y = 0.0f;
    sphere.m_kCenter.z = 12.25f;
    sphere.m_fRadius = 31.5f;
    checkViewerText(sphere.GetViewerString_00a7fb20("bound%"),
                    "bound% = (-3.5, 0, 12.25) , 31.5");
    assert(!sphere.GetViewerString_00a7fb20(nullptr));
    checkViewerText(NiGetViewerString("flag", true), "flag = true");
    checkViewerText(NiGetViewerString("flag", false), "flag = false");
    checkViewerText(FormatStringAssignment("letter", 'Z'), "letter = Z");
    checkViewerText(NiGetViewerString_00a7d410("byte", UCHAR_MAX), "byte = 255");
    checkViewerText(NiGetViewerString_00a7d450("short", SHRT_MIN), "short = -32768");
    checkViewerText(NiGetViewerString_00a7d490("word", USHRT_MAX), "word = 65535");
    checkViewerText(NiGetViewerString_00a7d4d0("signed", INT_MIN), "signed = -2147483648");
    checkViewerText(NiGetViewerString_00a7d510("count", UINT_MAX), "count = 4294967295");
    checkViewerText(NiGetViewerString_00a7d550("scale", 1.25f), "scale = 1.25");
    checkViewerText(NiGetViewerString_00a7d5e0("name", nullptr), "name = NULL");
    checkViewerText(NiGetViewerString_00a7d5e0("name", ""), "name = ");
    const std::string value(1024, '%');
    checkViewerText(NiGetViewerString_00a7d5e0("%s", value.c_str()), ("%s = " + value).c_str());

    NiObject object;
    NiViewerStringsArray lines(0, 2);
    object.GetViewerStrings(&lines);
    assert(lines.m_usSize == 3 && lines.m_usESize == 3 && lines.m_usMaxSize == 4);
    char address[64];
    sprintf_s(address, "this = %p", static_cast<void*>(&object));
    checkViewerText(lines.m_pBase[0], "--- NiObject ---");
    checkViewerText(lines.m_pBase[1], address);
    checkViewerText(lines.m_pBase[2], "m_uiRefCount = 0");

    NiViewerStringsArray full(USHRT_MAX, 1);
    full.m_usSize = full.m_usMaxSize;
    auto* dropped = NiViewerStrings_NiGetViewerString_Title("full");
    assert(dropped && FnvMemory::Size(dropped));
    AppendViewerString(full, dropped);
    assert(full.m_usSize == USHRT_MAX && !full.m_usESize && !FnvMemory::Size(dropped));
}

}

// The parent viewers are linked from the Gamebryo archives; the shader
// viewers and pass names below come from the rebuilt shader sources.
#include "lighting30shader_property.h"
#include "NiObjectTypeChecks.h"
// No texture assets are loaded by this test. Keep these unrelated lifetime
// dependencies out of the viewer probe and fail if handed a live texture.
template<> inline NiPointer<BSTextureSet>::NiPointer() : m_pObject(nullptr) {}
template<> inline NiPointer<BSTextureSet>::~NiPointer() { assert(!m_pObject); }
template<> inline NiPointer<BSShaderPPLightingProperty__TangentSpaceData>::NiPointer() : m_pObject(nullptr) {}
template<> inline NiPointer<BSShaderPPLightingProperty__TangentSpaceData>::~NiPointer() { assert(!m_pObject); }
template<> inline NiPointer<BSShaderPPLightingProperty::TextureEffectData>::NiPointer() : m_pObject(nullptr) {}
template<> inline NiPointer<BSShaderPPLightingProperty::TextureEffectData>::~NiPointer() { assert(!m_pObject); }
static const char* BSUtilities_GetTextureName(void* t) { assert(!t); return nullptr; }
BSShaderLightingProperty::BSShaderLightingProperty() : lLightList{}, uiReferenceID(123) {}
NiObject* BSShaderLightingProperty::MakeClone(CloningProcess&) { std::abort(); }
unsigned short BSShaderLightingProperty::GetNumberOfActiveLights() { return 0; }
BSShaderPPLightingProperty::BSShaderPPLightingProperty() : spTextures{}, pbGlossMap(nullptr), TextureClampMode(0) {}
NiObject* BSShaderPPLightingProperty::MakeClone(CloningProcess&) { std::abort(); }
void BSShaderPPLightingProperty::LoadBinary(NiStream&) { std::abort(); }
void BSShaderPPLightingProperty::LinkObject(NiStream&) { std::abort(); }
bool BSShaderPPLightingProperty::RegisterStreamables(NiStream&) { std::abort(); }
void BSShaderPPLightingProperty::SaveBinary(NiStream&) { std::abort(); }
bool BSShaderPPLightingProperty::IsEqual(NiObject*) const { std::abort(); }
void BSShaderPPLightingProperty::PostLinkObject(NiStream&) { std::abort(); }
#include "shader_viewer_bodies.inl"

#include "ni_clone_maps_smoke.inl"
#include "ni_face_node_smoke.inl"
#include "ni_camera_smoke.inl"
#include "ni_collision_object_smoke.inl"
BSShaderProperty::BSShaderProperty() = default;
// Borrowed stack entries in this test are never owned by the shader.
BSShaderProperty::ShaderPassList::PassArray::PassArray(unsigned int capacity, unsigned int growBy)
    : m_pBase(nullptr), m_usMaxSize(0), m_usSize(0), m_usESize(0), m_usGrowBy(static_cast<unsigned short>(growBy))
{
    assert(capacity == 0);
}
BSShaderProperty::ShaderPassList::PassArray::~PassArray() = default;
void BSShaderProperty::ShaderPassList::PassArray::operator delete(void*) noexcept { std::abort(); }
BSShaderProperty::ShaderPassList::ShaderPassList(unsigned int capacity) : m_kRenderPasses(capacity, 3), m_uiCount(0) {}
BSShaderProperty::ShaderPassList::~ShaderPassList() = default;
BSShaderProperty::ShaderPassEntry::ShaderPassEntry(NiGeometry*, unsigned short type, bool first,
                                                  unsigned char, ShadowSceneLight*, ...)
    : m_usShaderPassType(type), m_bIsBest(first) {}

namespace {
void checkShaderFades()
{
    static_assert(offsetof(BSShaderLightingProperty, uiReferenceID) == 0x70);
    static_assert(offsetof(BSShaderPPLightingProperty, spTextures) == 0xac);
    static_assert(offsetof(BSShaderPPLightingProperty, TextureClampMode) == 0xd8);
    static_assert(offsetof(BSShaderPPLightingProperty, fRefractionPower) == 0xe0);
    BSShaderPPLightingProperty pp;
    pp.ulFlags[0] = 0x81;
    pp.ulFlags[1] = 0;
    pp.fCameraDistance = 12.0f;
    assert(pp.GetSpecularLODFade() == 1 && pp.GetEnvMapLODFade() == 1);
    DAT_011f9454 = 10; DAT_011f9458 = 14;
    DAT_011f945c = 9; DAT_011f9460 = 13;
    DAT_011f9464 = 11; DAT_011f9468 = 15;
    assert(pp.GetSpecularLODFade() == 0.5f && pp.GetEnvMapLODFade() == 0.25f);
    pp.ulFlags[0] |= 0x20000;
    assert(pp.GetEnvMapLODFade() == 0.75f);
    pp.ulFlags[1] = 0x800000;
    assert(pp.GetSpecularLODFade() == 1 && pp.GetEnvMapLODFade() == 1);
    pp.ulFlags[1] = 0;
    pp.fCameraDistance = 10;
    assert(pp.GetSpecularLODFade() == 1 && pp.GetEnvMapLODFade() == 1);
    pp.fCameraDistance = 15;
    assert(pp.GetSpecularLODFade() == 0 && pp.GetEnvMapLODFade() == 0);
    assert(!pp.GetClampNI());
    pp.TextureClampMode = 3;
    assert(pp.GetClampNI() == 3);

    struct FixedFade final : Lighting30ShaderProperty {
        float GetSpecularLODFade() override { return 1.0f; }
        float GetEnvMapLODFade() override { return 1.0f; }
    } fixed;
    fixed.ulFlags[0] = 0x81;
    fixed.ulFlags[1] = 0;
    fixed.fCameraDistance = 15;
    fixed.fAlpha = fixed.fFadeAlpha = fixed.fEnvmapScale = 1;
    fixed.fDepthBias = 0;
    fixed.iShader = fixed.iLastRenderPassState = 0;
    fixed.pRenderPassList = nullptr;
    assert(NiObject_IsExactKindOf(&Lighting30ShaderProperty::ms_RTTI, &fixed));
    assert(!NiObject_IsExactKindOf(&BSShaderPPLightingProperty::ms_RTTI, &fixed));
    assert(NiObject_IsExactKindOf(&BSShaderPPLightingProperty::ms_RTTI, &pp));
    assert(Lighting30ShaderProperty::ms_RTTI.m_pkBaseRTTI == &BSShaderPPLightingProperty::ms_RTTI);
    NiViewerStringsArray lines(0, 2);
    static_cast<NiObject*>(&fixed)->GetViewerStrings(&lines);
    assert(lines.m_usSize >= 7);
    const unsigned n = lines.m_usSize - 1;
    assert(!std::strcmp(lines.m_pBase[n], "--- Lighting30ShaderProperty ---"));
    assert(!std::strcmp(lines.m_pBase[n - 6], "--- BSShaderPPLightingProperty ---"));
    assert(!std::strcmp(lines.m_pBase[n - 3], "clamp = true"));
    assert(!std::strcmp(lines.m_pBase[n - 2], "specular lod = 1"));
    assert(!std::strcmp(lines.m_pBase[n - 1], "envmap lod = 1"));
    for (unsigned i = 0; i < lines.m_usSize; ++i) _NiFree_00aa10f0(const_cast<char*>(lines.m_pBase[i]));
    std::puts("Win32 shader fades, Lighting30 descriptor and parent-first viewer passed");
}

void checkShaderViewer()
{
    static_assert(sizeof(BSShaderProperty) == 0x60 && offsetof(BSShaderProperty, ulFlags) == 0x20);
    static_assert(offsetof(BSShaderProperty, pRenderPassList) == 0x3c && offsetof(BSShaderProperty, iShader) == 0x58);
    BSShaderProperty shader;
    NiObject* object = &shader;
    const NiRTTI* type = object->GetRTTI();
    assert(type == &BSShaderProperty::ms_RTTI && type->m_pkBaseRTTI == &NiShadeProperty::ms_RTTI);
    assert(type->m_pkBaseRTTI->m_pkBaseRTTI == &NiProperty::ms_RTTI);
    shader.ulFlags[0] = 0;
    shader.ulFlags[1] = 0;
    shader.fAlpha = shader.fFadeAlpha = 1.0f;
    shader.fDepthBias = 0.0f;
    shader.iShader = -1;
    shader.iLastRenderPassState = 5;
    shader.pRenderPassList = nullptr;
    static_assert(offsetof(NiObjectNET, m_kName) == 8 && offsetof(NiShadeProperty, m_uFlags) == 0x18);
    auto check = [object](const char* name, const char* smooth, std::initializer_list<const char*> expected) {
        NiViewerStringsArray lines(0, 2);
        object->GetViewerStrings(&lines);
        assert(lines.m_usSize == expected.size() + 8 && lines.m_usESize == lines.m_usSize);
        char address[64];
        sprintf_s(address, "this = %p", static_cast<void*>(object));
        checkViewerText(lines.m_pBase[0], "--- NiObject ---");
        checkViewerText(lines.m_pBase[1], address);
        checkViewerText(lines.m_pBase[2], "m_uiRefCount = 0");
        checkViewerText(lines.m_pBase[3], "--- NiObjectNET ---");
        checkViewerText(lines.m_pBase[4], name);
        checkViewerText(lines.m_pBase[5], "--- NiProperty ---");
        checkViewerText(lines.m_pBase[6], "--- NiShadeProperty ---");
        checkViewerText(lines.m_pBase[7], smooth);
        unsigned i = 8;
        for (const char* text : expected) checkViewerText(lines.m_pBase[i++], text);
    };
    shader.m_uFlags = 0xfffe;
    check("m_kName = NULL", "m_bSmooth = false", {"--- BSShaderProperty ---", "Shader Index = -1",
           "iLastRenderPassState = 5", "--- pRenderPassList not found ---"});

    shader.ulFlags[0] = (1u << 31) | 0x80;
    shader.ulFlags[1] = 1u | (1u << 23) | (1u << 24);
    shader.fAlpha = 0.5f;
    shader.fFadeAlpha = 0.25f;
    shader.fDepthBias = 1.25f;
    shader.fEnvmapScale = 1.5f;
    using Entry = BSShaderProperty::ShaderPassEntry;
    Entry tile(nullptr, 757, true, 0, nullptr), last(nullptr, 758, false, 0, nullptr),
          past(nullptr, 759, false, 0, nullptr);
    Entry* entries[] = {&tile, nullptr, &last, &past};
    BSShaderProperty::ShaderPassList passes(0);
    passes.m_kRenderPasses.m_pBase = entries;
    passes.m_uiCount = 4;
    shader.pRenderPassList = &passes;
    shader.m_uFlags |= 1;
    shader.m_kName.m_kHandle = NiGlobalStringTable::AddString("viewer%test");
    check("m_kName = viewer%test", "m_bSmooth = true", {"--- BSShaderProperty ---", "environment mapping = true",
           "zbuffer test = true", "zbuffer write = true", "stinger prop = true", "fAlpha = 0.5",
           "fFadeAlpha = 0.25", "fDepthBias = 1.25", "Envmap Scale = 1.5", "Shader Index = -1",
           "iLastRenderPassState = 5", "number of passes = 4", " Fpass = BSSM_TILE", "  pass = ???"});
    std::puts("Win32 shader viewer: parent, flags, fields, pass bounds and ownership passed");
}
}

namespace {
struct LifetimeProbe final : NiRefObject
{
    unsigned& releases;
    unsigned& destroyed;
    LifetimeProbe(unsigned& r, unsigned& d) : releases(r), destroyed(d) {}
    void DeleteThis() override { ++releases; NiRefObject::DeleteThis(); }
    ~LifetimeProbe() override { ++destroyed; }
};

void checkReferences()
{
    const auto live = NiRefObject::ms_lObjectCount;
    unsigned releases = 0, destroyed = 0;
    auto* object = new LifetimeProbe(releases, destroyed);
    assert(FnvMemory::Size(object) >= sizeof(*object));
    assert(!object->GetRefCount() && NiRefObject::ms_lObjectCount == live + 1);
    {
        NiPointer<NiRefObject> owner(object);
        {
            auto copy = owner;
            assert(copy->GetRefCount() == 2);
        }
        assert(owner->GetRefCount() == 1 && !releases && !destroyed);
        auto share = [object] {
            for (unsigned i = 0; i < 10000; ++i) {
                NiPointer<NiRefObject> temporary(object);
            }
        };
        std::thread worker(share);
        share();
        worker.join();
        assert(owner->GetRefCount() == 1 && !releases && !destroyed);
    }
    assert(releases == 1 && destroyed == 1 && !FnvMemory::Size(object));
    assert(NiRefObject::ms_lObjectCount == live);
}

struct QueueProbe final : ScrapHeapTaskQueue
{
    void vfn_00() override { std::abort(); }
    void vfn_04() override { std::abort(); }
    void vfn_08() override { std::abort(); }
    void vfn_0c() override { std::abort(); }
    void vfn_10() override { std::abort(); }
    unsigned calls = 0;
    struct Failure {};
    bool Enqueue(void* message) override
    {
        assert(lock == 1 && message == this);
        if (++calls == 3)
            throw Failure{};
        return calls != 2;
    }
};

void checkQueue()
{
    QueueProbe queue;
    assert(queue.QueueCall(&queue) && !queue.lock && queue.calls == 1);
    assert(!queue.QueueCall(&queue) && !queue.lock && queue.calls == 2);
    try {
        queue.QueueCall(&queue);
        std::abort();
    } catch (const QueueProbe::Failure&) {
        assert(!queue.lock && queue.calls == 3);
    }
    assert(queue.QueueCall(&queue) && !queue.lock && queue.calls == 4);
}

class LODProbe final : public NiLODData
{
public:
    unsigned assignments = 0;
    NiObjectGroup* group = nullptr;
    void SetGroup(NiObjectGroup* value) override { group = value; ++assignments; }
    int GetLODLevel(const NiCamera*, NiLODNode*) const override { std::abort(); }
    void UpdateWorldData(NiLODNode*) override { std::abort(); }
    NiLODData* Duplicate() override { std::abort(); }
    int GetLODIndex(int) const override { std::abort(); }
};

struct GroupInput final : NiBinaryStream
{
    unsigned value = 0;
    unsigned available = 4;
    GroupInput()
    {
        m_pfnRead = [](NiBinaryStream* stream, void* dst, unsigned bytes, unsigned* widths, unsigned count) {
            auto& input = *static_cast<GroupInput*>(stream);
            assert(bytes == 4 && count == 1 && widths[0] == 4);
            std::memcpy(dst, &input.value, input.available);
            return input.available;
        };
    }
};

void checkObjectNetEquality()
{
    struct Entry final : NiExtraData {
        int value;
        bool selected;
        Entry(const char* key, int payload, bool include = true)
            : NiExtraData(NiFixedString(key)), value(payload), selected(include) {}
        bool IsGeometryController() override { return selected; }
        bool IsEqual(NiObject* other) const override
        {
            return NiExtraData::IsEqual(other) && value == static_cast<Entry*>(other)->value;
        }
    };
    struct Link final : ControllerFixture<> {
        int id;
        explicit Link(int key) : id(key) {}
        bool IsEqual(NiObject* other) const override
        {
            return other && id == static_cast<Link*>(other)->id;
        }
    };
    const auto live = NiRefObject::ms_lObjectCount;
    {
        NiObjectNET left, right;
        NiAlphaProperty alpha, peer;
        NiObject* object = &left;
        assert(!object->IsEqual(nullptr) && !object->IsEqual(&alpha));
        assert(object->IsEqual(&right) && alpha.NiProperty::IsEqual(&peer));
        left.SetName(NiFixedString("net"));
        peer.SetName(left.m_kName);
        assert(!object->IsEqual(&right) && !alpha.NiProperty::IsEqual(&peer));
        right.SetName(left.m_kName);
        assert(left.AddExtraData(new Entry("ignore", 12, false)));
        assert(object->IsEqual(&right) && right.IsEqual(&left));
        assert(right.AddExtraData(new Entry("first", 7)));
        assert(!object->IsEqual(&right)); // Index zero counts as a selected item.
        auto* first = new Entry("first", 9);
        assert(left.AddExtraData(first));
        assert(!object->IsEqual(&right));
        first->value = 7;
        assert(object->IsEqual(&right));
        assert(left.AddExtraData(new Entry("second", 13)));
        assert(right.AddExtraData(new Entry("second", 13)));
        assert(object->IsEqual(&right));
        std::swap(right.m_ppkExtra[0], right.m_ppkExtra[1]);
        assert(!object->IsEqual(&right));
        std::swap(right.m_ppkExtra[0], right.m_ppkExtra[1]);

        auto install = [](NiObjectNET& owner, int id) {
            auto* head = new Link(id);
            head->IncRefCount();
            owner.m_spControllers = head;
            return head;
        };
        auto* a = install(left, 1);
        assert(!object->IsEqual(&right));
        auto* b = install(right, 1);
        assert(object->IsEqual(&right));
        a->m_spNext = new Link(2);
        assert(!object->IsEqual(&right));
        auto* tail = new Link(1);
        b->m_spNext = tail;
        b->id = 2;
        assert(!object->IsEqual(&right));
        b->id = 1;
        assert(!object->IsEqual(&right));
        tail->id = 2;
        assert(object->IsEqual(&right) && right.IsEqual(&left));
    }
    assert(NiRefObject::ms_lObjectCount == live);
}

void checkAlphaFlags()
{
    NiAlphaProperty alpha;
    assert(alpha.m_uFlags == 0xec && !alpha.m_ucAlphaTestRef);
    assert(alpha.GetRTTI() == &NiAlphaProperty::ms_RTTI);
    assert(alpha.GetRTTI()->m_pkBaseRTTI == &NiProperty::ms_RTTI);
    for (unsigned i = 0; i < 256; ++i) {
        alpha.NiAlphaProperty_SetTestRef(static_cast<unsigned char>(i));
        assert(alpha.m_ucAlphaTestRef == i && alpha.m_uFlags == 0xec);
    }
    alpha.NiAlphaProperty_SetTestRef(0x69);
    for (unsigned word : {0u, 0xffffu, 0xa55au, 0x5aa5u}) {
        for (unsigned mode = 0; mode < 16; ++mode) {
            alpha.m_uFlags = static_cast<unsigned short>(word);
            alpha.NiAlphaProperty_SetSrcBlendMode(mode);
            assert(alpha.m_uFlags == ((word & ~0x1eu) | (mode << 1)));
            alpha.m_uFlags = static_cast<unsigned short>(word);
            alpha.NiAlphaProperty_SetDestBlendMode(mode);
            assert(alpha.m_uFlags == ((word & ~0x1e0u) | (mode << 5)));
            alpha.m_uFlags = static_cast<unsigned short>(word);
            alpha.SetTestMode(static_cast<unsigned short>(mode));
            assert(alpha.m_uFlags == ((word & ~0x1c00u) | (mode << 10)));
            assert(alpha.m_ucAlphaTestRef == 0x69);
        }
        for (bool set : {false, true}) {
            for (unsigned bit = 0; bit < 16; ++bit) {
                const auto mask = static_cast<unsigned short>(1u << bit);
                const unsigned expected = set ? word | mask : word & ~mask;
                alpha.m_uFlags = static_cast<unsigned short>(word);
                alpha.NiAlphaProperty_SetBit(set, mask);
                assert(alpha.m_uFlags == expected);
                alpha.m_uFlags = static_cast<unsigned short>(word);
                switch (mask) {
                case 1: alpha.NiAlphaProperty_SetAlphaBlending(set); break;
                case 0x200: alpha.SetFlag512(set); break;
                case 0x2000: alpha.NiAlphaProperty_SetNoSorter(set); break;
                default: continue;
                }
                assert(alpha.m_uFlags == expected && alpha.m_ucAlphaTestRef == 0x69);
            }
        }
    }
}

void checkPropertyStreams()
{
    static_assert(offsetof(NiStream, m_usNiPropertyFlags) == 0x288);
    static_assert(offsetof(NiStream, m_usNiTimeControllerFlags) == 0x286);
    static_assert(offsetof(NiAlphaProperty, m_uFlags) == 0x18);
    static_assert(offsetof(NiAlphaProperty, m_ucAlphaTestRef) == 0x1a);
    struct Input final : NiBinaryStream
    {
        // Group, empty name, zero extra data links, null controller, flags, test ref.
        unsigned char bytes[26] = {0,0,0,0, 0,0,0,0, 0,0,0,0,
            0xff,0xff,0xff,0xff, 0x5a,0xc3,0xe1};
        unsigned available = sizeof(bytes);
        Input()
        {
            m_pfnRead = [](NiBinaryStream* s, void* dst, unsigned n, unsigned* sizes, unsigned count) {
                auto& input = *static_cast<Input*>(s);
                const unsigned pos = input.GetPosition();
                assert(count == 1 && sizes[0] == n && pos <= input.available);
                if (n > input.available - pos)
                    return 0u;
                std::memcpy(dst, input.bytes + pos, n);
                return n;
            };
        }
    };
    struct Output final : NiBinaryStream
    {
        unsigned char bytes[15]{};
        Output()
        {
            m_pfnWrite = [](NiBinaryStream* s, const void* src, unsigned n, unsigned* sizes, unsigned count) {
                auto& output = *static_cast<Output*>(s);
                const unsigned pos = output.GetPosition();
                assert(count == 1 && sizes[0] == n && pos + n <= sizeof(output.bytes));
                std::memcpy(output.bytes + pos, src, n);
                return n;
            };
        }
    };
    // The parent reader rejects the old linked-list metadata format.
    // Cover its earliest supported format through the last separate modes.
    for (unsigned version : {0x0500000bu, 0x0a000101u, 0x0a000102u,
                             0x0a010071u, 0x0a010072u, 0x14010001u, 0x14010002u}) {
        const bool inherited = version < 0x0a000102;
        const bool separate = version < 0x14010002;
        const unsigned prefixSize = version < 0x0a010072 ? 16 : 12;
        auto checkWord = [&](NiProperty& property, unsigned short& flags, unsigned expected,
                             unsigned extraWords, unsigned mode) {
            Input input;
            std::memset(input.bytes, 0, sizeof(input.bytes));
            if (version >= 0x14010001)
                std::memset(input.bytes, 0xff, 4); // null fixed-string table index
            std::memset(input.bytes + prefixSize - 4, 0xff, 4);
            input.bytes[prefixSize] = 0x57;
            input.bytes[prefixSize + 1] = 0xc3;
            input.available = prefixSize + 2;
            if (extraWords) {
                input.bytes[input.available] = static_cast<unsigned char>(mode);
                input.available += 4 * extraWords; // second vertex word = LIGHTING_E
            }
            NiStream stream;
            stream.m_uiNifFileVersion = version;
            stream.m_pkIstr = &input;
            NiObject* base = &property;
            base->LoadBinary(stream);
            stream.m_pkIstr = nullptr;
            assert(input.GetPosition() == input.available && flags == expected);
            base->LinkObject(stream);
            Output output;
            NiStream save;
            save.m_pkOstr = &output;
            base->SaveBinary(save);
            save.m_pkOstr = nullptr;
            const unsigned char prefix[] = {0xff,0xff,0xff,0xff, 0,0,0,0, 0xff,0xff,0xff,0xff};
            assert(output.GetPosition() == 14 && !std::memcmp(output.bytes, prefix, sizeof(prefix)));
            assert(output.bytes[12] == (expected & 255) && output.bytes[13] == (expected >> 8));
        };
        NiZBufferProperty depth;
        NiVertexColorProperty vertex;
        NiSpecularProperty specular;
        checkWord(depth, depth.m_usFlags, inherited ? 0x001b : separate ? 0xc35b : 0xc357,
                  separate ? 1 : 0, 6);
        checkWord(vertex, vertex.m_uiObjectFlags, inherited ? 0x0027 : separate ? 0xc367 : 0xc357,
                  separate ? 2 : 0, 2);
        checkWord(specular, specular.m_uFlags, inherited ? 1 : 0xc357, 0, 0);
    }
    for (unsigned version : {0x0a000101u, 0x0a000102u}) {
        for (unsigned low : {0x5au, 0x5bu}) {
            // The legacy slot carries several flags, but only bit zero is smooth shading.
            Input input;
            input.bytes[16] = static_cast<unsigned char>(low);
            input.available = 18;
            NiPointer<NiObject> shade(new NiShadeProperty);
            NiStream stream;
            stream.m_pkIstr = &input;
            stream.m_uiNifFileVersion = version;
            shade->LoadBinary(stream);
            stream.m_pkIstr = nullptr;
            assert(input.GetPosition() == 18);
            shade->LinkObject(stream);
            assert(stream.m_uiLinkBlockIndex == 1 && stream.m_uiLinkIndex == 1);
            const unsigned expected = version < 0x0a000102 ? low & 1 : 0xc300 | low;
            assert(static_cast<NiShadeProperty*>(shade.m_pObject)->m_uFlags == expected);
            Output output;
            NiStream save;
            assert(shade->RegisterStreamables(save));
            assert(save.GetLinkIDFromObject(shade.m_pObject) == 0 && !shade->RegisterStreamables(save));
            save.m_pkOstr = &output;
            shade->SaveBinary(save);
            save.m_pkOstr = nullptr;
            const unsigned char prefix[] = {0xff,0xff,0xff,0xff, 0,0,0,0, 0xff,0xff,0xff,0xff};
            assert(output.GetPosition() == 14 && !std::memcmp(output.bytes, prefix, sizeof(prefix)));
            assert(output.bytes[12] == (expected & 255) && output.bytes[13] == (expected >> 8));
        }
        for (unsigned available : {16u, 18u, 19u}) {
            Input input;
            input.available = available;
            NiStream stream;
            stream.m_pkIstr = &input;
            stream.m_uiNifFileVersion = version;
            stream.m_usNiTimeControllerFlags = 0x5678;
            stream.m_usNiPropertyFlags = 0x1357;
            NiAlphaProperty alpha;
            bool truncated = false;
            try {
                alpha.LoadBinary(stream);
            } catch (const std::runtime_error&) {
                truncated = true;
            }
            stream.m_pkIstr = nullptr;
            assert(input.GetPosition() == available && truncated == (available < 19));
            assert(stream.m_usNiTimeControllerFlags == 0x5678);
            const bool inherited = version == 0x0a000101u;
            assert(stream.m_usNiPropertyFlags == (inherited && available >= 18 ? 0xc35a : 0x1357));
            assert(alpha.m_uFlags == (available < 18 ? 0xec : inherited ? 0x035a : 0xc35a));
            assert(alpha.m_ucAlphaTestRef == (truncated ? 0 : 0xe1));
            if (!truncated) {
                Output output;
                NiStream save;
                save.m_pkOstr = &output;
                NiObject* property = &alpha;
                property->SaveBinary(save);
                save.m_pkOstr = nullptr;
                const unsigned char prefix[] = {0xff,0xff,0xff,0xff, 0,0,0,0, 0xff,0xff,0xff,0xff};
                assert(output.GetPosition() == 15 && !std::memcmp(output.bytes, prefix, sizeof(prefix)));
                assert(output.bytes[12] == 0x5a && output.bytes[13] == (inherited ? 0x03 : 0xc3));
                assert(output.bytes[14] == 0xe1);
            }
        }
    }
}

struct RangeIO final : NiBinaryStream
{
    // Three center values, count, then two pairs of near/far planes.
    unsigned words[8] = {0x3f800000, 0xc0000000, 0x40400000, 2, 0, 0x41200000, 0x41200000, 0x41a00000};
    unsigned saved[8]{};
    RangeIO()
    {
        m_pfnRead = [](NiBinaryStream* stream, void* dst, unsigned n, unsigned* sizes, unsigned count) {
            auto& io = *static_cast<RangeIO*>(stream);
            assert(n == 4 && count == 1 && sizes[0] == 4 && io.GetPosition() < sizeof(io.words));
            std::memcpy(dst, &io.words[io.GetPosition() / 4], n);
            return n;
        };
        m_pfnWrite = [](NiBinaryStream* stream, const void* src, unsigned n, unsigned* sizes, unsigned count) {
            auto& io = *static_cast<RangeIO*>(stream);
            assert(n == 4 && count == 1 && sizes[0] == 4 && io.GetPosition() < sizeof(io.saved));
            std::memcpy(&io.saved[io.GetPosition() / 4], src, n);
            return n;
        };
    }
};

// Tests use production light factories and the same clone map operations
// as the game. TestContext forces all entries into one hash bucket.
void checkLightCopies()
{
    const auto live = NiRefObject::ms_lObjectCount;
    assert(!NiRenderer::ms_pRenderer);
    for (int pass = 0; pass != 2; ++pass) {
        TestContext context;
        auto make = [](const char* name, NiObject* (*factory)()) {
            assert(!FnvNif::FindFactory(name));
            assert(NiStream::RegisterObjectLoader(name, factory) == 0);
            auto* fn = FnvNif::FindFactory(name);
            assert(fn == factory);
            NiObject* result = fn();
            NiStream::UnregisterObjectLoader(name);
            assert(result && !FnvNif::FindFactory(name));
            return result;
        };
        NiPointer<NiObject> point(make("NiPointLight", NiPointLight::CreateObject));
        NiPointer<NiObject> directional(make("NiDirectionalLight", NiDirectionalLight::CreateObject));
        NiPointer<NiObject> ambient(make("NiAmbientLight", NiAmbientLight::CreateObject));
        auto* p = static_cast<NiPointLight*>(point.m_pObject);
        auto* d = static_cast<NiDirectionalLight*>(directional.m_pObject);
        auto* a = static_cast<NiAmbientLight*>(ambient.m_pObject);
        assert(p->GetRTTI() == &NiSceneTypes::PointLight && p->effectType == 2);
        assert(d->GetRTTI() == &NiSceneTypes::DirectionalLight && d->effectType == 3);
        assert(a->GetRTTI() == &NiSceneTypes::AmbientLight && a->effectType == 0);
        assert(p->iIndex + 1 == d->iIndex && d->iIndex + 1 == a->iIndex);
        assert(p->m_fAtten0 == 0 && p->m_fAtten1 == 1 && p->m_fAtten2 == 0);
        assert(d->m_kWorldDir.x == 1 && !d->m_kWorldDir.y && !d->m_kWorldDir.z);
        assert(p->m_fDimmer == 1 && p->switchState && p->revID == 1 && !p->pushCount);
        assert(!p->m_pMaterialData && !p->unaffectedNodes.m_pkHead && !p->shadowGenerator.m_pkTail);
        assert(p->m_kAmb.g == 1 && p->m_kDiff.b == 1 && p->m_kSpec.r == 1);
        p->m_kAmb.r = -0.5f;
        p->m_kAmb.b = 0.25f;
        checkViewerText(p->m_kAmb.GetViewerString("test"), "test = (-0.500,1.000,0.250)");
        p->m_fAtten0 = 3; p->m_fAtten1 = 5; p->m_fAtten2 = 7;
        p->m_fDimmer = 0.75f;
        p->m_uFlags = 0x104;
        p->m_kLocal.m_fScale = 7;
        p->m_kWorld.m_fScale = 11;
        p->revID = 17;
        p->pushCount = 23;
        p->switchState = false;
        d->m_kWorldDir.y = -0.5f;

        NiPointer<NiProperty> first(new NiShadeProperty), last(new NiShadeProperty);
        NiPointer<NiProperty> alpha(new NiAlphaProperty), ignored(new NiSpecularProperty);
        AddPropertyLink(*p, *first.m_pObject);
        AddPropertyLink(*p, *alpha.m_pObject);
        AddPropertyLink(*p, *last.m_pObject);
        AddPropertyLink(*p, *ignored.m_pObject);
        AddPropertyLink(*a, *last.m_pObject);
        AddPropertyLink(*d, *first.m_pObject);
        auto& lock = NiPropertyState::ms_kPropertyLock;
        lock.Lock(nullptr);
        NiPointer<NiObject> cloned(point->CreateSharedClone(context));
        assert(lock.m_uiRecursionCount == 1);
        lock.Unlock();
        auto* q = static_cast<NiPointLight*>(cloned.m_pObject);
        assert(q && q != p && q->GetRTTI() == p->GetRTTI() && p->iIndex != q->iIndex);
        assert(q->m_fAtten0 == 3 && q->m_fAtten1 == 5 && q->m_fAtten2 == 7);
        assert(q->m_fDimmer == 0.75f && q->m_kAmb.r == -0.5f && q->m_kAmb.b == 0.25f);
        assert(!q->switchState && q->pushCount == 23 && q->revID == 17);
        assert(q->m_uFlags == 0x80104 && q->m_kLocal.m_fScale == 7 && q->m_kWorld.m_fScale == 1);
        assert(q->m_kPropertyList.m_kItemCount.m_uiCount == 3);
        auto* head = q->m_kPropertyList.m_pkHead;
        auto* tail = q->m_kPropertyList.m_pkTail;
        assert(head && tail && head->m_pkNext == tail->m_pkPrev && head->m_pkNext);
        assert(head->m_pkNext->m_element.m_pObject == alpha.m_pObject);
        assert(head->m_element.m_pObject != last.m_pObject && tail->m_element.m_pObject != first.m_pObject);
        assert(head->m_element.m_pObject == last->CreateSharedClone(context));
        assert(tail->m_element.m_pObject == first->CreateSharedClone(context));
        assert(q->GetProperty(NiProperty::SHADE) == head->m_element.m_pObject);
        NiObject* result = nullptr;
        assert(!ignored->FindClone(context, result));
        assert(point->CreateSharedClone(context) == q && q->GetRefCount() == 1);
        assert(context.m_pProcessMap->m_kItemCount.m_uiCount == 0);
        NiPointer<NiObject> other(ambient->CreateSharedClone(context));
        assert(other->GetRTTI() == &NiSceneTypes::AmbientLight);
        assert(static_cast<NiAmbientLight*>(other.m_pObject)->GetProperty(NiProperty::SHADE) == head->m_element.m_pObject);
        assert(head->m_element.m_pObject->GetRefCount() == 2);
        // The PC checks the mapped property type again, even on a cache hit.
        first->NiObject::CopyMemberData(ignored.m_pObject, context);
        NiPointer<NiObject> dirCopy(directional->CreateSharedClone(context));
        auto* e = static_cast<NiDirectionalLight*>(dirCopy.m_pObject);
        assert(e->m_kWorldDir.y == -0.5f && !e->m_kPropertyList.m_pkHead);
        first->NiObject::CopyMemberData(nullptr, context);
        assert(!first->CreateSharedClone(context));
        assert(first->FindClone(context, result) && !result);
    }
    assert(NiRefObject::ms_lObjectCount == live);
}

void checkControllerCopies()
{
    const auto live = NiRefObject::ms_lObjectCount;
    {
        TestContext context;
        ControllerFixture<> from, to;
        NiNode target(0), mapped(0);
        NiShadeProperty wrong;
        from.m_uiObjectFlags = 0x5a6c;
        from.m_fFrequency = 1; from.m_fPhase = 2; from.m_fLoKeyTime = 3;
        from.m_fHiKeyTime = 4; from.m_fStartTime = 5;
        from.m_fLastTime = 6; from.m_fWeightedLastTime = 7;
        from.m_fScaledTime = 8;
        to.m_fScaledTime = 97;
        from.m_pkTarget = nullptr;
        to.m_pkTarget = &target;
        from.CopyMemberData(&to, context);
        assert(to.m_pkTarget == &target && to.m_uiObjectFlags == 0x5a6c);
        assert(to.m_fFrequency == 1 && to.m_fPhase == 2 && to.m_fLoKeyTime == 3);
        assert(to.m_fHiKeyTime == 4 && to.m_fStartTime == 5 && to.m_fLastTime == 6);
        assert(to.m_fWeightedLastTime == 7 && to.m_fScaledTime == 97);
        NiObject* out = nullptr;
        assert(from.FindClone(context, out) && out == &to);
        from.m_pkTarget = &target;
        from.CopyMemberData(&to, context);
        assert(!to.m_pkTarget && !target.FindClone(context, out));
        target.NiObject::CopyMemberData(&wrong, context);
        from.CopyMemberData(&to, context);
        assert(!to.m_pkTarget);
        target.NiObject::CopyMemberData(&mapped, context);
        NiPointer<NiTimeController> next(new ControllerFixture<>);
        from.m_spNext = next;
        from.CopyMemberData(&to, context);
        assert(to.m_pkTarget == &mapped);
        assert(to.m_spNext.m_pObject == next.m_pObject && next->GetRefCount() == 3);
        assert(!next->FindClone(context, out));
        from.CopyMemberData(&to, context);
        assert(next->GetRefCount() == 3 && to.m_fScaledTime == 97);
    }
    assert(NiRefObject::ms_lObjectCount == live);
}

void checkSceneProcessClone()
{
    const auto live = NiRefObject::ms_lObjectCount;
    struct Extra final : NiExtraData {
        std::string& order;
        explicit Extra(std::string& log) : NiExtraData(NiFixedString("tag")), order(log) {}
        void ProcessClone(CloningProcess& c) override { order += 'E'; NiObject::ProcessClone(c); }
    };
    struct Controller final : ControllerFixture<> {
        std::string& order;
        explicit Controller(std::string& log) : order(log) {}
        void ProcessClone(CloningProcess& c) override { order += 'T'; NiObject::ProcessClone(c); }
    };
    struct Property final : NiShadeProperty {
        std::string& order;
        char id;
        Property(std::string& log, char ch) : order(log), id(ch) {}
        void ProcessClone(CloningProcess& c) override { order += id; NiObjectNET::ProcessClone(c); }
    };
    struct Collision final : NiCollisionObject {
        std::string& order;
        explicit Collision(std::string& log) : order(log) {}
        void ProcessClone(CloningProcess& c) override { order += 'C'; NiObject::ProcessClone(c); }
        void Unk_24(NiUpdateData&) override { std::abort(); }
        void Unk25() override { std::abort(); }
    };
    struct Child final : NiNode {
        std::string& order;
        char id;
        Child(std::string& log, char ch) : NiNode(0), order(log), id(ch) {}
        void ProcessClone(CloningProcess& c) override { order += id; NiNode::ProcessClone(c); }
    };
    {
        TestContext context;
        std::string order;
        NiPointer<NiNode> source(new NiNode(0)), target(new NiNode(0));
        target->ReplaceNthObject(0, new Child(order, 'X'));
        source->NiObject::CopyMemberData(target.m_pObject, context);
        assert(source->AddExtraData(new Extra(order)));
        auto* controller = new Controller(order);
        controller->IncRefCount();
        source->m_spControllers = controller;
        auto* first = new Property(order, 'A');
        auto* skip = new Property(order, 'F');
        auto* last = new Property(order, 'B');
        AddPropertyLink(*source.m_pObject, *first);
        AddPropertyLink(*source.m_pObject, *skip);
        AddPropertyLink(*source.m_pObject, *last);
        AddPropertyLink(*source.m_pObject, *first);
        source->AssignCollisionObject(new Collision(order));
        auto* a = new Child(order, '1');
        source->ReplaceNthObject(0, a);
        AddPropertyLink(*a, *last);
        source->ReplaceNthObject(3, new Child(order, '2'));

        skip->NiObject::ProcessClone(context);
        auto* entry = context.m_pProcessMap->m_ppkHashTable[0];
        assert(entry && entry->m_key == skip);
        entry->m_val = false;
        assert(NiObject::HasProcessedClone(skip, context));
        assert(!NiObject::HasProcessedClone(first, context));
        source->ProcessClone(context);
        assert(order == "ETABC12" && !entry->m_val);
        assert(NiObject::HasProcessedClone(last, context));
        assert(!NiObject::HasProcessedClone(target.m_pObject, context));
        order.clear();
        source->NiObject::CopyMemberData(nullptr, context);
        source->ProcessClone(context);
        assert(order == "ETC12" && !entry->m_val);
    }
    assert(NiRefObject::ms_lObjectCount == live);
}

void checkScreenLOD()
{
    const auto live = NiRefObject::ms_lObjectCount;
    const char* name = "NiScreenLODData";
    assert(!FnvNif::FindFactory(name));
    assert(NiStream::RegisterObjectLoader(name, NiScreenLODData::CreateObject) == 0);
    const auto factory = FnvNif::FindFactory(name);
    assert(factory == NiScreenLODData::CreateObject);
    {
        NiPointer<NiObject> object(factory());
        assert(object->GetRTTI() == &NiScreenLODData::ms_RTTI);
        auto* screen = static_cast<NiScreenLODData*>(object.m_pObject);
        assert(!screen->m_uiProportionCount && !screen->m_pfProportions);
        assert(!screen->m_kBound.m_fRadius && !screen->m_kWorldBound.m_fRadius);
        OrderedStreamIO input, output;
        const float spheres[] = {1.f, -2.f, 3.f, 4.f, 0.f, 3.f, 4.f, 1.f};
        const unsigned count = 3;
        const float proportions[] = {0.6f, 0.2f, 0.05f};
        std::memcpy(input.bytes, spheres, 32);
        std::memcpy(input.bytes + 32, &count, 4);
        std::memcpy(input.bytes + 36, proportions, 12);
        NiStream stream;
        stream.m_uiNifFileVersion = 0x14020007;
        stream.m_pkIstr = &input;
        object->LoadBinary(stream);
        stream.m_pkIstr = nullptr;
        object->LinkObject(stream);
        assert(input.GetPosition() == 48 && screen->m_uiProportionCount == count);
        stream.m_pkOstr = &output;
        object->SaveBinary(stream);
        stream.m_pkOstr = nullptr;
        assert(output.GetPosition() == 48 && !std::memcmp(input.bytes, output.bytes, 48));
        NiViewerStringsArray lines(0, 2);
        object->GetViewerStrings(&lines);
        assert(lines.m_usSize == 6);
        checkViewerText(lines.m_pBase[0], "--- NiScreenLODData ---");
        checkViewerText(lines.m_pBase[1], "Bound = (1, -2, 3) , 4");
        checkViewerText(lines.m_pBase[2], "World Bound = (0, 3, 4) , 1");
        checkViewerText(lines.m_pBase[3], "Proportion[0] = 0.6");
        checkViewerText(lines.m_pBase[4], "Proportion[1] = 0.2");
        checkViewerText(lines.m_pBase[5], "Proportion[2] = 0.05");

        NiPointer<NiCamera> camera(new NiCamera);
        auto& view = camera->m_kViewFrustum;
        camera->m_fLODAdjust = 1.f;
        view.left = -2.f; view.right = 2.f; view.bottom = -1.f; view.top = 1.f;
        view.ortho = false;
        auto* data = static_cast<NiLODData*>(screen);
        auto level = [&]() { return data->GetLODLevel(camera.m_pObject, nullptr); };
        assert(level() == 1); // 3-4-5 distance; equal to the second threshold.
        view.ortho = true;
        assert(level() == 0);
        view.ortho = false;
        camera->m_fLODAdjust = 0.125f;
        assert(level() == 3);
        view.left = -0.25f; view.right = 0.25f;
        assert(level() == 2);
        assert(data->GetLODIndex(-1) == 0 && data->GetLODIndex(2) == 2 && data->GetLODIndex(5) == 3);
        camera->m_kWorld.m_Translate = screen->m_kWorldBound.m_kCenter;
        assert(level() == 0);

        TestContext context;
        NiPointer<NiObject> clone(object->MakeClone(context));
        NiPointer<NiLODData> duplicate(data->Duplicate());
        NiPointer<NiLODNode> node(new NiLODNode);
        node->m_kWorld.m_fScale = 2.f;
        node->m_kWorld.m_Translate.x = 6.f;
        for (NiObject* result : {clone.m_pObject, static_cast<NiObject*>(duplicate.m_pObject)}) {
            assert(result != object.m_pObject && result->GetRTTI() == &NiScreenLODData::ms_RTTI);
            auto* copy = static_cast<NiScreenLODData*>(result);
            assert(copy->m_kBound == screen->m_kBound && !copy->m_kWorldBound.m_fRadius);
            assert(!copy->IsEqual(screen) && copy->m_pfProportions != screen->m_pfProportions);
            copy->UpdateWorldData(node.m_pObject);
            assert(copy->m_kWorldBound.m_fRadius == 8.f && copy->m_kWorldBound.m_kCenter.x == 8.f);
            copy->m_kWorldBound.m_kCenter = screen->m_kWorldBound.m_kCenter;
            copy->m_kWorldBound.m_fRadius = screen->m_kWorldBound.m_fRadius;
            assert(copy->IsEqual(screen));
            copy->m_pfProportions[1] = 0.75f;
            assert(!copy->IsEqual(screen) && screen->m_pfProportions[1] == 0.2f);
        }
        screen->SetNumProportions(2);
        screen->SetNumProportions(4);
        assert(screen->m_pfProportions[0] == 0.6f && screen->m_pfProportions[1] == 0.2f);
        screen->SetNumProportions(0);
        assert(!screen->m_pfProportions && !screen->m_uiProportionCount);

        struct Child final : NiNode {
            explicit Child(float offset) : NiNode(0), x(offset) { EnsureWorldBound(); }
            float x;
            unsigned visits = 0;
            void UpdateDownwardPass(NiUpdateData& packet, unsigned flags) override
            {
                assert(packet.fTime == 31.f && flags == 0 && packet.pad1);
                ++visits;
                auto& sphere = GetBoundingVolume();
                sphere.m_kCenter.x = x;
                sphere.m_kCenter.y = sphere.m_kCenter.z = 0.f;
                sphere.m_fRadius = 1.f;
            }
        };
        auto* a = new Child(-3.f);
        auto* b = new Child(3.f);
        node->ReplaceNthObject(0, a);
        node->ReplaceNthObject(2, b);
        node->m_fSavedTime = 31.f;
        node->m_usFlags = 3;
        screen->m_kBound.m_fRadius = 0.f;
        screen->m_kWorldBound.m_kCenter.x = 0.f;
        screen->m_kWorldBound.m_kCenter.y = screen->m_kWorldBound.m_kCenter.z = 0.f;
        screen->UpdateWorldData(node.m_pObject);
        assert(a->visits == 1 && b->visits == 1);
        assert(screen->m_kWorldBound.m_fRadius == 4.f && screen->m_kWorldBound.m_kCenter.x == 0.f);
        assert(screen->m_kBound.m_fRadius == 2.f && screen->m_kBound.m_kCenter.x == -3.f);
        screen->m_kBound.m_fRadius = 0.f;
        screen->UpdateWorldData(node.m_pObject);
        assert(a->visits == 1 && b->visits == 1);
        ++node->m_uiRevID;
        screen->UpdateWorldData(node.m_pObject);
        assert(a->visits == 1 && b->visits == 1);
        screen->m_kBound.m_fRadius = 0.f;
        screen->UpdateWorldData(node.m_pObject);
        assert(a->visits == 2 && b->visits == 2);
    }
    NiStream::UnregisterObjectLoader(name);
    assert(!FnvNif::FindFactory(name) && NiRefObject::ms_lObjectCount == live);
}

void checkLODNodeStreams()
{
    const auto live = NiRefObject::ms_lObjectCount;
    const char* name = "NiLODNode";
    assert(!FnvNif::FindFactory(name));
    assert(NiStream::RegisterObjectLoader(name, NiLODNode::CreateObject) == 0);
    const auto factory = FnvNif::FindFactory(name);
    assert(factory == NiLODNode::CreateObject);
    for (unsigned version : {0x0a00010bu, 0x0a00010cu, 0x14020007u}) {
        const bool legacy = version < 0x0a00010cu;
        NiPointer<NiObject> created(factory());
        assert(created->GetRTTI() == &NiLODNode::ms_RTTI);
        auto* node = static_cast<NiLODNode*>(created.m_pObject);
        assert(node->m_iIndex == 0 && node->m_bLODActive && !node->m_spLODData.m_pObject);
        OrderedStreamIO input;
        input.record(34, false);
        unsigned pos = 84;
        if (version < 0x0a010072u) {
            std::memmove(input.bytes + 8, input.bytes + 4, 80);
            std::memset(input.bytes, 0, 8); // Group and inline name length.
            pos += 4;
        }
        auto put = [&](auto value) {
            assert(pos + sizeof(value) < sizeof(input.bytes));
            std::memcpy(input.bytes + pos, &value, sizeof(value));
            pos += sizeof(value);
        };
        put(static_cast<unsigned short>(0x8151));
        put(-1);
        NiStream load;
        assert(load.RegisterSaveObject(node));
        if (legacy) {
            put(1.f); put(2.f); put(3.f); put(2u);
            put(0.f); put(2.5f); put(2.5f); put(14.f);
        } else {
            assert(load.RegisterSaveObject(new NiRangeLODData));
            put(1u);
        }
        load.m_uiNifFileVersion = version;
        load.m_BSStreamHeader.uiVersion = 34;
        load.m_pkIstr = &input;
        created->LoadBinary(load);
        load.m_pkIstr = nullptr;
        assert(input.GetPosition() == pos);
        assert(node->m_iIndex == -1 && node->m_usFlags == 0x8153);
        assert((node->m_spLODData.m_pObject != nullptr) == legacy);
        created->LinkObject(load);
        assert(load.m_uiLinkBlockIndex == 4 && load.m_uiLinkIndex == (legacy ? 2 : 3));
        auto* ranges = static_cast<NiRangeLODData*>(node->m_spLODData.m_pObject);
        assert(ranges && ranges->GetRTTI() == &NiRangeLODData::ms_RTTI);
        if (legacy) {
            assert(ranges->m_uiRangeCount == 2 && ranges->m_kCenter.z == 3.f);
            assert(ranges->m_pRanges[0].m_fFarPlane == 2.5f && ranges->m_pRanges[1].m_fFarPlane == 14.f);
        } else {
            assert(ranges == load.GetLoadedObject(1));
        }

        OrderedStreamIO output, expected;
        expected.record(34, false);
        const unsigned short flags = 0x8153;
        const unsigned link = 1;
        const int index = -1;
        std::memcpy(expected.bytes + 84, &flags, 2);
        std::memcpy(expected.bytes + 86, &index, 4);
        std::memcpy(expected.bytes + 90, &link, 4);
        NiStream save;
        assert(created->RegisterStreamables(save) && !created->RegisterStreamables(save));
        save.m_pkOstr = &output;
        created->SaveBinary(save);
        save.m_pkOstr = nullptr;
        assert(output.GetPosition() == 94 && !std::memcmp(output.bytes, expected.bytes, 94));

        input.m_uiAbsoluteCurrentPos = 0;
        input.limit = pos - 1;
        NiStream truncated;
        truncated.m_uiNifFileVersion = version;
        truncated.m_BSStreamHeader.uiVersion = 34;
        truncated.m_pkIstr = &input;
        try {
            created->LoadBinary(truncated);
            std::abort();
        } catch (const std::runtime_error&) {
            assert(input.GetPosition() == pos - 1 && node->m_spLODData.m_pObject == ranges);
        }
        truncated.m_pkIstr = nullptr;
    }
    NiStream::UnregisterObjectLoader(name);
    assert(!FnvNif::FindFactory(name) && NiRefObject::ms_lObjectCount == live);
}

void checkLODNodeSelection()
{
    const auto live = NiRefObject::ms_lObjectCount;
    assert(NiLODNode::ms_iGlobalLOD == -1);
    {
        NiPointer<NiLODNode> node(new NiLODNode);
        NiPointer<NiCamera> camera(new NiCamera);
        RecordingCuller culler;
        culler.m_pkCamera = camera.m_pObject;
        camera->m_fLODAdjust = 0.5f;
        auto* first = new NiNode(0);
        auto* last = new NiNode(0);
        node->ReplaceNthObject(0, first);
        node->ReplaceNthObject(2, last);
        node->OnVisible(culler);
        assert(culler.visits.size() == 1 && culler.visits.back() == first);
        NiViewerStringsArray lines(0, 2);
        node->GetViewerStrings(&lines);
        assert(lines.m_usSize >= 2);
        for (unsigned i = 0; i + 2 < lines.m_usSize; ++i)
            _NiFree_00aa10f0(const_cast<char*>(lines.m_pBase[i]));
        checkViewerText(lines.m_pBase[lines.m_usSize - 2], "--- NiLODNode ---");
        checkViewerText(lines.m_pBase[lines.m_usSize - 1], "NULL LOD Data");

        NiPointer<NiRangeLODData> data(new NiRangeLODData);
        node->SetLODData(data.m_pObject);
        node->SetLODData(data.m_pObject);
        assert(data->GetRefCount() == 2);
        data->SetRangeCount(4);
        for (unsigned i = 0; i < 4; ++i) {
            data->m_pRanges[i].m_fNearPlane = 5.f * i;
            data->m_pRanges[i].m_fFarPlane = 5.f * (i + 1);
        }
        data->m_kCenter.x = 2.f;
        node->m_kLocal.m_Translate.x = 3.f;
        node->m_kLocal.m_fScale = 2.f;
        NiUpdateData update(13.f, true, false);
        node->UpdateWorldData(update);
        assert(data->m_kWorldCenter.x == 7.f && data->m_pRanges[3].m_fWorldFar == 40.f);
        auto visit = [&](float x, int expected, NiAVObject* selected) {
            camera->m_kWorld.m_Translate.x = x;
            camera->m_kWorld.m_Translate.y = 500.f;
            culler.visits.clear();
            node->OnVisible(culler);
            assert(node->m_iIndex == expected && culler.visits.size() == (selected ? 1 : 0));
            if (selected)
                assert(culler.visits.back() == selected);
        };
        visit(7.f, 0, first);
        visit(-13.f, 0, first); // Hit the hole at 1.
        visit(47.f, 2, last);   // Inclusive near edge, opposite direction.
        visit(-53.f, 2, last);  // Range 3 lies beyond the child array.
        visit(87.f, -1, nullptr);
        NiLODNode::ms_iGlobalLOD = 2;
        visit(7.f, 2, last);
        NiLODNode::ms_iGlobalLOD = -1;
        node->m_bLODActive = false;
        visit(7.f, 2, last);

        TestContext context;
        NiPointer<NiObject> cloned(node->MakeClone(context));
        assert(cloned->GetRTTI() == &NiLODNode::ms_RTTI);
        auto* copy = static_cast<NiLODNode*>(cloned.m_pObject);
        auto* other = static_cast<NiRangeLODData*>(copy->m_spLODData.m_pObject);
        assert(copy->m_bLODActive && copy->m_iIndex == 2 && other && other != data.m_pObject);
        assert(other->m_pRanges != data->m_pRanges && other->m_kCenter.x == 2.f);
        assert(other->m_kWorldCenter.x == 0.f && node->IsEqual(copy));
        other->m_pRanges[2].m_fNearPlane = 14.f;
        assert(data->m_pRanges[2].m_fNearPlane == 10.f && !node->IsEqual(copy));
        node->SetLODData(nullptr);
        assert(data->GetRefCount() == 1 && !node->IsEqual(copy));
    }
    assert(NiRefObject::ms_lObjectCount == live);
}

void checkSwitchUpdates()
{
    const auto live = NiRefObject::ms_lObjectCount;
    struct Probe final : NiSwitchNode {
        ControllerTrace& trace;
        explicit Probe(ControllerTrace& t) : trace(t) {}
        void UpdateWorldData(NiUpdateData& data) override { trace.record('W', data); }
    };
    {
        ControllerTrace trace;
        Probe node(trace);
        NiAVObject& base = node;
        node.EnsureWorldBound();
        node.m_uFlags = 0x8000fu;
        auto* a = new BoundChild(trace, 'A', 0, 0, 1);
        auto* b = new BoundChild(trace, 'B', 2, 4, 1);
        auto* c = new BoundChild(trace, 'C', 0x12, 10, 1);
        node.ReplaceNthObject(0, a);
        node.ReplaceNthObject(2, b);
        node.ReplaceNthObject(3, c);
        auto attach = [&](NiAVObject& target, char id) {
            auto* controller = new TracedTimeController(trace, id);
            controller->IncRefCount();
            target.m_spControllers = controller;
        };
        attach(node, 'P');
        attach(*a, 'A');
        attach(*b, 'B');
        attach(*c, 'C');
        auto controllers = [&](int index, const char* order) {
            node.m_iIndex = index;
            trace.begin(1, 0, 1);
            base.UpdateControllers(trace.data);
            trace.expect(order);
        };
        controllers(-1, "");
        controllers(1, "P");
        controllers(2, "PB");
        node.m_usFlags &= ~1u;
        controllers(2, "PABC");
        node.m_usFlags = 0x8813;
        trace.begin(0, 0, 0);
        base.UpdateDownwardPass(trace.data, 0x81);
        trace.expect("WFB");
        assert(node.m_usFlags == 0x8811 && node.m_fSavedTime == trace.data.fTime);
        assert(node.m_uiRevID == 2 && node.m_kChildRevID.m_pBase[2] == 2);
        assert(testSphere(node) == testSphere(*b));
        trace.begin(1, 0, 1);
        base.UpdateDownwardPass(trace.data, 0x81);
        trace.expect("PWFB");
        assert(node.m_usFlags == 0x8813 && node.m_uiRevID == 3);
        trace.begin(0x5a, 1, 1);
        base.UpdateSelectedDownwardPass(trace.data, 0x81);
        trace.expect("PWSB");
        node.m_uFlags &= ~8u;
        trace.begin(0x5a, 1, 0);
        base.UpdateRigidDownwardPass(trace.data, 0x81);
        trace.expect("PWRB");
        node.m_iIndex = 3;
        trace.begin(0x5a, 1, 0);
        base.UpdateSelectedDownwardPass(trace.data, 0x81);
        trace.expect("PWRC");
        assert(node.m_kChildRevID.m_pBase[3] == 6 && testSphere(node) == testSphere(*c));
        node.m_iIndex = 0;
        trace.begin(0x5a, 1, 0);
        base.UpdateRigidDownwardPass(trace.data, 0x81);
        trace.expect("PW");
        assert(node.m_kChildRevID.m_pBase[0] == 7 && testSphere(node) == testSphere(*a));
        node.m_iIndex = -1;
        trace.begin(0, 0, 0);
        base.UpdateDownwardPass(trace.data, 0x81);
        trace.expect("W");
        assert(node.m_uiRevID == 8 && testSphere(node) == testSphere(*a));
        node.m_usFlags = 0;
        trace.begin(1, 0, 1);
        base.UpdateDownwardPass(trace.data, 0x80);
        trace.expect("PWFAFBFC");
        assert(node.m_uiRevID == 8 && node.m_usFlags == 2);
        trace.begin(0x5a, 1, 0);
        base.UpdateSelectedDownwardPass(trace.data, 0x80);
        trace.expect("PSBRC");
        trace.begin(0x5a, 1, 0);
        base.UpdateRigidDownwardPass(trace.data, 0x80);
        trace.expect("PWRBRC");
    }
    assert(NiRefObject::ms_lObjectCount == live);
}

void checkSwitchVisibility()
{
    struct Child final : NiNode {
        Child() : NiNode(0) {}
        unsigned updates = 0;
        bool controllers = false;
        void UpdateDownwardPass(NiUpdateData& data, unsigned flags) override
        {
            auto* sw = static_cast<NiSwitchNode*>(m_pkParent);
            assert(sw->m_kChildRevID.m_pBase[sw->m_iIndex] == sw->m_uiRevID);
            assert(flags == 0 && data.fTime == sw->m_fSavedTime);
            assert(!data.pad2 && !data.pad3 && !data.pad4 && !data.pad5);
            controllers = data.pad1 != 0;
            ++updates;
        }
    };
    const auto live = NiRefObject::ms_lObjectCount;
    {
        RecordingCuller culler;
        NiPointer<NiSwitchNode> node(new NiSwitchNode);
        NiPointer<NiNode> first(new NiNode(0));
        auto* child = new Child;
        node->ReplaceNthObject(0, first.m_pObject);
        node->ReplaceNthObject(2, child);
        NiNode* base = node.m_pObject;
        node->m_fSavedTime = 4.75f;
        for (int index : {-1, 1}) {
            node->m_iIndex = index;
            base->OnVisible(culler);
        }
        assert(culler.visits.empty() && !node->m_kWorldBound);
        node->m_iIndex = 2;
        base->OnVisible(culler);
        base->OnVisible(culler);
        assert(child->updates == 1 && child->controllers);
        assert((culler.visits == std::vector<NiAVObject*>{child, child}));
        node->m_usFlags = 1;
        child->m_uFlags |= NiAVObject::APP_CULLED;
        ++node->m_uiRevID;
        base->OnVisible(culler);
        assert(child->updates == 2 && !child->controllers && culler.visits.size() == 2);
        node->EnsureWorldBound();
        auto* dest = reinterpret_cast<NiBound*>(node->m_kWorldBound);
        dest->m_kCenter.x = -17.f;
        dest->m_fRadius = 5.f;
        base->UpdateWorldBound();
        assert(*dest == DAT_011f4288 && !child->m_kWorldBound);
        child->EnsureWorldBound();
        auto* src = reinterpret_cast<NiBound*>(child->m_kWorldBound);
        src->m_kCenter.x = 12.f;
        src->m_kCenter.y = -3.f;
        src->m_kCenter.z = 4.f;
        src->m_fRadius = 9.f;
        base->UpdateWorldBound();
        assert(*dest == *src);
        node->m_iIndex = 1;
        base->UpdateWorldBound();
        assert(dest->m_kCenter.x == 12.f && dest->m_fRadius == 0.f);
        node->m_usFlags = 0;
        base->UpdateWorldBound();
        assert(*dest == *src);

        for (bool activeOnly : {true, false}) {
            node->m_iIndex = activeOnly ? -1 : 2;
            node->m_usFlags = activeOnly ? 1 : 2;
            NiViewerStringsArray lines(0, 2);
            base->GetViewerStrings(&lines);
            assert(lines.m_usSize > 4);
            const auto split = lines.m_usSize - 3;
            for (int i = 0; i < split; ++i)
                _NiFree_00aa10f0(const_cast<char*>(lines.m_pBase[i]));
            checkViewerText(lines.m_pBase[split], "--- NiSwitchNode ---");
            checkViewerText(lines.m_pBase[split + 1], activeOnly ? "m_iIndex = -1" : "m_iIndex = 2");
            checkViewerText(lines.m_pBase[split + 2], activeOnly ?
                "m_bUpdateOnlyActive = true" : "m_bUpdateOnlyActive = false");
        }
    }
    assert(NiRefObject::ms_lObjectCount == live);
}

void checkSwitchClone()
{
    const auto live = NiRefObject::ms_lObjectCount;
    {
        NiPointer<NiSwitchNode> source(new NiSwitchNode);
        NiPointer<NiNode> a(new NiNode(0)), b(new NiNode(0));
        source->ReplaceNthObject(0, a.m_pObject);
        source->ReplaceNthObject(3, b.m_pObject);
        source->m_usFlags = 0xb1a4;
        source->m_iIndex = 3;
        source->m_uiRevID = 17;
        source->m_fSavedTime = 91.f;
        source->m_kChildRevID.SetAt(3, 42u);
        b->SetName(NiFixedString("switch child"));
        b->m_kLocal.m_fScale = 7.f;
        b->m_kWorld.m_fScale = 11.f;
        b->m_uFlags = 0x124;
        NiPointer<NiProperty> shade(new NiShadeProperty);
        AddPropertyLink(*a.m_pObject, *shade.m_pObject);
        AddPropertyLink(*b.m_pObject, *shade.m_pObject);
        TestContext context;
        context.m_eCloneCopyMode = NiObjectNET::COPY_EXACT;
        NiPointer<NiObject> cloned(source->CreateSharedClone(context));
        assert(cloned.m_pObject != source.m_pObject && cloned->GetRTTI() == &NiSceneTypes::SwitchNode);
        auto* copy = static_cast<NiSwitchNode*>(cloned.m_pObject);
        assert(copy->m_usFlags == 0xb1a4 && copy->m_iIndex == 3);
        assert(copy->m_fSavedTime == 0 && copy->m_uiRevID == 1);
        assert(copy->m_kChildRevID.m_usSize == 4 && !copy->m_kChildRevID.m_pBase[3]);
        assert(source->m_kChildRevID.m_pBase[3] == 42 && source->m_uiRevID == 17);
        assert(copy->GetNumChildren() == 4 && !copy->GetChildAt(1) && !copy->GetChildAt(2));
        auto* left = copy->GetChildAt(0);
        auto* right = copy->GetChildAt(3);
        assert(left && right && left != a.m_pObject && right != b.m_pObject && left != right);
        assert(left->m_pkParent == copy && right->m_pkParent == copy && copy->GetActiveChild() == right);
        assert(source->GetChildAt(0) == a.m_pObject && source->GetActiveChild() == b.m_pObject);
        assert(a->m_pkParent == source.m_pObject && b->m_pkParent == source.m_pObject);
        assert(right->GetRTTI() == &NiNode::ms_kRTTI && right->m_uFlags == 0x80124);
        assert(right->m_kName.m_kHandle == b->m_kName.m_kHandle);
        assert(right->m_kLocal.m_fScale == 7.f && right->m_kWorld.m_fScale != 11.f);
        const auto* property = left->GetProperty(NiProperty::SHADE);
        assert(property && property != shade.m_pObject && property == right->GetProperty(NiProperty::SHADE));
        assert(b->CreateSharedClone(context) == right && source->CreateSharedClone(context) == copy);
        assert(context.m_pCloneMap->m_kItemCount.m_uiCount == 4);
        copy->RemoveObject(right);
        assert(!copy->GetActiveChild() && source->GetActiveChild() == b.m_pObject);
        assert(b->m_pkParent == source.m_pObject && b->GetRefCount() == 2);
    }
    assert(NiRefObject::ms_lObjectCount == live);
}

void checkSortAdjustStreams()
{
    const auto live = NiRefObject::ms_lObjectCount;
    const char* name = "NiSortAdjustNode";
    assert(!FnvNif::FindFactory(name));
    assert(NiStream::RegisterObjectLoader(name, NiSortAdjustNode::CreateObject) == 0);
    auto factory = FnvNif::FindFactory(name);
    assert(factory == NiSortAdjustNode::CreateObject);
    for (unsigned version : {0x14000003u, 0x14000004u, 0x14020007u}) {
        const bool legacy = version < 0x14000004;
        for (int mode : {-1, 0, 1, 2, INT_MAX}) {
            NiPointer<NiObject> created(factory());
            assert(created->GetRTTI() == &NiSortAdjustNode::ms_RTTI);
            assert(created->GetRTTI()->m_pkBaseRTTI == &NiNode::ms_kRTTI);
            auto* node = static_cast<NiSortAdjustNode*>(created.m_pObject);
            assert(node->m_eSortingMode == 0 && !node->GetNumChildren());
            OrderedStreamIO input;
            input.record(34, false);
            if (version < 0x14010001)
                std::memset(input.bytes, 0, 4); // Inline name length, before the string table.
            std::memcpy(input.bytes + 84, &mode, 4);
            if (legacy)
                std::memset(input.bytes + 88, 0xff, 4);
            const unsigned size = legacy ? 92 : 88;
            input.bytes[size] = 0x7d;
            NiStream load;
            load.m_uiNifFileVersion = version;
            load.m_BSStreamHeader.uiVersion = 34;
            load.m_pkIstr = &input;
            created->LoadBinary(load);
            load.m_pkIstr = nullptr;
            const int expectedMode = mode >= 2 ? 0 : mode;
            assert(input.GetPosition() == size && node->m_eSortingMode == expectedMode);
            created->LinkObject(load);
            assert(load.m_uiLinkBlockIndex == 4 && load.m_uiLinkIndex == (legacy ? 3 : 2));

            OrderedStreamIO output, expected;
            expected.record(34, false);
            std::memcpy(expected.bytes + 84, &expectedMode, 4);
            NiStream save;
            save.m_pkOstr = &output;
            created->SaveBinary(save);
            save.m_pkOstr = nullptr;
            assert(output.GetPosition() == 88 && !std::memcmp(output.bytes, expected.bytes, 88));

            TestContext context;
            NiPointer<NiObject> cloned(created->MakeClone(context));
            assert(created->IsEqual(cloned.m_pObject) && cloned.m_pObject != created.m_pObject);
            auto* copy = static_cast<NiSortAdjustNode*>(cloned.m_pObject);
            assert(copy->m_eSortingMode == expectedMode);
            copy->m_eSortingMode ^= 1;
            assert(!created->IsEqual(copy) && node->m_eSortingMode == expectedMode);
        }
    }
    NiStream::UnregisterObjectLoader(name);
    assert(!FnvNif::FindFactory(name) && NiRefObject::ms_lObjectCount == live);
}

void checkSortAdjustVisibility()
{
    struct VisibleSet {
        NiGeometry** items = objects;
        unsigned count = 0;
        NiGeometry* objects[4]{};
    };
    struct Culler final : NiCullingProcess {
        Culler() : NiCullingProcess(nullptr) { m_pkVisibleSet = &initial; }
        VisibleSet initial, result;
        NiSortAdjustNode* outer = nullptr;
        unsigned afterInner = 0;
        void Process(NiAVObject* object) override
        {
            object->OnVisible(*this);
            if (object->GetRTTI() == &NiSortAdjustNode::ms_RTTI)
                afterInner = result.items[1]->m_uFlags;
        }
        void Append(NiGeometry* geometry) override
        {
            if (!result.count) {
                // The outer traversal must retain its original decision and
                // start index, but read the new visible set after the visit.
                outer->m_eSortingMode ^= 1;
                m_pkVisibleSet = &result;
                result.items[result.count++] = initial.items[0];
            }
            assert(result.count < 4);
            result.items[result.count++] = geometry;
        }
    };
    const auto live = NiRefObject::ms_lObjectCount;
    for (int mode : {0, 1, -1}) {
        NiPointer<NiSortAdjustNode> outer(new NiSortAdjustNode);
        NiPointer<NiSortAdjustNode> inner(new NiSortAdjustNode);
        NiPointer<NiGeometry> prior(new NiGeometry), a(new NiGeometry), b(new NiGeometry), hidden(new NiGeometry);
        outer->m_eSortingMode = mode;
        inner->m_eSortingMode = mode == 1 ? 0 : 1;
        for (auto* n : {outer.m_pObject, inner.m_pObject}) {
            n->EnsureWorldBound();
            reinterpret_cast<NiBound*>(n->m_kWorldBound)->m_fRadius = 1.f;
        }
        outer->AddObjectAt(0, inner.m_pObject);
        outer->AddObjectAt(2, hidden.m_pObject);
        outer->AddObjectAt(3, b.m_pObject);
        inner->AddObjectAt(0, a.m_pObject);
        const unsigned initialFlags = mode == 1 ? 0x80420u : 0x80460u;
        prior->m_uFlags = b->m_uFlags = initialFlags;
        a->m_uFlags = initialFlags ^ 0x40u; // Inner must flip this before outer restores it.
        hidden->m_uFlags = initialFlags | NiAVObject::APP_CULLED;
        Culler culler;
        culler.outer = outer.m_pObject;
        culler.initial.items[culler.initial.count++] = prior.m_pObject;
        outer->OnVisible(culler);
        assert(culler.initial.count == 1 && culler.result.count == 3);
        assert(culler.result.items[1] == a.m_pObject && culler.result.items[2] == b.m_pObject);
        assert(culler.afterInner == initialFlags && prior->m_uFlags == initialFlags);
        assert(a->m_uFlags == (initialFlags ^ 0x40u) && b->m_uFlags == a->m_uFlags);
        assert(hidden->m_uFlags == (initialFlags | NiAVObject::APP_CULLED));
    }
    assert(NiRefObject::ms_lObjectCount == live);
}

void checkSwitchFactory()
{
    const auto live = NiRefObject::ms_lObjectCount;
    const char* name = "NiSwitchNode";
    assert(!FnvNif::FindFactory(name));
    assert(NiStream::RegisterObjectLoader(name, NiSwitchNode::CreateObject) == 0);
    const auto factory = FnvNif::FindFactory(name);
    assert(factory == NiSwitchNode::CreateObject);
    for (unsigned version : {0x0a000101u, 0x0a000102u, 0x14020007u}) {
        const bool packed = version < 0x0a000102;
        const bool narrow = version < 0x14010001;
        const int index = packed ? -1 : 5;
        const unsigned short flags = packed ? 0x16b : 0x8153;
        NiPointer<NiObject> created(factory());
        assert(created->GetRTTI() == &NiSceneTypes::SwitchNode);
        auto* node = static_cast<NiSwitchNode*>(created.m_pObject);
        assert(node->GetRefCount() == 1 && node->m_usFlags == 3 && node->m_iIndex == -1);

        OrderedStreamIO input;
        unsigned pos = 0;
        auto put = [&](auto value) {
            assert(pos + sizeof(value) < sizeof(input.bytes));
            std::memcpy(input.bytes + pos, &value, sizeof(value));
            pos += sizeof(value);
        };
        if (version < 0x0a010072)
            put(0u); // NiObject group.
        put(narrow ? 0u : 0xffffffffu); put(0u); put(0xffffffffu);
        if (narrow)
            put(static_cast<unsigned short>(0xda41));
        else
            put(0xda41u);
        for (float f : {1.f, 2.f, 3.f, 1.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 0.f, 1.f, 2.f})
            put(f);
        put(0u); put(0xffffffffu); put(0u); put(0u);
        if (!packed)
            put(static_cast<unsigned short>(0x8151));
        put(index);
        input.bytes[pos] = 0x7d;
        NiStream load;
        load.m_uiNifFileVersion = version;
        load.m_BSStreamHeader.uiVersion = narrow ? 27 : 34;
        load.m_pkIstr = &input;
        created->LoadBinary(load);
        load.m_pkIstr = nullptr;
        assert(input.GetPosition() == pos && node->m_iIndex == index && node->m_usFlags == flags);
        created->LinkObject(load);
        assert(load.m_uiLinkBlockIndex == 4 && load.m_uiLinkIndex == 2);

        OrderedStreamIO output, expected;
        expected.record(34, false); // Only the first 84 bytes (NiNode) are shared.
        const unsigned av = packed ? 0x8000fu : narrow ? 0x8da0fu : 0x8da4fu;
        std::memcpy(expected.bytes + 12, &av, 4);
        std::memcpy(expected.bytes + 84, &flags, 2);
        std::memcpy(expected.bytes + 86, &index, 4);
        NiStream save;
        save.m_pkOstr = &output;
        created->SaveBinary(save);
        save.m_pkOstr = nullptr;
        assert(output.GetPosition() == 90 && !std::memcmp(output.bytes, expected.bytes, 90));

        input.m_uiAbsoluteCurrentPos = 0;
        input.limit = pos - 1;
        NiStream truncated;
        truncated.m_uiNifFileVersion = version;
        truncated.m_BSStreamHeader.uiVersion = narrow ? 27 : 34;
        truncated.m_pkIstr = &input;
        try {
            created->LoadBinary(truncated);
            std::abort();
        } catch (const std::runtime_error&) {
            assert(input.GetPosition() == pos - 1);
        }
        truncated.m_pkIstr = nullptr;
    }
    NiStream::UnregisterObjectLoader(name);
    assert(!FnvNif::FindFactory(name) && NiRefObject::ms_lObjectCount == live);
}

void checkShadeFactory()
{
    const auto live = NiRefObject::ms_lObjectCount;
    const char* name = "NiShadeProperty";
    assert(!FnvNif::FindFactory(name) && !NiShadeProperty::GetDefault());
    {
        assert(NiStream::RegisterObjectLoader(name, NiShadeProperty::CreateObject) == 0);
        const auto factory = FnvNif::FindFactory(name);
        assert(factory == NiShadeProperty::CreateObject);
        NiPointer<NiObject> created(factory());
        NiStream::UnregisterObjectLoader(name);
        assert(!FnvNif::FindFactory(name));
        assert(created->GetRTTI() == &NiShadeProperty::ms_RTTI);
        auto* source = static_cast<NiShadeProperty*>(created.m_pObject);
        assert(source->GetType() == NiProperty::SHADE && source->m_uFlags == 1);
        assert(source->iShaderPropertyType == -1 && source->GetRefCount() == 1);
        source->SetName(NiFixedString("source"));
        source->m_uFlags = 0xa55b;
        source->iShaderPropertyType = 17;
        TestContext context;
        context.m_eCloneCopyMode = NiObjectNET::COPY_EXACT;
        NiPointer<NiObject> cloned(created->MakeClone(context));
        assert(cloned.m_pObject && cloned.m_pObject != source);
        assert(cloned->GetRTTI() == &NiShadeProperty::ms_RTTI);
        auto* copy = static_cast<NiShadeProperty*>(cloned.m_pObject);
        assert(copy->m_uFlags == 0xa55b && copy->iShaderPropertyType == -1);
        assert(copy->m_kName.m_kHandle == source->m_kName.m_kHandle);
        assert(context.m_pCloneMap->m_kItemCount.m_uiCount == 1);
        const auto* pair = context.m_pCloneMap->m_ppkHashTable[0];
        assert(pair->m_key == source && pair->m_val == copy);
        assert(!context.m_pProcessMap->m_kItemCount.m_uiCount);
        created->ProcessClone(context);
        const auto* done = context.m_pProcessMap->m_ppkHashTable[0];
        assert(done && done->m_key == source && done->m_val);
        assert(created->IsEqual(copy) && cloned->IsEqual(source));
        for (unsigned bit = 0; bit < 16; ++bit) {
            copy->m_uFlags = static_cast<unsigned short>(source->m_uFlags ^ (1u << bit));
            assert(created->IsEqual(copy) == (bit != 0));
        }
        copy->m_uFlags = source->m_uFlags;
        copy->SetName(NiFixedString("different"));
        assert(!created->IsEqual(copy));
        NiShadeProperty__SDMInit();
        auto* first = NiShadeProperty::GetDefault();
        assert(first && first != source && first->GetRefCount() == 1);
        NiPointer<NiShadeProperty> retained(first);
        assert(first->GetRefCount() == 2);
        NiShadeProperty__SDMInit();
        auto* second = NiShadeProperty::GetDefault();
        assert(second && second != first && second->GetRefCount() == 1);
        assert(first->GetRefCount() == 1 && second->m_uFlags == 1 && second->iShaderPropertyType == -1);
        NiShadeProperty__SDMShutdown();
        NiShadeProperty__SDMShutdown();
        assert(!NiShadeProperty::GetDefault() && retained->GetRefCount() == 1);
    }
    assert(NiRefObject::ms_lObjectCount == live);
}

void checkAlphaFactory()
{
    struct Controller final : ControllerFixture<> {
        NiObject* MakeClone(CloningProcess& context) override
        {
            auto* copy = new Controller;
            NiObject::CopyMemberData(copy, context);
            return copy;
        }
    };

    const auto live = NiRefObject::ms_lObjectCount;
    const char* name = "NiAlphaProperty";
    assert(!FnvNif::FindFactory(name) && !NiAlphaProperty::GetDefault());
    assert(!NiAlphaProperty::ms_bForceClone);
    {
        assert(NiStream::RegisterObjectLoader(name, NiAlphaProperty::CreateObject) == 0);
        const auto factory = FnvNif::FindFactory(name);
        assert(factory == NiAlphaProperty::CreateObject);
        NiPointer<NiObject> created(factory());
        NiStream::UnregisterObjectLoader(name);
        assert(!FnvNif::FindFactory(name));
        assert(created->GetRTTI() == &NiAlphaProperty::ms_RTTI);
        auto* source = static_cast<NiAlphaProperty*>(created.m_pObject);
        assert(source->GetType() == NiProperty::ALPHA && source->GetRefCount() == 1);
        assert(source->m_uFlags == 0xec && !source->m_ucAlphaTestRef);
        source->SetName(NiFixedString("leaf"));
        source->m_uFlags = 0xe000 | (6 << 10) | (15 << 5) | (10 << 1) | 1;
        source->m_ucAlphaTestRef = 217;
        {
            TestContext shared;
            shared.m_eCloneCopyMode = NiObjectNET::COPY_UNIQUE;
            assert(created->MakeClone(shared) == source);
            const auto* pair = shared.m_pCloneMap->m_ppkHashTable[0];
            assert(pair && pair->m_key == source && pair->m_val == source && !pair->m_pkNext);
            assert(source->GetRefCount() == 1 && !std::strcmp(source->m_kName.m_kHandle, "leaf"));
        }
        {
            TestContext forced;
            forced.m_eCloneCopyMode = NiObjectNET::COPY_EXACT;
            NiAlphaProperty::ms_bForceClone = 1;
            NiPointer<NiObject> cloned(created->MakeClone(forced));
            NiAlphaProperty::ms_bForceClone = 0;
            assert(cloned.m_pObject && cloned.m_pObject != source);
            const auto* pair = forced.m_pCloneMap->m_ppkHashTable[0];
            assert(pair && pair->m_key == source && pair->m_val == cloned.m_pObject);
            auto* copy = static_cast<NiAlphaProperty*>(cloned.m_pObject);
            assert(copy->m_uFlags == source->m_uFlags && copy->m_ucAlphaTestRef == 217);
            assert(copy->m_kName.m_kHandle == source->m_kName.m_kHandle);
            assert(created->IsEqual(copy) && cloned->IsEqual(source));
            for (unsigned bit = 0; bit < 16; ++bit) {
                copy->m_uFlags = static_cast<unsigned short>(source->m_uFlags ^ (1u << bit));
                assert(created->IsEqual(copy) == (bit >= 14));
            }
            copy->m_uFlags = source->m_uFlags;
            ++copy->m_ucAlphaTestRef;
            assert(!created->IsEqual(copy)); // Even with testing disabled.
            copy->m_ucAlphaTestRef = source->m_ucAlphaTestRef;
            copy->SetName(NiFixedString("another"));
            assert(!created->IsEqual(copy));
        }
        {
            NiViewerStringsArray lines(0, 2);
            created->GetViewerStrings(&lines);
            assert(lines.m_usSize == 14 && lines.m_usESize == 14);
            char address[64];
            sprintf_s(address, "this = %p", static_cast<void*>(source));
            const char* expected[] = {
                "--- NiObject ---", address, "m_uiRefCount = 1", "--- NiObjectNET ---",
                "m_kName = leaf", "--- NiProperty ---", "--- NiAlphaProperty ---",
                "m_bAlpha = true", "m_eSrcBlend = ALPHA_SRCALPHASAT", "m_eDestBlend = UNKNOWN!!!",
                "m_bAlphaTest = false", "m_eTestMode = TEST_GREATEREQUAL",
                "m_ucTestRef = 217", "m_bNoSorter = true"
            };
            for (unsigned i = 0; i < lines.m_usSize; ++i)
                checkViewerText(lines.m_pBase[i], expected[i]);
        }
        {
            auto* controller = new Controller;
            controller->IncRefCount();
            source->m_spControllers = controller;
            TestContext animated;
            NiPointer<NiObject> cloned(created->MakeClone(animated));
            assert(cloned.m_pObject && cloned.m_pObject != source);
            auto* copy = static_cast<NiAlphaProperty*>(cloned.m_pObject);
            assert(copy->m_uFlags == source->m_uFlags && copy->m_ucAlphaTestRef == 217);
            assert(copy->m_spControllers && copy->m_spControllers != controller);
            assert(controller->GetRefCount() == 1 && copy->m_spControllers->GetRefCount() == 1);
            assert(animated.m_pCloneMap->m_kItemCount.m_uiCount == 2);
        }

        NiAlphaProperty__SDMInit();
        auto* first = NiAlphaProperty::GetDefault();
        assert(first && first != source && first->GetRefCount() == 1);
        NiPointer<NiAlphaProperty> retained(first);
        NiAlphaProperty* raw = retained;
        assert(raw == first && raw->GetRefCount() == 2);
        NiAlphaProperty__SDMInit();
        auto* second = NiAlphaProperty::GetDefault();
        assert(second && second != first && second->GetRefCount() == 1);
        assert(first->GetRefCount() == 1 && second->m_uFlags == 0xec && !second->m_ucAlphaTestRef);
        NiAlphaProperty__SDMShutdown();
        NiAlphaProperty__SDMShutdown();
        assert(!NiAlphaProperty::GetDefault() && retained->GetRefCount() == 1);
    }
    assert(NiRefObject::ms_lObjectCount == live);
}

void checkOtherPropertyTypes()
{
    const auto before = NiRefObject::ms_lObjectCount;
    struct Controller final : ControllerFixture<> {
        NiObject* MakeClone(CloningProcess& context) override
        {
            auto* copy = new Controller;
            NiObject::CopyMemberData(copy, context);
            return copy;
        }
    };
    auto load = [](const char* name, NiObject* (*factory)()) {
        assert(!FnvNif::FindFactory(name));
        assert(NiStream::RegisterObjectLoader(name, factory) == 0);
        auto entry = FnvNif::FindFactory(name);
        assert(entry == factory);
        NiObject* p = entry();
        NiStream::UnregisterObjectLoader(name);
        assert(p && !FnvNif::FindFactory(name));
        return p;
    };
    {
        NiPointer<NiObject> v(load("NiVertexColorProperty", NiVertexColorProperty::CreateObject));
        NiPointer<NiObject> z(new NiZBufferProperty);
        NiPointer<NiObject> s(load("NiSpecularProperty", NiSpecularProperty::CreateObject));
        auto* vertex = static_cast<NiVertexColorProperty*>(v.m_pObject);
        auto* depth = static_cast<NiZBufferProperty*>(z.m_pObject);
        auto* spec = static_cast<NiSpecularProperty*>(s.m_pObject);
        assert(vertex->GetType() == 10 && vertex->m_uiObjectFlags == 8);
        assert(depth->GetType() == 11 && depth->m_usFlags == 15);
        assert(spec->GetType() == 9 && spec->m_uFlags == 0);
        assert(v->GetRTTI() == &NiVertexColorProperty::ms_RTTI);
        assert(z->GetRTTI() == &NiZBufferProperty::ms_RTTI);
        assert(s->GetRTTI() == &NiSpecularProperty::ms_RTTI);
        auto check = [](auto* property, auto flags, unsigned mask, bool shared) {
            using P = std::remove_pointer_t<decltype(property)>;
            property->*flags = 0xc32b;
            assert(property->GetRTTI()->m_pkBaseRTTI == &NiProperty::ms_RTTI);
            NiPointer<NiObject> peer(new P);
            P* other = static_cast<P*>(peer.m_pObject);
            for (unsigned bit = 0; bit < 16; ++bit) {
                other->*flags = static_cast<unsigned short>(0xc32b ^ (1u << bit));
                assert(property->IsEqual(other) == ((mask & (1u << bit)) == 0));
            }
            {
                TestContext context;
                NiAlphaProperty::ms_bForceClone = 1;
                NiPointer<NiObject> cloned(property->MakeClone(context));
                NiAlphaProperty::ms_bForceClone = 0;
                auto* copy = static_cast<P*>(cloned.m_pObject);
                assert(copy && (copy == property) == shared && copy->*flags == 0xc32b);
                const auto* pair = context.m_pCloneMap->m_ppkHashTable[0];
                assert(pair && pair->m_key == property && pair->m_val == copy);
            }
            auto* controller = new Controller;
            controller->IncRefCount();
            property->m_spControllers = controller;
            TestContext context;
            NiPointer<NiObject> clone(property->MakeClone(context));
            auto* copy = static_cast<P*>(clone.m_pObject);
            assert(copy && copy != property && copy->*flags == 0xc32b);
            assert(copy->m_spControllers && copy->m_spControllers != controller);
            assert(context.m_pCloneMap->m_kItemCount.m_uiCount == 2);
        };
        auto view = [](NiProperty* property, const char* title, std::initializer_list<const char*> fields) {
            NiViewerStringsArray lines(0, 2);
            property->GetViewerStrings(&lines);
            const auto offset = lines.m_usSize - fields.size() - 1;
            assert(lines.m_usSize >= fields.size() + 1);
            for (unsigned i = 0; i < offset; ++i)
                _NiFree_00aa10f0(const_cast<char*>(lines.m_pBase[i]));
            checkViewerText(lines.m_pBase[offset], title);
            unsigned i = static_cast<unsigned>(offset) + 1;
            for (auto expected : fields)
                checkViewerText(lines.m_pBase[i++], expected);
        };
        view(vertex, "--- NiVertexColorProperty ---", {"Source Mode = SOURCE_IGNORE", "Lighting Mode = LIGHTING_E_A_D"});
        view(depth, "--- NiZBufferProperty ---", {"m_bZTest = true", "m_bZWrite = true", "Test Function = TEST_LESSEQUAL"});
        view(spec, "--- NiSpecularProperty ---", {"m_bSpec = false"});
        check(vertex, &NiVertexColorProperty::m_uiObjectFlags, 0x38, true);
        check(depth, &NiZBufferProperty::m_usFlags, 0x3f, true);
        check(spec, &NiSpecularProperty::m_uFlags, 1, false);
    }
    assert(NiRefObject::ms_lObjectCount == before);
}

void checkScenePropertyPasses()
{
    constexpr unsigned cached = 0x40000u;
    auto& lock = NiPropertyState::ms_kPropertyLock;
    const auto before = NiRefObject::ms_lObjectCount;
    struct Leaf final : NiAVObject {
        NiProperty* expected = nullptr;
        unsigned visits = 0;
        void UpdatePropertiesDownwardPass(NiPropertyState* state) override
        {
            assert(state && state->m_aspProps[NiProperty::SHADE] == expected);
            assert(expected && expected->GetRefCount() == 3);
            assert(NiPropertyState::ms_kPropertyLock.m_uiRecursionCount == 1);
            ++visits;
            NiAVObject::UpdatePropertiesDownwardPass(state);
        }
    };
    {
        ControllerTrace trace;
        NiPointer<NiNode> root(new NiNode(3)), branch(new NiNode(1));
        NiPointer<NiProperty> outer(new NiShadeProperty), inner(new NiShadeProperty);
        auto* controller = new TracedTimeController(trace, 'P');
        controller->IncRefCount();
        outer->m_spControllers = controller;
        root->AttachProperty(static_cast<NiObject*>(outer.m_pObject));
        branch->AttachProperty(static_cast<NiObject*>(inner.m_pObject));
        auto* leaf = new Leaf;
        auto* sibling = new Leaf;
        leaf->expected = inner.m_pObject;
        sibling->expected = outer.m_pObject;
        root->AddObjectAt(0, branch.m_pObject);
        root->AddObjectAt(2, sibling);
        branch->AddObjectAt(0, leaf);
        for (int pass = 0; pass < 2; ++pass) {
            branch->m_uFlags |= cached;
            root->m_uFlags &= ~cached;
            if (!pass)
                root->UpdateProperties(); // Sparse children; sibling sees the outer state.
            else
                leaf->UpdateProperties(); // The upward state must survive both parents.
            assert(root->m_uFlags & cached);
            assert(!(branch->m_uFlags & cached));
            assert(outer->GetRefCount() == 2 && inner->GetRefCount() == 2);
            assert(!lock.m_uiOwningThreadID && !lock.m_uiRecursionCount);
        }
        assert(leaf->visits == 2 && sibling->visits == 1);
        Leaf detached;
        detached.expected = inner.m_pObject;
        detached.PreAttachUpdateProperties(branch.m_pObject);
        assert(detached.visits == 1 && !detached.m_pkParent);
        assert(outer->GetRefCount() == 2 && inner->GetRefCount() == 2);
        assert(!lock.m_uiOwningThreadID && !lock.m_uiRecursionCount);

        // After detaching a local override, both traversal directions must
        // inherit the parent's shade without disturbing the sibling.
        branch->RemoveProperty(NiProperty::SHADE);
        assert(inner->GetRefCount() == 1);
        leaf->expected = outer.m_pObject;
        root->NiAVObject::UpdateProperties();
        leaf->NiAVObject::UpdateProperties();
        assert(leaf->visits == 4 && sibling->visits == 2);
        assert(outer->GetRefCount() == 2 && inner->GetRefCount() == 1);
        assert(!lock.m_uiOwningThreadID && !lock.m_uiRecursionCount);
    }
    assert(NiRefObject::ms_lObjectCount == before);
}

void checkQueuedChildren()
{
    const auto live = NiRefObject::ms_lObjectCount;
    {
        NiPointer<NiNode> parent(new NiNode(0));
        NiPointer<NiSwitchNode> sw(new NiSwitchNode);
        NiPointer<NiNode> left(new NiNode(0)), right(new NiNode(0));
        parent->AddObjectAt(0, left.m_pObject);
        parent->AddObjectAt(3, right.m_pObject);
        unsigned visited = 0;
        auto recurse = [&](NiAVObject* child) {
            visited = visited * 10 + (child == left.m_pObject ? 1 : 2);
            return child == right.m_pObject;
        };
        auto submit = [](NiTriBasedGeom*) { assert(false); return false; };
        auto walk = [&](NiAVObject* node) {
            visited = 0;
            return VisitQueuedChildren(node, recurse, submit);
        };
        assert(walk(nullptr) && !visited);
        assert(!walk(parent.m_pObject) && !visited);
        assert(UseSingleLightList(parent.m_pObject) == (DAT_011f4288.m_fRadius < 150.0f));
        parent->EnsureWorldBound();
        auto& radius = reinterpret_cast<NiBound*>(parent->m_kWorldBound)->m_fRadius;
        radius = 0.0f;
        assert(!walk(parent.m_pObject) && !visited);
        radius = 150.0f;
        assert(!UseSingleLightList(parent.m_pObject));
        radius = 149.99f;
        assert(UseSingleLightList(parent.m_pObject));
        const auto oldFlags = parent->m_uFlags;
        const auto oldRefs = parent->GetRefCount();
        for (unsigned bit = 0; bit < 32; ++bit) {
            const unsigned mask = 1u << bit;
            parent->SetBit(true, mask);
            assert(parent->HasAnyFlags(mask) && parent->m_uFlags == (oldFlags | mask));
            parent->SetBit(false, mask);
            assert(!parent->HasAnyFlags(mask) && parent->m_uFlags == (oldFlags & ~mask));
            parent->m_uFlags = oldFlags;
        }
        parent->SetBit(true, 0x80000002u);
        parent->SetAppCulled(false);
        assert(!parent->GetAppCulled_00456610() && parent->HasAnyFlags(3u));
        assert(!parent->HasAnyFlags(0u));
        parent->SetAppCulled(true);
        parent->SetAppCulled(true);
        assert(parent->GetAppCulled_00456610() && parent->m_uFlags == (oldFlags | 0x80000003u));
        assert(!walk(parent.m_pObject) && !visited);
        parent->SetAppCulled(false);
        assert(parent->m_uFlags == ((oldFlags | 0x80000002u) & ~1u) && parent->GetRefCount() == oldRefs);
        parent->m_uFlags = oldFlags & ~1u;
        radius = -1.0f;
        assert(!walk(parent.m_pObject) && visited == 12); // False does not stop the second visit.
        parent->ReplaceNthObject(0, nullptr);
        parent->ReplaceNthObject(3, nullptr);
        sw->ReplaceNthObject(0, left.m_pObject);
        sw->ReplaceNthObject(3, right.m_pObject);
        sw->EnsureWorldBound();
        reinterpret_cast<NiBound*>(sw->m_kWorldBound)->m_fRadius = 1.0f;
        const auto refs = right->GetRefCount();
        for (int invalid : {-1, 1, 2, 4, 65536})
        {
            sw->m_iIndex = invalid;
            assert(!sw->GetActiveChild());
            assert(walk(sw.m_pObject) && !visited);
        }
        sw->m_iIndex = 0;
        assert(sw->GetActiveChild() == left.m_pObject);
        assert(!walk(sw.m_pObject) && visited == 1);
        sw->m_iIndex = 3;
        assert(sw->GetActiveChild() == right.m_pObject);
        assert(walk(sw.m_pObject) && visited == 2);
        assert(right->GetRefCount() == refs);

        NiNode* base = sw.m_pObject;
        auto& revisions = sw->m_kChildRevID;
        assert(revisions.m_usSize == 4 && revisions.m_usESize == 0);
        revisions.SetAt(0, 12u);
        revisions.SetAt(3, 99u);
        sw->m_uiRevID = 6;
        NiPointer<NiAVObject> result;
        base->ReplaceNthObject2(0, left.m_pObject, &result.m_pObject);
        assert(result.m_pObject == left.m_pObject && sw->m_uiRevID == 1);
        assert(!revisions.m_pBase[0] && revisions.m_pBase[3] == 99 && revisions.m_usESize == 1);
        assert(sw->GetActiveChild() == right.m_pObject);
        base->RemoveObject(left.m_pObject);
        assert(sw->m_iIndex == 3 && !left->m_pkParent);
        base->AttachChildInAvailableSlot(left.m_pObject, true);
        assert(base->GetChildAt(0) == left.m_pObject && base->GetNumChildren() == 4);
        assert(revisions.m_usSize == 5 && revisions.m_pBase[3] == 99);
        base->RemoveNthObject2(3, &result.m_pObject);
        assert(result.m_pObject == right.m_pObject && !right->m_pkParent);
        assert(sw->m_iIndex == -1 && !sw->GetActiveChild());
        assert(!revisions.m_pBase[3] && !revisions.m_usESize && revisions.m_usSize == 5);
        assert(left->GetRefCount() == 2 && right->GetRefCount() == 2);
        sw->m_iIndex = 0;
        revisions.SetAt(0, 55u);
        base->RemoveObject2(left.m_pObject, &result.m_pObject);
        assert(sw->m_iIndex == -1 && !revisions.m_usESize && !left->m_pkParent);
        assert(result.m_pObject == left.m_pObject && right->GetRefCount() == 1);
        base->RemoveNthObject2(99, &result.m_pObject);
        assert(!result.m_pObject && left->GetRefCount() == 1);
        base->ReplaceNthObject(5, right.m_pObject);
        sw->m_iIndex = 5;
        revisions.SetAt(5, 7u);
        base->ReplaceNthObject(5, nullptr);
        assert(sw->m_iIndex == 5 && !sw->GetActiveChild() && revisions.m_usSize == 6);
        base->RemoveNthObject(5);
        assert(sw->m_iIndex == -1 && revisions.m_usSize == 5);
        std::puts("Win32 switch: revisions, hole reuse, active selection and retained references passed");
    }
    assert(live == NiRefObject::ms_lObjectCount);
}

void checkCaravanUpdates()
{
    // The test only needs the Win32 slot layout. Use actual Gamebryo objects
    // to observe each translation and its following downward update.
    struct Card final : NiAVObject {
        unsigned index = 0;
        unsigned* next = nullptr;
        float z = 0;
        Card* other = nullptr;
        void UpdateDownwardPass(NiUpdateData& packet, unsigned flags) override
        {
            assert(!flags && next && *next == index);
            ++*next;
            assert(packet.fTime == 0 && !packet.pad1 && !packet.pad2 &&
                   !packet.pad3 && !packet.pad4 && !packet.pad5);
            assert(m_kLocal.m_Translate.x == 0 && m_kLocal.m_Translate.y == 0);
            assert(m_kLocal.m_Translate.z == z);
            if (other)
                assert(other->m_kLocal.m_Translate.z == z);
            packet.pad1 = 1; // Each following call must construct a fresh packet.
        }
    } cards[7];
    CaravanMenu menu{};
    unsigned next = 0;
    for (int track : {0, 5})
    {
        for (unsigned i = 0; i < 7; ++i)
        {
            menu.tracks[track][i] = &cards[i];
            cards[i].index = i;
            cards[i].next = &next;
            cards[i].z = 3;
        }
        next = 0;
        menu.SelectWholeTrack(track);
        assert(next == 7);
        for (auto& card : cards)
            card.z = 0;
        next = 0;
        menu.DeselectWholeTrack(track);
        assert(next == 7);
        for (auto& slot : menu.tracks[track])
            slot = nullptr;
    }
    menu.markers[0] = &cards[0];
    menu.markers[1] = &cards[1];
    cards[0].other = &cards[1];
    cards[0].z = cards[1].z = -100;
    next = 0;
    menu.DeselectTrackCard();
    assert(next == 2);
    std::puts("Win32 Caravan: outer tracks, fresh update packets, two-marker translation order passed");
}

void checkSceneUpdateDispatch()
{
    const auto live = NiRefObject::ms_lObjectCount;
    {
        struct UpdatingNode final : NiNode {
            UpdatingNode() : NiNode(0) {}
            NiUpdateData* seen = nullptr;
            void UpdateDownwardPass(NiUpdateData& packet, unsigned flags) override
            {
                assert(!flags && !seen && packet.fTime == 12.5f);
                assert(packet.pad1 && !packet.pad2 && !packet.pad3);
                seen = &packet;
                packet.pad3 = 1;
            }
        } node;
        NiUpdateData timed(12.5f, true, false);
        node.Update(timed); // The inherited call must forward the same mutable packet.
        assert(node.seen == &timed && timed.pad3 == 1);

        struct Parent final : NiNode {
            Parent() : NiNode(0) {}
            unsigned visits = 0;
            void UpdateWorldBound() override { ++visits; m_pkParent = nullptr; }
        } first, second;
        struct Child final : NiAVObject {
            unsigned full = 0, selected = 0;
            NiNode* next = nullptr;
            void UpdateDownwardPass(NiUpdateData&, unsigned flags) override
            {
                assert(!flags && m_pkParent);
                ++full;
                m_pkParent = next;
            }
            void UpdateSelectedDownwardPass(NiUpdateData&, unsigned flags) override
            {
                assert(!flags);
                ++selected;
            }
        } child;
        NiUpdateData data;
        child.next = &second;
        child.PreAttachUpdate(&first, data);
        assert(child.full == 1 && !child.m_pkParent && !first.visits && !second.visits);
        child.m_pkParent = &first;
        child.Update(data); // Read the changed parent, not the original one.
        assert(child.full == 2 && !child.selected && !first.visits && second.visits == 1);
        second.m_pkParent = &first;
        child.UpdateSelected(data); // Capture the grandparent before UpdateWorldBound.
        assert(child.full == 2 && child.selected == 1 && first.visits == 1 && second.visits == 2);
        child.CompleteAttachUpdate();
        assert(first.visits == 1 && second.visits == 3);
        child.FinalizeAttachUpdate(&first);
        assert(!child.m_pkParent);
    }
    assert(NiRefObject::ms_lObjectCount == live);
}

void checkPropertyTraversal()
{
    auto& lock = NiPropertyState::ms_kPropertyLock;
    const auto before = NiRefObject::ms_lObjectCount;
    {
        NiPointer<NiNode> node(new NiNode(0));
        NiPropertyState parent;
        NiPropertyState* result = nullptr;
        node->PushLocalProperties(&parent, true, result);
        assert(result == &parent && !lock.m_uiOwningThreadID);
        NiPointer<NiProperty> first(new NiShadeProperty), second(new NiShadeProperty);
        NiPointer<NiProperty> depth(new NiZBufferProperty), vertex(new NiVertexColorProperty);
        NiPointer<NiProperty> specular(new NiSpecularProperty);
        parent.SetSlot(nullptr);
        for (auto* item : {depth.m_pObject, vertex.m_pObject, specular.m_pObject}) {
            parent.SetSlot(item);
            assert(item->GetRefCount() == 1);
        }
        for (auto* p : parent.m_aspProps)
            assert(!p);
        parent.SetSlot(second.m_pObject);
        parent.SetSlot(second.m_pObject);
        assert(second->GetRefCount() == 2);
        node->AttachProperty(static_cast<NiObject*>(first.m_pObject));
        node->AttachProperty(static_cast<NiObject*>(second.m_pObject));
        assert(node->GetProperty(NiProperty::SHADE) == second.m_pObject);
        lock.Lock(nullptr);
        node->PushLocalProperties(&parent, true, result);
        assert(lock.m_uiRecursionCount == 1);
        lock.Unlock();
        assert(result && result != &parent && result->m_aspProps[3] == first.m_pObject);
        assert(parent.m_aspProps[3] == second.m_pObject);
        assert(first->GetRefCount() == 3 && second->GetRefCount() == 3);
        result->~NiPropertyState();
        g_memoryManager.Deallocate(result);
        assert(first->GetRefCount() == 2 && second->GetRefCount() == 3);
        node->PushLocalProperties(&parent, false, result);
        assert(result == &parent && parent.m_aspProps[3] == first.m_pObject);
        assert(first->GetRefCount() == 3 && second->GetRefCount() == 2);
        assert(!lock.m_uiOwningThreadID && !lock.m_uiRecursionCount);
    }
    assert(NiRefObject::ms_lObjectCount == before);
}

void checkPropertyLock()
{
    auto& lock = NiPropertyState::ms_kPropertyLock;
    static_assert(sizeof(RecursiveSpinLock) == 32 && alignof(RecursiveSpinLock) == 32);
    assert(reinterpret_cast<uintptr_t>(&lock) % 32 == 0);
    assert(!lock.m_uiOwningThreadID && !lock.m_uiRecursionCount);
    lock.Lock(nullptr);
    const unsigned owner = lock.m_uiOwningThreadID;
    assert(owner && lock.m_uiRecursionCount == 1);
    lock.Lock(nullptr);
    assert(lock.m_uiOwningThreadID == owner && lock.m_uiRecursionCount == 2);

    // Test the nonblocking path on both sides of the first release. The
    // worker must not acquire until the outermost acquisition is released.
    std::atomic<int> phase{0};
    std::thread worker([&] {
        assert(!lock.TryLock());
        phase = 1;
        while (phase != 2)
            std::this_thread::yield();
        assert(!lock.TryLock());
        phase = 3;
        lock.Lock(nullptr);
        const unsigned second = lock.m_uiOwningThreadID;
        assert(second && second != owner && lock.m_uiRecursionCount == 1);
        assert(lock.TryLock());
        assert(lock.m_uiRecursionCount == 2);
        lock.Unlock();
        assert(lock.m_uiOwningThreadID == second && lock.m_uiRecursionCount == 1);
        lock.Unlock();
    });
    while (phase != 1)
        std::this_thread::yield();
    lock.Unlock();
    assert(lock.m_uiOwningThreadID == owner && lock.m_uiRecursionCount == 1);
    phase = 2;
    while (phase != 3)
        std::this_thread::yield();
    lock.Unlock();
    worker.join();
    assert(!lock.m_uiOwningThreadID && !lock.m_uiRecursionCount);
    assert(lock.TryLock());
    assert(lock.m_uiOwningThreadID == owner && lock.m_uiRecursionCount == 1);
    lock.Unlock();
}

void checkPropertyState()
{
    static_assert(sizeof(NiPropertyState) == 7 * sizeof(NiProperty*));
    const auto live = NiRefObject::ms_lObjectCount;
    assert(!NiAlphaProperty::GetDefault() && !NiShadeProperty::GetDefault());
    {
        NiPropertyState empty;
        for (auto* p : empty.m_aspProps)
            assert(!p);
        NiAlphaProperty__SDMInit();
        NiShadeProperty__SDMInit();
        auto* alpha = NiAlphaProperty::GetDefault();
        auto* shade = NiShadeProperty::GetDefault();
        NiPropertyState state;
        assert(state.m_aspProps[0] == alpha && state.m_aspProps[3] == shade);
        assert(alpha->GetRefCount() == 2 && shade->GetRefCount() == 2);
        for (unsigned i : {1u, 2u, 4u, 5u, 6u}) assert(!state.m_aspProps[i]);
        state.Reset();
        assert(alpha->GetRefCount() == 2 && shade->GetRefCount() == 2);
        NiPropertyState copied(state);
        assert(alpha->GetRefCount() == 3 && shade->GetRefCount() == 3);
        empty = copied;
        empty = empty;
        assert(alpha->GetRefCount() == 4 && shade->GetRefCount() == 4);
        NiAlphaProperty__SDMInit();
        state.Reset();
        assert(state.m_aspProps[0] == NiAlphaProperty::GetDefault());
        assert(copied.m_aspProps[0] == alpha && alpha->GetRefCount() == 2);
        NiAlphaProperty__SDMShutdown();
        NiShadeProperty__SDMShutdown();
        assert(state.m_aspProps[0]->GetRefCount() == 1 && shade->GetRefCount() == 3);
        copied.Reset();
        for (auto* p : copied.m_aspProps)
            assert(!p);
        assert(alpha->GetRefCount() == 1 && shade->GetRefCount() == 2);
    }
    assert(NiRefObject::ms_lObjectCount == live);

    // A test property per slot makes accidental copies, a reset of slot 6,
    // and release in reverse order visible.
    struct Tracked final : NiProperty {
        unsigned index;
        std::string& order;
        Tracked(unsigned n, std::string& log) : index(n), order(log) {}
        enum NiProperty::Type GetType() const override { return static_cast<enum NiProperty::Type>(index); }
        ~Tracked() override { order += static_cast<char>('0' + index); }
    };
    std::string order;
    {
        NiPropertyState source;
        for (unsigned i = 0; i != NiProperty::COUNT; ++i) {
            auto* p = new Tracked(i, order);
            p->IncRefCount();
            source.m_aspProps[i] = p;
        }
        {
            NiPropertyState copy(source);
            NiPropertyState assigned;
            assigned = source;
            assigned = copy;
            for (unsigned i = 0; i != NiProperty::COUNT; ++i) {
                assert(source.m_aspProps[i] == copy.m_aspProps[i]);
                assert(copy.m_aspProps[i] == assigned.m_aspProps[i]);
                assert(source.m_aspProps[i]->GetRefCount() == 3);
            }
            assigned.Reset();
            for (unsigned i = 0; i != NiProperty::WIREFRAME; ++i)
                assert(!assigned.m_aspProps[i] && source.m_aspProps[i]->GetRefCount() == 2);
            assert(assigned.m_aspProps[6] == source.m_aspProps[6] && source.m_aspProps[6]->GetRefCount() == 3);
        }
        for (auto* p : source.m_aspProps)
            assert(p->GetRefCount() == 1);
        assert(order.empty());
    }
    assert(order == "0123456" && NiRefObject::ms_lObjectCount == live);
}

void checkTextureMapNames()
{
    const char* expected[] = {
        "Base", "Dark", "Detail", "Gloss", "Glow", "Bump", "Normal", "Parallax", "Decal", "Shader"
    };
    NiFixedString held[10];
    long before[10];
    auto count = [](const NiFixedString& name) {
        return *reinterpret_cast<const long*>(NiGlobalStringTable::GetRealBufferStart(name.m_kHandle));
    };
    auto& names = NiTexturingProperty::ms_kTextureMapNames;
    for (unsigned i = 0; i < 10; ++i) {
        assert(!names[i].m_kHandle);
        held[i].m_kHandle = NiGlobalStringTable::AddString(expected[i]);
        before[i] = count(held[i]);
    }
    for (int cycle = 0; cycle < 2; ++cycle) {
        NiTexturingProperty::InitializeMapNames();
        NiTexturingProperty::InitializeMapNames();
        for (unsigned i = 0; i < 10; ++i) {
            assert(names[i].m_kHandle == held[i].m_kHandle);
            assert(count(held[i]) == before[i] + 1);
        }
        NiTexturingProperty__SDMShutdown();
        NiTexturingProperty__SDMShutdown();
        for (unsigned i = 0; i < 10; ++i)
            assert(!names[i].m_kHandle && count(held[i]) == before[i]);
    }
}

void checkRange()
{
    const char* name = "NiRangeLODData";
    assert(!FnvNif::FindFactory(name));
    assert(NiStream::RegisterObjectLoader(name, CreateRangeLODData) == 0);
    const auto factory = FnvNif::FindFactory(name);
    assert(factory == CreateRangeLODData);
    NiPointer<NiObject> created(factory());
    NiStream::UnregisterObjectLoader(name);
    assert(!FnvNif::FindFactory(name));
    assert(created->GetRTTI() == &NiRangeLODData::ms_RTTI);
    assert(created->GetRTTI()->m_pkBaseRTTI == &NiLODData::ms_RTTI);
    auto& range = *static_cast<NiRangeLODData*>(created.m_pObject);
    assert(range.GetLODIndex(1) == -1);
    RangeIO io;
    NiStream stream;
    stream.m_pkIstr = &io;
    created->LoadBinary(stream);
    stream.m_pkIstr = nullptr;
    assert(io.GetPosition() == sizeof(io.words) && range.m_uiRangeCount == 2);
    assert(range.m_kCenter.x == 1 && range.m_kCenter.y == -2 && range.m_kCenter.z == 3);
    assert(range.GetLODIndex(-1) == 0 && range.GetLODIndex(1) == 1 && range.GetLODIndex(9) == 1);
    range.m_kWorldCenter.y = 14;
    range.m_pRanges[1].m_fWorldNear = 20;
    io.m_uiAbsoluteCurrentPos = 0;
    stream.m_pkOstr = &io;
    created->SaveBinary(stream);
    stream.m_pkOstr = nullptr;
    assert(io.GetPosition() == sizeof(io.saved) && !std::memcmp(io.words, io.saved, sizeof(io.words)));
    NiPointer<NiLODData> duplicate(range.Duplicate());
    auto& copy = *static_cast<NiRangeLODData*>(duplicate.m_pObject);
    assert(copy.m_pRanges != range.m_pRanges && range.IsEqual(&copy));
    assert(copy.m_kWorldCenter.y == 0 && copy.m_pRanges[1].m_fWorldNear == 20);
    NiRangeLODData clone;
    range.CopyTo(&clone, nullptr);
    assert(clone.m_kWorldCenter.y == 14 && clone.m_pRanges != range.m_pRanges);
    copy.m_pRanges[1].m_fFarPlane = 99;
    assert(!range.IsEqual(&copy) && range.m_pRanges[1].m_fFarPlane == 20);
    range.SetRangeCount(1);
    assert(range.m_pRanges[0].m_fFarPlane == 10);
    range.SetRangeCount(0);
    assert(!range.m_pRanges && !range.m_uiRangeCount);
}

static void checkProcessorTransforms()
{
    using namespace NiProcessorSpecificCode;
    assert(!identified && !processor);
    assert(TransformPoints == NiProcessorSpecificCode_TransformPointsBasic);
    assert(TransformVectors == NiProcessorSpecificCode_TransformVectorsBasic);

    NiTransform xf;
    const float rows[3][3] = {{2, -1, 3}, {0, 4, 1}, {-3, 2, 0}};
    std::memcpy(xf.m_Rotate.m_pEntry, rows, sizeof(rows));
    xf.m_fScale = -2;
    xf.m_Translate = NiPoint3(13, 5, 20);
    const NiPoint3 src[] = {NiPoint3(1, 2, 3), NiPoint3(-2, 1, 4)};
    const NiPoint3 sentinel(99, 101, 103);
    auto check = [](const NiPoint3& p, float x, float y, float z) {
        assert(p.x == x && p.y == y && p.z == z);
    };
    auto checkBatch = [&]() {
        NiPoint3 dst[] = {sentinel, sentinel, sentinel, sentinel};
        TransformPoints(0, nullptr, dst, &xf);
        TransformVectors(0, nullptr, dst, &xf.m_Rotate);
        check(dst[0], 99, 101, 103);
        TransformPoints(2, src, dst + 1, &xf);
        check(dst[1], -5, -17, 18);
        check(dst[2], -1, -11, 4);
        check(dst[0], 99, 101, 103);
        check(dst[3], 99, 101, 103);
        TransformVectors(2, src, dst + 1, &xf.m_Rotate);
        check(dst[1], 9, 11, 1);
        check(dst[2], 7, 8, 8);
        check(dst[0], 99, 101, 103);
        check(dst[3], 99, 101, 103);
    };
    checkBatch();
    NiProcessorSpecificCode_OptimizeMainEngineForProcessor();
    assert(identified && processor >= 0 && processor <= 6);
    const int detected = processor;
    checkBatch();
    for (int level = -1; level <= 7; ++level)
    {
        processor = level;
        NiProcessorSpecificCode_OptimizeMainEngineForProcessor();
        const bool fast = level >= 1 && level <= 6;
        assert(processor == level);
        assert(TransformPoints == (fast ? NiTransformPointsPentium : NiProcessorSpecificCode_TransformPointsBasic));
        assert(TransformVectors == (fast ? NiTransformVectorsPentium : NiProcessorSpecificCode_TransformVectorsBasic));
        checkBatch();
    }
    processor = detected;
    NiProcessorSpecificCode_OptimizeMainEngineForProcessor();
    std::puts("Win32 processor dispatch: basic defaults, CPUID, levels -1..7, points and vectors passed");
}

void checkNiObject()
{
    const auto live = NiRefObject::ms_lObjectCount;
    checkMemory();
    checkPointMath();
    checkMatrixMath();
    checkProcessorTransforms();
    checkMatrixStreams();
    std::puts("Win32 math: shared point table, matrix products, rotations and binary streams passed");
    std::puts("Win32 NiMemObject: early allocation, raw storage, constructor failure and array deletion passed");
    checkSceneHandles();
    checkSceneTypeIdentity();
    std::puts("Win32 scene RTTI: identity, nulls, ancestry, query count and borrowed casts passed");
    checkSkinBones();
    std::puts("Win32 skin bone transform, bound and vertex weight comparisons passed");
    checkSceneEquality();
    checkLocalTranslationAndScale();
    std::puts("Win32 local translation: point, pointer, self-copy and unchanged neighboring state passed");
    checkNodeOverrides();
    std::puts("Win32 node overrides: fade tail call, static bounds, culling and lifetime passed");
    std::puts("Win32 scene equality: transforms, culling, property order and sparse child dispatch passed");
    checkLegacySceneLoadFlags();
    std::puts("Win32 legacy NIF flags: version cutoff, object table, sparse descendants and parent filter passed");
    std::puts("Win32 scene handles: name collision, self-assignment, sweep and final release passed");
    checkSceneControllers();
    checkFaceNodeClone();
    checkSceneCulling();
    checkObjectNetEquality();
    std::puts("Win32 NiObjectNET: type, name, selected data, order and controller comparisons passed");
    checkAlphaFlags();
    std::puts("Win32 NiAlphaProperty: 16 flag bits, blending, testing, sorting and threshold isolation passed");
    checkPropertyStreams();
    checkOrderedStream();
    checkFadeViewer();
    std::puts("Win32 scene viewers: typed nodes, transformed bounds, fade flags and BSX dispatch passed");
    std::puts("Win32 BSOrderedNode: versioned load, exact save bytes and truncation passed");
    std::puts("Win32 NiShadeProperty: load, link, register and exact output bytes passed");
    std::puts("Win32 NiAlphaProperty: inherited flags, direct flags and truncated records passed");
    std::puts("Win32 scene: controller gates, update order, visibility dispatch and child traversal passed");
    checkViewerStrings();
    checkShaderViewer();
    checkShaderFades();
    std::puts("Win32 NiViewerStrings: 11 formatters, sphere, array growth and release passed");
    checkReferences();
    checkQueue();
    std::puts("Win32 NiRefObject: concurrent references, final deletion and queue cleanup passed");
    checkShadeFactory();
    checkLightCopies();
    checkCameraFactory();
    std::puts("Win32 NiCamera: factory, clone, projection, look-at, viewer and nine stream versions passed");
    checkCollisionOwnership();
    std::puts("Win32 NiCollisionObject: attachment, clone ownership, link IDs, viewer and cleanup passed");
    checkCollisionModes();
    checkCollisionTags();
    checkUnionVolumes();
    checkSphereVolumes();
    checkSphereConverters();
    checkBoxVolumes();
    checkBoxFit();
    checkHalfSpaceVolumes();
    checkCapsuleVolumes();
    checkSegmentQueries();
    checkTriangleDispatch();
    checkTriangleDistances();
    checkParallelogramDistances();
    checkTriangleIntersectors();
    checkTriangleContacts();
    checkBoxFrustum();
    checkBoxContacts();
    checkVolumeTests();
    checkVolumeFind();
    checkOBBTree();
    checkOBBCallbacks();
    checkPickTraversal();
    checkPickStreams();
    checkGeometryBuffers();
    checkMeshMath();
    checkMeshRecords();
    checkDynamicMeshRecords();
    checkBaseShader();
    checkGeometryTransforms();
    checkGeometryWorld();
    checkPostLinkAndBillboards();
    checkSkinInstances();
    checkSkinData();
    checkSkinClones();
    checkCapsuleContacts();
    checkHalfSpaceContacts();
    std::puts("Win32 collision mode helpers: five versions, mode conversion and keep flags passed");
    checkControllerCopies();
    std::puts("Win32 controller copy: timings, mapped target type, next pointer and ownership passed");
    std::puts("Win32 light factories: point, directional, ambient, shared clones and property order passed");
    std::puts("Win32 NiShadeProperty: real loader, clone, flags, shared default and destruction passed");
    checkAlphaFactory();
    std::puts("Win32 NiAlphaProperty: shared, forced and controlled clones, equality, viewer and default lifetime passed");
    checkPropertyLock();
    checkPropertyTraversal();
    checkScenePropertyPasses();
    checkSceneUpdateDispatch();
    checkCaravanUpdates();
    checkTempNodes();
    checkSceneProcessClone();
    std::puts("Win32 clone traversal: source order, false entry, sharing and repeated dispatch passed");
    checkScreenLOD();
    std::puts("Win32 screen LOD: projection, thresholds, bounds, copy, stream and cleanup passed");
    checkLODNodeStreams();
    checkLODNodeSelection();
    std::puts("Win32 LOD node: factory, streams, distance, selection, clone and cleanup passed");
    checkSwitchUpdates();
    std::puts("Win32 switch updates: controller traversal, full, selected and rigid passes passed");
    checkSwitchVisibility();
    std::puts("Win32 switch visibility: revisions, culling, active bounds and viewer passed");
    checkSwitchClone();
    std::puts("Win32 node clones: sparse children, independent parents, shared shade and switch state passed");
    checkSortAdjustStreams();
    checkSortAdjustVisibility();
    std::puts("Win32 sort adjust: factory, stream, clone, nested geometry and visible-set replacement passed");
    checkSwitchFactory();
    std::puts("Win32 switch: factory, packed flags, typed records and short reads passed");
    checkQueuedChildren();
    std::puts("Win32 queued lights: sparse siblings, switch selection and radius gates passed");
    checkNodeUpdates();
    std::puts("Win32 NiNode: four passes, growth, mask changes, empty/fixed bounds and sphere merges passed");
    std::puts("Win32 scene updates: inherited state, sibling isolation, attachment and parent dispatch passed");
    checkOtherPropertyTypes();
    std::puts("Win32 vertex color, Z buffer and specular: type, flags, equality, clones and viewers passed");
    std::puts("Win32 local properties: ignored types, reuse, copy, nested lock and last match passed");
    std::puts("Win32 NiPropertyState: recursive ownership, contention and handoff passed");
    checkPropertyState();
    std::puts("Win32 NiPropertyState: defaults, seven-slot copy, reset, replace and release order passed");
    checkTextureMapNames();
    std::puts("Win32 NiTexturingProperty: all ten map names and reference counts passed two cycles");
    checkRange();
    assert(NiRefObject::ms_lObjectCount == live);
    std::puts("Win32 range LOD: factory, payload, copy, resize and cleanup passed");
    {
        NiObject base;
        assert(base.GetRTTI() == &NiObject::ms_RTTI && base.IsEqual(&base));
        assert(!base.IsEqual(nullptr));
        GroupInput input;
        NiStream stream;
        stream.m_pkIstr = &input;
        input.value = 1;
        stream.LoadObjectGroups(); // One group with one byte of storage.
        assert(input.GetPosition() == 8 && stream.m_kGroups.m_usSize == 2);
        auto* group = stream.GetObjectGroup(1);
        assert(group && group->m_uiSize == 1 && !stream.GetObjectGroup(0));
        try {
            stream.GetObjectGroup(stream.m_kGroups.m_usSize);
            std::abort();
        } catch (const std::runtime_error&) {
            assert(stream.GetObjectGroup(1) == group);
        }
        auto* probe = new LODProbe;
        NiObject* object = probe;
        assert(!std::strcmp(object->GetRTTI()->m_pcName, "NiLODData"));
        assert(object->GetRTTI()->m_pkBaseRTTI == base.GetRTTI());
        assert(!base.IsEqual(probe) && object->IsEqual(probe));
        assert(object->RegisterStreamables(stream) && !object->RegisterStreamables(stream));
        assert(object->GetRefCount() == 1);

        for (unsigned version : {0x05000005u, 0x0a010072u}) {
            stream.m_uiNifFileVersion = version;
            object->LoadBinary(stream);
            assert(!probe->assignments && input.GetPosition() == 8);
        }
        stream.m_uiNifFileVersion = 0x05000006;
        object->LoadBinary(stream);
        assert(probe->assignments == 1 && probe->group == group && input.GetPosition() == 12);
        stream.m_uiNifFileVersion = 0x0a010071;
        input.value = 2;
        object->LoadBinary(stream);
        assert(probe->assignments == 1 && probe->group == group && input.GetPosition() == 16);
        input.value = 0;
        input.available = 2;
        object->LoadBinary(stream);
        assert(probe->assignments == 1 && probe->group == group && input.GetPosition() == 18);
        input.available = 4;
        object->LoadBinary(stream);
        assert(probe->assignments == 2 && !probe->group && input.GetPosition() == 22);
        stream.m_pkIstr = nullptr;
    }
    assert(NiRefObject::ms_lObjectCount == live);
    std::puts("Win32 NiObject: RTTI, registration, version gates, group reads and final release passed");
}
}
