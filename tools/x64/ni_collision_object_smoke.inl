#include "NiCollisionObject.h"
#include "NiCollisionDataStream.h"
#include "NiBoundingVolumeStream.h"
#include "NiTriangleTest.h"
#include "NiBoxFrustum.h"
#include "fnv_marker_overlap.h"
#include "NiTrigon.h"
#include "NiSegmentQueries.h"
#include "NiTriIntersector.h"
#include "NiBoxIntersector.h"
#include "NiCapsuleIntersector.h"
#include "NiBoxQueries.h"
#include "NiVolumeQueries.h"
#include <cfloat>
#include "NiUnionBV.h"
#include "NiSphereBV.h"
#include "NiBoxBV.h"
#include "NiCapsuleBV.h"
#include "NiHalfSpaceBV.h"
#include "NiCollisionConvert.h"
#include "NiOBBNode.h"
#include "NiCollisionData.h"
#include "NiPick.h"
#include "NiPickTraversal.h"
#include "NiGeometryRTTI.h"
#include "NiCameraOrigin.h"
#include "NiSkinMatrices.h"
#include "NiShader.h"
#include "NiShaderRTTI.h"
#include "NiGeometryIterators.h"
#include "NiAdditionalGeometryData.h"
#include "NiGeometryBufferData.h"
#include "NiGeometryGroup.h"
#include "NiTriShapeDynamicData.h"
#include "NiTriStripsDynamicData.h"

namespace {
static_assert(sizeof(NiCollisionObject) == 0x0c && offsetof(NiCollisionObject, m_pkSceneObject) == 8);
static_assert(std::is_abstract_v<NiCollisionObject>);
static_assert(std::is_abstract_v<NiBoundingVolume> && sizeof(NiBoundingVolume) == 4);

// Record dispatch only. No concrete shape or payload is synthesized here.
int recordedVolumeTag;
NiStream* recordedStream;
template<int Tag>
NiBoundingVolume* __cdecl recordVolumeTag(NiStream& stream)
{
    assert(!recordedStream);
    recordedVolumeTag = Tag;
    recordedStream = &stream;
    return nullptr;
}

void checkCollisionTags()
{
    using namespace NiVolumeStream;
    Loader probes[] = {recordVolumeTag<Sphere>, recordVolumeTag<Box>, recordVolumeTag<Capsule>,
                       recordVolumeTag<LegacyLozenge>, recordVolumeTag<Union>, recordVolumeTag<HalfSpace>};
    static_assert(Count == 6);
    for (unsigned i = 0; i < Count; ++i)
    {
        assert(!loaders[i]);
        loaders[i] = probes[i];
    }
    for (int tag : {-2147483647 - 1, -1, 0, 1, 2, 3, 4, 5, 6, 2147483647})
    {
        CameraRecordIO input;
        std::memcpy(input.bytes, &tag, sizeof(tag));
        NiStream stream;
        stream.m_pkIstr = &input;
        recordedStream = nullptr;
        recordedVolumeTag = -1;
        assert(!NiBoundingVolume::CreateFromStream(stream));
        assert(input.GetPosition() == 4);
        const bool valid = tag >= 0 && tag < Count;
        assert(recordedStream == (valid ? &stream : nullptr));
        assert(recordedVolumeTag == (valid ? tag : -1));
        stream.m_pkIstr = nullptr;
    }
    for (auto& loader : loaders)
        loader = nullptr;
    recordedStream = nullptr;
    std::puts("Win32 volume dispatch: all six tags, signed bounds and stream identity passed");
}

void checkBoxFit()
{
    using namespace NiCollisionConvert;
    for (const auto& row : NiMatrix3::ZERO.m_pEntry)
        for (float value : row)
            assert(value == 0.0f);
    const NiPoint3 x(1,0,0), y(0,1,0), z(0,0,1);
    const NiPoint3 flat[] = {NiPoint3(0,4,2), NiPoint3(2,4,4), NiPoint3(10,4,12)};
    assert(!ConvertToBoxBV(0, flat) && !ConvertToBoxBV(3, nullptr));
    auto* one = ConvertToBoxBV(1, flat);
    const NiBoxBV expectedOne(NiPoint3(0.1f,0.1f,0.1f), flat[0], x, y, z);
    assert(one && one->IsEqual(expectedOne));
    auto* thin = ConvertToBoxBV(3, flat);
    const NiBoxBV expectedThin(NiPoint3(5,0.1f,5), NiPoint3(4,4,6), x, y, z);
    assert(thin && thin->IsEqual(expectedThin));

    // Center (1,1,0) gives the PC matrix [[2,2,0],[2,2,0],[0,0,0]].
    // Its XY axes are (1,-1)/sqrt(2) and (1,1)/sqrt(2). For point zero
    // the PC seeds (-2,-1,-3), *not* its projection on those axes.
    const NiPoint3 points[] = {NiPoint3(-1,0,-3), NiPoint3(3,2,3)};
    auto* fit = ConvertToBoxBV(2, points);
    assert(fit && fit->F3() == 1 && fit->IsDifferent(thin));
    const auto& bounds = fit->m_kBox;
    const float c = 1.0f / std::sqrt(2.0f);
    const auto nearValue = [](float a, float b) { return std::fabs(a - b) < 1e-5f; };
    assert(nearValue(bounds.m_akAxis[0].x, c) && nearValue(bounds.m_akAxis[0].y, -c));
    assert(nearValue(bounds.m_akAxis[1].x, c) && nearValue(bounds.m_akAxis[1].y, c));
    assert(nearValue(bounds.m_akAxis[2].z, 1.0f));
    assert(nearValue(bounds.m_afExtent[0], (c + 2) * 0.5f));
    assert(nearValue(bounds.m_afExtent[1], (3*c + 1) * 0.5f));
    assert(nearValue(bounds.m_afExtent[2], 3.0f));
    assert(nearValue(bounds.m_kCenter.x, 1 + c * (4*c - 3) * 0.5f));
    assert(nearValue(bounds.m_kCenter.y, 1 + c * (2*c + 1) * 0.5f));
    assert(nearValue(bounds.m_kCenter.z, 0.0f));
    delete fit;
    delete thin;
    delete one;
    assert(!FnvMemory::Size(fit) && !FnvMemory::Size(thin) && !FnvMemory::Size(one));
    std::puts("Win32 box fit: absent, single, flat, non-axis-aligned and cleanup passed");
}

// The half-space and capsule records transfer one four-byte scalar at a time.
void checkScalarTransfers(CameraRecordIO& input, CameraRecordIO& output)
{
    input.m_pfnRead = [](NiBinaryStream* s, void* dst, unsigned n, unsigned* sizes, unsigned count) {
        auto& io = *static_cast<CameraRecordIO*>(s);
        assert(n == 4 && count == 1 && sizes[0] == 4 && s->GetPosition() <= io.limit - n);
        std::memcpy(dst, io.bytes + s->GetPosition(), n);
        return n;
    };
    output.m_pfnWrite = [](NiBinaryStream* s, const void* src, unsigned n, unsigned* sizes, unsigned count) {
        auto& io = *static_cast<CameraRecordIO*>(s);
        assert(n == 4 && count == 1 && sizes[0] == 4 && s->GetPosition() <= io.limit - n);
        std::memcpy(io.bytes + s->GetPosition(), src, n);
        return n;
    };
}

void checkHalfSpaceVolumes()
{
    using namespace NiVolumeStream;
    assert(!loaders[HalfSpace]);
    loaders[HalfSpace] = NiHalfSpaceBV_CreateFromStream;
    struct Record { int tag; float data[7]; } record{5, {0,4,0,8, 1,9,2}};
    static_assert(sizeof(Record) == 32);
    CameraRecordIO input, output;
    input.limit = output.limit = sizeof(record);
    checkScalarTransfers(input, output);
    std::memcpy(input.bytes, &record, sizeof(record));
    NiStream stream;
    stream.m_pkIstr = &input;
    auto* volume = static_cast<NiHalfSpaceBV*>(NiBoundingVolume::CreateFromStream(stream));
    stream.m_pkIstr = nullptr;
    assert(volume && volume->F3() == 5 && !volume->GetWhichObjectIntersect() && input.GetPosition() == 32);
    stream.m_pkOstr = &output;
    volume->SaveBinary(stream);
    stream.m_pkOstr = nullptr;
    assert(output.GetPosition() == 32 && !std::memcmp(output.bytes, &record, sizeof(record)));

    auto* created = static_cast<NiHalfSpaceBV*>(volume->v6());
    auto* clone = static_cast<NiHalfSpaceBV*>(volume->Clone());
    const NiPoint3 zero = NiPoint3::ZERO, up(0,1,0);
    const NiHalfSpaceBV unit(zero, up), expected(NiPoint3(6,2,3), NiPoint3(0,3,0));
    assert(created && created->IsEqual(unit) && !std::memcmp(&created->m_kCenter, &zero, sizeof(zero)));
    assert(clone && clone->IsEqual(expected) && clone->IsDifferent(volume));
    assert(clone->m_kCenter.x == 1 && clone->m_kCenter.y == 9 && clone->m_kCenter.z == 2);
    created->Copy(*volume);
    assert(created->IsEqual(*clone) && !std::memcmp(&created->m_kCenter, &zero, sizeof(zero)));
    NiSphereBV sphere;
    assert(clone->IsDifferent(&sphere));
    NiTransform xf;
    const float rotation[3][3] = {{0,-1,0}, {1,0,0}, {0,0,1}};
    std::memcpy(xf.m_Rotate.m_pEntry, rotation, sizeof(rotation));
    xf.m_Translate = NiPoint3(6,7,8);
    xf.m_fScale = -2;
    created->v5(volume, &xf);
    assert(created->m_kHalfSpacePlane.m_kNormal == -4 && created->m_kHalfSpacePlane.m_fConstant == -40);
    assert(!std::memcmp(&created->m_kCenter, &zero, sizeof(zero)));
    clone->v5(clone, &xf);
    assert(clone->m_kHalfSpacePlane.m_kNormal == -1 && clone->m_kHalfSpacePlane.y == 0);
    assert(clone->m_kHalfSpacePlane.m_fConstant == -10 && clone->m_kCenter.y == 9);
    char prefix[] = "test";
    NiTPrimitiveArray<char*> lines;
    clone->AddViewerStrings(prefix, &lines);
    assert(lines.m_usSize == 1 && !std::strcmp(lines.m_pBase[0], "test = HALFSPACE_BV"));
    _NiFree_00aa10f0(lines.m_pBase[0]);
    delete volume;
    delete created;
    delete clone;
    assert(!FnvMemory::Size(volume) && !FnvMemory::Size(created) && !FnvMemory::Size(clone));
    loaders[HalfSpace] = nullptr;
    std::puts("Win32 half-space: raw stream, normalization, copy vs clone, world plane and cleanup passed");
}

void checkCapsuleVolumes()
{
    using namespace NiVolumeStream;
    assert(!loaders[Capsule]);
    loaders[Capsule] = fnv_00ea04b0::NiCapsuleBV_CreateFromStream;
    struct Record { int tag; float data[8]; } record{2, {1,2,3, 0,1,0, 4,1}};
    static_assert(sizeof(Record) == 36);
    CameraRecordIO input, output;
    input.limit = output.limit = sizeof(record);
    checkScalarTransfers(input, output);
    std::memcpy(input.bytes, &record, sizeof(record));
    NiStream stream;
    stream.m_pkIstr = &input;
    auto* volume = static_cast<NiCapsuleBV*>(NiBoundingVolume::CreateFromStream(stream));
    stream.m_pkIstr = nullptr;
    auto matches = [](const NiPoint3& p, float x, float y, float z) {
        return p.x == x && p.y == y && p.z == z;
    };
    assert(volume && volume->F3() == 2 && !volume->GetWhichObjectIntersect() && input.GetPosition() == 36);
    assert(matches(volume->m_kCapsule.m_kSegment.m_kOrigin, 1,-1,3) && matches(volume->m_kCapsule.m_kSegment.m_kDirection, 0,6,0));
    stream.m_pkOstr = &output;
    volume->SaveBinary(stream);
    stream.m_pkOstr = nullptr;
    assert(output.GetPosition() == 36 && !std::memcmp(output.bytes, &record, sizeof(record)));
    auto* created = static_cast<NiCapsuleBV*>(volume->v6());
    assert(created && matches(created->m_kCenter, 0,0,0) && matches(created->m_kAxis, 1,0,0));
    assert(created->m_fExtent == 1 && created->m_kCapsule.m_fRadius == 1);
    assert(matches(created->m_kCapsule.m_kSegment.m_kOrigin, 0,0,0) && matches(created->m_kCapsule.m_kSegment.m_kDirection, 0,0,0));
    // Equality uses the cached segment. Copy and Clone must rebuild it.
    volume->m_kCapsule.m_kSegment.m_kDirection.y = 17;
    auto* clone = static_cast<NiCapsuleBV*>(volume->Clone());
    created->Copy(*volume);
    assert(clone && clone->IsDifferent(volume) && clone->IsEqual(*created));
    volume->UpdateSegment();
    assert(clone->IsEqual(*volume));
    clone->m_kCenter.x = 123;
    clone->m_fExtent = 7;
    clone->m_kAxis.z = 9;
    assert(clone->IsEqual(*volume));
    clone->m_kCapsule.m_fRadius += 1;
    assert(clone->IsDifferent(volume));
    clone->Copy(*volume);
    NiSphereBV sphere;
    assert(clone->IsDifferent(&sphere));
    NiTransform xf;
    const float rotation[3][3] = {{0,-1,0}, {1,0,0}, {0,0,1}};
    std::memcpy(xf.m_Rotate.m_pEntry, rotation, sizeof(rotation));
    xf.m_Translate = NiPoint3(6,7,8);
    xf.m_fScale = -2;
    created->v5(volume, &xf);
    clone->v5(clone, &xf);
    assert(clone->IsEqual(*created) && matches(clone->m_kCenter, 10,5,2));
    assert(matches(clone->m_kAxis, -1,0,0) && clone->m_fExtent == -8 && clone->m_kCapsule.m_fRadius == -2);
    assert(matches(clone->m_kCapsule.m_kSegment.m_kOrigin, 4,5,2) && matches(clone->m_kCapsule.m_kSegment.m_kDirection, 12,0,0));
    volume->m_fExtent = 0;
    volume->UpdateSegment();
    assert(matches(volume->m_kCapsule.m_kSegment.m_kOrigin, 1,3,3) && matches(volume->m_kCapsule.m_kSegment.m_kDirection, 0,-2,0));
    char prefix[] = "test";
    NiTPrimitiveArray<char*> lines;
    clone->AddViewerStrings(prefix, &lines);
    assert(lines.m_usSize == 1 && !std::strcmp(lines.m_pBase[0], "test = CAPSULE_BV"));
    _NiFree_00aa10f0(lines.m_pBase[0]);
    delete volume;
    delete created;
    delete clone;
    assert(!FnvMemory::Size(volume) && !FnvMemory::Size(created) && !FnvMemory::Size(clone));
    loaders[Capsule] = nullptr;
    std::puts("Win32 capsule: scalar record, cached segment, equality, signed scale and cleanup passed");
}

void checkSegmentQueries()
{
    const NiPoint3 zero = NiPoint3::ZERO;
    const NiSegment x{zero, NiPoint3(4,0,0)}, point{zero, zero};
    float s = -10, t = -11;
    const NiPoint3 p = x.GetPoint(1.25f);
    assert(p.x == 5 && p.y == 0 && p.z == 0);
    assert(DistanceSquaredToSegment(NiPoint3(-2,3,0), x, t) == 13 && t == 0);
    assert(DistanceSquaredToSegment(NiPoint3(3,3,0), x, t) == 9 && t == 0.75f);
    assert(DistanceSquaredToSegment(NiPoint3(5,3,0), x, t) == 10 && t == 1);
    assert(DistanceSquaredToSegment(NiPoint3(1,2,3), point, t) == 14 && t == 0);

    const NiSegment y{NiPoint3(1,-3,2), NiPoint3(0,4,0)};
    assert(NiSqrDistance_Compute(x, y, s, t) == 4 && s == 0.25f && t == 0.75f);
    assert(NiSqrDistance_Compute(y, x, s, t) == 4 && s == 0.75f && t == 0.25f);
    // PC EAFE16: a zero-length first segment still picks (1,0).
    assert(NiSqrDistance_Compute(point, y, s, t) == 14 && s == 1 && t == 0);
    const NiSegment a{zero, NiPoint3(4,1,0)}, b{zero, NiPoint3(4 + 1.0f / 256,1,0)};
    assert(NiSqrDistance_Compute(a, b, s, t) == 0 && s == 0 && t == 0);
    std::puts("Win32 segment: unclamped point, clamped distance, skew, zero and near-parallel passed");
}

void checkTriangleDispatch()
{
    using namespace NiVolumeStream;
    assert(!NiCollision::triangleTests);
    NiCollision::TriangleTest* callbacks[Count]{};
    callbacks[Box] = NiBoxBV_BoxTriTestIntersect;
    callbacks[Union] = NiUnionBV_UnionTriTestIntersect;
    callbacks[HalfSpace] = NiHalfSpaceBV_HalfSpaceTriTestIntersect;
    NiCollision::triangleTests = callbacks;

    const NiPoint3 zero = NiPoint3::ZERO;
    const NiPoint3 a(-0.5f,-0.5f,0), b(0.5f,-0.5f,0), c(0,0.5f,0);
    NiBoxBV box;
    assert(NiBoundingVolume_TestTriIntersect(0, box, zero, a,b,c,zero));
    const NiPoint3 farA(-0.5f,-0.5f,3), farB(0.5f,-0.5f,3), farC(0,0.5f,3), down(0,0,-2);
    assert(!NiBoundingVolume_TestTriIntersect(0.5f, box, zero, farA,farB,farC,down));
    assert(NiBoundingVolume_TestTriIntersect(1, box, zero, farA,farB,farC,down));
    assert(NiBoundingVolume_TestTriIntersect(1, box, NiPoint3(0,0,2), farA,farB,farC,zero));

    assert(!loaders[Union] && !loaders[HalfSpace]);
    loaders[Union] = NiUnionBV_CreateFromStream;
    loaders[HalfSpace] = NiHalfSpaceBV_CreateFromStream;
    struct Plane { int tag; float data[7]; };
    struct Record { int tag, count; Plane first, second; };
    Record record{4,2, {5,{0,0,1,5, 0,0,5}}, {5,{0,0,1,3, 0,0,3}}};
    CameraRecordIO input;
    std::memcpy(input.bytes, &record, sizeof(record));
    NiStream stream;
    stream.m_pkIstr = &input;
    auto* group = static_cast<NiUnionBV*>(NiBoundingVolume::CreateFromStream(stream));
    stream.m_pkIstr = nullptr;
    assert(group && input.GetPosition() == sizeof(record));
    const NiPoint3 up(0,0,3);
    assert(NiBoundingVolume_TestTriIntersect(1, *group, zero, a,b,c,up));
    assert(group->GetWhichObjectIntersect() == 1);
    assert(!NiBoundingVolume_TestTriIntersect(0.5f, *group, zero, a,b,c,up));
    assert(group->GetWhichObjectIntersect() == 1);
    assert(NiBoundingVolume_TestTriIntersect(2, *group, zero, a,b,c,up));
    assert(group->GetWhichObjectIntersect() == 0);
    assert(NiBoundingVolume_TestTriIntersect(0, *group, zero, a,b,farC,zero));
    assert(group->GetWhichObjectIntersect() == 1);
    delete group;
    loaders[Union] = loaders[HalfSpace] = nullptr;
    NiCollision::triangleTests = nullptr;
    std::puts("Win32 triangle tests: box sweep, half-space boundary, union hit order and miss passed");
}

void checkTriangleDistances()
{
    const NiPoint3 zero = NiPoint3::ZERO;
    const NiTrigon tri{zero, NiPoint3(4,0,0), NiPoint3(0,2,0)};
    const NiTrigon reversed{zero, tri.edge1, tri.edge0};
    const auto n = tri.GetNormal();
    assert(n.x == 0 && n.y == 0 && n.z == 1 && reversed.GetNormal().z == -1);
    float r = -1, u = -2, v = -3;
    assert(GetSquaredDistanceToTriangle(NiPoint3(1,1,3), tri, u, v) == 9);
    assert(u == 0.25f && v == 0.5f);
    assert(GetSquaredDistanceToTriangle(NiPoint3(3,3,0), tri, u, v) == 5);
    assert(u == 0.5f && v == 0.5f);
    assert(GetSquaredDistanceToTriangle(NiPoint3(-1,-2,0), tri, u, v) == 5 && u == 0 && v == 0);

    const NiSegment crossing{NiPoint3(1,1,2), NiPoint3(0,0,-4)};
    assert(SegmentTriangleDistance(crossing, tri, r, u, v) == 0 && r == 0.5f && u == 0.25f && v == 0.5f);
    const NiSegment parallel{NiPoint3(1,1,3), NiPoint3(0.5f,0,0)};
    assert(SegmentTriangleDistance(parallel, tri, r, u, v) == 9 && r == 0 && u == 0.25f && v == 0.5f);
    const NiSegment above{NiPoint3(1,1,3), NiPoint3(0,0,-1)};
    assert(SegmentTriangleDistance(above, tri, r, u, v) == 4 && r == 1 && u == 0.25f && v == 0.5f);

    NiSphereBV sphere;
    sphere.m_kSphere = NiSphere{1,1,3,1};
    NiCollision::TriangleTest* callbacks[NiVolumeStream::Count]{};
    callbacks[NiVolumeStream::Sphere] = SphereTriangleSweepTest;
    assert(!NiCollision::triangleTests);
    NiCollision::triangleTests = callbacks;
    const auto hit = [&](float time, const NiPoint3& a, const NiPoint3& b) {
        return NiBoundingVolume_TestTriIntersect(time, sphere, a, tri.origin, tri.edge0, tri.edge1, b);
    };
    const NiPoint3 down(0,0,-2);
    assert(!hit(0.5f, down, zero) && hit(1, down, zero));
    assert(!hit(2, down, down) && hit(1, zero, NiPoint3(0,0,2)));
    sphere.m_kSphere.z = 1;
    assert(hit(0, zero, zero));
    NiCollision::triangleTests = nullptr;
    std::puts("Win32 triangle distance: projections, winding, parallel segments and sphere sweep passed");
}

void checkParallelogramDistances()
{
    // Float products alone round 4097^2 down one unit before cancellation.
    NiPoint3 aDot(4097, -4096, 0);
    const NiPoint3 bDot(4097, 4098, 0);
    assert(aDot.DotProduct(bDot) == 1 && bDot.DotProduct(aDot) == 1);
    const NiPoint3 zero = NiPoint3::ZERO;
    const NiParallelogram area{zero, NiPoint3(4,0,0), NiPoint3(0,2,0)};
    float r, u, v, s, t;
    assert(PointParallelogramDistance(NiPoint3(3,1,2), area, s, t) == 4);
    assert(s == 0.75f && t == 0.5f);
    const NiParallelogram line{zero, NiPoint3(1,0,0), NiPoint3(4,0,0)};
    assert(PointParallelogramDistance(NiPoint3(2,0,3), line, s, t) == 9);
    assert(s == 0 && t == 0.5f);
    const NiSegment piercing{NiPoint3(3,1,2), NiPoint3(0,0,-4)};
    assert(SegmentParallelogramDistance(piercing, area, r, s, t) == 0);
    assert(r == 0.5f && s == 0.75f && t == 0.5f);
    const NiTrigon tri{zero, NiPoint3(4,0,0), NiPoint3(0,4,0)};
    const NiParallelogram swept{NiPoint3(1,1,2), NiPoint3(1,0,0), NiPoint3(0,0,-4)};
    // Both side edges pierce the triangle. The edge starting at (1,1,2) wins.
    assert(TriangleParallelogramDistance(tri, swept, u, v, s, t) == 0);
    assert(u == 0.25f && v == 0.25f && s == 0 && t == 0.5f);
    const NiTrigon vertical{NiPoint3(3,1,2), NiPoint3(0,0,-4), NiPoint3(0.5f,0,0)};
    assert(TriangleParallelogramDistance(vertical, area, u, v, s, t) == 0);
    assert(u == 0.5f && v == 0 && s == 0.75f && t == 0.5f);

    NiCapsuleBV capsule;
    capsule.m_kCenter = NiPoint3(1.5f,1,2);
    capsule.m_fExtent = 0.5f;
    capsule.m_kCapsule.m_fRadius = 0.25f;
    capsule.UpdateSegment();
    const auto hit = [&](float time, const NiPoint3& a, const NiPoint3& b) {
        return CapsuleTriangleIntersect(time, capsule, a, zero, tri.edge0, tri.edge1, b);
    };
    const NiPoint3 down(0,0,-4), up(0,0,4);
    assert(!hit(1, down, down) && !hit(1, up, zero));
    assert(!hit(0.25f, down, zero) && hit(1, down, zero) && hit(1, zero, up));
    capsule.m_kCenter.z = 0.25f;
    capsule.UpdateSegment();
    assert(hit(1, down, down));
    std::puts("Win32 capsule triangle: swept area, line fallback, edge order and relative motion passed");
}

void checkTriangleIntersectors()
{
    const NiPoint3 zero = NiPoint3::ZERO;
    const NiPoint3 a(1,1,0), b(5,1,0), c(1,5,0), down(0,0,-2), up(0,0,2);
    NiSphereBV ball;
    ball.m_kSphere = NiSphere{2,2,3,3};
    NiSphereTriIntersector sphere(ball, a,b,c, 2, 0.001f, 0.0001f, 32);
    NiIntersector& query = sphere;
    assert(query.GetIntersectionType() == NiIntersector::Pending && query.GetContactTime() == FLT_MAX);
    assert(query.GetContactPoint().x == FLT_MAX && query.GetContactNormal().y == FLT_MAX);
    assert(sphere.m_fParameter0 == FLT_MAX && sphere.m_fParameter1 == FLT_MAX);
    // 9*(float)(1/9)-1 is positive when the product isn't rounded before the subtraction.
    assert(query.Pseudodistance(zero,zero,0) == 1.0f / 134217728.0f);
    query.Test(zero,zero);
    assert(query.GetIntersectionType() == NiIntersector::Contact && query.GetContactTime() == 0);
    assert(query.GetContactPoint().x == 2 && query.GetContactPoint().y == 2 && query.GetContactPoint().z == 0);
    assert(query.GetContactNormal().z == -1);
    ball.m_kSphere.z = 1;
    query.Find(up,down);
    assert(query.GetIntersectionType() == NiIntersector::Overlap && query.GetContactTime() == 0);
    assert(query.GetContactPoint().z == 0);
    ball.m_kSphere.z = 5;
    query.Test(zero, up);
    assert(query.GetIntersectionType() == NiIntersector::Contact);
    assert(query.GetContactTime() > 0.999f && query.GetContactTime() < 1.001f);
    assert(query.GetContactPoint().z == 2 * query.GetContactTime());
    const float lastZ = query.GetContactPoint().z;
    query.Find(up, up);
    assert(query.GetIntersectionType() == NiIntersector::Separated && query.GetContactTime() == FLT_MAX);
    assert(query.GetContactPoint().z == lastZ && query.GetContactNormal().z == -1);
    query.Find(up, zero);
    assert(query.GetIntersectionType() == NiIntersector::Separated && query.GetContactTime() == FLT_MAX);
    assert(ball.m_kSphere.z == 5 && sphere.m_kTri.origin.z == 0);

    NiCapsuleBV cap;
    cap.m_kCenter = NiPoint3(2.5f,2,3);
    cap.m_fExtent = 0.5f;
    cap.UpdateSegment();
    NiCapsuleTriIntersector capsule(cap, a,b,c, 2, 0.001f, 0.0001f, 32);
    NiIntersector& axis = capsule;
    axis.Test(down,zero);
    assert(axis.GetIntersectionType() == NiIntersector::Contact);
    assert(axis.GetContactTime() > 0.999f && axis.GetContactTime() < 1.001f);
    assert(axis.GetContactPoint().x == 2 && axis.GetContactPoint().y == 2);
    assert(axis.GetContactNormal().z == -1 && axis.GetContactPoint().z == 0);
    assert(capsule.m_fParameter0 == 0.25f && capsule.m_fParameter1 == 0.25f);
    assert(cap.m_kCapsule.m_kSegment.m_kOrigin.z == 3);
    // The PC still finishes if the budget runs out, without refreshing the
    // saved coordinates at the reported time. The endpoint probe is at t=1.
    ball.m_kSphere = NiSphere{2,2,3,1};
    NiSphereTriIntersector limit(ball, a,b,c, 1, 0.001f, 0.0001f, 0);
    limit.Find(NiPoint3(1,0,-2), zero);
    assert(limit.GetIntersectionType() == NiIntersector::Contact && limit.GetContactTime() == 0);
    assert(limit.GetContactPoint().x == 3 && limit.GetContactPoint().y == 2);

    std::puts("Win32 triangle contacts: shared search, precision, overlap, moving contact and miss passed");
}

void checkTriangleContacts()
{
    using namespace NiVolumeStream;
    assert(!NiCollision::triangleFinders);
    NiCollision::TriangleFind* callbacks[Count]{};
    callbacks[Sphere] = SphereTriangleCollision;
    callbacks[Capsule] = NiCapsuleBV_CapsuleTriFindIntersect;
    callbacks[Box] = NiBoxBV_BoxTriFindIntersect;
    callbacks[Union] = NiUnionBV_UnionTriFindIntersect;
    callbacks[HalfSpace] = NiHalfSpaceBV_HalfSpaceTriFindIntersect;
    NiCollision::triangleFinders = callbacks;

    const NiPoint3 zero = NiPoint3::ZERO, unitX(1,0,0), unitY(0,1,0), unitZ(0,0,1);
    const NiPoint3 a(1,1,0), b(5,1,0), c(1,5,0), down(0,0,-2), up(0,0,3);
    float t = -11;
    NiPoint3 p(11,12,13), n0(14,15,16), n1(17,18,19);
    const auto find = [&](float time, NiBoundingVolume& volume, const NiPoint3& velocity,
                          const NiPoint3& v0, const NiPoint3& v1, const NiPoint3& v2,
                          const NiPoint3& motion, bool normals) {
        return NiBoundingVolume_FindTriIntersect(time, volume, velocity, v0,v1,v2,motion,t,p,normals,n0,n1);
    };

    NiSphereBV ball;
    ball.m_kSphere = NiSphere{2,2,1.1f,1.1f};
    assert(!find(1, ball, unitZ, zero,unitX,unitY,zero,true));
    assert(t == -11); // Widened d*d exceeds the rounded squared radius.
    ball.m_kSphere = NiSphere{2,2,2,1};
    const NiPoint3 fast(0,0,-7);
    const float cutoff = 1.0e-5f / 49;
    assert(!find(cutoff, ball, fast, a,c,b,zero,true) && t == -11);
    assert(!find(cutoff, ball, fast, a,b,c,zero,true) && t == FLT_MAX);
    assert(p.z == 13 && n0.z == 16 && n1.z == 19);

    ball.m_kSphere.z = 0.75f;
    assert(find(0, ball, zero, a,b,c,zero,false) && t == 0);
    assert(p.x == 2 && p.y == 2 && p.z == 0 && n0.z == 16 && n1.z == 19);
    assert(find(0, ball, zero, a,b,c,zero,true) && n0.z == -1 && n1.z == 1);
    ball.m_kSphere.z = 4;
    assert(find(2, ball, zero, a,b,c,up,true));
    assert(t > 0.999f && t < 1.001f && p.z == 3*t && n0.z == -1 && n1.z == 1);

    NiCapsuleBV cap;
    cap.m_kCenter = NiPoint3(2.5f,2,3);
    cap.m_fExtent = 0.5f;
    cap.UpdateSegment();
    assert(find(2, cap, down, a,b,c,zero,true));
    assert(t > 0.999f && t < 1.001f && p.x == 2 && p.y == 2 && p.z == 0);
    assert(n0.z == -1 && n1.z == 1 && cap.m_kCenter.z == 3);
    cap.m_kCenter.z = 1;
    cap.UpdateSegment();
    assert(find(0, cap, zero, a,c,b,zero,true));
    assert(t == 0 && p.z == 0 && n0.z == 1 && n1.z == -1);

    NiBoxBV box;
    const NiPoint3 dz(0,0,-1);
    p.z = 13;
    n0.z = 16;
    n1.z = 19;
    assert(!find(2, box, zero, NiPoint3(3,0,2), NiPoint3(4,0,2), NiPoint3(3,1,2), dz, true));
    assert(t == 1 && p.z == 13 && n0.z == 16 && n1.z == 19);
    assert(find(2, box, zero, NiPoint3(0,0,2), NiPoint3(1,0,2), NiPoint3(0,1,2), dz, true));
    assert(t == 1 && p.x == 0 && p.y == 0 && p.z == 1 && n0.z == -1 && n1.z == 1);

    assert(!loaders[Union] && !loaders[HalfSpace]);
    loaders[Union] = NiUnionBV_CreateFromStream;
    loaders[HalfSpace] = NiHalfSpaceBV_CreateFromStream;
    struct Plane { int tag; float data[7]; };
    struct Record { int tag, count; Plane first, second; };
    Record record{4,2, {5,{0,0,1,5, 0,0,5}}, {5,{0,0,2,6, 0,0,3}}};
    CameraRecordIO input;
    std::memcpy(input.bytes, &record, sizeof(record));
    NiStream stream;
    stream.m_pkIstr = &input;
    auto* group = static_cast<NiUnionBV*>(NiBoundingVolume::CreateFromStream(stream));
    stream.m_pkIstr = nullptr;
    assert(group && input.GetPosition() == sizeof(record));
    assert(find(1, *group, zero, a,b,c,up,true));
    assert(group->GetWhichObjectIntersect() == 1 && t == 1 && p.z == 3);
    assert(n0.z == -2 && n1.z == 2);
    assert(!find(0.5f, *group, zero, a,b,c,up,true));
    assert(group->GetWhichObjectIntersect() == 1 && t == 1 && p.z == 3);
    assert(find(2, *group, zero, a,b,c,up,false));
    assert(group->GetWhichObjectIntersect() == 0 && t == 5.0f / 3.0f && p.z == 6);
    assert(p.x == a.x && p.y == a.y && n0.z == -2 && n1.z == 2);
    auto& plane = *group->m_kBoundingVolume.m_pBase[1];
    assert(find(2, plane, unitZ, a,b,c,up,true));
    assert(t == 1.5f && p.z == 6 && n0.z == -2 && n1.z == 2);
    assert(find(0, plane, zero, a,up,NiPoint3(1,1,8),zero,true));
    assert(t == 0 && p.x == 0 && p.y == 0 && p.z == 3);
    delete group;
    loaders[Union] = loaders[HalfSpace] = nullptr;
    NiCollision::triangleFinders = nullptr;
    std::puts("Win32 triangle contacts: five tags, precision gates, miss outputs and union order passed");
}

void checkBoxFrustum()
{
    const NiPoint3 center(4,5,6), extents(3,2,1);
    const FnvCellScene::Box box(center, extents);
    NiPoint3 corners[8];
    for (unsigned i = 0; i < 8; ++i)
    {
        box.Vertex(i, corners[i]);
        assert(corners[i].x == ((i & 4) ? 1 : 7));
        assert(corners[i].y == ((i & 2) ? 3 : 7));
        assert(corners[i].z == ((i & 1) ? 5 : 7));
    }
    NiFrustumPlanes planes;
    auto& plane = planes.m_akCullingPlanes[5];
    plane.z = 1;
    plane.m_fConstant = 7;
    assert(NiBoxFrustum::Visible(planes, corners, false));
    assert(!NiBoxFrustum::Visible(planes, corners, true));
    plane.m_fConstant = 8;
    assert(!NiBoxFrustum::Visible(planes, corners, false));
    planes.m_uiActivePlanes &= ~(1u << 5);
    assert(NiBoxFrustum::Visible(planes, corners, false));
    plane.m_kNormal = 4097;
    plane.y = -4096;
    plane.m_fConstant = 1;
    assert(NiBoxFrustum::WhichSide(plane, NiPoint3(4097,4098,0)) == 0);
    const float turn[3][3] = {{0,-1,0},{1,0,0},{0,0,1}};
    NiBoxFrustum::OrientedVertices(center, extents, turn, corners);
    for (unsigned i = 0; i < 8; ++i)
    {
        assert(corners[i].x == ((i & 2) ? 6 : 2));
        assert(corners[i].y == ((i & 4) ? 2 : 8));
        assert(corners[i].z == ((i & 1) ? 5 : 7));
    }
    planes.m_uiActivePlanes = 1u << 5;
    plane.m_kNormal = 1;
    plane.y = plane.z = 0;
    plane.m_fConstant = 6;
    assert(NiBoxFrustum::Visible(planes, corners, false));
    assert(!NiBoxFrustum::Contained(planes, corners));
    plane.m_fConstant = 2;
    assert(NiBoxFrustum::Contained(planes, corners));
    plane.m_fConstant = 7;
    assert(!NiBoxFrustum::Visible(planes, corners, false));
    planes.m_uiActivePlanes = 0;
    assert(NiBoxFrustum::Contained(planes, corners));
    std::puts("Win32 box culling: corner order, active planes, flat pairs and PC precision passed");
}

void checkBoxDistance()
{
    NiBoxBV shape;
    NiBox& box = shape.m_kBox;
    const NiPoint3 zero = NiPoint3::ZERO;
    float x, y, z, t;
    const auto segment = [&](NiPoint3 origin, NiPoint3 dir, float distance, float param,
                             float u, float v, float w) {
        const float d = SegmentBoxDistance(NiSegment{origin, dir}, box, t, x, y, z);
        assert(std::fabs(d - distance) < 1.0e-5f && std::fabs(t - param) < 1.0e-6f);
        assert(std::fabs(x-u) < 1.0e-6f && std::fabs(y-v) < 1.0e-6f && std::fabs(z-w) < 1.0e-6f);
    };
    // Signed direction, one/two/three moving axes, lower/upper endpoint, edges and corners.
    segment(NiPoint3(3,-4,5), zero, 29,0, 1,-1,1);
    segment(NiPoint3(-2,0,0), NiPoint3(4,0,0), 0,0.75f, 1,0,0);
    segment(NiPoint3(2,0,0), NiPoint3(-4,0,0), 0,0.75f, -1,0,0);
    segment(NiPoint3(0,-2,0), NiPoint3(0,4,0), 0,0.75f, 0,1,0);
    segment(NiPoint3(0,0,2), NiPoint3(0,0,-4), 0,0.75f, 0,0,-1);
    segment(NiPoint3(-3,0,2), NiPoint3(1,0,0), 2,1, -1,0,1);
    segment(NiPoint3(-3,0,2), NiPoint3(-1,0,0), 5,0, -1,0,1);
    segment(NiPoint3(-4,0,2), NiPoint3(4,4,0), 3,0.5f, -1,1,1);
    segment(NiPoint3(2,-4,0), NiPoint3(0,4,4), 3,0.5f, 1,-1,1);
    segment(NiPoint3(-4,2,0), NiPoint3(4,0,4), 3,0.5f, -1,1,1);
    segment(NiPoint3(-4,0,-1), NiPoint3(4,4,2), 2,0.5f, -1,1,0);
    segment(NiPoint3(-4,-4,1), NiPoint3(4,4,4), 6,0.5f, -1,-1,1);
    segment(NiPoint3(-3,-3,-3), NiPoint3(6,6,6), 0,2.0f/3, 1,1,1);
    box.m_kCenter = NiPoint3(10,20,30);
    box.m_akAxis[0] = NiPoint3(0,1,0);
    box.m_akAxis[1] = NiPoint3(-1,0,0);
    assert(PointBoxDistance(NiPoint3(12,17,30),box,x,y,z) == 5 && x == -1 && y == -1 && z == 0);
    segment(NiPoint3(10,17,30), NiPoint3(0,6,0), 0,2.0f/3, 1,0,0);
    std::puts("Win32 box distance: all direction masks, endpoints, face/edge/corner and rotated box passed");
}

void checkBoxContacts()
{
    checkBoxDistance();
    NiBoxBV box;
    const NiPoint3 zero = NiPoint3::ZERO, up(0,0,1), down(0,0,-2);
    NiSphereBV sphere(1, NiPoint3(0,0,4));
    NiBoxSphereIntersector query(box,sphere,2,0.001f,0.0001f,32);
    assert(query.m_afParameter[0] == FLT_MAX && query.m_fInvRadiusSqr == 1);
    assert(query.Pseudodistance(zero,down,0.5f) == 3 && query.m_afParameter[2] == 1);
    assert(!IntersectsSphereAndBox(0.5f,box,zero,sphere,down));
    assert(IntersectsSphereAndBox(1,box,zero,sphere,down));
    float t = -2;
    NiPoint3 p(7,8,9), n0(11,12,13), n1(14,15,16);
    assert(!NiBoxBV_BoxSphereFindIntersect(1,box,up,sphere,up,t,p,true,n0,n1));
    assert(t == FLT_MAX && p.z == 9 && n0.z == 13 && n1.z == 16);
    assert(NiBoxBV_BoxSphereFindIntersect(2,box,zero,sphere,down,t,p,true,n0,n1));
    assert(t > 0.999f && t < 1.001f && p.z == 1 && n0.z == 1 && n1.z == -1);
    sphere.m_kSphere.z = 1.5f;
    query.Find(zero,zero);
    assert(query.GetIntersectionType() == NiIntersector::Overlap && query.GetContactPoint().z == 0.75f);
    query.Find(zero,up);
    assert(query.GetContactPoint().z == 1 && query.GetContactNormal().z == 1);
    query.Find(up,zero);
    assert(query.GetContactPoint().z == 0.5f && query.GetContactNormal().z == 1);
    assert(sphere.m_kSphere.z == 1.5f && box.m_kBox.m_kCenter.z == 0);

    NiCapsuleBV capsule;
    capsule.m_kCenter.z = 4;
    capsule.UpdateSegment();
    NiBoxCapsuleIntersector capQuery(box,capsule,2,0.001f,0.0001f,32);
    assert(capQuery.m_afParameter[2] == FLT_MAX && capQuery.Pseudodistance(zero,down,0.5f) == 3);
    assert(!NiBoxBV_BoxCapsuleTestIntersect(0.5f,box,zero,capsule,down));
    assert(NiBoxBV_BoxCapsuleTestIntersect(2,box,zero,capsule,down));
    assert(NiBoxBV_BoxCapsuleFindIntersect(2,box,zero,capsule,down,t,p,true,n0,n1));
    assert(t > 0.999f && t < 1.001f && p.z == 1 && n0.z == 1 && n1.z == -1);
    assert(NiBoxBV_BoxCapsuleFindIntersect(2,box,up,capsule,down,t,p,false,n1,n0));
    assert(t > 0.666f && t < 0.667f && p.z == 1 + t && n0.z == 1 && n1.z == -1);
    capsule.m_kCenter = zero;
    capsule.UpdateSegment();
    assert(NiBoxBV_BoxCapsuleTestIntersect(0,box,zero,capsule,zero));
    auto normal = box.GetNormal(-1,1,0,zero);
    assert(normal.x < -0.707f && normal.y > 0.707f && normal.z == 0);
    normal = box.GetNormal(1,1,-1,NiPoint3(FLT_EPSILON,1,0));
    assert(normal.x == 0 && normal.y == 1 && normal.z == 0);
    normal = box.GetNormal(1,1,0,up);
    assert(normal.x == 0 && normal.y == 0 && normal.z == 0);
    box.m_kBox.m_afExtent[0] = 0;
    capQuery.Find(zero,zero);
    assert(capQuery.GetIntersectionType() == NiIntersector::Overlap);
    assert(capQuery.GetContactNormal().x == -1);
    std::puts("Win32 box contacts: shape-specific overlap, translated contact, optional normals and side ties passed");
}

void checkVolumeTests()
{
    using namespace NiVolumeStream;
    assert(!NiCollision::volumeTests);
    NiCollision::VolumeTest* pairs[Count * Count];
    for (auto& f : pairs)
        f = CheckSweptSphereOverlap;
    NiCollision::InitializeVolumeTests(pairs);
    const unsigned mask[] = {1, 7, 5, 0, 0x37, 0x27};
    for (unsigned i = 0; i < Count; ++i)
        for (unsigned j = 0; j < Count; ++j)
            assert(bool(pairs[Count*i + j]) == bool(mask[i] & (1u << j)));
    NiCollision::volumeTests = pairs;
    const auto test = NiBoundingVolume_TestIntersect;
    const NiPoint3 zero = NiPoint3::ZERO, up(0,1,0), down(0,-1,0), rise(0,3,0);
    const auto touch = [&](NiBoundingVolume& a, NiBoundingVolume& b) {
        assert(!test(0.99f,a,up,b,rise) && !test(0.99f,b,rise,a,up));
        assert(test(1,a,up,b,rise) && test(1,b,rise,a,up));
        assert(!test(1,a,up,b,up));
    };
    NiSphereBV s(1,zero), moved(1,NiPoint3(0,-4,0));
    touch(s,moved);
    assert(test(2,s,up,moved,rise));
    assert(!test(1,s,rise,moved,up));
    moved.m_kSphere.m_kCenter = 2;
    assert(test(3,s,up,moved,rise));
    moved.m_kSphere.m_kCenter = 2.01f;
    assert(!test(3,s,up,moved,rise));
    moved.m_kSphere.m_kCenter = 0;
    NiCapsuleBV cap, other;
    cap.m_fExtent = other.m_fExtent = 2;
    cap.UpdateSegment();
    other.m_kCenter.y = -4;
    other.UpdateSegment();
    touch(cap,moved);
    touch(s,other);
    touch(cap,other);

    NiBoxBV a, b;
    b.m_kBox.m_kCenter.y = -4;
    touch(a,b);
    touch(a,moved);
    touch(a,other);
    auto& box = b.m_kBox;
    box.m_kCenter = NiPoint3(3,0,0);
    // Only the swept axes separate these paths.
    assert(!test(1,a,zero,b,NiPoint3(-2,6,0)));
    assert(test(1,a,zero,b,NiPoint3(-2,4,0)));
    const float u = 1.0f/3.0f;
    box.m_akAxis[0] = NiPoint3(u,2*u,2*u);
    box.m_akAxis[1] = NiPoint3(2*u,u,-2*u);
    box.m_akAxis[2] = NiPoint3(-2*u,2*u,-u);
    for (float sign : {-1.0f, 1.0f})
    {
        box.m_kCenter = NiPoint3(0,2.25f*sign,-2.25f*sign);
        assert(!test(1,a,zero,b,zero));
        assert(test(1,a,zero,b,NiPoint3(0,-0.25f*sign,0.25f*sign)));
        assert(!test(1,a,zero,b,NiPoint3(0,(-0.25f + 2*FLT_EPSILON)*sign,(0.25f+FLT_EPSILON)*sign)));
    }

    NiHalfSpaceBV plane(zero,up), high(up,up), low(down,down);
    moved.m_kSphere.y = -3;
    touch(plane,moved);
    box.m_kCenter = NiPoint3(0,-4,0);
    box.m_akAxis[0] = down;
    box.m_akAxis[1] = NiPoint3(1,0,0);
    box.m_akAxis[2] = NiPoint3(0,0,1);
    box.m_afExtent[0] = 2;
    box.m_afExtent[1] = box.m_afExtent[2] = 0.25f;
    touch(plane,b);
    other.m_kAxis = up;
    other.UpdateSegment();
    touch(plane,other);
    touch(high,low);
    low.m_kHalfSpacePlane.y = -0.999999f;
    assert(!test(0,high,zero,low,zero));
    low.m_kHalfSpacePlane.y = -0.999998f;
    assert(test(0,high,zero,low,zero));
    const NiPoint3 fast(0,10,0);
    moved.m_kSphere.y = a.m_kBox.m_kCenter.y = -8;
    other.m_kCapsule.m_kSegment = NiSegment{NiPoint3(0,-8,0),down};
    // Only the capsule case stores the reach limit in a float first.
    assert(!test(0.7f,plane,zero,moved,fast));
    assert(!test(0.7f,plane,zero,a,fast));
    assert(test(0.7f,plane,zero,other,fast));
    assert(test(0.71f,plane,zero,moved,fast) && test(0.71f,plane,zero,a,fast));

    assert(!loaders[Union] && !loaders[Sphere]);
    loaders[Union] = NiUnionBV_CreateFromStream;
    loaders[Sphere] = NiSphereBV_CreateFromStream;
    const auto loadPair = [](float first, float second) {
        struct Ball { int tag; float x,y,z,r; };
        struct Record { int tag, count; Ball left, right; };
        Record data{4,2,{0,0,first,0,1},{0,0,second,0,1}};
        CameraRecordIO input;
        std::memcpy(input.bytes, &data, sizeof(data));
        NiStream stream;
        stream.m_pkIstr = &input;
        auto* group = static_cast<NiUnionBV*>(NiBoundingVolume::CreateFromStream(stream));
        stream.m_pkIstr = nullptr;
        assert(group && input.GetPosition() == sizeof(data));
        return group;
    };
    auto* left = loadPair(8,0);
    auto* right = loadPair(-4,2);
    assert(test(1,s,zero,*left,zero) && left->GetWhichObjectIntersect() == 1);
    assert(!test(1,moved,zero,*left,zero) && left->GetWhichObjectIntersect() == 1);
    assert(test(0,*left,zero,*right,zero));
    assert(left->GetWhichObjectIntersect() == 1 && right->GetWhichObjectIntersect() == 1);
    assert(test(1,*left,up,*right,rise));
    assert(left->GetWhichObjectIntersect() == 1 && right->GetWhichObjectIntersect() == 0);
    assert(test(2,*left,up,*right,rise));
    assert(left->GetWhichObjectIntersect() == 0 && right->GetWhichObjectIntersect() == 1);
    assert(test(0,high,zero,*left,zero));
    assert(test(0,*left,zero,cap,zero));
    assert(test(0,b,zero,*right,zero));
    delete right;
    delete left;
    loaders[Union] = loaders[Sphere] = nullptr;
    NiCollision::volumeTests = nullptr;
    std::puts("Win32 volume tests: all 15 ordered callbacks, reversed velocities, tangency and union order passed");
}

void checkCapsuleContacts()
{
    const NiPoint3 zero = NiPoint3::ZERO, up(0,1,0), down(0,-1,0);
    NiCapsuleBV a, b;
    a.m_fExtent = 2.5f;
    a.m_kCapsule.m_fRadius = 0.5f;
    a.UpdateSegment();
    b.m_fExtent = 2.5f;
    b.m_kCapsule.m_fRadius = 1.5f;
    b.m_kAxis = NiPoint3(0,0,1);
    NiSphereBV sphere(1.5f, zero);
    const auto place = [&](float y) {
        sphere.m_kSphere.y = b.m_kCenter.y = y;
        b.UpdateSegment();
    };
    place(4);
    NiCapsuleSphereIntersector cs(a,sphere,2,0.001f,0.0001f,32);
    NiCapsuleCapsuleIntersector cc(a,b,2,0.001f,0.0001f,32);
    assert(cs.m_fInvRadiusSqr == 0.25f && cs.m_fParameter == FLT_MAX);
    assert(cc.m_fInvRadiusSqr == 0.25f && cc.m_afParameter[0] == FLT_MAX && cc.m_afParameter[1] == FLT_MAX);
    assert(cs.Pseudodistance(up, down, 1) == 0 && cs.m_fParameter == 0.5f);
    assert(cc.Pseudodistance(up, down, 1) == 0 && cc.m_afParameter[0] == 0.5f && cc.m_afParameter[1] == 0.5f);
    const auto verify = [&](NiCollision::VolumeFind* find, NiBoundingVolume& other) {
        place(4);
        NiPoint3 p(8,9,10), n0(2,3,4), n1(5,6,7);
        float time = -1;
        assert(!find(1,a,up,other,up,time,p,true,n0,n1));
        assert(time == FLT_MAX && p.y == 9 && n0.y == 3 && n1.y == 6);
        assert(find(2,a,up,other,down,time,p,false,n0,n1));
        assert(std::fabs(time-1) < 0.001f && p.y == time + 0.5f && n0.y == 3 && n1.y == 6);
        place(2);
        assert(find(2,a,zero,other,zero,time,p,true,n0,n1));
        assert(time == 0 && p.y == 0.5f && n0.y == 1 && n1.y == -1);
        place(1.5f);
        assert(find(2,a,up,other,down,time,p,true,n0,n1));
        assert(time == 0 && p.y == 0.75f && n0.y == 1 && n1.y == -1);
        place(0);
        assert(find(2,a,zero,other,zero,time,p,true,n0,n1));
        assert(p.y == 0 && n0.z == 1 && n1.z == -1);
        place(1.0e-7f);
        assert(find(2,a,zero,other,zero,time,p,true,n0,n1));
        assert(n0.x == 0 && n0.y == 0 && n0.z == 0 && n1.z == 0);
    };
    verify(NiCapsuleBV_CapsuleSphereFindIntersect,sphere);
    verify(NiCapsuleBV_CapsuleCapsuleFindIntersect,b);
    place(0);
    a.m_fExtent = a.m_kCapsule.m_fRadius;
    a.UpdateSegment();
    cs.Pseudodistance(zero,zero,0);
    cc.Pseudodistance(zero,zero,0);
    assert(cs.m_fParameter == 0 && cc.m_afParameter[0] == 1 && cc.m_afParameter[1] == 0);
    std::puts("Win32 capsule contacts: radius weighting, moving/overlap, optional outputs and cached parameters passed");
}

void checkHalfSpaceContacts()
{
    const NiPoint3 zero = NiPoint3::ZERO, up(0,1,0), down(0,-1,0), drift(2,3,0);
    NiHalfSpaceBV plane(zero,up);
    NiSphereBV s(1,NiPoint3(0,-3,0));
    NiBoxBV box;
    box.m_kBox.m_kCenter.y = -4;
    box.m_kBox.m_afExtent[1] = 2;
    NiCapsuleBV cap;
    cap.m_kCenter = NiPoint3(2,-3,0);
    cap.m_fExtent = 3;
    cap.UpdateSegment();
    float t = -7;
    NiPoint3 p(7,8,9), n0(3,4,5), n1(0,0,2);
    const auto swept = [&](NiCollision::VolumeFind* fn, NiBoundingVolume& other, bool normals) {
        return fn(1,plane,up,other,drift,t,p,normals,n0,n1);
    };
    const auto miss = [&](NiCollision::VolumeFind* fn, NiBoundingVolume& a, NiBoundingVolume& b) {
        assert(!fn(0.99f,a,up,b,drift,t,p,true,n0,n1));
        assert(t == -7 && p.y == 8 && n0.y == 4 && n1.z == 2);
    };
    NiHalfSpaceBV hi(up,up), lo(down,down);
    miss(NiHalfSpaceBV_HalfSpaceSphereFindIntersect,plane,s);
    miss(NiHalfSpaceBV_HalfSpaceBoxFindIntersect,plane,box);
    miss(NiHalfSpaceBV_HalfSpaceCapsuleFindIntersect,plane,cap);
    miss(IntersectPlanes,hi,lo);
    // PC E9D439 reads normal1 even with calcNormals off. Seed it explicitly.
    assert(swept(NiHalfSpaceBV_HalfSpaceSphereFindIntersect,s,false));
    assert(t == 1 && p.x == 2 && p.y == 0 && p.z == 2 && n0.y == 4 && n1.z == 2);
    assert(swept(NiHalfSpaceBV_HalfSpaceCapsuleFindIntersect,cap,false));
    assert(t == 1 && p.x == 4 && p.y == 1 && p.z == 0 && n1.z == 2);
    assert(swept(NiHalfSpaceBV_HalfSpaceSphereFindIntersect,s,true));
    assert(t == 1 && p.x == 2 && p.y == 1 && n0.y == -1 && n1.y == 1);
    assert(swept(NiHalfSpaceBV_HalfSpaceBoxFindIntersect,box,true));
    assert(t == 1 && p.x == 2 && p.y == 1 && n0.y == -1 && n1.x == 2 && n1.y == 5);
    auto& segment = cap.m_kCapsule.m_kSegment;
    segment.m_kDirection.y = -2;
    assert(swept(NiHalfSpaceBV_HalfSpaceCapsuleFindIntersect,cap,true));
    assert(t == 1 && p.x == 2 && p.y == 1 && n0.y == -1 && n1.y == 1);
    segment.m_kOrigin.y = -5;
    segment.m_kDirection.y = 2;
    assert(swept(NiHalfSpaceBV_HalfSpaceCapsuleFindIntersect,cap,true));
    assert(t == 1 && p.x == 6 && p.y == 1);
    segment.m_kOrigin.y = -1;
    segment.m_kDirection.y = 4;
    assert(swept(NiHalfSpaceBV_HalfSpaceCapsuleFindIntersect,cap,true));
    assert(t == 0 && p.x == 1 && p.y == 0);
    segment.m_kDirection.y = 0;
    cap.m_kCenter.y = -1;
    assert(swept(NiHalfSpaceBV_HalfSpaceCapsuleFindIntersect,cap,true));
    assert(t == 0 && p.x == 2 && p.y == 0);
    cap.m_kCenter.y = -9;
    t = -7;
    assert(!NiHalfSpaceBV_HalfSpaceCapsuleFindIntersect(0,plane,up,cap,drift,t,p,true,n0,n1));
    assert(t == 0 && p.x == 2 && p.y == 0);

    assert(IntersectPlanes(1,hi,up,lo,drift,t,p,true,n0,n1));
    assert(t == 1 && p.x == 0 && p.y == 2 && n0.y == -1 && n1.y == 1);
    NiHalfSpaceBV over(NiPoint3(0,3,0),down);
    assert(IntersectPlanes(0,hi,zero,over,zero,t,p,true,n0,n1));
    assert(t == 0 && p.y == 4);
    NiHalfSpaceBV cross(NiPoint3(3,0,0),NiPoint3(1,0,0));
    assert(IntersectPlanes(0,hi,zero,cross,zero,t,p,true,n0,n1));
    assert(t == 0 && p.x == 3 && p.y == 1 && n0.y == -1 && n1.x == -1);
    std::puts("Win32 half-space contacts: sphere, box, capsule, planes and optional outputs passed");
}

void checkVolumeFind()
{
    using namespace NiVolumeStream;
    assert(!NiCollision::volumeFinders);
    NiCollision::VolumeFind* pairs[Count * Count];
    for (auto& f : pairs)
        f = IntersectSpheres;
    NiCollision::InitializeVolumeFinders(pairs);
    const unsigned mask[] = {1, 7, 5, 0, 0x3f, 0x27};
    for (unsigned i = 0; i < Count; ++i)
        for (unsigned j = 0; j < Count; ++j)
            assert(bool(pairs[Count*i + j]) == bool(mask[i] & (1u << j)));
    assert(pairs[Union * Count + LegacyLozenge] == NiUnionBV_UnionOtherFindIntersect);
    NiCollision::volumeFinders = pairs;
    const auto find = NiBoundingVolume_FindIntersect;
    const NiPoint3 z = NiPoint3::ZERO, x(1,0,0), back(-1,0,0), left(-2,0,0), up(0,1,0);
    NiPoint3 p(7,8,9), n(2,3,4), m(5,6,7);
    float t = -1;
    NiSphereBV ball(1,z), other(1,NiPoint3(3,0,0));
    assert(!find(.99999f,ball,z,other,back,t,p,true,n,m));
    assert(t == -1 && p.x == 7 && n.y == 3 && m.y == 6);
    assert(!CheckSweptSphereOverlap(.999999f,ball,z,other,back));
    assert(find(.999999f,ball,z,other,back,t,p,false,n,m));
    assert(t == .999999f && p.x == 1+4*FLT_EPSILON && n.y == 3 && m.y == 6);
    other.m_kSphere = {6,0,0,2};
    assert(find(2,ball,x,other,left,t,p,true,n,m));
    assert(t == 1 && p.x == 2 && n.x == 1 && m.x == -1);
    other.m_kSphere.m_kCenter = 1;
    n.y = m.y = 7;
    assert(find(1,ball,z,other,back,t,p,false,n,m));
    assert(!t && p.x == 0.5f && n.y == 7 && m.y == 7);
    assert(find(1,ball,z,other,x,t,p,false,n,m));
    assert(!t && p.x == 1 && n.x == 1 && m.x == -1 && !n.y && !m.y);
    assert(find(1,ball,z,other,z,t,p,false,n,m) && !t && p.x == -1);
    other.m_kSphere.m_kCenter = 0;
    assert(find(1,ball,z,other,x,t,p,true,n,m) && !t && !p.x && n.x == 1 && m.x == -1);

    NiBoxBV a, b;
    auto& box = b.m_kBox;
    assert(find(0,a,z,b,z,t,p,true,n,m) && !t && !p.x && n.x == 1 && m.x == -1);
    box.m_kCenter = NiPoint3(3,3,0);
    p.y = n.z = m.z = 9;
    assert(!find(1,a,z,b,left,t,p,true,n,m));
    assert(t == 0.5f && p.y == 9 && n.z == 9 && m.z == 9);
    assert(find(1,a,z,b,NiPoint3(-2,-2,0),t,p,true,n,m));
    assert(t == 0.5f && p.x == 1 && p.y == 1 && !p.z && n.x == 1 && !n.y && m.x == -1);
    box.m_kCenter = NiPoint3(3,0,0);
    const NiPoint3 skew(-2,6,0);
    // EA7D40 omits the six motion axes checked by EA0AD0. The candidate
    // at (1,3,0) is projected back onto the first box.
    assert(!NiBoxBV_BoxBoxTestIntersect(1,a,z,b,skew));
    assert(find(1,a,z,b,skew,t,p,true,n,m));
    assert(t == 0.5f && p.x == 1 && p.y == 1 && !p.z && n.x == 1 && m.x == -1);
    n.y = m.y = 4;
    assert(find(1,b,left,a,z,t,p,false,n,m));
    assert(t == 0.5f && p.x == 1 && !p.y && n.y == 4 && m.y == 4);
    const float u = 1.0f/3.0f;
    box.m_akAxis[0] = NiPoint3(u,2*u,2*u);
    box.m_akAxis[1] = NiPoint3(2*u,u,-2*u);
    box.m_akAxis[2] = NiPoint3(-2*u,2*u,-u);
    for (float sign : {-1.0f, 1.0f})
    {
        box.m_kCenter = NiPoint3(0,2.25f*sign,-2.25f*sign);
        assert(find(1,a,z,b,NiPoint3(0,-0.5f*sign,0.5f*sign),t,p,true,n,m));
        assert(std::fabs(t-0.5f)<1.e-5f && std::fabs(p.x)<1.e-5f);
        assert(std::fabs(p.y-sign)<1.e-5f && std::fabs(p.z+sign)<1.e-5f);
        assert(!n.x && std::fabs(n.y-0.70710678f*sign)<1.e-5f && n.y == -n.z && m.y == -n.y);
    }

    NiHalfSpaceBV plane(z,up);
    other.m_kSphere = {0,-3,0,1};
    const NiPoint3 rise(0,3,0);
    assert(find(1,other,rise,plane,up,t,p,true,n,m));
    assert(t == 1 && p.y == 1 && n.y == 1 && m.y == -1);
    assert(find(1,plane,up,other,rise,t,p,true,n,m));
    assert(t == 1 && p.y == 1 && n.y == -1 && m.y == 1);
    assert(!loaders[Union] && !loaders[Sphere]);
    loaders[Union] = NiUnionBV_CreateFromStream;
    loaders[Sphere] = NiSphereBV_CreateFromStream;
    const auto loadPair = [](float first, float second) {
        struct Ball { int tag; float x,y,z,r; };
        struct Record { int tag, count; Ball left, right; };
        Record data{4,2,{0,0,first,0,1},{0,0,second,0,1}};
        CameraRecordIO input;
        std::memcpy(input.bytes, &data, sizeof(data));
        NiStream stream;
        stream.m_pkIstr = &input;
        auto* group = static_cast<NiUnionBV*>(NiBoundingVolume::CreateFromStream(stream));
        stream.m_pkIstr = nullptr;
        assert(group && input.GetPosition() == sizeof(data));
        return group;
    };
    auto* g0 = loadPair(8,0);
    auto* g1 = loadPair(-4,2);
    assert(find(0,ball,z,*g0,z,t,p,true,n,m) && g0->GetWhichObjectIntersect() == 1);
    assert(find(0,*g0,z,*g1,z,t,p,true,n,m) && !t);
    assert(g0->GetWhichObjectIntersect() == 1 && g1->GetWhichObjectIntersect() == 1);
    // (0,1) hits at t=2, (1,0) at t=1; the PC returns the first successful pair.
    assert(find(2,*g0,up,*g1,rise,t,p,true,n,m) && t == 2 && p.y == 9);
    assert(g0->GetWhichObjectIntersect() == 0 && g1->GetWhichObjectIntersect() == 1);
    other.m_kSphere.y = 30;
    assert(!find(1,*g1,z,other,z,t,p,true,n,m) && g1->GetWhichObjectIntersect() == 1);
    delete g1;
    delete g0;
    loaders[Union] = loaders[Sphere] = nullptr;
    NiCollision::volumeFinders = nullptr;
    std::puts("Win32 volume contacts: 16 callbacks, sphere limits, box faces and edges, swapped normals and union order passed");
}

void checkOBBTree()
{
    const NiPoint3 zero = NiPoint3::ZERO, x(1,0,0), y(0,1,0), z(0,0,1);
    const unsigned short face[] = {0,1,2};
    NiPoint3 triangle[] = {zero,NiPoint3(2,0,0),NiPoint3(0,2,0)};
    NiOBBRoot first(1,face,triangle,triangle,1), second(1,face,triangle,triangle,1);
    assert(first.m_pkTree->IsTerminalNode() && !first.m_pkTree->HasChildren());
    assert(!first.CompareBounds(&first,nullptr,nullptr,-1,-1));
    assert(first.CompareBounds(&second,nullptr,nullptr,-1,-1));
    NiOBBox a, b;
    a.root = &first;
    b.root = &second;
    a.local.m_kCenter = zero;
    a.local.m_akAxis[0] = x;
    a.local.m_akAxis[1] = y;
    a.local.m_akAxis[2] = z;
    for (float& extent : a.local.m_afExtent)
        extent = 1;
    a.world = b.world = a.local;
    first.m_fTimeStep = 1;
    assert(!a.TestIntersection(NiPoint3(2,0,0), NiPoint3(-1.e-7f,0,0)));
    assert(a.TestIntersection(NiPoint3(2,0,0), NiPoint3(-2.e-7f,0,0)));
    assert(a.TestIntersection(x,x));
    assert(!a.TestIntersection(NiPoint3(2,0,0),x));
    float t = -1;
    NiPoint3 p(7,8,9);
    assert(a.FindIntersection(b,t,p) && t == 0 && p.x == 7 && p.y == 8 && p.z == 9);
    b.world.m_kCenter = NiPoint3(3,3,0);
    second.m_kValue = NiPoint3(-2,-2,0);
    assert(a.TestIntersection(b) && a.FindIntersection(b,t,p));
    assert(t == 0.5f && p.x == 1 && p.y == 2 && p.z == 0);

    // PC EBC2A0 and EBA680 are deliberately not interchangeable.
    b.world.m_kCenter = NiPoint3(3,0,0);
    second.m_kValue = NiPoint3(-1,4,0);
    assert(!a.TestIntersection(b) && a.FindIntersection(b,t,p));
    assert(t == 1 && p.x == 1 && p.y == 4 && p.z == 0);
    b.world.m_kCenter = NiPoint3(3,4,0);
    second.m_kValue = NiPoint3(-2,-1,0);
    assert(!a.TestIntersection(b) && !a.FindIntersection(b,t,p));
    assert(t == 1 && p.x == 1 && p.y == 4 && p.z == 0);
    b.world.m_akAxis[0] = NiPoint3(.8f,.6f,0);
    b.world.m_akAxis[1] = NiPoint3(-.36f,.48f,.8f);
    b.world.m_akAxis[2] = NiPoint3(.48f,-.64f,.6f);
    b.world.m_kCenter = NiPoint3(-3,-1,-3);
    second.m_kValue = NiPoint3(3,1,3);
    assert(a.TestIntersection(b) && a.FindIntersection(b,t,p));
    assert(std::fabs(t-.310344815f) < 1.e-6f && std::fabs(p.y+.448275864f) < 1.e-6f && p.x == -1 && p.z == -1);

    a.local.m_kCenter = NiPoint3(1,2,3);
    a.local.m_afExtent[1] = 2;
    a.local.m_afExtent[2] = 3;
    NiTransform transform;
    transform.ResetToIdentity();
    transform.m_Rotate.m_pEntry[0][0] = transform.m_Rotate.m_pEntry[1][1] = 0;
    transform.m_Rotate.m_pEntry[0][1] = -1;
    transform.m_Rotate.m_pEntry[1][0] = 1;
    transform.m_fScale = -2;
    transform.m_Translate = NiPoint3(10,20,30);
    {
        float bytes[] = {0,-1,0, 1,0,0, 0,0,1, 10,20,30, -2};
        CameraRecordIO input, output;
        input.limit = output.limit = sizeof(bytes);
        checkScalarTransfers(input, output);
        std::memcpy(input.bytes, bytes, sizeof(bytes));
        NiStream stream;
        stream.m_pkIstr = &input;
        NiTransform restored;
        restored.LoadBinary(stream);
        stream.m_pkIstr = nullptr;
        assert(input.GetPosition() == sizeof(bytes) && !(restored != transform));
        stream.m_pkOstr = &output;
        restored.SaveBinary(&stream);
        stream.m_pkOstr = nullptr;
        assert(output.GetPosition() == sizeof(bytes) && !std::memcmp(output.bytes, bytes, sizeof(bytes)));
    }
    a.Transform(transform);
    assert(a.world.m_kCenter.x == 14 && a.world.m_kCenter.y == 18 && a.world.m_kCenter.z == 24);
    assert(a.world.m_afExtent[0] == -2 && a.world.m_afExtent[1] == -4 && a.world.m_afExtent[2] == -6);
    assert(a.world.m_akAxis[0].y == 1 && a.world.m_akAxis[1].x == -1 && a.world.m_akAxis[2].z == 1);
    NiPoint3 normal;
    a.ComputeNormal(a.world.m_kCenter,normal);
    assert(normal.x == 0 && normal.y == 1 && normal.z == 0);
    transform.m_fScale = 2;
    a.Transform(transform);
    p = a.world.m_kCenter;
    p += y;
    a.ComputeNormal(p,normal);
    assert(normal.x == 1 && normal.y == 0 && normal.z == 0);

    NiPointer<NiNode> scene(new NiNode(0));
    auto* object = scene.m_pObject;
    object->m_kWorld.ResetToIdentity();
    {
        NiPick pick(0,2);
        pick.m_bReturnNormal = true;
        bool hit = false;
        const NiPoint3 origin(.5f,.5f,3), down(0,0,-1);
        assert(first.FindIntersections(origin,down,&pick,hit,object,1) == 0 && hit);
        auto& pool = pick.m_pickResults;
        assert(pool.m_uiValidCount == 1 && pool.m_usSize == 1 && pool.m_usMaxSize == 2);
        auto* record = pool.m_pBase[0];
        assert(record->m_spObject.m_pObject == object && record->m_fDistance == 3);
        assert(record->m_intersect.x == .5f && record->m_intersect.y == .5f && record->m_intersect.z == 0);
        assert(record->m_normal.x == 0 && record->m_normal.y == 0 && record->m_normal.z == 1);
        const NiPoint3 behind(.5f,.5f,-1);
        assert(!first.FindIntersections(behind,z,&pick,hit,object,1) && !hit && pool.m_uiValidCount == 1);
        pick.m_bFrontOnly = false;
        assert(!first.FindIntersections(behind,z,&pick,hit,object,1) && hit && pool.m_uiValidCount == 2);
        auto* third = pick.AddResult(object);
        third->m_fDistance = 2;
        assert(pool.m_usSize == 3 && pool.m_uiValidCount == 3 && pool.m_usMaxSize == 4);
        pool.SortResults();
        assert(pool.m_pBase[0]->m_fDistance == 1 && pool.m_pBase[1] == third && pool.m_pBase[2] == record);
        record->m_fDistance = .25f;
        pool.FindClosest();
        assert(pool.m_uiValidCount == 1 && pool.m_usSize == 3 && pool.m_pBase[0] == record);
        third->m_spProxyParent = object;
        third->m_color[2] = .75f;
        assert(pick.AddResult(object) == third && !third->m_spProxyParent.m_pObject && third->m_color[2] == .75f);
        assert(object->m_uiRefCount == 4);
    }
    assert(object->m_uiRefCount == 1);

    // Non-leaf construction uses the centroid workspace and a real covariance eigensolve.
    const unsigned short indices[] = {0,1,2,3,4,5,6,7,8};
    NiPoint3 vertices[] = {zero,NiPoint3(2,0,0),NiPoint3(0,2,0),
        NiPoint3(4,0,0),NiPoint3(6,0,0),NiPoint3(4,2,0),
        NiPoint3(8,0,0),NiPoint3(10,0,0),NiPoint3(8,2,0)};
    NiOBBRoot tree(3,indices,vertices,vertices,1), group(3,indices,vertices,vertices,3);
    auto* top = tree.m_pkTree;
    assert(top->HasChildren() && !top->IsTerminalNode());
    assert(!group.m_pkTree->HasChildren() && !group.m_pkTree->IsTerminalNode());
    assert(top->m_pLeft->IsTerminalNode() != top->m_pRight->IsTerminalNode());
    for (const auto& vertex : vertices)
    {
        auto& box = top->m_box.local;
        const NiPoint3 d(vertex.x-box.m_kCenter.x,vertex.y-box.m_kCenter.y,vertex.z-box.m_kCenter.z);
        for (int i = 0; i < 3; ++i)
            assert(std::fabs(d.Dot(box.m_akAxis[i])) <= box.m_afExtent[i] + 1.e-5f);
    }
    assert(tree.CompareBounds(&first,object,object,-1,-1));
    bool hit = false;
    assert(!tree.TestAgainst(&first,nullptr,nullptr,object,object,0,0,&hit) && hit);
    NiPick many(1,1);
    tree.FindIntersections(NiPoint3(4.5f,.5f,3),NiPoint3(0,0,-1),&many,hit,object,2);
    assert(many.m_pickResults.m_uiValidCount == 1 && many.m_pickResults.m_pBase[0]->m_fDistance == 3);
    assert(top->m_uiChangeStamp == 2);
    tree.m_uiChangeStamp = 2;
    object->m_kWorld.m_Translate.x = 20;
    assert(tree.CompareBounds(&first,object,object,0,0));
    tree.m_uiChangeStamp = 1;
    assert(!tree.CompareBounds(&first,object,object,0,0));
    std::puts("Win32 OBB: ray/triangle, sweep, tree, transform, change stamp and pick record pool passed");
}

int obbCallbackOrder, obbFirstResult, obbSecondResult;
OBBCollisionRecord obbFirst, obbSecond;

int __cdecl recordFirstOBB(OBBCollisionRecord* record)
{
    obbCallbackOrder = 10 * obbCallbackOrder + 1;
    obbFirst = *record;
    return obbFirstResult;
}

int __cdecl recordSecondOBB(OBBCollisionRecord* record)
{
    obbCallbackOrder = 10 * obbCallbackOrder + 2;
    obbSecond = *record;
    return obbSecondResult;
}

void checkOBBCallbacks()
{
    const auto live = NiRefObject::ms_lObjectCount;
    {
        NiPointer<NiNode> root0(new NiNode(1)), root1(new NiNode(1));
        NiPointer<NiNode> leaf0(new NiNode(0)), leaf1(new NiNode(0));
        root0->AddObjectAt(0,leaf0.m_pObject);
        root1->AddObjectAt(0,leaf1.m_pObject);
        NiPointer<NiCollisionData> c0(new NiCollisionData), c1(new NiCollisionData), cap(new NiCollisionData);
        assert(c0->GetRTTI() == &NiCollisionData::ms_RTTI &&
               c0->GetRTTI()->m_pkBaseRTTI == &NiCollisionObject::ms_RTTI);
        assert(c0->m_eCollisionMode == 3 && c0->m_ePropagationMode == 2 && !c0->m_pkOBBRoot);
        c0->SetSceneObject(leaf0.m_pObject);
        c1->SetSceneObject(root1.m_pObject);
        c0->m_pfnCollideCallback = recordFirstOBB;
        c1->m_pfnCollideCallback = recordSecondOBB;
        const NiPoint3 z = NiPoint3::ZERO;
        NiPoint3 a[] = {z,NiPoint3(2,0,0),NiPoint3(0,2,0)};
        NiPoint3 b[] = {NiPoint3(.25f,.25f,1),NiPoint3(1.25f,.25f,1),NiPoint3(.25f,1.25f,1)};
        const unsigned short face[] = {0,1,2};
        NiOBBRoot& low = *(c0->m_pkOBBRoot = new NiOBBRoot(1,face,a,a,1));
        NiOBBRoot& high = *(c1->m_pkOBBRoot = new NiOBBRoot(1,face,b,b,1));
        low.m_fTimeStep = high.m_fTimeStep = 2;
        low.m_kValue = NiPoint3(2,0,0);
        high.m_kValue = NiPoint3(2,0,-1);
        auto collide = [&](int r0, int r1, int expectedOrder)
        {
            obbCallbackOrder = 0;
            obbFirstResult = r0;
            obbSecondResult = r1;
            bool hit = false;
            int result = low.TestAgainst(&high,root0.m_pObject,root1.m_pObject,
                leaf0.m_pObject,leaf1.m_pObject,-1,-1,&hit);
            assert(hit && obbCallbackOrder == expectedOrder);
            return result;
        };
        assert(collide(0,0,12) == 0);
        assert(collide(1,0,12) == 1);
        assert(collide(2,1,12) == 2);
        assert(collide(0,2,12) == 2);
        assert(obbFirst.root0 == root0.m_pObject && obbFirst.root1 == root1.m_pObject);
        assert(obbSecond.root0 == obbFirst.root1 && obbSecond.root1 == obbFirst.root0);
        assert(obbFirst.object0 == leaf0.m_pObject && obbFirst.object1 == leaf1.m_pObject);
        assert(obbSecond.object0 == obbFirst.object0 && obbSecond.object1 == obbFirst.object1);
        assert(obbFirst.vertices0[0] == a && obbFirst.vertices1[0] == b);
        assert(obbSecond.vertices0 == obbFirst.vertices0 && obbSecond.vertices1 == obbFirst.vertices1);
        assert(obbFirst.time == 1 && obbFirst.point.x >= 2.25f && obbFirst.point.x <= 3.25f && obbFirst.point.z == 0);
        assert(obbSecond.time == obbFirst.time && obbSecond.point.x == obbFirst.point.x);
        // Existing collision data with no callback suppresses fallback to the leaf.
        cap->SetSceneObject(root0.m_pObject);
        assert(collide(2,1,2) == 1);

        OBBCollisionRecord manual{};
        manual.root0 = root0.m_pObject;
        manual.root1 = root1.m_pObject;
        manual.object0 = leaf0.m_pObject;
        manual.object1 = leaf1.m_pObject;
        manual.point = z;
        manual.normal0 = NiPoint3(1,2,3);
        manual.normal1 = NiPoint3(4,5,6);
        obbCallbackOrder = 0;
        assert(NiOBBNode_CollisionCallback(&manual) == 1 && obbCallbackOrder == 2);
        assert(manual.normal0.x == 4 && manual.normal0.z == 6 && manual.normal1.y == 2);
        assert(manual.root0 == root1.m_pObject && !manual.vertices0 && !manual.vertices1);

        NiUpdateData update;
        root0->m_kWorld.ResetToIdentity();
        auto& r = root0->m_kWorld.m_Rotate.m_pEntry;
        r[0][0] = r[1][1] = 0;
        r[0][1] = -1;
        r[1][0] = 1;
        cap->m_kWorldVelocity = NiPoint3(20,30,40);
        c0->m_kLocalVelocity = NiPoint3(1,2,3);
        assert(!NiCollisionData::ms_bUpdateWorldVelocity);
        c0->Unk_24(update);
        assert(c0->m_kWorldVelocity.x == 0 && c0->m_bWorldVerticesNeedUpdate && c0->m_bWorldNormalsNeedUpdate);
        NiCollisionData::ms_bUpdateWorldVelocity = true;
        c0->Unk_24(update);
        NiCollisionData::ms_bUpdateWorldVelocity = false;
        assert(c0->m_kWorldVelocity.x == 18 && c0->m_kWorldVelocity.y == 31 && c0->m_kWorldVelocity.z == 43);
        obbFirst = obbSecond = {};
    }
    assert(live == NiRefObject::ms_lObjectCount);
    std::puts("Win32 NiCollisionData: motion, triangle contact, callback order, fallback, normals and release passed");
}

void checkPickTraversal()
{
    using namespace NiPickIntersections;
    const auto live = NiRefObject::ms_lObjectCount;
    {
        const NiPoint3 zero = NiPoint3::ZERO, direction(0,0,2);
        NiPick pick(0,2);
        auto& results = pick.m_pickResults;
        assert(!pick.PerformPick(zero, direction, false));
        NiPointer<NiNode> root(new NiNode(0));
        auto& node = *root.m_pObject;
        pick.m_spRoot = &node;
        node.EnsureWorldBound();
        auto& bound = node.GetBoundingVolume();
        bound.m_kCenter = NiPoint3(0,0,4);
        bound.m_fRadius = 1;
        assert(RayIntersectsBound(node, zero, direction));
        assert(RayIntersectsBound(node, NiPoint3(1,0,0), direction)); // tangent
        assert(!RayIntersectsBound(node, NiPoint3(1.01f,0,0), direction));
        assert(!RayIntersectsBound(node, NiPoint3(0,0,6), direction));
        assert(!RayIntersectsBound(node, zero, zero));
        assert(RayIntersectsBound(node, NiPoint3(0,0,5), direction));
        assert(RayIntersectsBound(node, bound.m_kCenter, zero));

        pick.m_ePickType = NiPick::FIND_FIRST;
        pick.m_eIntersectType = NiPick::BOUND_INTERSECT;
        assert(pick.PerformPick(zero, direction, false) && results.m_uiValidCount == 1);
        assert(results.m_pBase[0]->m_spObject.m_pObject == &node);
        assert(pick.PerformPick(zero, direction, true) && results.m_uiValidCount == 2);
        node.m_uFlags |= 1;
        pick.m_bObserveAppCullFlag = true;
        assert(!pick.PerformPick(zero, direction, false) && !results.m_uiValidCount);
        pick.m_bObserveAppCullFlag = false;
        assert(pick.PerformPick(zero, direction, false));
        node.m_uFlags &= ~1u;
        node.m_uFlags |= 1u << 21;
        assert(!pick.PerformPick(zero, direction, false));
        node.m_uFlags &= ~(1u << 21);
        bound.m_kCenter.x = 20;
        assert(!pick.PerformPick(zero, direction, false));
        node.m_uFlags |= 1u << 13;
        assert(pick.PerformPick(zero, direction, false));

        // Only the descriptor is supplied by the fixture. Traversal, node
        // selection, the scene bounds and pooled records are game code.
        struct Leaf final : NiAVObject
        {
            const NiRTTI* type;
            Leaf(const NiRTTI& t, float z) : type(&t)
            {
                m_kWorld.m_Translate = NiPoint3(0,0,z);
                EnsureWorldBound();
                GetBoundingVolume().m_kCenter = m_kWorld.m_Translate;
                GetBoundingVolume().m_fRadius = 1.0f;
            }
            const NiRTTI* GetRTTI() const override { return type; }
        };
        NiPointer<NiSwitchNode> sw(new NiSwitchNode);
        sw->EnsureWorldBound();
        sw->GetBoundingVolume().m_kCenter = NiPoint3(0,0,4);
        sw->GetBoundingVolume().m_fRadius = 4;
        auto* line = new Leaf(NiGeometryTypes::NiLines, 5);
        auto* particles = new Leaf(NiGeometryTypes::NiParticles, 3);
        sw->AddObjectAt(1, line);
        sw->AddObjectAt(4, particles);
        node.AddObjectAt(3, sw.m_pObject);
        pick.m_ePickType = NiPick::FIND_ALL;
        pick.m_eIntersectType = NiPick::TRIANGLE_INTERSECT;
        sw->m_iIndex = 1;
        assert(!pickLines && !pickParticles);
        assert(!pick.PerformPick(zero, direction, false) && !results.m_uiValidCount);
        pickLines = pickParticles = true;
        for (int index : {-1,0,2,5})
        {
            sw->m_iIndex = index;
            assert(!pick.PerformPick(zero, direction, false) && !results.m_uiValidCount);
        }
        sw->m_iIndex = 1;
        assert(!pick.PerformPick(zero, direction, false) && results.m_uiValidCount == 1);
        auto* first = results.m_pBase[0];
        assert(first->m_spObject.m_pObject == line && first->m_fDistance == 5);
        sw->m_iIndex = 4;
        assert(!pick.PerformPick(zero, direction, false) && results.m_uiValidCount == 1);
        assert(first->m_spObject.m_pObject == particles && first->m_fDistance == 3 && first->m_intersect.z == 6);
        node.AddObjectAt(5, new Leaf(NiGeometryTypes::NiLines, 6));
        assert(!pick.PerformPick(zero, direction, false) && results.m_uiValidCount == 2);
        assert(results.m_pBase[1]->m_fDistance == 6);
        pick.m_ePickType = NiPick::FIND_FIRST;
        pick.m_eSortType = NiPick::NO_SORT;
        assert(pick.PerformPick(zero, direction, false) && results.m_uiValidCount == 1);
        assert(first->m_spObject.m_pObject == particles);
        pickParticles = pickLines = false;
    }
    assert(live == NiRefObject::ms_lObjectCount);
    std::puts("Win32 NiPick: bounds, flags, sparse nodes, switch, line and particle records passed");
}

void checkPickStreams()
{
    using Block = NiAdditionalGeometryData::NiAGDDataBlock;
    using Stream = NiAdditionalGeometryData::NiAGDDataStream;
    NiAdditionalGeometryData mesh{};
    assert(!mesh.IsPacked());
    Block* block = mesh.CreateNiAGDDataBlock();
    assert(block && !block->size && !block->data && !block->ownsData);
    assert(!block->AllocateBuffer(0));
    block->size = 64;
    block->data = static_cast<unsigned char*>(block->AllocateBuffer(block->size));
    block->ownsData = true;
    assert(FnvMemory::Size(block->data) >= 64);

    Stream streams[] = {{0,1,12,24,29,0,1}, {0,2,8,16,29,0,13}, {0,3,4,8,29,0,21}};
    mesh.m_uiRevision = 99;
    mesh.m_usVertexCount = 2;
    mesh.m_uiStreamCount = 3;
    mesh.m_pkStreams = streams;
    mesh.m_usBlockCapacity = mesh.m_usBlockCount = 1;
    mesh.m_ppkBlocks = &block;
    unsigned int size = 88;
    assert(!mesh.LockDataBlock(1, size) && !size);
    assert(mesh.LockDataBlock(0, size) == block->data && size == 64);
    const float values[] = {3, -4, 5, .5f, .25f};
    const unsigned int color = 0x80402010;
    std::memcpy(block->data + 30, values, sizeof(values));
    std::memcpy(block->data + 50, &color, sizeof(color));
    unsigned char* bytes = nullptr;
    unsigned short count = 0;
    unsigned type, total, unit, stride;
    auto get = [&](unsigned i) { return mesh.GetDataStream(i, bytes, type, count, total, unit, stride); };
    assert(get(0) && type == 1 && count == 2 && total == 24 && unit == 12 && stride == 29);
    NiPoint3 p;
    NiGeometryIterator{bytes,stride,false}.Get(1,p);
    assert(p.x == 3 && p.y == -4 && p.z == 5);
    assert(get(1) && type == 2 && total == 16 && unit == 8);
    NiPoint2 tex;
    NiGeometryIterator{bytes,stride,false}.Get(1,tex);
    assert(tex.x == .5f && tex.y == .25f);
    assert(get(2) && type == 3 && total == 8 && unit == 4);
    float rgba[4];
    NiGeometryIterator{bytes,stride,true}.Get(1,rgba);
    assert(rgba[0] == 64/255.f && rgba[1] == 32/255.f && rgba[2] == 16/255.f && rgba[3] == 128/255.f);
    const float full[] = {.25f, .125f, 1, 0};
    std::memcpy(block->data + 1, full, sizeof(full));
    NiGeometryIterator{block->data + 1,16,false}.Get(0,rgba);
    assert(!std::memcmp(rgba, full, sizeof(full)));
    assert(!get(3));
    streams[0].type = 0;
    assert(!get(0) && !type);
    streams[1].blockOffset = 65;
    assert(!get(1) && type == 2 && unit == 8);
    mesh.UnlockDataBlock(1);
    assert(mesh.m_uiRevision == 99);
    mesh.UnlockDataBlock(0);
    assert(mesh.m_uiRevision == 100);
    block->FreeBuffer(nullptr);
    assert(!FnvMemory::Size(block->data));
    delete block;
    std::puts("Win32 pick streams: block lifetime, interleaved XYZ, UV, BGRA and float colors passed");
}

void checkGeometryBuffers()
{
    auto* data = new NiGeometryBufferData;
    NiGeometryData::RendererData* base = data;
    assert(!data->m_uiRegisterStreamCount && !data->m_ppkVertexBuffers && !data->m_puiVertexStrides);
    assert(!data->m_pkOwnerGroup && !data->m_pkVertexDeclaration && !data->m_pkIndexBuffer);
    assert(data->m_eRequestType == 4 && !data->m_uiValue1 && !data->m_uiPrimitiveCount);
    for (unsigned mask = 0; mask < 8; ++mask)
        for (unsigned sets = 0; sets <= 9; ++sets)
        {
            data->m_uiValue1 = (sets << 24) | (mask << 21) | 0x1fffff;
            for (int k = -1; k <= 15; ++k)
            {
                const bool expected = (k == 3 && (mask & 4)) || (k == 4 && (mask & 2)) ||
                    ((k == 13 || k == 14) && (mask & 1)) ||
                    (k >= 5 && k <= 12 && static_cast<unsigned>(k - 5) < sets);
                assert(base->IsKindEnabled(k) == expected);
            }
        }

    NiVBChip chips[2];
    data->SetStreamCount(2);
    for (unsigned i = 0; i < 2; ++i)
    {
        assert(!data->m_ppkVertexBuffers[i] && !data->m_puiVertexStrides[i]);
        data->m_ppkVertexBuffers[i] = &chips[i];
        data->m_puiVertexStrides[i] = 12 + 8 * i;
    }
    auto* old = data->m_ppkVertexBuffers;
    auto* strides = data->m_puiVertexStrides;
    assert(FnvMemory::Size(old) >= 2 * sizeof(*old) && FnvMemory::Size(strides) >= 2 * sizeof(*strides));
    data->SetStreamCount(2);
    assert(old == data->m_ppkVertexBuffers && strides == data->m_puiVertexStrides);
    data->SetStreamCount(5);
    assert(!FnvMemory::Size(old) && !FnvMemory::Size(strides));
    for (unsigned i = 0; i < 5; ++i)
    {
        assert(data->m_ppkVertexBuffers[i] == (i < 2 ? chips + i : nullptr));
        assert(data->m_puiVertexStrides[i] == (i < 2 ? 12 + 8 * i : 0));
    }
    data->SetStreamCount(1);
    assert(data->m_ppkVertexBuffers[0] == chips && data->m_puiVertexStrides[0] == 12);
    data->SetStreamCount(0);
    assert(!data->m_uiRegisterStreamCount);
    data->SetStreamCount(3);
    old = data->m_ppkVertexBuffers;
    strides = data->m_puiVertexStrides;
    assert(!old[0] && !strides[0]);
    assert(FnvMemory::Size(data) >= sizeof(*data));
    delete base;
    assert(!FnvMemory::Size(old) && !FnvMemory::Size(strides) && !FnvMemory::Size(data));
    std::puts("Win32 geometry buffers: kind masks, stream resize and virtual release with the game allocator passed");
}

void checkMeshMath()
{
    static_assert(std::is_abstract_v<NiGeometryData>);
    static_assert(std::is_abstract_v<NiTriBasedGeomData>);
    static_assert(!std::is_abstract_v<NiTriShapeDynamicData>);
    static_assert(!std::is_abstract_v<NiTriStripsDynamicData>);
    auto bits = [](float value) {
        unsigned result;
        std::memcpy(&result, &value, sizeof(result));
        return result;
    };
    NiBound bound;
    bound.ComputeFromPoints(-1, static_cast<const NiPoint3*>(nullptr));
    assert(bound.m_kCenter.x == 0 && bound.m_kCenter.y == 0 && bound.m_kCenter.z == 0 && !bound.m_fRadius);
    NiPoint3 points[] = {{4,2,3}, {-2,2,3}, {1,-1,3}, {1,5,3}, {1,2,6}, {1,2,0}, {2,3,4}};
    bound.ComputeFromPoints(7, points);
    assert(bound.m_kCenter.x == 1 && bound.m_kCenter.y == 2 && bound.m_kCenter.z == 3);
    assert(bound.m_fRadius == 3);
    bound.ComputeBoundingSphere(1, points);
    assert(bound.m_kCenter.x == 4 && bound.m_kCenter.y == 2 && bound.m_kCenter.z == 3 && !bound.m_fRadius);
    const NiPoint3 opposite[] = {{1.00000012f, .381f, .94f}, {-1.00000012f, -.381f, -.94f}};
    bound.ComputeBoundingSphere(2, opposite);
    assert(bits(bound.m_fRadius) == 0x3fb650f7);
    bound.ComputeBoundingSphere(0, nullptr);
    assert(!bound.m_fRadius && !bound.m_kCenter.x);

    assert(!NiPoint3_ms_pSqrtTable);
    NiPoint3::InitializePoint3();
    struct Vertex { NiPoint3 normal; unsigned tag; };
    Vertex rows[] = {{{1,1,1}, 12}, {{0,0,0}, 13}, {{3,-4,0}, 14}};
    NiPoint3::NiPoint3_UnitizeVector(rows[0].normal);
    for (float f : rows[0].normal.components) assert(bits(f) == 0x3f13cd3a);
    NiPoint3::NormalizePoints(&rows[0].normal, 3, sizeof(Vertex));
    for (float f : rows[0].normal.components) assert(bits(f) == 0x3f141758);
    for (float f : rows[1].normal.components) assert(f == 0.0f);
    assert(rows[2].normal.x == .6f && rows[2].normal.y == -.8f && rows[2].normal.z == 0.0f);
    for (int i = 0; i < 3; ++i) assert(rows[i].tag == 12u + i);
    NiPoint3 tiny(0,0,1e-8f), underflow(0,0,1e-25f);
    NiPoint3::NiPoint3_UnitizeVector(tiny);
    NiPoint3::NiPoint3_UnitizeVector(underflow);
    assert(bits(tiny.z) == 0x3f802999 && underflow.z == 0.0f);
    NiPoint3::NormalizePoints(nullptr, 0, 0);
    NiPoint3::ShutdownPoint3();
    std::puts("Win32 mesh math: bounds, rounded radius, two-stage normals, tiny and strided vectors passed");
}

// Construct PC records without calling the writer under test. Both start with
// the same one-vertex NBT mesh, including a link to no additional data.
void checkMeshRecords()
{
    const auto live = NiRefObject::ms_lObjectCount;
    auto record = [](CameraRecordIO& io, bool strips, unsigned group, bool payload = true) {
        unsigned used = 0;
        auto put = [&](auto v) {
            assert(used + sizeof(v) <= sizeof io.bytes);
            std::memcpy(io.bytes + used, &v, sizeof(v));
            used += sizeof(v);
        };
        auto word = [&](unsigned v) { put(static_cast<unsigned short>(v)); };
        auto byte = [&](unsigned v) { put(static_cast<unsigned char>(v)); };
        put(group); word(1); byte(6); byte(9); byte(1);
        if (payload) { put(0.f); put(2.f); put(3.f); }
        word(0x1001); byte(1);
        if (payload)
            for (int i = 1; i <= 9; ++i) put(static_cast<float>(i));
        put(4.f); put(5.f); put(6.f); put(7.f);
        byte(1);
        if (payload) {
            put(.5f); put(.25f); put(.75f); put(1.f);
            put(-1.f); put(2.f);
        }
        word(0x4000); put(0xffffffffu);
        assert(used == (payload ? 107u : 35u));
        word(1); // Triangle count.
        if (strips) {
            word(1); word(3); byte(1);
            word(0); word(0); word(0);
        } else {
            put(3u); byte(1); word(0); word(0); word(0);
            word(4);
            // First-fit shared normals: 3 entries in a block of four,
            // all eight entries in the new head, then reuse the old tail.
            for (unsigned length : {3u, 8u, 1u, 0u}) {
                word(length);
                for (unsigned j = 0; j < length; ++j) word(length + j);
            }
        }
        io.limit = used;
    };

    const auto equal = [](const NiObject* lhs, NiObject* rhs) { return lhs->IsEqual(rhs); };
    for (bool strips : {false, true}) {
        const char* type = strips ? "NiTriStripsData" : "NiTriShapeData";
        const auto factory = strips ? NiTriStripsData_CreateObject : NiTriShapeData_CreateObject;
        assert(!FnvNif::FindFactory(type));
        assert(!NiStream::RegisterObjectLoader(type, factory));
        {
            NiStream stream;
            stream.m_BSStreamHeader.uiVersion = 34;
            CameraRecordIO input, output;
            record(input, strips, 0u);
            NiPointer<NiObject> object(FnvNif::FindFactory(type)());
            auto* data = static_cast<NiTriBasedGeomData*>(object.m_pObject);
            assert(!std::strcmp(data->GetRTTI()->m_pcName, type));
            assert(data->m_bSaveVertexData && !data->m_usVertices && !data->m_usTriangles);
            stream.m_pkIstr = &input;
            object->LoadBinary(stream);
            stream.m_pkIstr = nullptr;
            object->LinkObject(stream);
            assert(input.GetPosition() == input.limit && stream.m_uiLinkIndex == 1);
            assert(!data->m_spAdditionalGeomData.m_pObject && data->m_usDataFlags == 0x1001);
            assert(data->m_pkNormal[2].z == 9.f && data->m_kBound.m_fRadius == 7.f);
            assert(data->m_pkColor->b == .75f && data->m_pkTexture->x == -1.f);
            assert(data->GetBlockAllocationSize() == (strips ? 80u : 72u));
            if (!strips) {
                auto* rows = data->IsTriShapeData()->m_pkSharedNormals;
                assert(rows && rows[0].m_usNormalCount == 3 && rows[1].m_pusNormalIndices[7] == 15);
                assert(rows[2].m_pusNormalIndices == rows[0].m_pusNormalIndices + 3);
                assert(!rows[3].m_usNormalCount && !rows[3].m_pusNormalIndices);
            }
            data->m_usDirtyFlags |= 0x0fffu;
            stream.m_pkOstr = &output;
            object->SaveBinary(stream);
            stream.m_pkOstr = nullptr;
            assert(output.GetPosition() == input.limit && !std::memcmp(input.bytes, output.bytes, input.limit));

            // Exercise registration, save links, object-size table, factory
            // lookup and cleanup through the native whole-file path too.
            NiStream save, reload;
            save.m_BSStreamHeader.uiVersion = 34;
            save.InsertObject(data);
            char* file = nullptr;
            int length = 0;
            assert(save.Save(file, length) && file && length > 0);
            assert(reload.Load(file, length) && reload.GetObjectCount() == 1);
            FnvMemory::Free(file);
            auto* other = static_cast<NiTriBasedGeomData*>(reload.GetRootObject(0));
            assert(other && other != data && equal(data, other) && equal(other, data));
            other->m_pkNormal[2].z = -2.f;
            assert(!equal(data, other));
            other->m_pkNormal[2].z = 9.f;
            other->m_pkVertex->x = -0.f;
            assert(equal(data, other));
            other->m_pkVertex->x = std::numeric_limits<float>::quiet_NaN();
            assert(!equal(data, other));
            other->m_pkVertex->x = 0.f;
            auto* colors = data->m_pkColor;
            data->m_pkColor = nullptr;
            assert(equal(data, other) && !equal(other, data));
            data->m_pkColor = colors;
            other->m_pkTexture->x = 9.f;
            assert(!equal(data, other));
            data->m_usDataFlags = other->m_usDataFlags = 0x1000;
            assert(equal(data, other));
            if (strips) {
                auto* a = data->IsTriStripsData();
                auto* b = other->IsTriStripsData();
                assert(a && b && b->m_pusStripLengths[0] == 3);
                b->m_pusStripLists[2] = 1;
                assert(!equal(data, other));
                a->m_usTriangles = b->m_usTriangles = 0xffffu;
                assert(equal(data, other)); // 0xffff + 2 wraps to one index.
                b->m_pusStripLists[0] = 1;
                assert(!equal(data, other));
            } else {
                auto* b = other->IsTriShapeData();
                assert(b && b->m_usSharedNormalsArraySize == 4);
                b->m_pkSharedNormals[1].m_pusNormalIndices[1] = 22;
                assert(equal(data, other)); // Extra normal indices do not participate.
                b->m_pusTriList[2] = 1;
                assert(!equal(data, other));
            }
        }
        NiStream::UnregisterObjectLoader(type);
        assert(!FnvNif::FindFactory(type) && NiRefObject::ms_lObjectCount == live);
    }

    // Grouped geometry shares its current group. Use a single active
    // group, restoring the slot after deletion and before stream teardown.
    for (bool truncated : {false, true}) {
        NiStream stream;
        stream.m_BSStreamHeader.uiVersion = 34;
        CameraRecordIO groups, input;
        const unsigned table[] = {1, 72};
        std::memcpy(groups.bytes, table, sizeof(table));
        stream.m_pkIstr = &groups;
        stream.LoadObjectGroups();
        auto* group = stream.GetObjectGroup(1);
        assert(stream.GetIDFromGroup(group) == 1 && stream.GetIDFromGroup(nullptr) == 0);
        record(input, false, 1u);
        if (truncated) input.limit = 106;
        stream.m_pkIstr = &input;
        {
            NiTriShapeData mesh;
            assert(!mesh.GetGroup());
            try {
                mesh.LoadBinary(stream);
                assert(!truncated);
                assert(mesh.GetGroup() == group && group->m_uiRefCount == 5);
                assert(mesh.m_pkVertex == group->m_pvBuffer);
                assert(group->m_pvFree == static_cast<char*>(group->m_pvBuffer) + 72);
            } catch (const std::runtime_error&) {
                assert(truncated && !mesh.GetGroup() && !mesh.m_pkVertex);
                assert(group->m_pvFree == group->m_pvBuffer);
            }
        }
        assert(group->m_uiRefCount == 1);
        NiTriShapeData reset;
        reset.SetGroup(nullptr);
        stream.m_pkIstr = nullptr;
    }
    {
        NiTriShapeData first(0, nullptr, nullptr, nullptr, nullptr, 2, DataFlags_None, 0, nullptr);
        NiTriShapeData empty;
        NiTriStripsData next(0, nullptr, nullptr, nullptr, nullptr, 3, DataFlags_None, 0, 0, nullptr, nullptr);
        assert(!first.m_usDataFlags && next.m_usDataFlags == 1);
        assert(next.m_usID == static_cast<unsigned short>(first.m_usID + 1));
        assert(empty.m_usTriangles == 0 && empty.m_bSaveVertexData && !empty.m_pkBuffData);
    }
    assert(NiRefObject::ms_lObjectCount == live);
    std::puts("Win32 mesh records: shape and strip NIF round trips, shared normals, groups, equality and ownership passed");
}

void checkDynamicMeshRecords()
{
    const auto live = NiRefObject::ms_lObjectCount;
    for (bool strips : {false, true})
    {
        const char* name = strips ? "NiTriStripsDynamicData" : "NiTriShapeDynamicData";
        const auto factory = strips ? NiTriStripsDynamicData_CreateObject : NiTriShapeDynamicData_CreateObject;
        assert(!FnvNif::FindFactory(name));
        assert(!NiStream::RegisterObjectLoader(name, factory));
        {
            // Active positions span [0,2]. The extra vertex at 100 is not
            // part of the shape bound, but DOES affect the strip bound.
            auto* positions = static_cast<NiPoint3*>(g_memoryManager.Allocate(4 * sizeof(NiPoint3)));
            for (unsigned i = 0; i < 4; ++i)
                ::new (static_cast<void*>(positions + i)) NiPoint3(i == 3 ? 100.f : float(i), 0.f, 0.f);
            auto* indices = static_cast<unsigned short*>(_NiMalloc_00aa1070(6 * sizeof(unsigned short)));
            for (unsigned i = 0; i < 6; ++i)
                indices[i] = static_cast<unsigned short>(i % 3);
            NiTriBasedGeomData* data;
            if (strips)
            {
                auto* length = static_cast<unsigned short*>(_NiMalloc_00aa1070(sizeof(unsigned short)));
                *length = 6;
                data = new NiTriStripsDynamicData(4, positions, nullptr, nullptr, nullptr, 0,
                                                 DataFlags_None, 4, 1, length, indices, 3, 1);
                assert(*length == 6);
            }
            else
            {
                data = new NiTriShapeDynamicData(4, positions, nullptr, nullptr, nullptr, 0,
                                                DataFlags_None, 2, indices, 3, 1);
                assert(data->IsTriShapeData()->m_uiTriListLength == 6);
            }
            NiPointer<NiObject> owned(data);
            assert(data->GetRTTI()->m_pkBaseRTTI == (strips ? &NiTriStripsData::ms_kRTTI : &NiTriShapeData::ms_kRTTI));
            assert(data->GetActiveVertexCount() == 3 && data->GetActiveTriangleCount() == 1);
            assert(data->m_usVertices == 4 && data->m_usTriangles == (strips ? 4 : 2));
            assert(data->m_kBound.m_fRadius == (strips ? 50.f : 1.f));

            NiStream stream;
            CameraRecordIO output;
            stream.m_pkOstr = &output;
            data->SaveBinary(stream);
            stream.m_pkOstr = nullptr;
            const unsigned size = output.GetPosition();
            const unsigned short tail[] = {3, 1};
            assert(size >= sizeof(tail) && !std::memcmp(output.bytes + size - sizeof(tail), tail, sizeof(tail)));
            NiStream reloaded;
            stream.InsertObject(data);
            stream.m_BSStreamHeader.uiVersion = 34;
            char* buffer = nullptr;
            int length = 0;
            assert(stream.Save(buffer, length) && reloaded.Load(buffer, length));
            FnvMemory::Free(buffer);
            auto* copy = static_cast<NiTriBasedGeomData*>(reloaded.GetRootObject(0));
            assert(copy && copy != data && copy->GetRTTI() == data->GetRTTI() && copy->IsEqual(data));
            assert(copy->GetActiveVertexCount() == 3 && copy->GetActiveTriangleCount() == 1);

            NiViewerStringsArray lines(0, 2);
            copy->GetViewerStrings(&lines);
            const unsigned n = lines.m_usSize;
            assert(n >= 3);
            assert(!std::strcmp(lines.m_pBase[n-3], strips ? "--- NiTriStripsDynamicData ---" : "--- NiTriShapeDynamicData ---"));
            assert(!std::strcmp(lines.m_pBase[n-2], "m_usActiveVertices = 3"));
            assert(!std::strcmp(lines.m_pBase[n-1], "m_usActiveTriangles = 1"));
            for (unsigned i = 0; i < n; ++i)
                _NiFree_00aa10f0(const_cast<char*>(lines.m_pBase[i]));

            copy->SetActiveVertexCount(2);
            assert(!copy->IsEqual(data));
            copy->SetActiveVertexCount(3);
            assert(copy->IsEqual(data));
            if (strips)
                assert(copy->IsTriStripsData()->m_pusStripLengths[0] == 6);
            copy->SetActiveTriangleCount(2);
            unsigned short count = 0;
            const unsigned short *lengths = nullptr, *list = nullptr;
            unsigned indexCount = 0;
            copy->GetStripData(&count, &lengths, &list, &indexCount);
            assert(!copy->IsEqual(data) && list && list != indices);
            if (strips)
                assert(count == 1 && lengths && lengths[0] == 2 && indexCount == 4);
            else
                assert(count == 2 && !lengths && indexCount == 6);
        }
        NiStream::UnregisterObjectLoader(name);
        assert(NiRefObject::ms_lObjectCount == live);
    }
    std::puts("Win32 dynamic mesh: active counts, bound inputs, factories, NIF, equality and viewer strings passed");
}

// Exercise the PC NiShader table through a base pointer, including methods
// returning false without modifying the caller's output slots.
__declspec(noinline) void checkBaseShaderDispatch(NiShader* shader)
{
    assert(shader->GetRTTI() == &NiShaderTypes::NiShader);
    assert(!shader->IsNiNode() && !shader->IsFadeNode() && !shader->IsMultiBoundNode());
    assert(!shader->IsGeometry() && !shader->IsTriBasedGeometry() && !shader->IsTriStrips());
    assert(!shader->IsTriShape() && !shader->IsSegmentedTriShape() && !shader->IsResizableTriShape());
    assert(!shader->IsParticlesGeom() && !shader->IsLineGeometry());
    assert(!shader->IsBhkNiCollisionObject() && !shader->IsBhkBlendCollisionObject());
    assert(!shader->IsBhkRigidBody() && !shader->IsBhkLimitedHingeConstraint());
    assert(!shader->IsInitialized() && shader->Initialize() && shader->IsInitialized());
    assert(shader->Initialize() && shader->SetupGeometry(nullptr));

    NiTransform xf;
    NiBound bound;
    assert(!shader->GetGeometryRenderCount(nullptr, nullptr, nullptr, nullptr, nullptr, xf, bound));
    assert(!shader->SetupGeometryShader(nullptr, nullptr, nullptr, nullptr, nullptr, xf, bound));
    assert(!shader->UpdateGeometryEffects(nullptr, nullptr, nullptr, nullptr, nullptr, xf, bound));
    assert(!shader->RenderPartitionedSkinGeometry(nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, xf, bound));
    assert(!shader->SetupTransformationsAlt(nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, xf, bound));
    assert(!shader->RenderPartitionedGeometry(nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, xf, bound));
    assert(!shader->vPrepareGeometryForRendering(nullptr, nullptr, nullptr, nullptr));
    assert(!shader->GetGeometryPassCount(nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, xf, bound));
    assert(!shader->RenderUnpartitionedGeometry(nullptr, nullptr, nullptr, nullptr, nullptr, xf, bound));
    shader->SetupTextures(nullptr);
    shader->UpdateConstants(nullptr);
    shader->SetBlendAlpha(nullptr);
    shader->SetTestAlpha(nullptr);
    shader->PreRenderSetup(nullptr, true);
    shader->PostRenderSetup(nullptr);
    assert(!shader->HasPasses() && !shader->GetMaxPasses() && !shader->StreamCanSkip());
    assert(!shader->BuildShaderDeclaration(3));
    unsigned slot = 0xaca51234;
    assert(!shader->GetNextPass(slot) && slot == 0xaca51234);
    auto blend = static_cast<NiAlphaProperty::AlphaFunction>(1);
    assert(!shader->SetAlphaBlend(2, true, true, blend, false, blend));
    assert(!shader->SetUsesNiRenderState(true));
    assert(!shader->BindGPUProgram(4, nullptr, slot) && slot == 0xaca51234);
    assert(!shader->CreateShaderConstantMap(4, 2));
    assert(!shader->ResolveSamplerId(4, slot, shader->GetName(), shader->GetName()) && slot == 0xaca51234);
    assert(!shader->GetShaderInstanceDesc());
}

void checkBaseShader()
{
    const auto live = NiRefObject::ms_lObjectCount;
    NiFixedString name("NiShader/base test");
    const auto refs = [&] {
        return *reinterpret_cast<const unsigned*>(NiGlobalStringTable::GetRealBufferStart(name.m_kHandle));
    };
    const auto before = refs();
    auto* shader = new NiShader;
    assert(sizeof(*shader) == 0x14 && FnvMemory::Size(shader) >= sizeof(*shader));
    assert(shader->GetName().m_kHandle == NiGlobalStringTable::ms_pcEmptyString);
    assert(!shader->GetImplementation() && !shader->GetRefCount());
    FnvNif::AssignFixedString(shader->m_kName, name);
    shader->m_uiImplementation = 0xf0000081;
    shader->IncRefCount();
    checkBaseShaderDispatch(shader);
    assert(shader->GetName().m_kHandle == name.m_kHandle && refs() == before + 1);
    assert(shader->GetImplementation() == 0xf0000081 && shader->IsInitialized());
    shader->DecRefCount();
    assert(refs() == before && !FnvMemory::Size(shader));
    {
        auto* a = new NiNode(0);
        auto* b = new NiNode(0);
        NiPointer<NiAVObject> owner(a);
        owner = a;
        assert(owner.m_pObject == a && a->GetRefCount() == 1);
        owner = b;
        assert(owner.m_pObject == b && b->GetRefCount() == 1 && !FnvMemory::Size(a));
        owner = static_cast<NiAVObject*>(nullptr);
        assert(!owner.m_pObject && !FnvMemory::Size(b));
    }
    assert(live == NiRefObject::ms_lObjectCount);
    std::puts("Win32 base shader: PC defaults, dispatch, output preservation, names and release passed");
}

void checkGeometryPayloads()
{
    for (unsigned version : {0x05000014u, 0x05000015u, 0x14010000u, 0x14010001u,
                             0x14020004u, 0x14020005u, 0x14020006u, 0x14020007u})
    for (bool extra : {false, true})
    {
        NiStream stream;
        CameraRecordIO io;
        unsigned end = 0;
        auto put = [&](auto value) {
            std::memcpy(io.bytes + end, &value, sizeof(value));
            end += sizeof(value);
        };
        put(37u);
        put(5u);
        if (version >= 0x14020005)
        {
            put(extra ? 2u : 0u);
            if (extra)
            {
                put(0xffffffffu); put(33u);
                put(0xffffffffu); put(66u);
            }
            put(42u);
            if (version >= 0x14020007)
                put(static_cast<unsigned char>(0xfe));
        }
        else if (version >= 0x05000015)
        {
            put(static_cast<unsigned char>(extra ? 2 : 0));
            if (extra)
            {
                if (version < 0x14010001)
                {
                    put(3u);
                    std::memcpy(io.bytes + end, "Tex", 3);
                    end += 3;
                }
                else
                    put(0xffffffffu);
                put(12u);
            }
        }
        const unsigned expected = end;
        put(0x12345678u);
        stream.m_uiNifFileVersion = version;
        stream.m_pkIstr = &io;
        FnvGeometry::ReadGeometryPayload(stream);
        stream.m_pkIstr = nullptr;
        assert(io.GetPosition() == expected && stream.m_kLinkIDs.m_uiUsed == 2);
        assert(stream.m_kLinkIDs.m_pBase[0] == 37 && stream.m_kLinkIDs.m_pBase[1] == 5);
    }
    NiStream stream;
    CameraRecordIO output;
    stream.m_uiNifFileVersion = 0x05000015;
    stream.m_pkOstr = &output;
    FnvGeometry::WriteGeometryPayload(stream, nullptr, nullptr);
    stream.m_pkOstr = nullptr;
    assert(output.GetPosition() == 17);
    for (unsigned i = 0; i < 17; ++i)
        assert(output.bytes[i] == (i < 8 ? 0xff : 0));

    for (bool huge : {false, true})
    {
        NiStream invalid;
        CameraRecordIO shortRead;
        invalid.m_uiNifFileVersion = 0x14020007;
        if (huge)
            std::memset(shortRead.bytes + 8, 0xff, 4);
        shortRead.limit = 16;
        invalid.m_pkIstr = &shortRead;
        bool rejected = false;
        try { FnvGeometry::ReadGeometryPayload(invalid); }
        catch (const std::runtime_error&) { rejected = true; }
        invalid.m_pkIstr = nullptr;
        assert(rejected && shortRead.GetPosition() == (huge ? 12u : 16u));
    }
    std::puts("Win32 geometry payloads: ordered links, 8 NIF versions, exact output, truncation and count checks passed");
}

void checkGeometryTransforms()
{
    checkGeometryPayloads();
    const auto live = NiRefObject::ms_lObjectCount;
    {
        // A dynamic mesh reports two active vertices but owns storage for three.
        auto points = []() {
            auto* p = static_cast<NiPoint3*>(g_memoryManager.Allocate(3 * sizeof(NiPoint3)));
            for (int i = 0; i < 3; ++i)
                ::new (static_cast<void*>(p+i)) NiPoint3(0,0,0);
            return p;
        };
        NiPoint3* v = points();
        NiPoint3* n = points();
        v[0] = NiPoint3(1,2,3);
        v[1] = NiPoint3(-1,-2,-3);
        n[0] = NiPoint3(2,0,4);
        n[1] = NiPoint3(0,4,0);
        v[2] = n[2] = NiPoint3(100,200,300);
        auto* mesh = new NiTriShapeDynamicData(3, v, n, nullptr, nullptr, 0, DataFlags_None, 0, nullptr, 2, 0);
        NiPointer<NiObject> owner(mesh);
        auto expect = [](const NiPoint3& p, float x, float y, float z) {
            assert(p.x == x && p.y == y && p.z == z);
        };
        NiTransform local;
        local.ResetToIdentity();
        NiMatrix3 m = NiMatrix3::ZERO;
        m.m_pEntry[0][0] = 2;
        m.m_pEntry[0][1] = 1;
        m.m_pEntry[1][1] = 4;
        m.m_pEntry[2][2] = 2;
        FnvGeometry::ApplyTransform(*mesh, local, m, NiPoint3(4,5,6), false);
        expect(v[0], 8,13,12);
        expect(v[1], 0,-3,0);
        expect(n[0], 1,-0.25f,2);
        expect(n[1], 0,1,0);
        expect(mesh->m_kBound.m_kCenter, 4,5,6);
        assert(mesh->m_kBound.m_fRadius == static_cast<float>(std::sqrt(116.0)));

        // Local basis rotated about Z; conjugation exchanges X and Y scale.
        local.m_Rotate.m_pEntry[0][0] = local.m_Rotate.m_pEntry[1][1] = 0;
        local.m_Rotate.m_pEntry[0][1] = -1;
        local.m_Rotate.m_pEntry[1][0] = 1;
        local.m_Translate = NiPoint3(2,4,6);
        local.m_fScale = 2;
        m.m_pEntry[0][1] = 0;
        v[0] = NiPoint3(1,2,3);
        n[0] = NiPoint3(4,4,4);
        FnvGeometry::ApplyTransform(*mesh, local, m, NiPoint3(6,2,0), true);
        expect(v[0], 11,0,9);
        expect(n[0], 1,2,2);

        m.m_pEntry[1][1] = 3;
        m.m_pEntry[2][2] = 0;
        NiMatrix3 result;
        assert(!m.Inverse(result) && result.m_pEntry[2][2] == 6);
        n[0] = NiPoint3(0,0,1);
        FnvGeometry::ApplyTransform(*mesh, local, m, NiPoint3(0,0,0), false);
        expect(n[0], 0,0,6);
        expect(v[2], 100,200,300);
        expect(n[2], 100,200,300);
        mesh->SetActiveVertexCount(0);
        FnvGeometry::ApplyTransform(*mesh, local, m, NiPoint3(1,1,1), false);
        assert(mesh->m_kBound.m_fRadius == 0);
        expect(mesh->m_kBound.m_kCenter, 0,0,0);
        expect(v[0], 22,0,0);
    }
    assert(NiRefObject::ms_lObjectCount == live);
    std::puts("Win32 geometry: active range, left and right transforms, normal inverse, singular matrix, bounds passed");
}

void checkGeometryWorld()
{
    const auto live = NiRefObject::ms_lObjectCount;
    auto expect = [](const NiBound& b, float x, float y, float z, float r) {
        assert(b.m_kCenter.x == x && b.m_kCenter.y == y && b.m_kCenter.z == z && b.m_fRadius == r);
    };
    {
        constexpr unsigned fixed = 0x2000, present = 0x80000, clean = 0x400000;
        NiPointer<NiNode> node(new NiNode(0));
        NiTriShapeData mesh;
        mesh.m_kBound.m_kCenter = NiPoint3(1,2,3);
        mesh.m_kBound.m_fRadius = 5;
        node->m_kWorld.ResetToIdentity();
        node->m_kWorld.m_Translate = NiPoint3(7,8,9);
        node->m_kWorld.m_fScale = 2;
        node->SetObjectBound(nullptr);
        const NiBound initial = DAT_011f4288;
        assert(!node->m_kWorldBound && initial.m_fRadius == 0);
        node->m_uFlags |= clean;
        FnvGeometry::UpdateWorldBound(*node.m_pObject, &mesh, nullptr);
        NiBound& world = node->GetBoundingVolume();
        assert(node->m_kWorldBound && (node->m_uFlags & present) && !(node->m_uFlags & clean));
        expect(world,9,12,15,10);
        assert(initial == DAT_011f4288);
        node->m_uFlags |= clean;
        FnvGeometry::UpdateWorldBound(*node.m_pObject, &mesh, nullptr);
        assert(node->m_uFlags & clean);
        node->m_uFlags &= ~clean;
        FnvGeometry::UpdateWorldBound(*node.m_pObject, &mesh, nullptr);
        assert(!(node->m_uFlags & clean));
        node->m_uFlags |= fixed | clean;
        world.m_fRadius = -2;
        FnvGeometry::UpdateWorldBound(*node.m_pObject, nullptr, nullptr);
        expect(world,9,12,15,-2);
        world.m_fRadius = 0;
        FnvGeometry::UpdateWorldBound(*node.m_pObject, &mesh, nullptr);
        expect(world,9,12,15,10);
        assert(!(node->m_uFlags & clean));

        FnvGeometry::UpdateParticleBound(world, mesh.m_kBound, true, -2, node->m_kWorld);
        expect(world,-2,-4,-6,-10);
        FnvGeometry::UpdateParticleBound(world, mesh.m_kBound, false, -2, node->m_kWorld);
        expect(world,9,12,15,10);

        NiPointer<NiNode> a(new NiNode(0)), b(new NiNode(0));
        NiObject* objects[] = {a.m_pObject, b.m_pObject};
        SkinBoneData bones[2]{};
        for (unsigned i = 0; i < 2; ++i)
        {
            auto& xf = static_cast<NiNode*>(objects[i])->m_kWorld;
            xf.ResetToIdentity();
            xf.m_Rotate.m_pEntry[0][0] = xf.m_Rotate.m_pEntry[1][1] = 0;
            xf.m_Rotate.m_pEntry[0][1] = -1;
            xf.m_Rotate.m_pEntry[1][0] = 1;
            bones[i].m_kBound.m_kCenter = 1;
            bones[i].m_kBound.m_fRadius = 1;
        }
        b->m_kWorld.m_Translate = NiPoint3(3,1,0);
        NiTransform root, skin;
        root.ResetToIdentity();
        skin.ResetToIdentity();
        FnvGeometry::ComputeSkinBound(world, bones, 2, objects, root, skin);
        expect(world,2,1,0,3);
        b->m_kWorld.m_fScale = 2;
        b->m_kWorld.m_Translate = NiPoint3(5,-1,0);
        FnvGeometry::ComputeSkinBound(world, bones, 2, objects, root, skin);
        expect(world,3,1,0,4);
        b->m_kWorld.m_fScale = 1;
        b->m_kWorld.m_Translate = NiPoint3(3,1,0);
        root.m_Translate = NiPoint3(2,1,0);
        root.m_fScale = 2;
        skin.m_Translate = NiPoint3(7,0,0);
        skin.m_fScale = 3;
        FnvGeometry::ComputeSkinBound(world, bones, 2, objects, root, skin);
        expect(world,7,0,0,4.5f);
        node->m_kWorld.m_Translate = NiPoint3(1,1,0);
        world.TransformPoint(node->m_kWorld);
        expect(world,15,1,0,9);

        root.m_Rotate.m_pEntry[0][0] = 4;
        root.m_Rotate.m_pEntry[1][1] = 2;
        NiTransform inverse;
        root.InvertTransform(inverse);
        assert(inverse.m_Rotate.m_pEntry[0][0] == .25f && inverse.m_Rotate.m_pEntry[1][1] == .5f);
        assert(inverse.m_Translate.x == -.25f && inverse.m_Translate.y == -.25f && inverse.m_fScale == .5f);

        // 004B4880 transposes instead of inverting. Keep the asymmetry and
        // non-unit diagonal so neither a direct copy nor 008B42E0 can pass.
        root.m_Rotate.m_pEntry[0][1] = 3;
        root.m_Rotate.m_pEntry[1][2] = 5;
        root.m_Rotate.m_pEntry[2][0] = 6;
        root.CalculateInverse(inverse);
        for (unsigned r = 0; r < 3; ++r)
            for (unsigned c = 0; c < 3; ++c)
                assert(inverse.m_Rotate.m_pEntry[r][c] == root.m_Rotate.m_pEntry[c][r]);
        assert(inverse.m_fScale == .5f && inverse.m_Translate.x == -4);
        assert(inverse.m_Translate.y == -4 && inverse.m_Translate.z == -2.5f);
        const auto again = inverse.m_Rotate.Transpose();
        assert(!std::memcmp(again.m_pEntry, root.m_Rotate.m_pEntry, sizeof(again.m_pEntry)));

        const auto previousOrigin = DAT_011f474c;
        DAT_011f474c = NiPoint3(10, 20, 30);
        float actual[16];
        BuildTransformMatrix(actual, root.m_Rotate, root.m_Translate, root.m_fScale);
        const float expected[16]{8,0,12,0, 6,4,0,0, 0,10,2,0, -8,-19,-30,1};
        for (unsigned i = 0; i < 16; ++i)
            assert(actual[i] == expected[i]);
        DAT_011f474c = previousOrigin;
        std::puts("Win32 DX9 camera matrix: transpose, scale, nonzero origin and homogeneous column passed");
    }
    assert(NiRefObject::ms_lObjectCount == live);
    std::puts("Win32 world bounds: allocation, cache flags, particles, bone order, inverse and signed scale passed");
}

void checkPostLinkAndBillboards()
{
    const auto live = NiRefObject::ms_lObjectCount;
    {
        // Exact RTTI, not a string comparison, is required by A5C6A0.
        struct Namesake final : NiExtraData {
            const NiRTTI* GetRTTI() const override
            {
                static const NiRTTI other("NiVertWeightsExtraData", nullptr);
                return &other;
            }
        };
        NiStream stream;
        stream.m_uiNifFileVersion = 0x14020007;
        NiPointer<NiNode> node(new NiNode(0));
        NiPointer<NiExtraData> first(static_cast<NiExtraData*>(NiVertWeightsExtraData_CreateObject()));
        NiPointer<NiExtraData> second(static_cast<NiExtraData*>(NiVertWeightsExtraData_CreateObject()));
        NiPointer<NiExtraData> keep(new Namesake);
        assert(node->AddExtraData(first.m_pObject));
        assert(node->AddExtraData(keep.m_pObject));
        assert(node->AddExtraData(second.m_pObject));
        assert(first->m_uiRefCount == 2 && second->m_uiRefCount == 2 && keep->m_uiRefCount == 2);
        NiObject* object = node.m_pObject;
        for (int pass = 0; pass < 2; ++pass)
        {
            object->PostLinkObject(stream);
            assert(node->m_usExtraDataSize == 1 && node->m_ppkExtra[0] == keep.m_pObject);
            assert(node->m_ppkExtra[1] == nullptr && node->m_ppkExtra[2] == nullptr);
            assert(first->m_uiRefCount == 1 && second->m_uiRefCount == 1 && keep->m_uiRefCount == 2);
        }
    }
    assert(live == NiRefObject::ms_lObjectCount);
    for (unsigned version : {0x04020002u, 0x04020003u, 0x0a000101u, 0x0a000102u})
    {
        NiStream stream;
        CameraRecordIO io, output;
        stream.m_uiNifFileVersion = version;
        stream.m_usNiAVObjectFlags = 0xa040;
        io.bytes[0] = 0x41;
        io.bytes[1] = 0x93;
        stream.m_pkIstr = &io;
        const auto flags = FnvNif::ReadBillboardFlags(stream);
        stream.m_pkIstr = nullptr;
        assert(flags == (version < 0x04020003 ? 0x109 : version < 0x0a000102 ? 0x289 : 0x9349));
        assert(io.GetPosition() == (version < 0x0a000102 ? 0 : 2));
        stream.m_pkOstr = &output;
        FnvNif::WriteBillboardFlags(stream, flags);
        stream.m_pkOstr = nullptr;
        assert(output.GetPosition() == 2 && !std::memcmp(output.bytes, &flags, 2));
    }
    std::puts("Win32 NIF post-link: exact RTTI, compaction, release, repeat and billboard flag boundaries passed");
}

void checkSkinInstances()
{
    static_assert(sizeof(NiSkinInstance) == 0x34 && sizeof(BSDismemberSkinInstance) == 0x40);
    const auto live = NiRefObject::ms_lObjectCount;
    for (unsigned version : {0x0a010064u, 0x0a010065u, 0x14020007u})
    {
        NiStream stream;
        CameraRecordIO io;
        auto* root = new NiNode(0);
        auto* bone = new NiNode(0);
        assert(stream.RegisterSaveObject(root) && stream.RegisterSaveObject(bone));
        const unsigned rootRefs = root->GetRefCount(), boneRefs = bone->GetRefCount();
        unsigned end = 0;
        auto put = [&](unsigned id) {
            std::memcpy(io.bytes + end, &id, sizeof(id));
            end += sizeof(id);
        };
        if (version < 0x0a010072)
            put(0xffffffffu); // NiObject group
        put(0xffffffffu); // no skin data
        if (version >= 0x0a010065)
            put(0xffffffffu); // partition now has its own link
        put(0);   // root
        put(2);   // link block size
        put(1); put(0xffffffffu);
        auto* skin = static_cast<NiSkinInstance*>(NiSkinInstance_CreateObject());
        NiPointer<NiObject> owner(skin);
        assert(skin->GetRTTI() == &NiSkinInstance::ms_kRTTI && FnvMemory::Size(skin) >= 0x34);
        assert(!skin->m_pRootParent && !skin->m_ppBones && skin->m_iFrameID == -1);
        assert(!skin->m_uiCachedBones && !skin->m_uiRegisterRows && !skin->m_uiBoneMatrixBytes);
        assert(!skin->m_pBoneMatrices && !skin->unk30);
        stream.m_uiNifFileVersion = version;
        stream.m_pkIstr = &io;
        owner->LoadBinary(stream);
        stream.m_pkIstr = nullptr;
        assert(io.GetPosition() == end && stream.m_kLinkIDBlocks.m_uiUsed == 1);
        owner->LinkObject(stream);
        owner->PostLinkObject(stream);
        assert(stream.m_uiLinkIndex == stream.m_kLinkIDs.m_uiUsed && stream.m_uiLinkBlockIndex == 1);
        auto** links = skin->m_ppBones;
        assert(skin->m_pRootParent == root && links[0] == bone && !links[1]);
        assert(FnvMemory::Size(links) >= 2 * sizeof(*links));
        TestContext context;
        NiObject* mapped = root;
        assert(!NiObject::LookupClone(root, context, mapped));
        root->NiObject::CopyMemberData(nullptr, context);
        assert(NiObject::LookupClone(root, context, mapped) && !mapped && skin->NeedClone(context));
        owner = nullptr;
        assert(!FnvMemory::Size(links) && !FnvMemory::Size(skin));
        assert(root->GetRefCount() == rootRefs && bone->GetRefCount() == boneRefs);
    }
    assert(NiRefObject::ms_lObjectCount == live);
    std::puts("Win32 skin instances: factory, cache layout, old/new links, mapped null, borrowed nodes and release passed");
}

// Write a fixture independently of the stream implementation. Disk weights
// are six bytes, not sizeof(SkinBoneVertData); bone zero may have no entries.
unsigned skinRecord(CameraRecordIO& io, unsigned version, bool weighted)
{
    unsigned pos = 0;
    auto put = [&](auto value) {
        assert(pos + sizeof(value) <= sizeof(io.bytes));
        std::memcpy(io.bytes + pos, &value, sizeof(value));
        pos += sizeof(value);
    };
    auto transform = [&](float tx) {
        for (unsigned i = 0; i < 9; ++i)
            put(i % 4 == 0 ? 1.f : 0.f);
        put(tx); put(0.f); put(0.f); put(1.f);
    };
    if (version >= 0x05000006 && version < 0x0a010072)
        put(0xffffffffu);
    transform(0);
    put(2u);
    if (version >= 0x04000001 && version < 0x0a010065)
        put(0u);
    if (version >= 0x0401000d)
        put(static_cast<unsigned char>(weighted));
    for (unsigned bone = 0; bone < 2; ++bone)
    {
        transform(float(bone));
        put(float(bone * 4)); put(0.f); put(0.f); put(1.f);
        put(static_cast<unsigned short>(bone * 2));
        if (bone && weighted)
        {
            put(static_cast<unsigned short>(7)); put(.25f);
            put(static_cast<unsigned short>(3)); put(.75f);
        }
    }
    if (version == 0x04010009)
        put(static_cast<unsigned char>(0xfe));
    io.limit = pos;
    return pos;
}

void checkSkinData()
{
    const auto live = NiRefObject::ms_lObjectCount;
    static unsigned warnings = 0;
    static char last[512];
    const auto oldCallback = g_NiMessageBox;
    assert(oldCallback);
    g_NiMessageBox = [](const char* message, const char* title, int flags) {
        assert(!std::strcmp(title, "Old Version") && !flags);
        strcpy_s(last, message);
        ++warnings;
        return 0;
    };
    for (unsigned version : {0x04000000u, 0x04000001u, 0x04010009u, 0x0401000cu, 0x0401000du,
                             0x0a010064u, 0x0a010065u, 0x14020007u})
    for (bool weighted : {true, false})
    {
        if (!weighted && version < 0x0401000d)
            continue;
        const auto before = warnings;
        const bool legacy = version >= 0x04000001 && version < 0x0a010065;
        NiStream stream;
        CameraRecordIO io, output, reference;
        const auto bytes = skinRecord(io, version, weighted);
        auto* partition = new NiNode(0); // opaque link target; never dispatch partition methods
        assert(stream.RegisterSaveObject(partition));
        stream.m_uiNifFileVersion = version;
        stream.m_uiNifFileUserDefinedVersion = weighted ? 10 : 11;
        stream.m_uiLastError = version == 0x04000001 ? 4 : 0;
        const bool rat = version == 0x04010009;
        strcpy_s(stream.m_acFileName, rat ? "meshes\\CREATURES\\Rat\\MANGE.nif" : "skin.nif");
        strcpy_s(stream.m_BSStreamHeader.pAuthor, legacy ? "test" : "");
        stream.m_pkIstr = &io;
        auto* data = static_cast<NiSkinData*>(NiSkinData_CreateObject());
        NiPointer<NiObject> owner(data);
        assert(data->GetRTTI() == &NiSkinData::ms_kRTTI && data->GetRTTI()->m_pkBaseRTTI == &NiObject::ms_RTTI);
        assert(!std::strcmp(data->GetRTTI()->m_pcName, "NiSkinData"));
        owner->LoadBinary(stream);
        stream.m_pkIstr = nullptr;
        const bool warn = weighted && !rat && version != 0x04000001;
        assert(warnings == before + unsigned(warn));
        assert(stream.m_uiLastError == (warn ? 3u : version == 0x04000001 ? 4u : 0u));
        if (warn)
            assert(!std::strcmp(last, legacy ? "test: skin.nif contains old skin info and needs to be re-exported."
                                              : "skin.nif contains old skin info and needs to be re-exported."));
        assert(io.GetPosition() == bytes && stream.m_kLinkIDs.m_uiUsed == unsigned(legacy));
        owner->LinkObject(stream);
        assert(data->m_sp.m_pObject == (legacy ? partition : nullptr));
        assert(data->GetBoneCount() == 2 && !data->m_pBoneData[0].m_usVertexWeightCount);
        auto* bones = data->m_pBoneData;
        auto* empty = bones[0].m_pkVertexWeights;
        auto* weights = bones[1].m_pkVertexWeights;
        assert(bool(empty) == weighted && bool(weights) == weighted && bones[1].m_usVertexWeightCount == 2);
        if (weighted)
            assert(weights[0].m_usBoneIndex == 7 && weights[1].m_fWeight == .75f);
        stream.m_pkOstr = &output;
        owner->SaveBinary(stream);
        stream.m_pkOstr = nullptr;
        const auto modern = skinRecord(reference, 0x14020007, weighted);
        assert(modern == (weighted ? 209u : 197u) && output.GetPosition() == modern);
        assert(!std::memcmp(output.bytes, reference.bytes, modern));
        const unsigned refs = partition->GetRefCount();
        {
            NiPointer<NiObject> instance(NiSkinInstance_CreateObject());
            auto* skin = static_cast<NiSkinInstance*>(instance.m_pObject);
            skin->m_pSkinData = data;
            instance->PostLinkObject(stream);
            assert(!data->m_sp.m_pObject && skin->m_pkSkinMeshPartition.m_pObject == (legacy ? partition : nullptr));
            assert(partition->GetRefCount() == refs);
        }
        assert(partition->GetRefCount() + unsigned(legacy) == refs);
        if (weighted)
        {
            data->FreeBoneVertData();
            assert(!FnvMemory::Size(empty) && !FnvMemory::Size(weights));
            assert(!bones[0].m_pkVertexWeights && !bones[1].m_pkVertexWeights && bones[1].m_usVertexWeightCount == 2);
            CameraRecordIO stripped;
            stream.m_pkOstr = &stripped;
            owner->SaveBinary(stream);
            stream.m_pkOstr = nullptr;
            const auto expected = skinRecord(reference, 0x14020007, false);
            assert(stripped.GetPosition() == expected && !std::memcmp(stripped.bytes, reference.bytes, expected));
        }
        owner = nullptr;
        assert(!FnvMemory::Size(bones) && !FnvMemory::Size(data));
    }

    // No callback is installed, but a legacy skin still sets the stream warning.
    g_NiMessageBox = nullptr;
    {
        NiStream stream;
        CameraRecordIO partial;
        skinRecord(partial, 0x14020007, true);
        partial.limit -= 1;
        stream.m_uiNifFileVersion = 0x14020007;
        stream.m_uiNifFileUserDefinedVersion = 10;
        stream.m_uiLastError = 0;
        strcpy_s(stream.m_acFileName, "short.nif");
        stream.m_pkIstr = &partial;
        NiPointer<NiObject> owner(NiSkinData_CreateObject());
        bool failed = false;
        try { owner->LoadBinary(stream); }
        catch (const std::runtime_error&) { failed = true; }
        stream.m_pkIstr = nullptr;
        assert(failed && stream.m_uiLastError == 3);
        auto* bones = static_cast<NiSkinData*>(owner.m_pObject)->m_pBoneData;
        auto* weights = bones[1].m_pkVertexWeights;
        owner = nullptr;
        assert(!FnvMemory::Size(bones) && !FnvMemory::Size(weights));
    }
    g_NiMessageBox = oldCallback;
    assert(NiRefObject::ms_lObjectCount == live);
    std::puts("Win32 skin data: eight versions, disk weights, warning gates, legacy transfer and release passed");
}

void checkSkinClones()
{
    const auto live = NiRefObject::ms_lObjectCount;
    {
        NiTransform identity;
        identity.ResetToIdentity();
        NiPoint3 vertices[] = {NiPoint3(0,0,0), NiPoint3(2,0,0), NiPoint3(9,0,0)};
        auto* bones = ::new(g_memoryManager.Allocate(2 * sizeof(SkinBoneData))) SkinBoneData[2];
        auto* weights = ::new(g_memoryManager.Allocate(2 * sizeof(SkinBoneVertData))) SkinBoneVertData[2];
        weights[0] = {0, .5f};
        weights[1] = {1, .5f};
        auto* last = ::new(g_memoryManager.Allocate(sizeof(SkinBoneVertData))) SkinBoneVertData{2, 1.f};
        bones[0].m_pkVertexWeights = weights;
        bones[0].m_usVertexWeightCount = 2;
        bones[1].m_pkVertexWeights = last;
        bones[1].m_usVertexWeightCount = 1;
        bones[0].m_kSkinToBoneTransform.value = identity;
        bones[0].m_kSkinToBoneTransform.value.m_Translate.x = 1;
        bones[0].m_kSkinToBoneTransform.value.m_fScale = 2;
        bones[1].m_kSkinToBoneTransform.value = identity;
        auto* data = new NiSkinData(2, bones, identity, vertices);
        assert(data->m_pBoneData == bones && data->GetBoneCount() == 2);
        assert(bones[0].m_kBound.m_kCenter == 3 && bones[0].m_kBound.m_fRadius == 2);
        assert(bones[1].m_kBound.m_kCenter == 9 && !bones[1].m_kBound.m_fRadius);
        NiPointer<NiNode> root(new NiNode(0)), a(new NiNode(0)), b(new NiNode(0)), mapped(new NiNode(0));
        root->m_kWorld = a->m_kWorld = b->m_kWorld = identity;
        NiPointer<NiObject> owner(NiSkinInstance_CreateObject());
        auto* skin = static_cast<NiSkinInstance*>(owner.m_pObject);
        skin->m_pSkinData = data;
        skin->SetRootParent(root.m_pObject);
        auto** links = static_cast<NiObject**>(_NiMalloc_00aa1070(2 * sizeof(NiObject*)));
        skin->m_ppBones = links;
        skin->SetBone(0, a.m_pObject);
        skin->SetBone(1, b.m_pObject);
        skin->m_uiCachedBones = 13;
        assert(skin->GetSkinData() == data && skin->GetBones() == links);
        assert(skin->m_pRootParent == root.m_pObject && root->GetRefCount() == 1);
        {
            NiPointer<NiObject> partition(new NiSkinPartition{});
            auto* part = static_cast<NiSkinPartition*>(partition.m_pObject);
            skin->SetSkinPartition(part);
            skin->SetSkinPartition(part);
            assert(skin->GetSkinPartition() == part && part->GetRefCount() == 2);
            skin->SetSkinPartition(nullptr);
            assert(!skin->GetSkinPartition() && part->GetRefCount() == 1);
        }
        unsigned count = 0;
        NiNode* slots[256]{};
        FnvLimbBones table{count, slots};
        a->SetName(NiFixedString("skin-bone"));
        mapped->SetName(NiFixedString("skin-bone"));
        assert(table.Append(mapped.m_pObject) && !table.ContainsBone(skin));
        skin->SetBone(0, mapped.m_pObject);
        assert(table.ContainsBone(skin) && a->GetRefCount() == 1 && mapped->GetRefCount() == 1);
        skin->SetBone(0, a.m_pObject);
        for (unsigned i = 1; i < 255; ++i)
            assert(table.Append(mapped.m_pObject));
        assert(!table.ContainsBone(skin) && table.Append(b.m_pObject) && table.ContainsBone(skin));
        assert(!table.Append(root.m_pObject) && count == 256 && slots[255] == b.m_pObject);
        table.Reset();
        assert(!count && !table.ContainsBone(skin));
        for (auto* slot : slots)
            assert(!slot);
        std::puts("Win32 skin bindings: borrowed slots, owner replacement, pointer identity and 256-entry reset passed");
        NiBound combined;
        skin->UpdateModelBound(combined);
        assert(combined.m_kCenter.x == 5 && combined.m_fRadius == 4);

        for (unsigned pass = 0; pass < 4; ++pass)
        {
            TestContext ctx;
            if (pass == 1) root->NiObject::CopyMemberData(mapped.m_pObject, ctx);
            if (pass == 2) b->NiObject::CopyMemberData(mapped.m_pObject, ctx);
            if (pass == 3) b->NiObject::CopyMemberData(nullptr, ctx);
            assert(skin->NeedClone(ctx) == (pass != 0));
            NiPointer<NiObject> result(owner->MakeClone(ctx));
            NiObject* registered = nullptr;
            if (!pass)
            {
                assert(result.m_pObject == skin && !NiObject::LookupClone(skin, ctx, registered));
                continue;
            }
            auto* copy = static_cast<NiSkinInstance*>(result.m_pObject);
            assert(copy != skin && NiObject::LookupClone(skin, ctx, registered) && registered == copy);
            assert(copy->m_pSkinData.m_pObject == data && data->GetRefCount() == 2);
            assert(!copy->m_uiCachedBones && copy->m_iFrameID == -1 && skin->m_uiCachedBones == 13);
            assert(copy->m_pRootParent == (pass == 1 ? mapped.m_pObject : root.m_pObject));
            auto** other = copy->m_ppBones;
            assert(other != links && other[0] == links[0]);
            assert(other[1] == (pass == 2 ? mapped.m_pObject : pass == 3 ? nullptr : b.m_pObject));
            assert(links[1] == b.m_pObject && root->GetRefCount() == 1 && mapped->GetRefCount() == 1);
            assert(owner->IsEqual(copy));
            result = nullptr;
            assert(!FnvMemory::Size(other) && data->GetRefCount() == 1);
        }
        {
            NiStream stream;
            CameraRecordIO out;
            stream.m_pkOstr = &out;
            assert(owner->RegisterStreamables(stream) && !owner->RegisterStreamables(stream));
            owner->SaveBinary(stream);
            stream.m_pkOstr = nullptr;
            const unsigned ids[] = {1, 0xffffffffu, 2, 2, 3, 4};
            assert(out.GetPosition() == sizeof(ids) && !std::memcmp(out.bytes, ids, sizeof(ids)));
        }
        // Use two poses to distinguish the 0x4c bind-pose stride from
        // the three- and four-register output strides at E6FE30.
        const auto oldOrigin = DAT_011f474c;
        DAT_011f474c = NiPoint3(1, 2, 3);
        NiTransform parent = identity;
        parent.m_Translate = NiPoint3(10, 10, 10);
        parent.m_fScale = 4;
        root->m_kWorld.m_Translate = NiPoint3(4,6,8);
        root->m_kWorld.m_fScale = 2;
        data->m_kSkinTransform.m_Translate = NiPoint3(1,1,1);
        auto& world = a->m_kWorld;
        world.m_Rotate.m_pEntry[0][0] = world.m_Rotate.m_pEntry[1][1] = 0;
        world.m_Rotate.m_pEntry[0][1] = -1;
        world.m_Rotate.m_pEntry[1][0] = 1;
        world.m_Translate = NiPoint3(10,20,30);
        world.m_fScale = 2;
        auto& pose = bones[0].m_kSkinToBoneTransform.value;
        pose.m_Translate = NiPoint3(1,2,3);
        pose.m_fScale = 3;
        auto checkMatrices = [&](const float* expected, unsigned n) {
            assert(skin->m_uiCachedBones == 2 && skin->m_uiRegisterRows * 8 == n);
            const auto* out = static_cast<const float*>(skin->m_pBoneMatrices);
            for (unsigned i = 0; i < n; ++i)
                assert(out[i] == expected[i]);
        };
        const float packed[]{0,-6,0,5, 6,0,0,20, 0,0,6,33,
                             1,0,0,-1, 0,1,0,-2, 0,0,1,-3};
        assert(!FnvSkin::MatricesCurrent(*skin, 20, 3));
        assert(!FnvSkin::UpdateMatrices(*skin, parent, 20, false, 3, true));
        checkMatrices(packed, 24);
        assert(FnvSkin::MatricesCurrent(*skin, 20, 3));
        assert(!FnvSkin::MatricesCurrent(*skin, 21, 3) && !FnvSkin::MatricesCurrent(*skin, 20, 4));
        const float ordinary[]{0,12,0,0, -12,0,0,0, 0,0,12,0, 17,44,67,1,
                               2,0,0,0, 0,2,0,0, 0,0,2,0, 5,0,-5,1};
        assert(!FnvSkin::UpdateMatrices(*skin, parent, 20, false, 4, false));
        checkMatrices(ordinary, 32);
        auto* retained = skin->m_pBoneMatrices;
        const float transposed[]{0,-6,0,5, 6,0,0,20, 0,0,6,33, 0,0,0,1,
                                 1,0,0,-1, 0,1,0,-2, 0,0,1,-3, 0,0,0,1};
        assert(!FnvSkin::UpdateMatrices(*skin, parent, 21, true, 4, true));
        checkMatrices(transposed, 32);
        assert(!FnvSkin::UpdateMatrices(*skin, parent, 22, true, 3, true));
        checkMatrices(packed, 24);
        assert(skin->m_pBoneMatrices == retained && skin->m_uiBoneMatrixBytes == 128);
        _NiAlignedFree(retained);
        skin->m_pBoneMatrices = nullptr;
        skin->m_uiBoneMatrixBytes = 0;
        DAT_011f474c = oldOrigin;
        std::puts("Win32 skin matrices: frame/row keys, two bind poses, palettes, camera offset and both 4x4 layouts passed");
        owner = nullptr;
        assert(!FnvMemory::Size(bones) && !FnvMemory::Size(weights) && !FnvMemory::Size(last));
        assert(!FnvMemory::Size(links) && !FnvMemory::Size(data));
        assert(a->GetRefCount() == 1 && b->GetRefCount() == 1 && root->GetRefCount() == 1);
    }
    assert(live == NiRefObject::ms_lObjectCount);
    std::puts("Win32 skin clones: bounds, reuse, root, bone, mapped null, saved IDs and release passed");
}

void checkBoxVolumes()
{
    using namespace NiVolumeStream;
    assert(!loaders[Box]);
    loaders[Box] = NiBoxBV_CreateFromStream;
    struct Record {
        int tag;
        float data[15];
    } record{1, {4, 5, 6,  0, 1, 0,  0, 0, 1,  1, 0, 0,  7, 8, 9}};
    static_assert(sizeof(Record) == 64);
    CameraRecordIO input, output;
    std::memcpy(input.bytes, &record, sizeof(record));
    // Tag and twelve coordinates transfer individually. The extents
    // transfer together with a single 4-byte component size descriptor.
    input.m_pfnRead = [](NiBinaryStream* s, void* dst, unsigned n, unsigned* sizes, unsigned count) {
        const unsigned pos = s->GetPosition();
        assert(pos <= 52 && n == (pos == 52 ? 12u : 4u) && count == 1 && sizes[0] == 4);
        std::memcpy(dst, static_cast<CameraRecordIO*>(s)->bytes + pos, n);
        return n;
    };
    output.m_pfnWrite = [](NiBinaryStream* s, const void* src, unsigned n, unsigned* sizes, unsigned count) {
        const unsigned pos = s->GetPosition();
        assert(pos <= 52 && n == (pos == 52 ? 12u : 4u) && count == 1 && sizes[0] == 4);
        std::memcpy(static_cast<CameraRecordIO*>(s)->bytes + pos, src, n);
        return n;
    };
    NiStream stream;
    stream.m_pkIstr = &input;
    auto* box = static_cast<NiBoxBV*>(NiBoundingVolume::CreateFromStream(stream));
    stream.m_pkIstr = nullptr;
    assert(box && box->F3() == 1 && !box->GetWhichObjectIntersect() && input.GetPosition() == 64);
    const NiBoxBV expected(NiPoint3(7,8,9), NiPoint3(4,5,6), NiPoint3(0,1,0), NiPoint3(0,0,1), NiPoint3(1,0,0));
    assert(box->IsEqual(expected));
    stream.m_pkOstr = &output;
    box->SaveBinary(stream);
    stream.m_pkOstr = nullptr;
    assert(output.GetPosition() == 64 && !std::memcmp(output.bytes, &record, sizeof(record)));

    NiSphereBV sphere;
    assert(box->IsDifferent(&sphere) && sphere.IsDifferent(box));
    auto* created = box->v6();
    auto* clone = static_cast<NiBoxBV*>(box->Clone());
    const NiBoxBV unit(NiPoint3(1,1,1), NiPoint3::ZERO, NiPoint3(1,0,0), NiPoint3(0,1,0), NiPoint3(0,0,1));
    assert(created && created->IsEqual(unit) && clone && clone->IsEqual(*box));
    for (unsigned i = 0; i < 15; ++i)
    {
        auto changed = record;
        changed.data[i] += 1;
        std::memcpy(&clone->m_kBox, changed.data, sizeof(changed.data));
        assert(box->IsDifferent(clone));
    }
    clone->Copy(*box);
    assert(box->IsEqual(*clone));
    NiTransform xf;
    const float rotation[3][3] = {{0, 1, 0}, {0, 0, 1}, {1, 0, 0}};
    std::memcpy(xf.m_Rotate.m_pEntry, rotation, sizeof(rotation));
    xf.m_fScale = -2;
    xf.m_Translate = NiPoint3(10,20,30);
    clone->v5(clone, &xf);
    const NiBoxBV world(NiPoint3(-14,-16,-18), NiPoint3(0,8,22), NiPoint3(1,0,0), NiPoint3(0,1,0), NiPoint3(0,0,1));
    assert(clone->IsEqual(world) && box->IsEqual(expected));
    char prefix[] = "test";
    NiTPrimitiveArray<char*> lines;
    clone->AddViewerStrings(prefix, &lines);
    assert(lines.m_usSize == 1 && !std::strcmp(lines.m_pBase[0], "test = BOX_BV"));
    _NiFree_00aa10f0(lines.m_pBase[0]);
    delete box;
    delete created;
    delete clone;
    assert(!FnvMemory::Size(box) && !FnvMemory::Size(created) && !FnvMemory::Size(clone));
    loaders[Box] = nullptr;
    std::puts("Win32 box volumes: 14 transfers, 15 fields, signed scale, axes, viewer and cleanup passed");
}

void checkSphereConverters()
{
    using namespace NiCollisionConvert;
    NiPoint3 point;
    point.x = 1;
    point.y = 2;
    point.z = 3;
    const NiSphere original{1, 2, 3, 4};
    const NiSphere overwritten{1, 2, 3, 5};
    NiSphereBV* shared = nullptr;
    for (int cycle = 0; cycle < 2; ++cycle)
    {
        assert(!fastSphere && !safeSphere);
        RegisterSphereConverters();
        assert(fastSphere == ConvertToSphereBV_Fast && safeSphere == ConvertToSphereBV_Safe);
        auto* first = fastSphere(4, point);
        assert(first && first->F3() == 0 && first->m_kSphere == original);
        assert(!shared || first == shared);
        shared = first;
        auto* owned = safeSphere(4, point);
        auto* other = safeSphere(5, point);
        assert(owned && other && owned != other && owned != first && other != first);
        assert(owned->IsEqual(*first) && owned->IsDifferent(other));
        assert(fastSphere(5, point) == first && first->m_kSphere == overwritten);
        UnregisterSphereConverters();
        assert(!fastSphere && !safeSphere && first->IsEqual(*other));
        assert(owned->m_kSphere == original);
        delete owned;
        delete other;
        assert(!FnvMemory::Size(owned) && !FnvMemory::Size(other));
        assert(first->m_kSphere == overwritten);
    }
    std::puts("Win32 sphere converters: two registration cycles, shared reuse and independent ownership passed");
}

void checkSphereVolumes()
{
    using namespace NiVolumeStream;
    assert(!loaders[Union] && !loaders[Sphere] && !loaders[LegacyLozenge]);
    loaders[Union] = NiUnionBV_CreateFromStream;
    loaders[Sphere] = NiSphereBV_CreateFromStream;
    loaders[LegacyLozenge] = ConvertLozengeToSphereBoundingVolume;

    // The next sphere must start exactly after the 12 floats of the old
    // lozenge, and both children must write the modern 4-float payload.
    struct Record {
        int tag, count, first;
        float legacy[12];
        int second;
        float current[4];
    } record = {4, 2, 3, {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, -3.499f}, 0, {8, 9, 10, 4}};
    struct Expected {
        int tag, count, first;
        float converted[4];
        int second;
        float current[4];
    } expected = {4, 2, 0, {1, 2, 3, -3.499f}, 0, {8, 9, 10, 4}};
    static_assert(sizeof(record) == 80 && sizeof(expected) == 48);
    CameraRecordIO input, output;
    std::memcpy(input.bytes, &record, sizeof(record));
    NiStream stream;
    stream.m_pkIstr = &input;
    auto* model = static_cast<NiUnionBV*>(NiBoundingVolume::CreateFromStream(stream));
    stream.m_pkIstr = nullptr;
    assert(model && input.GetPosition() == sizeof(record) && model->m_kBoundingVolume.m_usSize == 2);
    stream.m_pkOstr = &output;
    model->SaveBinary(stream);
    stream.m_pkOstr = nullptr;
    assert(output.GetPosition() == sizeof(expected) && !std::memcmp(output.bytes, &expected, sizeof(expected)));

    auto* first = model->m_kBoundingVolume.m_pBase[0];
    auto* second = model->m_kBoundingVolume.m_pBase[1];
    assert(first->F3() == 0 && !first->GetWhichObjectIntersect() && first->IsDifferent(model));
    auto* world = static_cast<NiUnionBV*>(model->v6());
    auto* same = static_cast<NiUnionBV*>(model->Clone());
    assert(!model->IsDifferent(same) && model->IsDifferent(world));
    auto* initial = static_cast<NiSphereBV*>(world->m_kBoundingVolume.m_pBase[0]);
    const NiSphere unit{0, 0, 0, 1};
    assert(initial->m_kSphere == unit);
    world->Copy(*model);
    assert(model->IsEqual(*world));

    char prefix[] = "test";
    NiTPrimitiveArray<char*> lines(1, 2);
    first->AddViewerStrings(prefix, &lines);
    assert(lines.m_usSize == 3 && !std::strcmp(lines.m_pBase[0], "test = SPHERE_BV"));
    assert(!std::strcmp(lines.m_pBase[1], "     center = (1,2,3)"));
    assert(!std::strcmp(lines.m_pBase[2], "     radius = -3.49"));
    for (unsigned i = 0; i < lines.m_usSize; ++i)
        _NiFree_00aa10f0(lines.m_pBase[i]);

    NiTransform xf;
    const float rotation[3][3] = {{0, 1, 0}, {0, 0, 1}, {1, 0, 0}};
    std::memcpy(xf.m_Rotate.m_pEntry, rotation, sizeof(rotation));
    xf.m_fScale = -2;
    xf.m_Translate.x = 1;
    xf.m_Translate.y = 2;
    xf.m_Translate.z = 3;
    second->v5(second, &xf);
    const NiSphere transformed{-17, -18, -13, -8};
    assert(static_cast<NiSphereBV*>(second)->m_kSphere == transformed);
    assert(model->IsDifferent(same) && same->IsEqual(*world));
    delete model;
    assert(!FnvMemory::Size(first) && !FnvMemory::Size(second));
    delete world;
    delete same;
    loaders[Union] = loaders[Sphere] = loaders[LegacyLozenge] = nullptr;
    std::puts("Win32 sphere volumes: legacy conversion, streams, signed scale, clone, viewer and cleanup passed");
}

void checkUnionVolumes()
{
    using namespace NiVolumeStream;
    assert(!loaders[Union]);
    loaders[Union] = NiUnionBV_CreateFromStream;

    // Three children force growth beyond the initial two. The middle one
    // has a child of its own, so position and membership both matter.
    const int record[] = {4, 3,  4, 0,  4, 1, 4, 0,  4, 0};
    CameraRecordIO input;
    input.limit = sizeof(record);
    std::memcpy(input.bytes, record, sizeof(record));
    NiStream stream;
    stream.m_pkIstr = &input;
    auto* model = static_cast<NiUnionBV*>(NiBoundingVolume::CreateFromStream(stream));
    stream.m_pkIstr = nullptr;
    assert(model && input.GetPosition() == sizeof(record));
    auto& a = model->m_kBoundingVolume;
    assert(model->F3() == 4 && model->GetWhichObjectIntersect() == 0);
    assert(a.m_usSize == 3 && a.m_usMaxSize == 3 && a.m_usESize == 3 && a.m_usGrowBy == 1);
    auto* middle = static_cast<NiUnionBV*>(a.m_pBase[1]);
    assert(middle->m_kBoundingVolume.m_usSize == 1);
    auto* nested = middle->m_kBoundingVolume.m_pBase[0];
    assert(nested && nested->F3() == 4);
    CameraRecordIO output;
    stream.m_pkOstr = &output;
    model->SaveBinary(stream);
    stream.m_pkOstr = nullptr;
    assert(output.GetPosition() == sizeof(record) && !std::memcmp(output.bytes, record, sizeof(record)));

    model->m_uiWhichObjectIntersect = 2;
    auto* cloned = static_cast<NiUnionBV*>(model->Clone());
    auto* created = static_cast<NiUnionBV*>(model->v6());
    assert(cloned && created && created->GetWhichObjectIntersect() == 0);
    assert(model->IsEqual(*cloned) && !model->IsDifferent(created));
    auto& b = cloned->m_kBoundingVolume;
    assert(b.m_pBase != a.m_pBase && b.m_pBase[1] != middle);
    auto* cloneMid = static_cast<NiUnionBV*>(b.m_pBase[1]);
    assert(cloneMid->m_kBoundingVolume.m_pBase[0] != nested);
    std::swap(b.m_pBase[0], b.m_pBase[1]);
    assert(model->IsDifferent(cloned));
    std::swap(b.m_pBase[0], b.m_pBase[1]);
    auto* first = b.m_pBase[0];
    b.SetAt(0, nullptr);
    assert(b.m_usESize == 2 && b.AddFirstEmpty(nullptr) == 0xffffffffu);
    assert(b.AddFirstEmpty(first) == 0 && b.m_usESize == 3 && b.m_usSize == 3);
    assert(model->IsEqual(*cloned));
    created->RemoveAllBoundingVolumes();
    assert(!created->m_kBoundingVolume.m_usSize && !created->m_kBoundingVolume.m_usESize);
    assert(model->IsDifferent(created));
    created->m_uiWhichObjectIntersect = 1;
    created->Copy(*model);
    assert(model->IsEqual(*created) && created->GetWhichObjectIntersect() == 1);
    assert(created->m_kBoundingVolume.m_pBase[1] != middle);
    created->Copy(*cloned);
    assert(model->IsEqual(*created));
    auto* slots = a.m_pBase;
    delete model;
    assert(!FnvMemory::Size(slots) && !FnvMemory::Size(nested) && !FnvMemory::Size(middle));
    assert(!FnvMemory::Size(model) && cloned->IsEqual(*created));
    delete cloned;
    delete created;
    assert(!FnvMemory::Size(cloned) && !FnvMemory::Size(created));
    loaders[Union] = nullptr;
    std::puts("Win32 union volumes: nested stream, sparse reuse, growth, create/copy/clone and cleanup passed");
}

// Test the mode payload independently of the collision link and the volume
// loader. Old records omit a mode on read but never on write.
void checkCollisionModes()
{
    using namespace NiCollisionStream;
    for (unsigned version : {0x0a000105u, 0x0a000106u, 0x0a00010fu, 0x0a000110u, 0x14020007u}) {
        const bool legacy = version == 0x0a000105;
        assert(NeedsLinkFlags(version) == (version <= 0x0a00010f));
        for (bool hasVolume : {false, true}) {
            NiStream stream;
            stream.m_uiNifFileVersion = version;
            CameraRecordIO input;
            const unsigned char record[] = {2, 0, 0, 0, 1, 0, 0, 0, 0};
            std::memcpy(input.bytes, record, sizeof(record));
            input.limit = legacy ? 5 : 9;
            input.bytes[input.limit - 1] = hasVolume ? 1 : 0;
            stream.m_pkIstr = &input;
            int propagation = -1, collision = 3;
            assert(ReadModes(stream, propagation, collision) == hasVolume);
            stream.m_pkIstr = nullptr;
            assert(input.GetPosition() == input.limit);
            assert(propagation == 2 && collision == (legacy ? 3 : 1));
            CameraRecordIO output;
            stream.m_pkOstr = &output;
            WriteModes(stream, 2, 1, hasVolume);
            stream.m_pkOstr = nullptr;
            assert(output.GetPosition() == sizeof(record));
            assert(!std::memcmp(output.bytes, record, 8) && output.bytes[8] == hasVolume);
        }
    }

    const int converted[] = {3, 3, 0, 2, 2};
    for (int original = -1; original <= 5; ++original) {
        for (bool model : {false, true}) {
            int p = original, c = 3;
            assert(!ConvertLegacy(0x0a000106, p, c, model) && p == original && c == 3);
            const bool reset = original == 0 || original == 2 || original == 3;
            assert(ConvertLegacy(0x0a000105, p, c, model) == reset);
            assert(p == ((original >= 0 && original < 5) ? converted[original] : original));
            assert(c == (reset ? (model ? 2 : 0) : 3));
        }
        for (unsigned start = 0; start < 256; ++start) {
            auto flags = static_cast<unsigned char>(start);
            KeepGeometry(flags, original);
            assert(flags == (original == 0 || original == 1 ? start | 0x33u : start));
        }
    }
}

// Only the two pure collision callbacks need a recorder. Attachment, cloning,
// RTTI, streaming, reference counting and deletion all use the real classes.
struct RecordedCollision final : NiCollisionObject
{
    RecordedCollision() = default;
    explicit RecordedCollision(NiAVObject* owner) : NiCollisionObject(owner) {}
    void Unk_24(NiUpdateData& data) override { update = &data; }
    void Unk25() override { ++notifications; }
    NiUpdateData* update = nullptr;
    unsigned notifications = 0;
};

void checkCollisionStream(NiCollisionObject& collision, NiCamera& owner)
{
    CameraRecordIO output;
    {
        NiStream save;
        assert(collision.RegisterStreamables(save));
        assert(!collision.RegisterStreamables(save) && !owner.RegisterStreamables(save));
        assert(save.GetLinkIDFromObject(&collision) == 0 && save.GetLinkIDFromObject(&owner) == 1);
        assert(save.m_kObjects.m_uiSize == 2);
        save.m_pkOstr = &output;
        collision.SaveBinary(save);
        assert(output.GetPosition() == 4);
        owner.SaveBinary(save);
        save.m_pkOstr = nullptr;
    }

    // Modern camera record: the collision link follows the 12-byte ObjectNET
    // prefix, flags, 13 transform floats and the empty property count.
    assert(output.GetPosition() == 4 + 135);
    unsigned ownerID, collisionID;
    std::memcpy(&ownerID, output.bytes, 4);
    std::memcpy(&collisionID, output.bytes + 4 + 72, 4);
    assert(ownerID == 1 && collisionID == 0);

    NiPointer<RecordedCollision> restored(new RecordedCollision);
    NiPointer<NiCamera> camera(new NiCamera);
    {
        CameraRecordIO input;
        input.limit = output.GetPosition();
        std::memcpy(input.bytes, output.bytes, input.limit);
        NiStream load;
        // Supply the real ID table without registering an abstract NIF factory.
        assert(load.RegisterSaveObject(restored.m_pObject));
        assert(load.RegisterSaveObject(camera.m_pObject));
        load.m_pkIstr = &input;
        restored->LoadBinary(load);
        assert(input.GetPosition() == 4 && !restored->m_pkSceneObject);
        camera->LoadBinary(load);
        load.m_pkIstr = nullptr;
        assert(input.GetPosition() == input.limit);
        restored->LinkObject(load);
        assert(restored->m_pkSceneObject == camera.m_pObject);
        assert(!camera->m_spCollisionObject.m_pObject && load.m_uiLinkIndex == 1);
        camera->LinkObject(load);
        assert(camera->m_spCollisionObject.m_pObject == restored.m_pObject);
        assert(load.m_uiLinkIndex == 4 && load.m_uiLinkBlockIndex == 4);
    }
    assert(camera->GetRefCount() == 1 && restored->GetRefCount() == 2);
    camera->AssignCollisionObject(nullptr);
    assert(restored->GetRefCount() == 1 && restored->m_pkSceneObject == camera.m_pObject);
    CameraRecordIO nullLink;
    std::memset(nullLink.bytes, 0xff, 4);
    nullLink.limit = 4;
    NiStream detached;
    detached.m_pkIstr = &nullLink;
    restored->LoadBinary(detached);
    detached.m_pkIstr = nullptr;
    assert(restored->m_pkSceneObject == camera.m_pObject);
    restored->LinkObject(detached);
    assert(!restored->m_pkSceneObject && detached.m_uiLinkIndex == 1);
}

void checkCollisionOwnership()
{
    const auto live = NiRefObject::ms_lObjectCount;
    {
        TestContext context;
        NiPointer<NiCamera> source(new NiCamera);
        NiPointer<RecordedCollision> collision(new RecordedCollision(source.m_pObject));
        NiPointer<RecordedCollision> alternate(new RecordedCollision);
        NiCollisionObject& base = *collision.m_pObject;
        assert(base.GetRTTI() == &NiCollisionObject::ms_RTTI);
        assert(!std::strcmp(base.GetRTTI()->m_pcName, "NiCollisionObject") &&
               base.GetRTTI()->m_pkBaseRTTI == &NiObject::ms_RTTI);
        assert(!alternate->m_pkSceneObject && base.m_pkSceneObject == source.m_pObject);
        assert(source->m_spCollisionObject.m_pObject == &base && source->GetRefCount() == 1);
        assert(base.GetRefCount() == 2);
        // 00a81060 compares this backlink with the other argument's presence,
        // not the other object's backlink. This intentionally isn't symmetric.
        assert(base.IsEqual(alternate.m_pObject) && !alternate->IsEqual(&base));
        assert(!base.IsEqual(nullptr) && !base.IsEqual(source.m_pObject));

        NiUpdateData update;
        source->NiAVObject::UpdateWorldData(update);
        base.Unk25();
        assert(collision->update == &update && collision->notifications == 1);

        NiViewerStringsArray lines(0, 2);
        base.GetViewerStrings(&lines);
        assert(lines.m_usSize == 6 && lines.m_usESize == 6);
        char address[64];
        checkViewerText(lines.m_pBase[0], "--- NiObject ---");
        sprintf_s(address, "this = %p", static_cast<void*>(&base));
        checkViewerText(lines.m_pBase[1], address);
        checkViewerText(lines.m_pBase[2], "m_uiRefCount = 2");
        checkViewerText(lines.m_pBase[3], "--- NiCollisionObject ---");
        checkViewerText(lines.m_pBase[4], "--- NiCollisionObject ---");
        sprintf_s(address, "m_pkSceneObject = %p", static_cast<void*>(source.m_pObject));
        checkViewerText(lines.m_pBase[5], address);
        checkCollisionStream(base, *source.m_pObject);

        // 00a5ac90 uses slot 18 directly, even if a shared clone is registered.
        base.CopyMemberData(alternate.m_pObject, context);
        assert(base.CreateSharedClone(context) == alternate.m_pObject);
        NiPointer<NiObject> clone(source->CreateSharedClone(context));
        assert(clone.m_pObject && clone->GetRTTI() == &NiCamera::ms_kRTTI);
        auto* copy = static_cast<NiCamera*>(clone.m_pObject);
        assert(copy != source.m_pObject && copy->m_spCollisionObject.m_pObject == &base);
        assert(source->m_spCollisionObject.m_pObject == &base && base.m_pkSceneObject == copy);
        assert(base.GetRefCount() == 3 && copy->GetRefCount() == 1);
        assert(alternate->GetRefCount() == 1 && !alternate->m_pkSceneObject);

        // The same smart pointer still repairs a mismatched raw backlink.
        source->AssignCollisionObject(&base);
        assert(base.GetRefCount() == 3 && base.m_pkSceneObject == source.m_pObject);
        copy->AssignCollisionObject(nullptr);
        assert(base.GetRefCount() == 2 && base.m_pkSceneObject == source.m_pObject);
        base.SetSceneObject(nullptr);
        assert(source->m_spCollisionObject.m_pObject == &base && base.GetRefCount() == 2);
        alternate->SetSceneObject(source.m_pObject);
        assert(source->m_spCollisionObject.m_pObject == alternate.m_pObject);
        assert(alternate->GetRefCount() == 2 && base.GetRefCount() == 1);
        alternate = nullptr;
        assert(source->m_spCollisionObject.m_pObject->GetRefCount() == 1);
        const auto beforeRelease = NiRefObject::ms_lObjectCount;
        source->AssignCollisionObject(nullptr);
        assert(NiRefObject::ms_lObjectCount + 1 == beforeRelease);
    }
    assert(NiRefObject::ms_lObjectCount == live);
}
} // namespace
