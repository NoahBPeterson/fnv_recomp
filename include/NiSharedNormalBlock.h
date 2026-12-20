#pragma once

#include <cstddef>

// Rows borrow slices from one of these blocks; only the chain owns their indices.
class NiTriShapeData__SNAMemBlock
{
  public:
    NiTriShapeData__SNAMemBlock(unsigned capacity, NiTriShapeData__SNAMemBlock* next);
    ~NiTriShapeData__SNAMemBlock();
    static void* operator new(std::size_t bytes);
    static void operator delete(void* memory) noexcept;

    unsigned short* m_pIndices;
    unsigned short* m_pCurrentIndex;
    unsigned m_uiIndexCapacity;
    unsigned m_uiRemaining;
    NiTriShapeData__SNAMemBlock* m_pkNext;
};
