// gamebryo2.2/corelibs/nimain/nishaderfactory.cpp: shader factory and global constants

#include "layout_support.h"
#include "../../../../include/NiFixedString.h"
#include "../../../../include/NiShaderConstantRelease.h"
#include "../../../../include/NiShaderFactory.h"
#include "../../../../include/NiD3DShaderProgram.h"
#include "../../../../include/NiGPUProgram.h"
#include "../../../../include/NiFile.h"

#include "../../../../include/NiShaderFactoryState.inl"
#include "../../../../include/NiGlobalConstantMap.inl"

extern char const* const g_0126f9ac_arg1;
// @fnv 0x00e89830
const NiRTTI* NiD3DShaderProgram::GetRTTI() const
{
    return (const NiRTTI*)&g_0126f9ac_arg1;
}

int __cdecl NiBinaryStream_DoByteSwap(void*, unsigned int, void*, void*);
// @fnv 0x00aa19e0
// src: GAMEBRYO_LIB 0x00aa19e0
// pdb: NiFile::ReadAndSwap | NiFile.obj | retail, upstream name already matches, high
// pdb params: pkThis, pvBuffer, uiBytes, puiComponentSizes, uiNumComponents
// pdb locals: uiBytesRead
unsigned int __cdecl NiFile_ReadAndSwap(NiFile* pkThis, void* pvBuffer, unsigned int uiBytes, void* puiComponentSizes, void* uiNumComponents)
{
    if (uiBytes <= 0)
        return 0;
    unsigned int r = pkThis->FileRead(pvBuffer, uiBytes);
    NiBinaryStream_DoByteSwap(pvBuffer, uiBytes, puiComponentSizes, uiNumComponents);
    return r;
}

#include "../../../../include/NiGlobalConstantEntry.inl"
#include "../../../../include/NiShaderFactoryBase.inl"

struct SpawnedArgBase : public NiRefObject
{
    int m_iArg08;
    SpawnedArgBase(int a2) throw()
    {
        m_iArg08 = a2;
    }
};

struct FUN_00e897d0 : public SpawnedArgBase
{
    virtual ~FUN_00e897d0() throw();
    virtual void DeleteThis();
    int m_unk0C;
    int m_unk10;
    int m_unk14;
    int m_unk18;
    int m_unk1C;
    int m_unk20;
    int m_unk24;
    int m_unk28;
    FUN_00e897d0(int pkRenderer, int eType) throw();
    void Init(int pkD3DRenderer);
};

// Constructs the object from a base argument and a1, zeroes eight fields, then calls Init(a1).
// @fnv 0x00e897d0
// pdb: NiD3DShaderProgram::NiD3DShaderProgram | NiD3DShaderProgram.obj | retail, call graph, high
// pdb params: pkRenderer, eType
FUN_00e897d0::FUN_00e897d0(int pkRenderer, int eType) throw() : SpawnedArgBase(eType)
{
    m_unk0C = 0;
    m_unk10 = 0;
    m_unk14 = 0;
    m_unk18 = 0;
    m_unk1C = 0;
    m_unk20 = 0;
    m_unk24 = 0;
    m_unk28 = 0;
    Init(pkRenderer);
}
