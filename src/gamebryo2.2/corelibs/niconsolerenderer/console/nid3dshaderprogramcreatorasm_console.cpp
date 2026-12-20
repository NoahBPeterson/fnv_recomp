
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "../../../../../include/NiD3DXShader.h"
#include "../../../../../include/NiD3DShaderProgramCreator.h"

bool NiD3DShaderProgramFactory_ResolveShaderFileName(const char* pcOriginalName, char* pcTrueName, unsigned int uiStringLen);
#include "../../../../../include/NiShaderError.h"
#include "fnv_native_allocator.h"
#include <cstring>

struct ShaderLoader
{
    void* m_vtbl;
    unsigned int m_uiValue1;

    bool AssembleShaderFile(const char* pcFileName, void** pvCode, unsigned int* uiCodeSize, int* pvConstantData, int* uiConstantSize,
                            int bRecoverable);
};

// Resolves the shader path, assembles it with D3DXAssembleShaderFromFileA, copies the bytecode into a NiMalloc buffer, and logs errors on failure.
// @fnv 0x00e97ea0
// pdb: NiD3DShaderProgramCreatorAsm::LoadShaderCodeFromFile | NiD3DShaderProgramCreatorAsm_Xenon.obj | retail, string-set bridge, high
// pdb params: pcFileName, pvCode, uiCodeSize, pvConstantData, uiConstantSize, bRecoverable
// pdb locals: uiFlags, pkErrors, acShaderPath, eResult, pkCode, pcErr, pvBuff, uiLen
bool ShaderLoader::AssembleShaderFile(const char* pcFileName, void** pvCode, unsigned int* uiCodeSize,
                                      int* pvConstantData, int* uiConstantSize, int bRecoverable)
{
    *pvCode = 0;
    *uiCodeSize = 0;
    *pvConstantData = 0;
    *uiConstantSize = 0;

    if (pcFileName && *pcFileName)
    {
        ID3DXBuffer* pkErrors = nullptr;
        ID3DXBuffer* pkShader = nullptr;
        char acPath[260];
        if (!NiD3DShaderProgramFactory_ResolveShaderFileName(pcFileName, acPath, 260))
        {
            NiShaderFactory_ReportError(1, bRecoverable, "Failed to find shader program file %s\n", pcFileName);
            return false;
        }

        unsigned int uiAssembleFlags = (m_uiValue1 | NiD3DShaderProgramCreator::ms_uiShaderCreationFlags) & 3;
        if (NiD3DX::AssembleShaderFromFileA(acPath, 0, 0, uiAssembleFlags, &pkShader, &pkErrors) < 0)
        {
            char* pcErrorText = 0;
            if (pkErrors)
            {
                char* pcErrorMsg = (char*)pkErrors->GetBufferPointer();
                if (pcErrorMsg)
                {
                    unsigned int uiErrorLen = pkErrors->GetBufferSize();
                    pcErrorText = (char*)_NiMalloc_00aa1070(uiErrorLen);
                    ::strcpy_s(pcErrorText, uiErrorLen, pcErrorMsg);
                    NiShaderFactory_ReportError(1, bRecoverable, "Failed to assemble shader %s\nError: %s\n", pcFileName, pcErrorText);
                }
                pkErrors->Release();
            }
            else
            {
                NiShaderFactory_ReportError(1, bRecoverable, "Failed to assemble shader %s\nError: NONE REPORTED\n", pcFileName);
            }
            _NiFree_00aa10f0(pcErrorText);
            if (pkShader)
                pkShader->Release();
            return false;
        }

        *uiCodeSize = pkShader->GetBufferSize();
        *pvCode = _NiMalloc_00aa1070(*uiCodeSize);
        std::memcpy(*pvCode, pkShader->GetBufferPointer(), *uiCodeSize);
        pkShader->Release();
        if (pkErrors)
            pkErrors->Release();
        return true;
    }

    NiShaderFactory_ReportError(1, 0, "Invalid shader file name\n");
    return false;
}


struct FUN_00e98080_shell
{
    void* vtable;
    unsigned int flags;

    bool NiD3DShaderProgramCreatorAsm_LoadShaderCodeFromBuffer(const char*, unsigned int, void**, unsigned int*, void**, unsigned int*, int);
};

// Assembles source, logs failures, and copies successful output into a newly allocated buffer returned through data.
// @fnv 0x00e98080
// src: COMMUNITY 0x00e98080
// pdb: NiD3DShaderProgramCreatorAsm::LoadShaderCodeFromBuffer | NiD3DShaderProgramCreatorAsm_Xenon.obj | retail, string-set bridge, high
// pdb params: pvBuffer, uiBufferSize, pvCode, uiCodeSize, pvConstantData, uiConstantSize, bRecoverable
// pdb locals: uiFlags, pkErrors, eResult, pkCode, pcErr, pvBuff, uiLen
bool FUN_00e98080_shell::NiD3DShaderProgramCreatorAsm_LoadShaderCodeFromBuffer(const char* pvBuffer, unsigned int uiBufferSize, void** pvCode,
                                      unsigned int* uiCodeSize, void** pvConstantData, unsigned int* uiConstantSize,
                                      int bRecoverable)
{
    *pvCode = 0;
    *uiCodeSize = 0;
    *pvConstantData = 0;
    *uiConstantSize = 0;

    if (!pvBuffer || !uiBufferSize)
        goto invalid;

    {
        unsigned int options = (flags | NiD3DShaderProgramCreator::ms_uiShaderCreationFlags) & 3;
        ID3DXBuffer* code = nullptr;
        ID3DXBuffer* error = nullptr;
        long status = NiD3DX::AssembleShader(pvBuffer, uiBufferSize, nullptr, nullptr, options, &code, &error);
        if (status < 0)
        {
            char* pszError = 0;
            if (error)
            {
                char* text = (char*)error->GetBufferPointer();
                if (text)
                {
                    unsigned int n = error->GetBufferSize();
                    pszError = (char*)_NiMalloc_00aa1070(n);
                    ::strcpy_s(pszError, n, text);
                    NiShaderFactory_ReportError(1, bRecoverable, "Failed to assemble shader from memory\nError: %s\n", pszError);
                }
                error->Release();
            }
            else
            {
                NiShaderFactory_ReportError(1, bRecoverable, "Failed to assemble shader from memory\nError: NONE REPORTED\n");
            }
            _NiFree_00aa10f0(pszError);
            if (code)
                code->Release();
            return false;
        }

        *uiCodeSize = code->GetBufferSize();
        *pvCode = _NiMalloc_00aa1070(*uiCodeSize);
        std::memcpy(*pvCode, code->GetBufferPointer(), *uiCodeSize);
        code->Release();
        if (error)
            error->Release();
        return true;
    }

invalid:
    NiShaderFactory_ReportError(1, bRecoverable, "Invalid shader buffer\n");
    return false;
}
