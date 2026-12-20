#pragma once

#include "NiBoundingVolume.h"
#include "NiPoint3.h"

namespace NiCollision
{
    using VolumeTest = bool __cdecl(float, NiBoundingVolume&, const NiPoint3&, NiBoundingVolume&, const NiPoint3&);
    using VolumeFind = bool __cdecl(float, NiBoundingVolume&, const NiPoint3&, NiBoundingVolume&, const NiPoint3&,
                                   float&, NiPoint3&, bool, NiPoint3&, NiPoint3&);
    extern VolumeTest** volumeTests;
    void InitializeVolumeTests(VolumeTest** table);
    extern VolumeFind** volumeFinders;
    void InitializeVolumeFinders(VolumeFind** table);
}

NiCollision::VolumeTest CheckSweptSphereOverlap;
NiCollision::VolumeTest IntersectsSphereAndBox;
NiCollision::VolumeTest NiBoxBV_BoxBoxTestIntersect;
NiCollision::VolumeTest NiBoxBV_BoxCapsuleTestIntersect;
NiCollision::VolumeTest SweepSphereAgainstCapsule;
NiCollision::VolumeTest IsCapsuleSweptHit;
NiCollision::VolumeTest NiUnionBV_UnionOtherTestIntersect;
NiCollision::VolumeTest NiUnionBV_UnionUnionTestIntersect;
NiCollision::VolumeTest NiHalfSpaceBV_HalfSpaceSphereTestIntersect;
NiCollision::VolumeTest IsIntersectingFogPlane;
NiCollision::VolumeTest NiHalfSpaceBV_HalfSpaceCapsuleTestIntersect;
NiCollision::VolumeTest NiHalfSpaceBV_HalfSpaceHalfSpaceTestIntersect;
NiCollision::VolumeTest NiBoundingVolume_TestIntersect;

NiCollision::VolumeFind IntersectSpheres;
NiCollision::VolumeFind NiBoxBV_BoxSphereFindIntersect;
NiCollision::VolumeFind NiBoxBV_BoxBoxFindIntersect;
NiCollision::VolumeFind NiBoxBV_BoxCapsuleFindIntersect;
NiCollision::VolumeFind NiCapsuleBV_CapsuleSphereFindIntersect;
NiCollision::VolumeFind NiCapsuleBV_CapsuleCapsuleFindIntersect;
NiCollision::VolumeFind NiHalfSpaceBV_HalfSpaceSphereFindIntersect;
NiCollision::VolumeFind NiHalfSpaceBV_HalfSpaceBoxFindIntersect;
NiCollision::VolumeFind NiHalfSpaceBV_HalfSpaceCapsuleFindIntersect;
NiCollision::VolumeFind IntersectPlanes;
NiCollision::VolumeFind NiUnionBV_UnionOtherFindIntersect;
NiCollision::VolumeFind NiUnionBV_UnionUnionFindIntersect;
NiCollision::VolumeFind NiBoundingVolume_FindIntersect;
