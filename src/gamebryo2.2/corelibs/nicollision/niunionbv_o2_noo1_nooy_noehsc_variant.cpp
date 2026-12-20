#define FNV64_NITARRAY_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "NiUnionBV.h"

// @fnv 0x00e9ee20
// The compiler destroys the array after the child volumes, then the base.
NiUnionBV::~NiUnionBV()
{
    RemoveAllBoundingVolumes();
}
