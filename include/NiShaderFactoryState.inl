#include "NiShaderFactory.h"
#include "NiLayoutCheck.h"

FNV_NI_LAYOUT_CHECK(ShaderFactoryMapSlot, offsetof(NiShaderFactory, m_kGlobalConstantMap), 0x08, 0x10);
FNV_NI_LAYOUT_CHECK(ShaderFactoryReportSlot, offsetof(NiShaderFactory, m_pfnErrorCallback), 0x20, 0x40);

// PC 011F6044. The D3D-specific factory pointer at 0126FA0C is separate.
NiShaderFactory* NiShaderFactory::ms_pShaderFactory = nullptr;

// @fnv 0x00a9fff0
NiShaderFactory* __cdecl NiShaderFactory::GetInstance()
{
    return ms_pShaderFactory;
}
