#include "NiD3DShader.h"
#include "NiD3DShaderDeclaration.h"
#include "NiD3DPass.h"
#include "NiD3DCurrentPass.h"
#include "NiD3DPixelShader.h"
#include "NiD3DVertexShader.h"
#include "NiLayoutCheck.h"

FNV_NI_LAYOUT_CHECK(NiD3DRenderStateOffset, offsetof(NiD3DShader, m_bUsesNiRenderState), 0x24, 0x40);

// @fnv 0x00b79d80
bool NiD3DShader::SetUsesNiRenderState(bool uses)
{
    m_bUsesNiRenderState = uses;
    return true;
}

// PC 0126F74C is borrowed during a pass and reset by NiD3DShader cleanup.
// Keep a single owner for the game and the standalone shader provider.
NiD3DPass* DAT_0126f74c = nullptr;

FNV_NI_LAYOUT_CHECK(NiD3DDeclarationOffset, offsetof(NiD3DShader, m_spShaderDecl), 0x28, 0x48);

// PC slots 47 and 48. Selection borrows the declaration without retaining it.
NiD3DShaderDeclaration* NiD3DShader::SelectVertexDeclaration()
{
    return m_spShaderDecl.m_pObject;
}

// @fnv 0x00e81420
void NiD3DShader::UseShaderDeclaration(NiD3DShaderDeclaration* next)
{
    NiD3DShaderDeclaration*& current = m_spShaderDecl.m_pObject;
    if (current == next)
        return;
    if (current)
        current->DecRefCount();
    current = next;
    if (current)
        current->IncRefCount();
}

// @fnv 0x00e81470
void NiD3DShader::UnloadShader()
{
    NiD3DPass* pass = DAT_0126f74c;
    if (pass)
    {
        if (NiD3DPixelShader* pixel = pass->m_spPixelShader.m_pObject)
            pixel->UnloadShader();
        if (NiD3DVertexShader* vertex = pass->m_spVertexShader.m_pObject)
            vertex->UnloadShader();
    }
    m_bInitialized = false;
}

// In 010EF39C all four interface queries are folded to EE8990 (false).
// Keep the declared names and the order; the D3D table overrides in pairs.
bool NiD3DShaderInterface::IsShaderAvailable() { return false; }
bool NiD3DShaderInterface::CanRenderGeometry() { return false; }
bool NiD3DShaderInterface::IsShaderSupported() { return false; }
bool NiD3DShaderInterface::IsShaderValid() { return false; }

FNV_NI_LAYOUT_CHECK(NiD3DBestImplementationOffset, offsetof(NiD3DShaderInterface, m_bIsBestImplementation), 0x20, 0x38);

// @fnv 0x00b79d90
bool NiD3DShaderInterface::IsShaderEnabled()
{
    return m_bIsBestImplementation;
}

// @fnv 0x00b79da0
void NiD3DShaderInterface::SetIsBest(bool best)
{
    m_bIsBestImplementation = best;
}

// PC 010EEDA4 slots 53/54 test the active vertex program; 55/56 test
// the pixel program. Both pairs require an active pass, unlike UnloadShader.
// @fnv 0x00e814f0
bool NiD3DShader::IsShaderAvailable()
{
    return DAT_0126f74c->m_spVertexShader.m_pObject != nullptr;
}

bool NiD3DShader::CanRenderGeometry()
{
    return DAT_0126f74c->m_spVertexShader.m_pObject != nullptr;
}

// @fnv 0x00e81500
bool NiD3DShader::IsShaderSupported()
{
    return DAT_0126f74c->m_spPixelShader.m_pObject != nullptr;
}

bool NiD3DShader::IsShaderValid()
{
    return DAT_0126f74c->m_spPixelShader.m_pObject != nullptr;
}
