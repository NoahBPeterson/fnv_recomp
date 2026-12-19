#pragma once

#include "NiMemObject.h"

// A packed caller must not change the layout of this shared polymorphic base.
#if defined(_M_X64)
#pragma pack(push, 8)
#endif

// RTTI (.?AVNiRefObject@@): base NiMemObject, which supplies operator new (0x00aa13e0) and the sized delete (0x00aa1460).
// pdb: class NiRefObject, size 0x8, bases: NiMemObject, 1 members
class NiRefObject : public NiMemObject
{
  public:
    unsigned int m_uiRefCount;

    NiRefObject();
    virtual ~NiRefObject();
    virtual void DeleteThis();

    void IncRefCount();
    void DecRefCount();
    void AcquireReference();
    void DecRef();
    unsigned int GetRefCount() const
    {
        return m_uiRefCount;
    }
    void IncrementReferenceCount();
    void DecrementReferenceCount();

    static unsigned int ms_lObjectCount;
};
#if defined(_M_X64)
#pragma pack(pop)
#endif
