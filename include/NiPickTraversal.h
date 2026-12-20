#pragma once

class NiAVObject;
class NiPoint3;
class NiPick;

namespace NiPickIntersections
{
    // PC 0126fa64 and 0126fa65 are zero-initialized switches.
    extern bool pickParticles;
    extern bool pickLines;
    bool FindIntersections(const NiPoint3& origin, const NiPoint3& direction, NiPick& pick, NiAVObject* root);
    bool RayIntersectsBound(const NiAVObject& object, const NiPoint3& origin, const NiPoint3& direction);
}
