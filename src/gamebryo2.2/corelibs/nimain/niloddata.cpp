// The PC compilation unit also contains the shared NiObject base. The file
// write at 0x00aa1570 is supplied by NiFile::FileWrite in native file I/O.
#include "../../../../include/NiLODData.h"
#include "fnv_native_niobject.inl"

// PC 0x011f6050, initialized at 0x00fb6640. NiScreenLODData has its own RTTI.
const NiRTTI NiLODData::ms_RTTI("NiLODData", &NiObject::ms_RTTI);

// @fnv 0x00aa09a0
NiLODData::NiLODData() = default;

// @fnv 0x00aa09c0
// MSVC emits the scalar deleting destructor (0x00aa09f0) for this vtable.
NiLODData::~NiLODData() = default;

// @fnv 0x00aa09d0
bool NiLODData::IsEqual(NiObject*) const
{
    // No fields at this level. Derived LOD types compare their payloads.
    return true;
}

// @fnv 0x00aa09e0
const NiRTTI* NiLODData::GetRTTI() const
{
    return &ms_RTTI;
}
