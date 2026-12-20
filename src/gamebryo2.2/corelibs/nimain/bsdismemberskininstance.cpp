#include <stddef.h>
#include "NiStream.h"
#include "../../../../include/BSDismemberSkinInstance.h"
#include "../../../../include/NiRTTI.h"

// PC 0x00fb5e80 / 0x00fb59f0: both descriptors explicitly use NiObject
// (0x011f4418) as parent, despite the C++ inheritance between the classes.
const NiRTTI NiSkinInstance::ms_kRTTI("NiSkinInstance", &NiObject::ms_RTTI);
const NiRTTI BSDismemberSkinInstance::ms_kRTTI("BSDismemberSkinInstance", &NiObject::ms_RTTI);

static_assert(sizeof(BSDismemberSkinInstance::Partition) == 4, "partition record size");
static_assert(offsetof(BSDismemberSkinInstance::Partition, enabled) == 0, "partition enabled byte");
static_assert(offsetof(BSDismemberSkinInstance::Partition, bodyPart) == 2, "partition body part");
#if defined(_M_IX86)
static_assert(offsetof(BSDismemberSkinInstance, uiPartitionDataArraySize) == 0x34, "partition count");
static_assert(offsetof(BSDismemberSkinInstance, pPartitionDataArray) == 0x38, "partition array");
static_assert(offsetof(BSDismemberSkinInstance, bVisiblePartitions) == 0x3c, "visible partitions");
static_assert(sizeof(BSDismemberSkinInstance) == 0x40, "Win32 dismember skin size");
#endif

// @fnv 0x00688590
const NiRTTI* NiSkinInstance::GetRTTI() const
{
    return &ms_kRTTI;
}

// @fnv 0x006885d0
const NiRTTI* BSDismemberSkinInstance::GetRTTI() const
{
    return &ms_kRTTI;
}

// @fnv 0x00a6c670
void BSDismemberSkinInstance::LinkObject(NiStream& stream)
{
    NiSkinInstance::LinkObject(stream);
}
