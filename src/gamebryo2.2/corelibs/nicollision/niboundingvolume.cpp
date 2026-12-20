#include "NiBoundingVolumeStream.h"
#include "fnv_native_stream_bytes.h"
#include "NiTriangleTest.h"
#include "NiVolumeQueries.h"

// PC 0126FA94. One ordered entry per pair; the legacy lozenge is
// converted by the stream loader and has no test callback of its own.
NiCollision::VolumeTest** NiCollision::volumeTests;

void NiCollision::InitializeVolumeTests(VolumeTest** table)
{
    using namespace NiVolumeStream;
    for (unsigned i = 0; i < Count * Count; ++i)
        table[i] = nullptr;
    table[Sphere * Count + Sphere] = CheckSweptSphereOverlap;
    table[Box * Count + Sphere] = IntersectsSphereAndBox;
    table[Box * Count + Box] = NiBoxBV_BoxBoxTestIntersect;
    table[Box * Count + Capsule] = NiBoxBV_BoxCapsuleTestIntersect;
    table[Capsule * Count + Sphere] = SweepSphereAgainstCapsule;
    table[Capsule * Count + Capsule] = IsCapsuleSweptHit;
    table[Union * Count + Sphere] = NiUnionBV_UnionOtherTestIntersect;
    table[Union * Count + Box] = NiUnionBV_UnionOtherTestIntersect;
    table[Union * Count + Capsule] = NiUnionBV_UnionOtherTestIntersect;
    table[Union * Count + Union] = NiUnionBV_UnionUnionTestIntersect;
    table[Union * Count + HalfSpace] = NiUnionBV_UnionOtherTestIntersect;
    table[HalfSpace * Count + Sphere] = NiHalfSpaceBV_HalfSpaceSphereTestIntersect;
    table[HalfSpace * Count + Box] = IsIntersectingFogPlane;
    table[HalfSpace * Count + Capsule] = NiHalfSpaceBV_HalfSpaceCapsuleTestIntersect;
    table[HalfSpace * Count + HalfSpace] = NiHalfSpaceBV_HalfSpaceHalfSpaceTestIntersect;
}

// @fnv 0x00e9c8c0
bool __cdecl NiBoundingVolume_TestIntersect(float time, NiBoundingVolume& first, const NiPoint3& v0,
    NiBoundingVolume& second, const NiPoint3& v1)
{
    using namespace NiVolumeStream;
    const int row = first.F3() * Count;
    if (auto* test = NiCollision::volumeTests[row + second.F3()])
        return test(time, first, v0, second, v1);

    const int reversed = second.F3() * Count;
    return NiCollision::volumeTests[reversed + first.F3()](time, second, v1, first, v0);
}

// PC 0126FA98. Find has an extra Union/legacy-lozenge slot compared to Test.
NiCollision::VolumeFind** NiCollision::volumeFinders;

void NiCollision::InitializeVolumeFinders(VolumeFind** table)
{
    using namespace NiVolumeStream;
    for (unsigned i = 0; i < Count * Count; ++i)
        table[i] = nullptr;
    table[Sphere * Count + Sphere] = IntersectSpheres;
    table[Box * Count + Sphere] = NiBoxBV_BoxSphereFindIntersect;
    table[Box * Count + Box] = NiBoxBV_BoxBoxFindIntersect;
    table[Box * Count + Capsule] = NiBoxBV_BoxCapsuleFindIntersect;
    table[Capsule * Count + Sphere] = NiCapsuleBV_CapsuleSphereFindIntersect;
    table[Capsule * Count + Capsule] = NiCapsuleBV_CapsuleCapsuleFindIntersect;
    table[Union * Count + Sphere] = NiUnionBV_UnionOtherFindIntersect;
    table[Union * Count + Box] = NiUnionBV_UnionOtherFindIntersect;
    table[Union * Count + Capsule] = NiUnionBV_UnionOtherFindIntersect;
    table[Union * Count + LegacyLozenge] = NiUnionBV_UnionOtherFindIntersect;
    table[Union * Count + Union] = NiUnionBV_UnionUnionFindIntersect;
    table[Union * Count + HalfSpace] = NiUnionBV_UnionOtherFindIntersect;
    table[HalfSpace * Count + Sphere] = NiHalfSpaceBV_HalfSpaceSphereFindIntersect;
    table[HalfSpace * Count + Box] = NiHalfSpaceBV_HalfSpaceBoxFindIntersect;
    table[HalfSpace * Count + Capsule] = NiHalfSpaceBV_HalfSpaceCapsuleFindIntersect;
    table[HalfSpace * Count + HalfSpace] = IntersectPlanes;
}

// @fnv 0x00e9c950
bool __cdecl NiBoundingVolume_FindIntersect(float time, NiBoundingVolume& first, const NiPoint3& v0,
    NiBoundingVolume& second, const NiPoint3& v1, float& contactTime, NiPoint3& point,
    bool calcNormals, NiPoint3& normal0, NiPoint3& normal1)
{
    using namespace NiVolumeStream;
    const int row = first.F3() * Count;
    if (auto* find = NiCollision::volumeFinders[row + second.F3()])
        return find(time, first, v0, second, v1, contactTime, point, calcNormals, normal0, normal1);

    const int reversed = second.F3() * Count;
    return NiCollision::volumeFinders[reversed + first.F3()](time, second, v1, first, v0,
        contactTime, point, calcNormals, normal1, normal0);
}

NiCollision::TriangleTest** NiCollision::triangleTests;

// @fnv 0x00e9ca10
bool __cdecl NiBoundingVolume_TestTriIntersect(float time, NiBoundingVolume& volume, const NiPoint3& velocity,
    const NiPoint3& a, const NiPoint3& b, const NiPoint3& c, const NiPoint3& triVelocity)
{
    return NiCollision::triangleTests[volume.F3()](time, volume, velocity, a, b, c, triVelocity);
}

NiCollision::TriangleFind** NiCollision::triangleFinders;

// @fnv 0x00e9ca50
bool __cdecl NiBoundingVolume_FindTriIntersect(float time, NiBoundingVolume& volume, const NiPoint3& velocity,
    const NiPoint3& a, const NiPoint3& b, const NiPoint3& c, const NiPoint3& triVelocity,
    float& contactTime, NiPoint3& point, bool calcNormals, NiPoint3& normal0, NiPoint3& normal1)
{
    return NiCollision::triangleFinders[volume.F3()](time, volume, velocity, a, b, c, triVelocity,
        contactTime, point, calcNormals, normal0, normal1);
}

NiBoundingVolume::~NiBoundingVolume() = default;


// @fnv 0x00e9e840
// Shared by every concrete shape. The base vtable itself has pure slots.
bool NiBoundingVolume::IsDifferent(NiBoundingVolume* other)
{
    return !IsEqual(*other);
}

unsigned int NiBoundingVolume::GetWhichObjectIntersect() const
{
    return 0;
}

NiVolumeStream::Loader NiVolumeStream::loaders[NiVolumeStream::Count];

// @fnv 0x00e9c7c0
int NiBoundingVolume::F3() const
{
    return -1;
}

// PC 010F16F4 slot 0 is the shared ret 4 at 00A89AF0. CreateFromStream
// already consumed the tag, so only the concrete reader consumes payload.
void NiBoundingVolume::LoadBinary(NiStream&)
{}

// @fnv 0x00e9cb10
// pdb: NiBoundingVolume::SaveBinary | NiBoundingVolume.obj | retail, call graph, high
// pdb params: kStream
void NiBoundingVolume::SaveBinary(NiStream& stream)
{
    FnvStartup::WriteStreamValue(stream, F3());
}

// @fnv 0x00e9cab0
// src: XBOX_PDB 0x00e9cab0
// pdb: NiBoundingVolume::CreateFromStream | NiBoundingVolume.obj | retail, upstream name already matches, high
// pdb params: kStream
// pdb locals: iType, fnCF
NiBoundingVolume* __cdecl NiBoundingVolume::CreateFromStream(NiStream& stream)
{
    int tag;
    FnvStartup::ReadStreamValue(stream, tag);
    if (tag < 0 || tag >= NiVolumeStream::Count)
        return nullptr;
    return NiVolumeStream::loaders[tag](stream);
}
