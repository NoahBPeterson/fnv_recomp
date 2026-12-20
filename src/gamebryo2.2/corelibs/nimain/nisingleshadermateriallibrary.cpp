
// src/gamebryo2.2/corelibs/nimain/nisingleshadermateriallibrary.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nimain/nisingleshadermateriallibrary.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../../../include/NiFixedString.h"
#include "../../../../include/NiMaterialLibrary.h"
#include "../../../../include/NiShaderFactory.h"
#include "../../../../include/NiShaderLibrary.h"
#include "../../../../include/NiShaderLibraryDesc.h"
#include "../../../../include/NiSingleShaderMaterial.h"
#include "../../../../include/NiLayoutCheck.h"
#include "../../../../include/NiSingleShaderMaterialLibrary.h"

// @fnv 0x00a8fd60
NiMaterial* NiSingleShaderMaterialLibrary::vf02(const NiFixedString* kName)
{
    return FindOrCreateShaderEntry(kName->m_kHandle, true);
}

extern NiMaterial* DAT_011f5e40;

// @fnv 0x00a8fcc0
// src: XBOX_PDB 0x00a8fcc0
// pdb: NiSingleShaderMaterialLibrary::_SDMShutdown | NiSingleShaderMaterialLibrary.obj | retail, upstream name already matches, high
void __cdecl NiSingleShaderMaterialLibrary__SDMShutdown()
{
    NiMaterial* material = DAT_011f5e40;
    if (material)
        ((void(__thiscall*)(NiMaterial*, int))(*reinterpret_cast<void***>(material))[0])(material, 1);
    DAT_011f5e40 = 0;
}

FNV_NI_LAYOUT_CHECK(LastLibraryOffset, offsetof(NiSingleShaderMaterialLibrary, m_pkLastLibrary), 0x0c, 0x18);
FNV_NI_LAYOUT_CHECK(LastDescOffset, offsetof(NiSingleShaderMaterialLibrary, m_uiLastDesc), 0x10, 0x20);

// Walks the shader factory's library list, summing the material count reported by each library's descriptor, and returns the total.
// @fnv 0x00a8fc70
// pdb: NiSingleShaderMaterialLibrary::GetMaterialCount | NiSingleShaderMaterialLibrary.obj | retail, object-file run extension, low
// pdb locals: pkLib, pkFactory, uiMaterialCount, pkDesc
unsigned int NiSingleShaderMaterialLibrary::vf04()
{
    NiShaderLibrary* pkLib;
    NiShaderFactory* pkFactory;
    unsigned int uiTotalMaterials;
    uiTotalMaterials = 0;
    pkFactory = NiShaderFactory::GetInstance();
    if (!pkFactory)
        return uiTotalMaterials;
    pkLib = pkFactory->GetFirstLibrary();
    while (pkLib)
    {
        NiShaderLibraryDesc* pkDesc = pkLib->GetLibraryDesc();
        if (pkDesc)
            uiTotalMaterials += pkDesc->GetShaderCount();
        pkLib = pkFactory->GetNextLibrary();
    }
    return uiTotalMaterials;
}

// Registers the class name string as the library name, then zeroes _c and _d.
// @fnv 0x00a8fce0
// pdb: NiSingleShaderMaterialLibrary::NiSingleShaderMaterialLibrary | NiSingleShaderMaterialLibrary.obj | retail, string-set bridge, high
NiSingleShaderMaterialLibrary::NiSingleShaderMaterialLibrary()
    : NiMaterialLibrary(NiFixedString("NiSingleShaderMaterialLibrary")), m_pkLastLibrary(0), m_uiLastDesc(0)
{
}

extern int DAT_0109f7b4;
void __cdecl _delete(void*, unsigned int);
// Sets the vfptr to DAT_0109f7b4, clears _c and _d, calls the NiMaterialLibrary destructor, and deletes this with size 0x14 when flag bit 0 is set.
// @fnv 0x00a8fd30
// pdb: NiSingleShaderMaterialLibrary::~NiSingleShaderMaterialLibrary | NiSingleShaderMaterialLibrary.obj | debug, object-file run extension, low
void* NiSingleShaderMaterialLibrary::Destroy(unsigned int auiFlags)
{
    *(void**)this = (void*)&DAT_0109f7b4;
    m_pkLastLibrary = 0;
    m_uiLastDesc = 0;
    NiMaterialLibrary::~NiMaterialLibrary();
    if (auiFlags & 1)
        _delete(this, 0x14);
    return this;
}

// @fnv 0x00a8fac0
// pdb: NiSingleShaderMaterialLibrary::GetFirstMaterialDesc | NiSingleShaderMaterialLibrary.obj | retail, object-file run extension, low
// pdb locals: pkFactory, pkDesc
void* NiSingleShaderMaterialLibrary::vf05()
{
    NiShaderFactory* pkFactory = NiShaderFactory::GetInstance();
    NiShaderLibrary* library = pkFactory->GetFirstLibrary();
    m_pkLastLibrary = library;
    m_uiLastDesc = 0;
    if (library)
    {
        NiShaderLibraryDesc* desc = library->GetLibraryDesc();
        while (!desc->GetShaderCount())
        {
            m_pkLastLibrary = pkFactory->GetNextLibrary();
            m_uiLastDesc = 0;
            desc = m_pkLastLibrary->GetLibraryDesc();
        }
        if (desc)
        {
            if (desc->GetShaderCount())
                return desc->GetShaderDesc(m_uiLastDesc);
        }
    }
    return 0;
}

// Stand-in for NameProvider (not declared in this unit)
struct NameProvider
{
    virtual void w0();
    virtual void w1();
    virtual const char* GetName();
};

// @fnv 0x00a8fbf0
// pdb: NiSingleShaderMaterialLibrary::GetMaterialName | NiSingleShaderMaterialLibrary.obj | retail, object-file run extension, low
// pdb params: uiMaterial
// pdb locals: uiCurrentIdx, pkLib, pkFactory, pkDesc, pkShaderDesc
const char* NiSingleShaderMaterialLibrary::GetShaderNameByIndex(unsigned int uiShaderIndex)
{
    unsigned int uiBaseIndex;
    NiShaderLibrary* pkLib;
    NiShaderFactory* pkFactory;
    NiShaderLibraryDesc* pkDesc;
    NameProvider* pkShaderDesc;

    uiBaseIndex = 0;
    pkFactory = NiShaderFactory::GetInstance();
    pkLib = pkFactory->GetFirstLibrary();
    if (pkLib)
    {
        do
        {
            pkDesc = pkLib->GetLibraryDesc();
            if (pkDesc)
            {
                if (pkDesc->GetShaderCount() + uiBaseIndex > uiShaderIndex)
                {
                    pkShaderDesc =
                        (NameProvider*)pkDesc->GetShaderDesc(uiShaderIndex - uiBaseIndex);
                    return pkShaderDesc->GetName();
                }
                uiBaseIndex += pkDesc->GetShaderCount();
            }
            pkLib = pkFactory->GetNextLibrary();
        } while (pkLib);
    }
    return 0;
}

// @fnv 0x00a8fb50
// pdb: NiSingleShaderMaterialLibrary::GetNextMaterialDesc | NiSingleShaderMaterialLibrary.obj | retail, object-file run extension, low
// pdb locals: pkLib, pkFactory, pkDesc
void* NiSingleShaderMaterialLibrary::vf06()
{
    NiShaderFactory* factory = NiShaderFactory::GetInstance();
    NiShaderLibrary* lib = factory->GetFirstLibrary();
    if (lib != m_pkLastLibrary)
    {
        do
        {
            lib = factory->GetNextLibrary();
        } while (lib != m_pkLastLibrary);
    }
    m_uiLastDesc++;
    if (lib == 0)
    {
        goto L_008b;
    }
    NiShaderLibraryDesc* desc;
L_0035:
    desc = lib->GetLibraryDesc();
    if (desc != 0)
    {
        if (desc->GetShaderCount() > m_uiLastDesc)
        {
            goto L_0067;
        }
    }
    lib = factory->GetNextLibrary();
    m_pkLastLibrary = lib;
    m_uiLastDesc = 0;
    if (lib != 0)
    {
        goto L_0035;
    }
L_0067:
    if (m_pkLastLibrary == 0)
    {
        goto L_008b;
    }
    if (desc == 0)
    {
        goto L_008b;
    }
    {
        unsigned int idx = m_uiLastDesc;
        if (desc->GetShaderCount() > idx)
        {
            return desc->GetShaderDesc(idx);
        }
    }
L_008b:
    return 0;
}
