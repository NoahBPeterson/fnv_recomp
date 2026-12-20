// Gamebryo geometry groups and device ownership.

#include "../../../../include/NiGeometryBufferData.h"
#include "../../../../include/NiGeometryGroup.h"
#include "nigeometrygroup_decls.h"
// Initializes the NiGeometryGroup vtable pointer, sets m_uiRefCount to 0, and clears the second member.
// @fnv 0x00e986f0
NiGeometryGroup::NiGeometryGroup()
{
    DAT_00fdf0e4((volatile long*)&m_uiRefCount, 0);
    m_pkD3DDevice = 0;
}

// @fnv 0x00e98750
// pdb: NiGeometryGroup::RemoveObject | NiGeometryGroup.obj | retail, upstream name already matches, high
// pdb params: pkBuffData
// pdb locals: uiStreamCount, i
void NiGeometryGroup::RemoveObject(NiGeometryBufferData* pkBuffData)
{
    InterlockedDecrement((volatile long*)&m_uiRefCount);
    unsigned int count = pkBuffData->m_uiRegisterStreamCount;
    pkBuffData->m_pkOwnerGroup = 0;
    for (unsigned int i = 0; i < count; ++i)
        ReleaseChip(pkBuffData, i);
    pkBuffData->ReleaseBuffers();
}

extern "C" __declspec(dllimport) long __stdcall InterlockedIncrement(long volatile*);

// @fnv 0x00e98730
// src: COMMUNITY 0x00e98730
// pdb: NiGeometryGroup::AddObject | NiGeometryGroup.obj | debug, upstream name already matches, high
// pdb params: pkBuffData
void NiGeometryGroup::AddObject(NiGeometryBufferData* pkBuffData)
{
    InterlockedIncrement(reinterpret_cast<volatile long*>(&m_uiRefCount));
    pkBuffData->m_pkOwnerGroup = this;
}

struct FakeDevice
{
    virtual void F0();
    virtual void F1();
    virtual unsigned long __stdcall Release();
};

// Releases the attached D3D device, if present.
// @fnv 0x00e98710
// pdb: NiGeometryGroup::~NiGeometryGroup | NiGeometryGroup.obj | debug, upstream name already matches, high
NiGeometryGroup::~NiGeometryGroup()
{
    void* device = m_pkD3DDevice;
    if (device != 0)
        ((FakeDevice*)device)->Release();
}

// The game's deleting destructor uses NiMemObject's sized deallocation.
// @fnv 0x00e98790
// pdb: NiGeometryGroup::`scalar deleting destructor' | NiGeometryGroup.obj | debug, object-file run extension, low
void* __fastcall DeleteNiGeometryGroup(NiGeometryGroup* group, int, unsigned int flags)
{
    group->NiGeometryGroup::~NiGeometryGroup();
    if (flags & 1)
        NiMemObject::operator delete(group, sizeof(NiGeometryGroup));
    return group;
}
