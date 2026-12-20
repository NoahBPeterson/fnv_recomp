#pragma once

#include "../../include/MemoryManager.h"
#include "../../include/NiPointer.h"
#include "tallgrass_geometry.h"
#include <cstddef>
#include <new>
#include <climits>

class NiAVObject;
struct IntegerDataBlock;

// The cache list owns these groups. Its 0xb61250 teardown invokes the same
// 0xbd8f90 destructor as the replacement path in 0xb62bd0.
struct FUN_00bd8f90
{
    NiPointer<NiAVObject> m_pReferencedObject;
    NiPointer<NiAVObject> m_spNode;
    NiPointer<TallGrassShaderProperty::GeometryCacheEntry> geometry;
    NiPointer<NiAVObject> m_spUnk0C;
    unsigned short capacity;
    unsigned short count;
    void* m_pUnk14;
    void* m_pUnk18;
    unsigned int storage1c[8];
    int cellX;
    int cellY;
    unsigned char lowDetail;

    void TallGrassGroup_SetGrassParam(IntegerDataBlock*);
    bool PushEntry(const float* instance, void* chunk);
    void UpdateGroupBound();
    void Reset();
    unsigned short GetRemaining() const { return capacity - count; }
    ~FUN_00bd8f90();
    static void* operator new(size_t bytes)
    {
        if (bytes <= UINT_MAX)
            if (void* p = MemoryManager::Instance().Allocate(static_cast<unsigned>(bytes)))
                return p;
        throw std::bad_alloc();
    }
    static void operator delete(void* p) { MemoryManager::Instance().Deallocate(p); }
};
#if !defined(_WIN64)
static_assert(sizeof(FUN_00bd8f90) == 0x48);
static_assert(offsetof(FUN_00bd8f90, geometry) == 8 && offsetof(FUN_00bd8f90, m_pUnk14) == 0x14);
static_assert(offsetof(FUN_00bd8f90, m_pUnk18) == 0x18);
static_assert(offsetof(FUN_00bd8f90, capacity) == 0x10 && offsetof(FUN_00bd8f90, count) == 0x12);
static_assert(offsetof(FUN_00bd8f90, cellX) == 0x3c && offsetof(FUN_00bd8f90, cellY) == 0x40);
#endif
