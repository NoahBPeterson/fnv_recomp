#include "../../../../include/NiStream.h"
#include "../../../../include/NiShapeData.inl"

// @fnv 0x00a7b700
// src: COMMUNITY 0x00a7b700
void __fastcall NiTriShapeData_SetData(NiTriShapeData* self, int, unsigned short ausValue, unsigned short* apusBuffer)
{
    self->m_usTriangles = ausValue;
    self->m_uiTriListLength = ausValue * 3;
    self->m_pusTriList = apusBuffer;
}

namespace fnv_00ba3d30 {
extern "C" char DAT_010b7fe4;

void __cdecl _NiFree_00aa10f0(void*);

extern "C" MemoryManager DAT_011f6238;

class HolderA
{
  public:
    void* m_pData;
    unsigned short m_usUnknown08;
    unsigned short m_usUnknown0A;
    unsigned short m_usUnknown0C;
    unsigned short m_usUnknown0E;

    virtual ~HolderA();
};

HolderA::~HolderA()
{
    void* memory = m_pData;
    _NiFree_00aa10f0(memory);
}

class HolderB
{
  public:
    void* m_pData;
    unsigned short m_usUnknown08;
    unsigned short m_usUnknown0A;
    unsigned short m_usUnknown0C;
    unsigned short m_usUnknown0E;

    virtual ~HolderB();
};

HolderB::~HolderB()
{
    void* memory = m_pData;
    _NiFree_00aa10f0(memory);
}

class HolderC
{
  public:
    void* m_pData;
    unsigned short m_usUnknown08;
    unsigned short m_usUnknown0A;
    unsigned short m_usUnknown0C;
    unsigned short m_usUnknown0E;

    virtual ~HolderC();
};

HolderC::~HolderC()
{
    void* memory = m_pData;
    _NiFree_00aa10f0(memory);
}

class HolderArray
{
  public:
    void* m_pData;
    unsigned short m_usUnknown08;
    unsigned short m_usElementCount;
    unsigned short m_usUnknown0C;
    unsigned short m_usUnknown0E;

    void __thiscall FUN_00ba3aa0(unsigned int index, void*& value);

    virtual ~HolderArray();
};

HolderArray::~HolderArray()
{
    void* memory = m_pData;
    _NiFree_00aa10f0(memory);
}

extern int DAT_010b9d24;
struct PlainHolder
{
    void* vtable;
    void* m_pData;
    unsigned short capacity, count, used, growth;
    void Release()
    {
        void* memory = m_pData;
        vtable = &DAT_010b9d24;
        _NiFree_00aa10f0(memory);
    }
};

class FUN_00ba3d30
{
  public:
    unsigned int unknown04;
    HolderA m_holder08;
    HolderB m_holder18;
    HolderC m_holder28;
    HolderArray m_holder38;
    PlainHolder m_holder48;

    virtual ~FUN_00ba3d30();
};

// Frees each non-null element of m_holder38 via DAT_011f6238, clears it, then releases m_holder48.
// @fnv 0x00ba3d30
// pdb: ImageSpaceEffect::~ImageSpaceEffect | ImageSpaceEffect.obj | retail, call graph, low
// pdb locals: i
FUN_00ba3d30::~FUN_00ba3d30()
{

    for (unsigned int index = 0; index < m_holder38.m_usElementCount; ++index)
    {
        if (((void**)m_holder38.m_pData)[index])
        {
            void* element = ((void**)m_holder38.m_pData)[index];
            DAT_011f6238.Deallocate(element);
            void* cleared = 0;
            m_holder38.FUN_00ba3aa0(index, cleared);
        }
    }
    m_holder48.Release();
}
}  // namespace fnv_00ba3d30

#include "NiTriangleList.inl"
