#include <algorithm>
#include <limits>
#include <new>
#include <stdexcept>
#include "fnv_native_allocator.h"
#include "NiTMallocInterface.h"
#include "NiTPrimitiveArray.h"

// NiTMallocInterface allocates elements, not bytes. NiTArray's capacity
// and counts remain 16-bit even when T is a native pointer.
template<class T>
T* NiTMallocInterface<T>::Allocate(unsigned count)
{
    if (!count)
        return nullptr;
    auto* values = static_cast<T*>(FnvMemory::Allocate(size_t(count) * sizeof(T), alignof(T)));
    if (!values)
        throw std::bad_alloc();
    std::fill_n(values, count, T{});
    return values;
}

template<class T>
void NiTMallocInterface<T>::Deallocate(T* values) { FnvMemory::Free(values); }

template<class T, class Alloc>
void NiTArray<T, Alloc>::SetSize(unsigned capacity)
{
    if (capacity == m_usMaxSize)
        return;
    if (capacity > (std::numeric_limits<unsigned short>::max)())
        throw std::length_error("NiTArray capacity exceeds its 16-bit limit");
    auto* values = Alloc::Allocate(capacity);
    const unsigned kept = (std::min<unsigned>)(m_usSize, capacity);
    unsigned used = 0;
    for (unsigned index = 0; index < kept; ++index)
        if ((values[index] = m_pBase[index]) != T{})
            ++used;
    Alloc::Deallocate(m_pBase);
    m_pBase = values;
    m_usMaxSize = static_cast<unsigned short>(capacity);
    m_usSize = static_cast<unsigned short>(kept);
    m_usESize = static_cast<unsigned short>(used);
}

template<class T, class Alloc>
void NiTArray<T, Alloc>::RemoveAll()
{
    if (m_usSize)
        std::fill_n(m_pBase, m_usSize, T{});
    m_usSize = m_usESize = 0;
}

template<class T, class Alloc>
void NiTArray<T, Alloc>::Compact()
{
    if (m_usESize == m_usSize)
        return;
    unsigned next = 0;
    for (unsigned index = 0; index < m_usSize; ++index)
        if (m_pBase[index] != T{})
            m_pBase[next++] = m_pBase[index];
    SetSize(next);
}
