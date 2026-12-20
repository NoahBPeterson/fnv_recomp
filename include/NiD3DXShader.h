#pragma once

#include "_D3DXMACRO.h"

struct IDirect3DDevice9;
struct _GUID;

// COM prefix used by the shader loaders. The constant table derives from
// ID3DXBuffer; the loaders retain and release it but do not edit constants.
struct ID3DXBuffer
{
    virtual long __stdcall QueryInterface(const _GUID&, void**) = 0;
    virtual unsigned long __stdcall AddRef() = 0;
    virtual unsigned long __stdcall Release() = 0;
    virtual void* __stdcall GetBufferPointer() = 0;
    virtual unsigned long __stdcall GetBufferSize() = 0;
};

struct ID3DXConstantTable : public ID3DXBuffer {};

// D3DX include handlers are not IUnknown objects: just Open and Close.
struct ID3DXInclude
{
    virtual long __stdcall Open(int type, const char* file, const void* parent,
                                const void** data, unsigned* bytes) = 0;
    virtual long __stdcall Close(const void* data) = 0;
};

namespace NiD3DX
{
    const char* __stdcall GetVertexShaderProfile(IDirect3DDevice9* device);
    const char* __stdcall GetPixelShaderProfile(IDirect3DDevice9* device);
    long __stdcall GetShaderConstantTable(const unsigned long* code, ID3DXConstantTable** table);
    long __stdcall CompileShader(const char* source, unsigned length, const _D3DXMACRO* macros,
        ID3DXInclude* includes, const char* entry, const char* profile, unsigned long flags,
        ID3DXBuffer** code, ID3DXBuffer** errors, ID3DXConstantTable** table);
    long __stdcall CompileShaderFromFileA(const char* source, const _D3DXMACRO* macros,
        ID3DXInclude* includes, const char* entry, const char* profile, unsigned long flags,
        ID3DXBuffer** code, ID3DXBuffer** errors, ID3DXConstantTable** table);
    long __stdcall AssembleShaderFromFileA(const char* source, const _D3DXMACRO* macros,
        ID3DXInclude* includes, unsigned long flags,
        ID3DXBuffer** code, ID3DXBuffer** errors);
    long __stdcall AssembleShader(const char* source, unsigned length, const _D3DXMACRO* macros,
        ID3DXInclude* includes, unsigned long flags,
        ID3DXBuffer** code, ID3DXBuffer** errors);
}
