#pragma once
#pragma pack(push, 8)
#include <windows.h>
#pragma pack(pop)
#include <cstring>
#include "NiD3DXShader.h"
#include "NiD3DXTexture.h"
#include <cstddef>

// The PC imports this specific D3DX version. The modern SDK omits its import
// library. Load once, keeping the DLL alive for borrowed strings and COM data.
namespace NiD3DX
{
    static HMODULE Library()
    {
        static HMODULE module = LoadLibraryExW(L"d3dx9_38.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
        return module;
    }

    template<class T>
    static T Resolve(const char* name)
    {
        auto module = Library();
        auto address = module ? GetProcAddress(module, name) : nullptr;
        T fn = nullptr;
        static_assert(sizeof(fn) == sizeof(address));
        std::memcpy(&fn, &address, sizeof(fn));
        return fn;
    }

    static_assert(sizeof(ImageInfo) == 28 && offsetof(ImageInfo, Format) == 16 &&
                  offsetof(ImageInfo, ResourceType) == 20 && offsetof(ImageInfo, ImageFileFormat) == 24);

    // @fnv 0x00ee6e22
    long __stdcall GetImageInfoFromFileInMemory(const void* bytes, unsigned size, ImageInfo* info)
    {
        static const auto fn = Resolve<decltype(&GetImageInfoFromFileInMemory)>("D3DXGetImageInfoFromFileInMemory");
        return fn ? fn(bytes, size, info) : HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND);
    }

    // @fnv 0x00ee6e1c
    long __stdcall CreateTextureFromFileInMemory(IDirect3DDevice9* device, const void* bytes,
        unsigned size, directx9::IDirect3DTexture9** texture)
    {
        static const auto fn = Resolve<decltype(&CreateTextureFromFileInMemory)>("D3DXCreateTextureFromFileInMemory");
        if (fn)
            return fn(device, bytes, size, texture);
        if (texture)
            *texture = nullptr;
        return HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND);
    }

    // @fnv 0x00ee6e16
    long __stdcall CreateCubeTextureFromFileInMemory(IDirect3DDevice9* device, const void* bytes,
        unsigned size, directx9::IDirect3DCubeTexture9** texture)
    {
        static const auto fn = Resolve<decltype(&CreateCubeTextureFromFileInMemory)>("D3DXCreateCubeTextureFromFileInMemory");
        if (fn)
            return fn(device, bytes, size, texture);
        if (texture)
            *texture = nullptr;
        return HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND);
    }

    // @fnv 0x00ee6e10
    long __stdcall CreateVolumeTextureFromFileInMemory(IDirect3DDevice9* device, const void* bytes,
        unsigned size, directx9::IDirect3DVolumeTexture9** texture)
    {
        static const auto fn = Resolve<decltype(&CreateVolumeTextureFromFileInMemory)>("D3DXCreateVolumeTextureFromFileInMemory");
        if (fn)
            return fn(device, bytes, size, texture);
        if (texture)
            *texture = nullptr;
        return HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND);
    }

    // @fnv 0x00ee6e2e
    const char* __stdcall GetVertexShaderProfile(IDirect3DDevice9* device)
    {
        static const auto fn = Resolve<decltype(&GetVertexShaderProfile)>("D3DXGetVertexShaderProfile");
        return fn ? fn(device) : nullptr;
    }

    // @fnv 0x00ee6e28
    const char* __stdcall GetPixelShaderProfile(IDirect3DDevice9* device)
    {
        static const auto fn = Resolve<decltype(&GetPixelShaderProfile)>("D3DXGetPixelShaderProfile");
        return fn ? fn(device) : nullptr;
    }

    // @fnv 0x00ee6e40
    long __stdcall GetShaderConstantTable(const unsigned long* code, ID3DXConstantTable** table)
    {
        static const auto fn = Resolve<decltype(&GetShaderConstantTable)>("D3DXGetShaderConstantTable");
        if (fn)
            return fn(code, table);
        if (table)
            *table = nullptr;
        return HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND);
    }

    static long MissingCompiler(ID3DXBuffer** code, ID3DXBuffer** errors, ID3DXConstantTable** table)
    {
        if (code) *code = nullptr;
        if (errors) *errors = nullptr;
        if (table) *table = nullptr;
        return HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND);
    }

    // @fnv 0x00ee6e0a
    long __stdcall CompileShader(const char* source, unsigned length, const _D3DXMACRO* macros,
        ID3DXInclude* includes, const char* entry, const char* profile, unsigned long flags,
        ID3DXBuffer** code, ID3DXBuffer** errors, ID3DXConstantTable** table)
    {
        static const auto fn = Resolve<decltype(&CompileShader)>("D3DXCompileShader");
        if (!fn)
            return MissingCompiler(code, errors, table);
        return fn(source, length, macros, includes, entry, profile, flags, code, errors, table);
    }

    // @fnv 0x00ee6e46
    long __stdcall CompileShaderFromFileA(const char* source, const _D3DXMACRO* macros,
        ID3DXInclude* includes, const char* entry, const char* profile, unsigned long flags,
        ID3DXBuffer** code, ID3DXBuffer** errors, ID3DXConstantTable** table)
    {
        static const auto fn = Resolve<decltype(&CompileShaderFromFileA)>("D3DXCompileShaderFromFileA");
        if (!fn)
            return MissingCompiler(code, errors, table);
        return fn(source, macros, includes, entry, profile, flags, code, errors, table);
    }

    // @fnv 0x00ee6e4c
    long __stdcall AssembleShaderFromFileA(const char* source, const _D3DXMACRO* macros,
        ID3DXInclude* includes, unsigned long flags,
        ID3DXBuffer** code, ID3DXBuffer** errors)
    {
        static const auto fn = Resolve<decltype(&AssembleShaderFromFileA)>("D3DXAssembleShaderFromFileA");
        if (!fn)
            return MissingCompiler(code, errors, nullptr);
        return fn(source, macros, includes, flags, code, errors);
    }

    // @fnv 0x00ee6e52
    long __stdcall AssembleShader(const char* source, unsigned length, const _D3DXMACRO* macros,
        ID3DXInclude* includes, unsigned long flags,
        ID3DXBuffer** code, ID3DXBuffer** errors)
    {
        static const auto fn = Resolve<decltype(&AssembleShader)>("D3DXAssembleShader");
        if (!fn)
            return MissingCompiler(code, errors, nullptr);
        return fn(source, length, macros, includes, flags, code, errors);
    }
}
