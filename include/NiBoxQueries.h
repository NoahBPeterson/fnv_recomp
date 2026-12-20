#pragma once

#include "NiBox.h"
#include "NiSegment.h"

// Squared distances. The closest point is returned in the box's local frame;
// t is the fraction along the segment's full direction (not a unit vector).
float __cdecl PointBoxDistance(const NiPoint3& point, const NiBox& box, float& x, float& y, float& z);
float __cdecl SegmentBoxDistance(const NiSegment& segment, const NiBox& box, float& t, float& x, float& y, float& z);
