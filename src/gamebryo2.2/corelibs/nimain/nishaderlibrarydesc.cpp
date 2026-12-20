#include "../../../../include/NiShaderLibraryDesc.h"
#include "../../../../include/NiLayoutCheck.h"

FNV_NI_LAYOUT_CHECK(LibraryDescSize, sizeof(NiShaderLibraryDesc), 0x48, 0x50);
FNV_NI_LAYOUT_CHECK(LibraryDescArray, offsetof(NiShaderLibraryDesc, m_ppShaders), 0x3c, 0x40);
FNV_NI_LAYOUT_CHECK(LibraryDescCount, offsetof(NiShaderLibraryDesc, m_usShaderCount), 0x44, 0x4c);

// @fnv 0x00a9ffe0
void* NiShaderLibraryDesc::GetShaderDesc(unsigned index) const
{
    return m_ppShaders[index];
}

// @fnv 0x00a9ffd0
unsigned NiShaderLibraryDesc::GetShaderCount() const
{
    return m_usShaderCount;
}
