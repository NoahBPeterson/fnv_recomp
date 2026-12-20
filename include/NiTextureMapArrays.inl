#pragma once

#include "NiTexturingProperty.h"
#include "NiResizePointerArray.h"
#include "MemoryManager.h"

extern MemoryManager g_memoryManager;

// The pointer buffer uses NiMalloc/NiFree. The optional shader array
// object itself uses ordinary game new/delete (401000/401030).
template <class T, class TAlloc> inline void* NiTArray<T, TAlloc>::operator new(size_t size)
{
    return g_memoryManager.Allocate(size);
}
template <class T, class TAlloc> inline void NiTArray<T, TAlloc>::SetAt(unsigned int i, const T& value)
{
    if (i >= m_usSize)
    {
        m_usSize = (unsigned short)(i + 1);
        if (value)
            ++m_usESize;
    }
    else if (value)
    {
        if (!m_pBase[i])
            ++m_usESize;
    }
    else if (m_pBase[i])
        --m_usESize;
    m_pBase[i] = value;
}
template <class T, class TAlloc> inline unsigned int NiTArray<T, TAlloc>::SetAtGrow(unsigned int i, const T& value)
{
    if (i >= m_usMaxSize)
        SetSize(i + m_usGrowBy);
    SetAt(i, value);
    return i;
}
template <class T, class TAlloc> inline T& NiTArray<T, TAlloc>::GetAt(unsigned int i)
{
    return m_pBase[i];
}

using TextureMapSlots = NiTArray<NiTexturingProperty::Map*, NiTMallocInterface<NiTexturingProperty::Map*>>;
// SetBaseMap lives in a separate /Od translation unit (533F40 -> 877A30).
template NiTexturingProperty::Map*& TextureMapSlots::GetAt(unsigned int);
using ShaderMapSlots = NiTArray<NiTexturingProperty::ShaderMap*, NiTMallocInterface<NiTexturingProperty::ShaderMap*>>;

template <> TextureMapSlots::~NiTArray()
{
    _NiFree_00aa10f0(m_pBase);
}

template <> ShaderMapSlots::~NiTArray()
{
    _NiFree_00aa10f0(m_pBase);
}

template <> void TextureMapSlots::SetSize(unsigned capacity)
{
    NiResizePointerArray(*this, capacity);
}

template <> void ShaderMapSlots::SetSize(unsigned capacity)
{
    NiResizePointerArray(*this, capacity);
}

template <> inline NiTArray<NiTexturingProperty::Map*, NiTMallocInterface<NiTexturingProperty::Map*> >::NiTArray(
    unsigned int maxSize, unsigned int growBy)
{
    m_usMaxSize = (unsigned short)maxSize;
    m_usGrowBy = (unsigned short)growBy;
    m_usSize = 0;
    m_usESize = 0;
    if (m_usMaxSize > 0)
        m_pBase = (NiTexturingProperty::Map**)_NiMalloc_00aa1070(sizeof(NiTexturingProperty::Map*) * m_usMaxSize);
    else
        m_pBase = 0;
}
template <> inline NiTPrimitiveArray<NiTexturingProperty::Map*>::NiTPrimitiveArray(unsigned int size, unsigned int grow) FNV64_NITPRIMITIVEARRAY_CTOR_SPEC
    : NiTArray<NiTexturingProperty::Map*, NiTMallocInterface<NiTexturingProperty::Map*> >(size, grow)
{}

template <> inline NiTArray<NiTexturingProperty::ShaderMap*, NiTMallocInterface<NiTexturingProperty::ShaderMap*> >::NiTArray(
    unsigned int maxSize, unsigned int growBy)
{
    m_usMaxSize = (unsigned short)maxSize;
    m_usGrowBy = (unsigned short)growBy;
    m_usSize = 0;
    m_usESize = 0;
    if (m_usMaxSize > 0)
    {
        unsigned int uiBytes = m_usMaxSize;
        m_pBase = (NiTexturingProperty::ShaderMap**)_NiMalloc_00aa1070(sizeof(void*) * uiBytes);
    }
    else
        m_pBase = 0;
}

// @fnv 0x00a6a990
template <> NiTPrimitiveArray<NiTexturingProperty::ShaderMap*>::NiTPrimitiveArray(unsigned int uiMaxSize, unsigned int uiGrowBy) FNV64_NITPRIMITIVEARRAY_CTOR_SPEC
    : NiTArray<NiTexturingProperty::ShaderMap*, NiTMallocInterface<NiTexturingProperty::ShaderMap*> >(uiMaxSize, uiGrowBy)
{}
