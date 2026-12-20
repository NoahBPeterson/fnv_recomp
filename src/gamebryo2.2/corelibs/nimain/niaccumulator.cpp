// src/gamebryo2.2/corelibs/nimain/niaccumulator.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nimain/niaccumulator.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../../../include/NiStream.h"
#include "../../../../include/NiAccumulator.h"

// @fnv 0x00aa0fc0
NiAccumulator::NiAccumulator() : m_pkCamera(nullptr)
{}

// @fnv 0x00aa0b00
// src: COMMUNITY 0x00aa0b00
const NiRTTI* NiAccumulator::GetRTTI() const
{
    return &ms_kRTTI;
}

// The native scalar-deleting destructor uses NiMemObject's sized delete.
// @fnv 0x00aa0b10
NiAccumulator::~NiAccumulator() = default;

// PC vtable 0x010a2304: camera binding (0xd47a40), reset (0xaa0fe0),
// then a pure RegisterObjectArray slot. Derived accumulators queue geometry.
void NiAccumulator::StartAccumulating(const NiCamera* camera)
{
    m_pkCamera = camera;
}

void NiAccumulator::FinishAccumulating()
{
    m_pkCamera = nullptr;
}

bool NiAccumulator::RegisterObject(NiGeometry*)
{
    return false; // 0xc9a420
}

bool NiAccumulator::AddShared(NiAVObject*)
{
    return true; // 0xaa09d0: no de-duplication in the base accumulator.
}

void NiAccumulator::ClearSharedMap() {} // 0xa29680
