#include <windows.h>
#include <d3d9.h>
#include "../../../../../include/NiD3DShaderProgramCreator.h"
#include "../../../../../include/NiShaderError.h"

unsigned NiD3DShaderProgramCreator::ms_uiShaderCreationFlags = 0;

// @fnv 0x00e98890
// The PC entry takes six arguments and uses only the bytecode. In
// particular it leaves the caller's vertex declaration unchanged.
IDirect3DVertexShader9* __stdcall NiD3DShaderProgramCreator::CreateVertexHandle(
    const void* code, void*, unsigned, void*, void*, unsigned)
{
    IDirect3DVertexShader9* shader;
    HRESULT result = ms_pkD3DDevice->CreateVertexShader(static_cast<const DWORD*>(code), &shader);
    if (FAILED(result))
    {
        NiShaderFactory_ReportError(1, 0, "Failed to create vertex shader\nError 0x%08x\n", result);
        return nullptr;
    }
    return shader;
}

// @fnv 0x00e988d0
IDirect3DPixelShader9* __stdcall NiD3DShaderProgramCreator::CreatePixelHandle(const void* code)
{
    IDirect3DPixelShader9* shader;
    HRESULT result = ms_pkD3DDevice->CreatePixelShader(static_cast<const DWORD*>(code), &shader);
    if (FAILED(result))
    {
        NiShaderFactory_ReportError(1, 0, "Failed to create pixel shader\nError 0x%08x\n", result);
        return nullptr;
    }
    return shader;
}
