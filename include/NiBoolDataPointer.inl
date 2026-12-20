#pragma once

#include "NiBoolData.h"
#include "NiPointer.h"
#include "NiRefObject_inline.h"

// PC A53280, A53600, A53300 and A53480: a single pointer, no allocator.
// A53600 releases the previous data before storing and retaining its replacement.
inline NiPointer<NiBoolData>::NiPointer() : m_pObject(nullptr) {}

inline NiPointer<NiBoolData>::NiPointer(NiBoolData* data) : m_pObject(data)
{
    if (data)
        data->IncRefCount();
}

inline NiPointer<NiBoolData>::~NiPointer()
{
    if (m_pObject)
        m_pObject->DecRefCount();
}

inline NiPointer<NiBoolData>::operator NiBoolData*() const { return m_pObject; }
inline NiBoolData* NiPointer<NiBoolData>::operator->() const { return m_pObject; }

inline NiPointer<NiBoolData>& NiPointer<NiBoolData>::operator=(NiBoolData* data)
{
    if (m_pObject != data)
    {
        if (m_pObject)
            m_pObject->DecRefCount();
        m_pObject = data;
        if (m_pObject)
            m_pObject->IncRefCount();
    }
    return *this;
}

inline NiPointer<NiBoolData>& NiPointer<NiBoolData>::operator=(const NiPointer& other)
{
    return operator=(other.m_pObject);
}
