#pragma once

#include <cstddef>
#include <climits>
#include <cstring>
#include <new>
#include "hkpCdBody.h"

class hkpEntity;
class hkpWorld;
class hkContactPoint;
class hkpSimpleConstraintContactMgr;
struct hkProcessCollisionInputStub;
struct hkProcessCollisionOutputStub;
struct hkGskCacheStub;
struct hkCPProperties
{
    float m_fAccumulatedImpulse, m_fImpulseLimit;
    unsigned int m_uiUserData;
    unsigned char m_fSlipAngle, m_fElasticity, m_usFlags, m_flags;
    float m_unk10;
    float getRestitution() const { return m_fElasticity * (1.f / 128.f); }
};
static_assert(sizeof(hkCPProperties) == 20);

// 00cfcba0 (manifold) and 00cfce80 (time of impact). World callbacks
// see a null source; each entity callback sees its own entity instead.
// The two variants share their leading fields, including the mutable result.
struct GPContact
{
    const hkpCdBody* pBodyA;
    const hkpCdBody* pBodyB;
    int kind;
    hkpEntity* source = nullptr;
    hkContactPoint* pPoint;
    const hkGskCacheStub* cache;
    hkCPProperties* properties;
    float velocity;
    int iFlag = 0;
    hkpSimpleConstraintContactMgr* manager;
    const hkProcessCollisionInputStub* input;
    hkProcessCollisionOutputStub* output;
    union {
        struct { unsigned short id, delay; } manifold;
        float time;
    };

    GPContact(const hkpCdBody* a, const hkpCdBody* b, hkContactPoint* point,
        const hkGskCacheStub* gsk, hkCPProperties* props, float speed,
        hkpSimpleConstraintContactMgr* owner, const hkProcessCollisionInputStub* in,
        hkProcessCollisionOutputStub* out, float toi)
        : pBodyA(a), pBodyB(b), kind(0), pPoint(point), cache(gsk), properties(props),
          velocity(speed), manager(owner), input(in), output(out), time(toi) {}

    template<class Reject>
    int FinishToi(float& speed, Reject remove) const
    {
        if (iFlag == 1)
            remove();
        else
            speed = velocity;
        return iFlag;
    }

    void SetManifold(unsigned short id, bool simple, unsigned short delay)
    {
        kind = 1;
        manifold = {id, static_cast<unsigned short>(simple ? delay : 0)};
    }
};
static_assert(offsetof(GPContact, iFlag) == (sizeof(void*) == 4 ? 0x20 : 0x3c));
static_assert(offsetof(GPContact, manifold) == (sizeof(void*) == 4 ? 0x30 : 0x58));
static_assert(sizeof(GPContact) == (sizeof(void*) == 4 ? 0x34 : 0x60));

namespace FnvContact {
// 00c93a20. Capacity counts pointers; the allocator takes bytes. A high
// bit marks borrowed storage, which we must never return to the heap.
template<class Array, class Allocator>
void Append(Array& list, void* listener, Allocator& heap)
{
    constexpr int maxCount = INT_MAX / static_cast<int>(sizeof(void*));
    const int capacity = list.m_iCapacityState & 0x3fffffff;
    if (list.m_iElementCount == capacity) {
        if (capacity >= maxCount)
            throw std::bad_alloc();
        const int count = !capacity ? 1 : capacity > maxCount / 2 ? maxCount : capacity * 2;
        int bytes = count * static_cast<int>(sizeof(void*));
        auto** next = static_cast<void**>(heap.bufAlloc(bytes));
        if (!next)
            throw std::bad_alloc();
        if (capacity)
            std::memcpy(next, list.m_data, sizeof(void*) * capacity);
        if (list.m_data && !(static_cast<unsigned>(list.m_iCapacityState) & 0x80000000u))
            heap.bufFree(list.m_data, capacity * static_cast<int>(sizeof(void*)));
        list.m_data = next;
        list.m_iCapacityState = bytes / static_cast<int>(sizeof(void*));
    }
    list.m_data[list.m_iElementCount++] = listener;
}

inline const hkpCdBody* Root(const hkpCdBody* body)
{
    while (body && body->m_parent)
        body = body->m_parent;
    return body;
}

// 00d01850 / 00d00110. Re-read the array after each call: a callback
// can unregister a listener or grow the buffer. New listeners wait one pass.
template<class Array, class Invoke>
void Dispatch(Array& listeners, GPContact& event, hkpEntity* source, Invoke invoke)
{
    event.source = source;
    for (int i = listeners.m_iElementCount - 1; i >= 0; --i)
        if (i < listeners.m_iElementCount)
            if (auto* listener = static_cast<void**>(listeners.m_data)[i])
                invoke(listener, event);

    auto** entries = static_cast<void**>(listeners.m_data);
    int kept = 0;
    for (int i = 0; i < listeners.m_iElementCount; ++i)
        if (entries[i])
            entries[kept++] = entries[i];
    listeners.m_iElementCount = static_cast<decltype(listeners.m_iElementCount)>(kept);
}

// Same compression as hkUFloat8::operator= (00ca9360).
inline unsigned char Friction(float value, const float (&values)[256])
{
    if (value < values[1])
        return 0;
    unsigned low = 1, high = 255;
    while (low < high) {
        const unsigned mid = (low + high) / 2;
        if (value > values[mid])
            low = mid + 1;
        else
            high = mid;
    }
    return static_cast<unsigned char>(low);
}

inline void ShapeKeys(const hkpCdBody* body, unsigned* keys, unsigned count)
{
    if (body && body->m_shapeKey == 0xffffffffu && body->m_parent)
        body = body->m_parent;
    for (unsigned i = 0; i < count && body; ++i, body = body->m_parent)
        keys[i] = body->m_shapeKey;
}

void Notify(hkpWorld*, hkpEntity* a, hkpEntity* b, GPContact&);
}
