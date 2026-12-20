#include "NiOBBNode.h"
#include "MemoryManagerGlobals.h"

void* NiOBBRoot::operator new(size_t size)
{
    return g_memoryManager.Allocate(static_cast<unsigned>(size));
}

void NiOBBRoot::operator delete(void* memory) noexcept
{
    g_memoryManager.Deallocate(memory);
}

// @fnv 0x00eb5f10
NiOBBRoot::NiOBBRoot(unsigned short count, const unsigned short* indices, const NiPoint3* vertices,
                     NiPoint3* world, int binSize)
{
    if (count > 1)
        m_pkTree = new NiOBBNode(this, count, indices, vertices, world, binSize);
    else
        m_pkTree = new NiOBBLeaf(this, indices, vertices, world, 0);
    m_fTimeStep = 0;
    m_kValue = NiPoint3::ZERO;
    m_kTransform.ResetToIdentity();
    m_bFlag = false;
    m_uiChangeStamp = 0;
}

// PC 00EB5FC0 includes the conditional deallocation in the deleting destructor.
NiOBBRoot::~NiOBBRoot()
{
    delete m_pkTree;
}

// @fnv 0x00eb5ff0
bool NiOBBRoot::CompareBounds(NiOBBRoot* other, NiAVObject* object0, NiAVObject* object1, int depth0, int depth1)
{
    return this != other && m_pkTree->CompareTreeRecursive(other->m_pkTree, object0, object1,
        depth0, depth1, m_uiChangeStamp, other->m_uiChangeStamp);
}

// @fnv 0x00eb6030
int NiOBBRoot::TestAgainst(NiOBBRoot* other, NiAVObject* root0, NiAVObject* root1,
                           NiAVObject* object0, NiAVObject* object1, int depth0, int depth1, bool* hit)
{
    if (this == other)
        return 0;
    return m_pkTree->Intersect(other->m_pkTree, root0, root1, object0, object1, depth0, depth1,
                               m_uiChangeStamp, other->m_uiChangeStamp, hit);
}

// @fnv 0x00dbd750
int NiOBBRoot::FindIntersections(const NiPoint3& origin, const NiPoint3& direction, NiPick* pick,
                                 bool& intersects, NiAVObject* object, int stamp)
{
    return m_pkTree->TestChildren(origin, direction, pick, intersects, object, stamp);
}
