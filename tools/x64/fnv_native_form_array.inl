#include <cstring>
#include "fnv_native_tes_array.inl"

using NativeFormArray = NiTLargeArray<TESForm*, NiTMallocInterface<TESForm*>>;
using NativeFormArrayPolicy = NiTMallocInterface<TESForm*>;

template<>
NativeFormArray::NiTLargeArray(unsigned capacity, unsigned grow)
    : m_pBase(NativeFormArrayPolicy::Allocate(capacity)), m_uiMaxSize(capacity),
      m_uiSize(0), m_uiESize(0), m_uiGrowBy(grow)
{
}

template<> NativeFormArray::~NiTLargeArray() { NativeFormArrayPolicy::Deallocate(m_pBase); }
template<> NiTLargePrimitiveArray<TESForm*>::NiTLargePrimitiveArray(unsigned capacity, unsigned grow)
    : NativeFormArray(capacity, grow) {}
template<> NiTLargePrimitiveArray<TESForm*>::~NiTLargePrimitiveArray() = default;
template<> unsigned NativeFormArray::GetSize() { return m_uiSize; }
template<> unsigned NativeFormArray::GetSize() const { return m_uiSize; }
template<> TESForm*& NativeFormArray::GetAt(unsigned index) { return m_pBase[index]; }

// Form arrays are non-owning, including the global list of live forms.
template<>
void NativeFormArray::RemoveAll()
{
    if (m_uiSize)
        std::fill_n(m_pBase, m_uiSize, nullptr);
    m_uiSize = m_uiESize = 0;
}

template<>
TESForm* NativeFormArray::RemoveAt(unsigned index)
{
    if (index >= m_uiSize)
        return nullptr;
    auto* result = m_pBase[index];
    m_pBase[index] = nullptr;
    if (result)
        --m_uiESize;
    if (index + 1 == m_uiSize)
        --m_uiSize;
    return result;
}

template class NiTMallocInterface<TESForm*>;

NiFormArray::~NiFormArray() = default;
unsigned NiFormArray::GetSize() { return m_uiSize; }
TESForm*& NiFormArray::FUN_00877a30(unsigned index) { return m_pBase[index]; }

// 0x0061bdc0. Retain the order of live entries when removing holes.
void NiFormArray::Compact()
{
    if (m_uiESize == m_uiSize)
        return;
    auto* compacted = NativeFormArrayPolicy::Allocate(m_uiESize);
    unsigned next = 0;
    for (unsigned index = 0; index < m_uiSize; ++index)
        if (m_pBase[index])
            compacted[next++] = m_pBase[index];
    NativeFormArrayPolicy::Deallocate(m_pBase);
    m_pBase = compacted;
    m_uiMaxSize = m_uiSize = m_uiESize;
}

// 0x0061bc10. Insert into the compacted list, or extend it with empty slots.
void NiFormArray::SetFormAtIndex(unsigned index, TESForm* form)
{
    Compact();
    constexpr unsigned maxCount = (std::numeric_limits<unsigned>::max)();
    const unsigned oldSize = m_uiSize;
    const unsigned last = (std::max)(index, oldSize);
    if (last == maxCount)
        throw std::length_error("NiFormArray index overflows");
    const unsigned length = last + 1;
    if (length > m_uiMaxSize)
        NativeFormArray::SetSize(length + (std::min)(m_uiGrowBy, maxCount - length));
    if (index < oldSize)
        std::memmove(m_pBase + index + 1, m_pBase + index, size_t(oldSize - index) * sizeof *m_pBase);
    m_pBase[index] = form;
    m_uiSize = length;
    if (form)
        ++m_uiESize;
}
