#include "NiRefObject.h"

unsigned int NiRefObject::ms_lObjectCount;
NiRefObject::NiRefObject() : m_uiRefCount(0)
{
    _InterlockedIncrement(reinterpret_cast<volatile long*>(&ms_lObjectCount));
}
NiRefObject::~NiRefObject()
{
    _InterlockedDecrement(reinterpret_cast<volatile long*>(&ms_lObjectCount));
}
void NiRefObject::IncRefCount()
{
    _InterlockedIncrement(reinterpret_cast<volatile long*>(&m_uiRefCount));
}
void NiRefObject::DecRefCount()
{
    if (_InterlockedDecrement(reinterpret_cast<volatile long*>(&m_uiRefCount)) == 0)
        DeleteThis();
}
// @fnv 0x00cfcc20
void NiRefObject::DeleteThis() { delete this; }
