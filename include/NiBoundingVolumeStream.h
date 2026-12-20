#pragma once

#include "NiStream.h"
#include "NiBoundingVolume.h"

// PC 0126FA7C: six consecutive NiStream readers, distinct from the
// shape-pair intersection tables that follow them.
namespace NiVolumeStream
{
    using Loader = NiBoundingVolume* (__cdecl*)(NiStream&);
    enum Tag { Sphere, Box, Capsule, LegacyLozenge, Union, HalfSpace, Count };
    extern Loader loaders[Count];
}

NiBoundingVolume* __cdecl NiSphereBV_CreateFromStream(NiStream&);
NiBoundingVolume* __cdecl NiBoxBV_CreateFromStream(NiStream&);
namespace fnv_00ea04b0
{
    NiBoundingVolume* __cdecl NiCapsuleBV_CreateFromStream(NiStream&);
}
NiBoundingVolume* __cdecl ConvertLozengeToSphereBoundingVolume(NiStream&);
NiBoundingVolume* __cdecl NiUnionBV_CreateFromStream(NiStream&);
NiBoundingVolume* __cdecl NiHalfSpaceBV_CreateFromStream(NiStream&);
