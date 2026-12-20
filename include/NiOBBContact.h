#pragma once

#include "NiPoint3.h"
class NiAVObject;

// EB85D0 and EB9B00 share one callback ABI. Vertex triplets belong to
// the leaf nodes; a box-only result has no vertex arrays.
struct OBBCollisionRecord
{
    NiAVObject *root0, *root1, *object0, *object1;
    float time;
    NiPoint3 point, normal0, normal1;
    NiPoint3 **vertices0, **vertices1;
};

using NiOBBCollideCallback = int (__cdecl*)(OBBCollisionRecord*);
int __stdcall NiOBBNode_CollisionCallback(OBBCollisionRecord* record);

#if !defined(_WIN64)
static_assert(sizeof(OBBCollisionRecord) == 0x40 && offsetof(OBBCollisionRecord, time) == 0x10 &&
              offsetof(OBBCollisionRecord, point) == 0x14 && offsetof(OBBCollisionRecord, normal0) == 0x20 &&
              offsetof(OBBCollisionRecord, normal1) == 0x2c && offsetof(OBBCollisionRecord, vertices0) == 0x38,
              "PC OBB collision record layout");
#endif
