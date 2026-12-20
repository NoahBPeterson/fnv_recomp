#pragma once

#include "NiTransform.h"

class NiOBBNode;
class NiPick;
class NiAVObject;

// PC 010F1B44: deleting destructor, test, find, then pick.
class NiOBBRoot
{
public:
    NiOBBRoot(unsigned short count, const unsigned short* indices, const NiPoint3* vertices,
              NiPoint3* world, int binSize);
    NiOBBRoot(const NiOBBRoot&) = delete;
    NiOBBRoot& operator=(const NiOBBRoot&) = delete;
    static void* operator new(size_t size);
    static void operator delete(void* memory) noexcept;
    virtual ~NiOBBRoot();
    virtual bool CompareBounds(NiOBBRoot* other, NiAVObject* object0, NiAVObject* object1, int depth0, int depth1);
    virtual int TestAgainst(NiOBBRoot* other, NiAVObject* root0, NiAVObject* root1, NiAVObject* object0,
                            NiAVObject* object1, int depth0, int depth1, bool* hit);
    virtual int FindIntersections(const NiPoint3& origin, const NiPoint3& direction, NiPick* pick,
                                  bool& intersects, NiAVObject* object, int stamp);

    float m_fTimeStep;
    NiOBBNode* m_pkTree;
    bool m_bFlag;
    NiPoint3 m_kValue;
    NiTransform m_kTransform;
    int m_uiChangeStamp;

    float GetDeltaTime() const { return m_fTimeStep; }
    const NiPoint3& GetSourceVelocity() const { return m_kValue; }
};

#if !defined(_WIN64)
static_assert(sizeof(NiOBBRoot) == 0x54 && offsetof(NiOBBRoot, m_pkTree) == 8 &&
              offsetof(NiOBBRoot, m_bFlag) == 0xc && offsetof(NiOBBRoot, m_kValue) == 0x10 &&
              offsetof(NiOBBRoot, m_kTransform) == 0x1c && offsetof(NiOBBRoot, m_uiChangeStamp) == 0x50,
              "PC OBB root layout");
#endif
