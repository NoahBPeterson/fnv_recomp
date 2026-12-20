#include "NiShaderFactory.h"
#include "NiFixedString.h"
#include "NiShaderConstantRelease.h"
#include "NiLayoutCheck.h"

FNV_NI_LAYOUT_CHECK(ShaderFactorySize, sizeof(NiShaderFactory), 0x24, 0x48);
FNV_NI_LAYOUT_CHECK(ShaderFactoryCreateSlot, offsetof(NiShaderFactory, m_pfnClassCreate), 0x18, 0x30);
FNV_NI_LAYOUT_CHECK(ShaderFactoryParserSlot, offsetof(NiShaderFactory, m_pfnRunParser), 0x1c, 0x38);

// @fnv 0x00aa0390
// Publication belongs to the derived factory's startup, not construction.
NiShaderFactory::NiShaderFactory()
    : m_kGlobalConstantMap(37), m_pfnClassCreate(nullptr), m_pfnRunParser(nullptr), m_pfnErrorCallback(nullptr)
{
}

// AA06C0 is the compiler's deleting destructor, using NiMemObject's sized delete.
// @fnv 0x00aa05a0
// pdb: NiShaderFactory::~NiShaderFactory | NiShaderFactory.obj | retail, upstream name already matches, high
// pdb locals: kIter, pkEntry, kName
NiShaderFactory::~NiShaderFactory()
{
    if (ms_pShaderFactory)
        ms_pShaderFactory->RemoveAllShaders();
    if (ms_pShaderFactory)
        ms_pShaderFactory->RemoveAllLibraries();

    auto& kMap = m_kGlobalConstantMap;
    void* pos = kMap.GetFirstPos();
    while (pos)
    {
        NiFixedString kName;
        NiGlobalConstantEntry* pkEntry = 0;
        kMap.GetNext(pos, kName, pkEntry);
        if (pkEntry)
            NiShaderFactory_ReleaseGlobalShaderConstant(&kName);
    }

    if (ms_pShaderFactory == this)
        ms_pShaderFactory = 0;
}

// NiShaderFactory base table 010A2164. PC slots 2-15 have the null,
// false or empty behavior below. D3D overrides *every* one of these.
// @fnv 0x00b57fc0
NiShader* NiShaderFactory::RetrieveShader(const char*, unsigned, bool) { return nullptr; }
NiShader* NiShaderFactory::FindShader(const char*, unsigned) { return nullptr; } // A8F410
bool NiShaderFactory::ReleaseShader(NiShader*) { return false; } // C9A420
bool NiShaderFactory::ReleaseShaderByName(const char*, unsigned) { return false; } // AA00C0
void NiShaderFactory::InsertShader(NiShader*, unsigned) {} // D070A0
void NiShaderFactory::RemoveShader(const char*, unsigned) {} // D070A0
void NiShaderFactory::RemoveAllShaders() {} // A29680
bool NiShaderFactory::IsDefaultShader(NiShader*) { return false; } // C9A420
void NiShaderFactory::InsertLibrary(NiShaderLibrary*) {} // A89AF0
// @fnv 0x00a38de0
NiShaderLibrary* NiShaderFactory::FindLibrary(const char*) { return nullptr; }
void NiShaderFactory::RemoveLibrary(const char*) {} // A89AF0
void NiShaderFactory::RemoveAllLibraries() {} // A29680
NiShaderLibrary* NiShaderFactory::GetFirstLibrary() { return nullptr; } // E7CD40
NiShaderLibrary* NiShaderFactory::GetNextLibrary() { return nullptr; } // E7CD40
