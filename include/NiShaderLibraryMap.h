#pragma once
#include "NiShaderLibrary.h"
#include "NiPointer.h"
#include "NiTStringPointerMap.h"

using ShaderLibraryRef = NiPointer<NiShaderLibrary>;
using ShaderLibraryMapBase = NiTMapBase<NiTPointerAllocator<unsigned>, const char*, ShaderLibraryRef>;
using ShaderLibraryPointerMap = NiTPointerMap<const char*, ShaderLibraryRef>;
using ShaderLibraryStringTemplateMap = NiTStringTemplateMap<ShaderLibraryPointerMap, ShaderLibraryRef>;
using ShaderLibraryStringMap = NiTStringPointerMap<ShaderLibraryRef>;

template<> inline ShaderLibraryRef::NiPointer() : m_pObject(nullptr) {}
template<> inline ShaderLibraryRef::NiPointer(NiShaderLibrary* object) : m_pObject(object)
{
    if (m_pObject)
        m_pObject->IncRefCount();
}
template<> inline ShaderLibraryRef::~NiPointer()
{
    if (m_pObject)
        m_pObject->DecRefCount();
}
template<> inline ShaderLibraryRef::NiPointer(const ShaderLibraryRef& other) : NiPointer(other.m_pObject) {}

template<> inline ShaderLibraryRef& ShaderLibraryRef::operator=(const ShaderLibraryRef& other)
{
    if (m_pObject != other.m_pObject)
    {
        if (m_pObject)
            m_pObject->DecRefCount();
        m_pObject = other.m_pObject;
        if (m_pObject)
            m_pObject->IncRefCount();
    }
    return *this;
}

template<> bool ShaderLibraryMapBase::GetAt(const char*, ShaderLibraryRef&) const;
template<> void ShaderLibraryMapBase::SetAt(const char*, ShaderLibraryRef);
template<> bool ShaderLibraryMapBase::RemoveAt(const char*);
template<> void ShaderLibraryMapBase::RemoveAll();
template<> void ShaderLibraryMapBase::GetNext(void*&, const char*&, ShaderLibraryRef&) const;
