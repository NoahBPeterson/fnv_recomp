#pragma once

#include "hkReferencedObject.h"
#include "hkArrayBase.h"

namespace FnvHavok {
// Pointer-sized native synchronization storage, owned by hkpWorld.
void* CreateWorldLock(unsigned spinCount);
void DestroyWorldLock(void* lock) noexcept;

// Complete initialization of the native fields after construction. Keeping
// the write here avoids touching a polymorphic object before its lifetime.
template<class T> T* Own(T* object)
{
    static_assert(sizeof(T) <= hkReferencedObject::MASK_MEMSIZE);
    object->m_memSizeAndFlags = static_cast<unsigned short>(sizeof(T));
    object->m_referenceCount = 1;
    return object;
}

// These are registered alongside the other retail singletons. The lock must
// remain alive until every object that needs it has been released.
hkReferencedObject* CreateReferencedObjectLock();
void PublishReferencedObjectLock(hkReferencedObject*) noexcept;
hkReferencedObject* CreateDummySingleton();
hkReferencedObject* CreateSystemClock();
void PublishSystemClock(hkReferencedObject*) noexcept;
hkReferencedObject* CreateUserShapePhantomTypeIdentifier();
void PublishUserShapePhantomTypeIdentifier(hkReferencedObject*) noexcept;
void RegisterShapePhantomType(int);
bool HasShapePhantomType(int);
hkReferencedObject* CreateVtableClassRegistry();
void PublishVtableClassRegistry(hkReferencedObject*) noexcept;
void ReserveClassPointers(hkArrayBase<const hkClass*>&, std::size_t additional);
template <typename Entries>
void AppendClassPointers(hkArrayBase<const hkClass*>& out, const Entries& entries)
{
    ReserveClassPointers(out, entries.size());
    for (const auto& entry : entries)
        out.m_data[out.m_iElementCount++] = entry.second;
}
void CallDummySingleton(hkReferencedObject&);
}

unsigned long long hkStopwatch_getTickCounter();
unsigned long long hkStopwatch_getTicksPerSecond();
