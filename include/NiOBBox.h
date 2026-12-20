#pragma once

#include "NiBox.h"
#include "NiOBBRoot.h"
#include "NiTransform.h"

// Non-polymorphic box embedded immediately after the tree node's vptr.
// The root owns the nodes; the back-pointer supplies the sweep time and velocity.
class NiOBBox
{
public:
    NiBox local;
    NiBox world;
    NiOBBRoot* root = nullptr;

    void Transform(const NiTransform& transform);
    void ComputeNormal(const NiPoint3& point, NiPoint3& normal) const;
    int TestIntersection(const NiPoint3& origin, const NiPoint3& direction) const;
    int TestIntersection(const NiOBBox& other) const;
    int FindIntersection(const NiOBBox& other, float& time, NiPoint3& point) const;
};

static_assert(offsetof(NiOBBox, world) == 0x3c && offsetof(NiOBBox, root) == 0x78, "PC NiOBBox layout");
#if !defined(_WIN64)
static_assert(sizeof(NiOBBox) == 0x7c, "PC NiOBBox size");
#endif
