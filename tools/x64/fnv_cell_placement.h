#pragma once

#include "NiPoint3.h"

namespace FnvTES { namespace Placement {
// PC 0054cfd0. Interior coordinates are zero. Multiplication avoids shifting
// a negative signed coordinate when crossing west or south of the origin.
inline bool Begin(int x, int y, bool interior, bool useDefault, NiPoint3& position, NiPoint3& rotation)
{
    position.x = static_cast<float>(x) * 4096.0f + 2048.0f;
    position.y = static_cast<float>(y) * 4096.0f + 2048.0f;
    position.z = 0.0f;
    rotation.x = rotation.y = rotation.z = 0.0f;
    return interior || !useDefault;
}

// 0054d090: save values, not pointers into the cell list. The last ordinary
// reference wins a tie; for each higher priority the first one wins.
class Candidates
{
    enum Priority { Empty, Ordinary, Static, Teleport, Marker, Heading, Start };
    Priority best = Empty;
    NiPoint3 point;
    NiPoint3 angles;
public:
    bool NeedsDoor() const noexcept { return best < Teleport; }
    void Door(const NiPoint3& returnPoint)
    {
        if (NeedsDoor())
        {
            best = Teleport;
            point = returnPoint;
        }
    }
    void Reference(unsigned baseID, int type, const NiPoint3& location, const NiPoint3& rotation)
    {
        // TESDataHandler sets up these reserved statics during form initialization.
        const auto priority = baseID == 0x32 ? Start : baseID == 0x34 ? Heading :
                              baseID == 0x3b ? Marker : type == 0x20 ? Static : Ordinary;
        if (priority < best || (priority == best && best != Ordinary))
            return;
        best = priority;
        point = location;
        if (best >= Heading)
            angles = rotation;
    }
    void Apply(NiPoint3& position, NiPoint3& rotation) const
    {
        if (best != Empty)
            position = point;
        if (best >= Heading)
            rotation = angles;
    }
};

inline void RaiseToSurface(NiPoint3& position, float land, float water)
{
    if (land < water)
        land = water;
    if (land > position.z)
        position.z = land;
}
} } // namespace FnvTES::Placement
