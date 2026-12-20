#pragma once

#include "BSShaderStage.h"
#include <limits.h>
#include <new>

// Both retail pools use the same free-list algorithm, but own different types
// of blocks. Slots are borrowed from those blocks; releasing a slot never
// frees an individual array element.
template <class T>
struct ShaderBlockPool : NiMemObject
{
    struct Block : NiMemObject
    {
        explicit Block(unsigned int n, Block* previous)
            : entries(new T[n]()), count(n), next(previous) {}
        ~Block() { delete[] entries; }
        T* entries;
        unsigned int count;
        Block* next;
    };

    T** freeList = nullptr;
    unsigned int capacity = 0;
    unsigned int available = 0;
    Block* blocks = nullptr;
    unsigned int growth = 8;
    unsigned int initialGrowth = 8;

    ShaderBlockPool() = default;
    ShaderBlockPool(const ShaderBlockPool&) = delete;
    ShaderBlockPool& operator=(const ShaderBlockPool&) = delete;

    ~ShaderBlockPool()
    {
        while (blocks)
        {
            Block* block = blocks;
            blocks = block->next;
            delete block;
        }
        if (freeList)
            NiMemObject::operator delete[](freeList, capacity * sizeof(T*));
    }

    void Reserve(unsigned int required)
    {
        if (required <= capacity)
            return;
        unsigned int n = capacity ? capacity : 1;
        while (n < required)
        {
            if (n > UINT_MAX / 2)
                throw std::bad_alloc();
            n *= 2;
        }
        if (n > size_t(-1) / sizeof(T*))
            throw std::bad_alloc();
        T** slots = static_cast<T**>(NiMemObject::operator new[](n * sizeof(T*)));
        for (unsigned int i = 0; i < available; ++i)
            slots[i] = freeList[i];
        if (freeList)
            NiMemObject::operator delete[](freeList, capacity * sizeof(T*));
        freeList = slots;
        capacity = n;
    }

    void AddBlock(unsigned int count)
    {
        if (!count || count > UINT_MAX - available)
            throw std::bad_alloc();
        Reserve(available + count);
        Block* block = new Block(count, blocks);
        blocks = block;
        for (unsigned int i = 0; i < count; ++i)
            freeList[available++] = &block->entries[i];
    }

    T* TakeAvailable()
    {
        T* item = freeList[0];
        freeList[0] = freeList[--available];
        return item;
    }

    void Put(T* item)
    {
        // The retail return path is FindOrAdd, not an unconditional push.
        for (unsigned int i = 0; i < available; ++i)
            if (freeList[i] == item)
                return;
        if (available == UINT_MAX)
            throw std::bad_alloc();
        Reserve(available + 1);
        freeList[available++] = item;
    }
};

template<> inline ShaderBlockPool<StageReturn>::Block::Block(unsigned n, Block* previous)
    : entries(n ? CreateStageArray(n) : nullptr), count(n), next(previous)
{}

// Texture stages own a chain: destroy this block's array first and let the
// next block finish before freeing this header (PC E7EC60/E7E7A0). Only this
// specialization recurses; the other pools retain their iterative teardown.
template<> inline ShaderBlockPool<StageReturn>::Block::~Block()
{
    delete[] entries; // E7E7C0: compiler owns the cookie and reverse walk
    delete next;
}

template<> inline ShaderBlockPool<StageReturn>::~ShaderBlockPool()
{
    available = 0;
    delete blocks;
    if (freeList)
        NiMemObject::operator delete[](freeList, capacity * sizeof(StageReturn*));
}

struct StagePool : ShaderBlockPool<StageReturn>
{
    void AppendBlock(unsigned int count);
    StageReturn* Get()
    {
        if (!available)
        {
            AppendBlock(growth);
            growth *= 2;
        }
        return TakeAvailable();
    }
};
struct StageStatePool : ShaderBlockPool<BeamTextureState> { void Grow(unsigned int count); };
extern StagePool* DAT_0126f6cc;
extern StageStatePool* DAT_0126f9a0;

void CreateStagePool();
void DestroyStagePool();
void NiD3DShader_InitializePools();
void NiD3DTextureStageGroup_InitializePools();
void NiD3DTextureStageGroup_ShutdownPools();
BeamTextureState* AllocatePoolItem();
void ResetAndRegister(BeamTextureState* state);
