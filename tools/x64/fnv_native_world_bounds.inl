#include "hkAabbUint32.h"
#include "hkpLinkedCollidable.h"

// 00d01a60. Empty child storage is independent of the cached AABB.
hkpCollidableBoundingVolumeData::hkpCollidableBoundingVolumeData()
    : m_uiNumChildShapeAabbs(0), m_uiCapacityChildShapeAabbs(0),
      m_pChildShapeAabbs(nullptr), m_pChildShapeKeys(nullptr)
{
    m_kMinimumCorner[0] = 1;
    m_kMaximumCorner[0] = 0;
}

hkpCollidable::hkpCollidable(const void* shape, const void* state, int type) throw()
    : m_pCollisionShape(static_cast<const hkpShape*>(shape)), m_uiCollisionShapeKey(~0u),
      m_pMotionState(state), m_parent(nullptr), m_ownerOffset(0), m_forceCollideOntoPpu(0),
      m_shapeSizeOnSpu(0), m_broadPhaseHandle(type), m_allowedPenetrationDepth(-1.f)
{
    static_assert(offsetof(hkpCollidable, m_broadPhaseHandle) < 128);
    m_broadPhaseHandle.m_ownerOffset = -int(offsetof(hkpCollidable, m_broadPhaseHandle));
}

inline hkpLinkedCollidable::hkpLinkedCollidable(const void* shape, const void* motionState, int type)
    : hkpCollidable(shape, motionState, type)
{
}

// 00d01a80 / 00d01ae0. Child bounds are 32-byte records. Keys are
// unsigned 32-bit integers padded to a four-entry multiple on both ABIs.
void hkpCollidable_freeBoundingVolumeData(hkpCollidableBoundingVolumeData& b)
{
    if (!b.m_pChildShapeAabbs && !b.m_pChildShapeKeys) return;
    auto& heap = hkMemoryRouter::getInstance().heap();
    const int count = b.m_uiCapacityChildShapeAabbs;
    if (b.m_pChildShapeAabbs) heap.blockFree(b.m_pChildShapeAabbs, int(count * sizeof(hkAabbUint32)));
    if (b.m_pChildShapeKeys) heap.blockFree(b.m_pChildShapeKeys, int(((count + 3) & ~3) * sizeof(unsigned)));
    b.m_pChildShapeAabbs = b.m_pChildShapeKeys = nullptr;
    b.m_uiNumChildShapeAabbs = b.m_uiCapacityChildShapeAabbs = 0;
}

void AllocateChildBounds(hkpCollidableBoundingVolumeData& b, int count)
{
    if (unsigned(count) > 0xffffu) throw std::length_error("child shape count is not representable");
    hkpCollidable_freeBoundingVolumeData(b);
    b.m_kMinimumCorner[0] = 1;
    b.m_kMaximumCorner[0] = 0;
    if (!count) return;
    auto& heap = hkMemoryRouter::getInstance().heap();
    b.m_uiNumChildShapeAabbs = b.m_uiCapacityChildShapeAabbs = static_cast<unsigned short>(count);
    try {
        b.m_pChildShapeAabbs = heap.blockAlloc(int(count * sizeof(hkAabbUint32)));
        if (!b.m_pChildShapeAabbs) throw std::bad_alloc{};
        b.m_pChildShapeKeys = heap.blockAlloc(int(((count + 3) & ~3) * sizeof(unsigned)));
        if (!b.m_pChildShapeKeys) throw std::bad_alloc{};
    } catch (...) {
        hkpCollidable_freeBoundingVolumeData(b);
        b.m_uiNumChildShapeAabbs = b.m_uiCapacityChildShapeAabbs = 0;
        throw;
    }
}
