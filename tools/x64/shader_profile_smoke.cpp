// The system D3DX runtime queries only GetDeviceCaps for the profile helpers.
#define CINTERFACE
#include <d3d9.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include "NiD3DXShader.inl"
#include "NiD3DTextureMips.h"

static unsigned queries = 0;
static HRESULT STDMETHODCALLTYPE GetCaps(IDirect3DDevice9*, D3DCAPS9* caps)
{
    ++queries;
    *caps = {};
    caps->VertexShaderVersion = D3DVS_VERSION(3, 0);
    caps->PixelShaderVersion = D3DPS_VERSION(2, 0);
    return S_OK;
}

struct Include : ID3DXInclude
{
    unsigned opened = 0, closed = 0;
    const char* content = "float4 Adjust(float4 p) { return p * SCALE; }\n";

    long __stdcall Open(int type, const char* name, const void*, const void** data, unsigned* length) override
    {
        assert(type == 0 && !std::strcmp(name, "adjust.hlsl"));
        ++opened;
        *data = content;
        *length = static_cast<unsigned>(std::strlen(content));
        return S_OK;
    }
    long __stdcall Close(const void* data) override
    {
        assert(data == content);
        ++closed;
        return S_OK;
    }
};

static void SaveInput(const char* path, const char* source)
{
    FILE* file = nullptr;
    assert(!fopen_s(&file, path, "wb"));
    assert(std::fwrite(source, 1, std::strlen(source), file) == std::strlen(source));
    assert(std::fclose(file) == 0);
}

static void CheckCompilation()
{
    using namespace NiD3DX;
    const char hlsl[] = "#include \"adjust.hlsl\"\nfloat4 offset;\n"
                        "float4 main(float4 p : POSITION) : POSITION { return Adjust(p) + offset; }\n";
    const char assembly[] = "vs.1.1\ndcl_position v0\nmov oPos, v0\n";
    const _D3DXMACRO macros[] = {{"SCALE", "2.0"}, {nullptr, nullptr}};
    SaveInput("shader.hlsl", hlsl);
    SaveInput("shader.vsh", assembly);
    Include handler;
    SaveInput("adjust.hlsl", handler.content);
    for (bool file : {false, true})
    {
        ID3DXBuffer* code = nullptr;
        ID3DXBuffer* errors = nullptr;
        ID3DXConstantTable* table = nullptr;
        HRESULT hr = file
            ? CompileShaderFromFileA("shader.hlsl", macros, nullptr, "main", "vs_3_0", 0, &code, &errors, &table)
            : CompileShader(hlsl, sizeof(hlsl)-1, macros, &handler, "main", "vs_3_0", 0, &code, &errors, &table);
        assert(SUCCEEDED(hr) && code && table);
        auto words = static_cast<const DWORD*>(code->GetBufferPointer());
        assert(code->GetBufferSize() > 4 && *words == D3DVS_VERSION(3, 0));
        ID3DXConstantTable* extracted = nullptr;
        assert(SUCCEEDED(GetShaderConstantTable(words, &extracted)) && extracted);
        assert(table->GetBufferSize() && table->GetBufferSize() == extracted->GetBufferSize());
        assert(!std::memcmp(table->GetBufferPointer(), extracted->GetBufferPointer(), table->GetBufferSize()));
        extracted->Release();
        table->Release();
        code->Release();
        if (errors) errors->Release();

        code = errors = nullptr;
        hr = file
            ? AssembleShaderFromFileA("shader.vsh", nullptr, nullptr, 0, &code, &errors)
            : AssembleShader(assembly, sizeof(assembly)-1, nullptr, nullptr, 0, &code, &errors);
        if (FAILED(hr))
            std::fprintf(stderr, "ASM %s HRESULT %08lx: %s\n", file ? "file" : "memory", hr,
                         errors ? static_cast<const char*>(errors->GetBufferPointer()) : "no diagnostic");
        assert(SUCCEEDED(hr) && code && code->GetBufferSize() > 4);
        assert(*static_cast<const DWORD*>(code->GetBufferPointer()) == D3DVS_VERSION(1, 1));
        code->Release();
        if (errors) errors->Release();
    }
    assert(handler.opened == 1 && handler.closed == 1);
    const char bad[] = "invalid!!";
    ID3DXBuffer* code = nullptr;
    ID3DXBuffer* errors = nullptr;
    ID3DXConstantTable* table = nullptr;
    assert(FAILED(CompileShader(bad, sizeof(bad)-1, nullptr, nullptr, "main", "ps_2_0", 0, &code, &errors, &table)));
    assert(!code && !table && errors && errors->GetBufferSize());
    errors->Release();
    errors = nullptr;
    assert(FAILED(AssembleShader(bad, sizeof(bad)-1, nullptr, nullptr, 0, &code, &errors)));
    assert(!code && errors && errors->GetBufferSize());
    errors->Release();
    std::puts("Win32 D3DX9_38: memory/file HLSL and assembly, includes, macros, constants and errors passed.");
}

static void CheckTextureInput()
{
    using namespace NiD3DX;
    // Eight-square DDS with 8, 4, 2 and 1 texel levels. Use the actual
    // D3DX parser before and after the loader selects its starting mip.
    for (unsigned kind = 1; kind <= 5; ++kind)
    {
        unsigned fixture[32 + 7 * 4]{};
        fixture[0] = 0x20534444;
        fixture[1] = 124;
        fixture[2] = 0xa1007;
        fixture[3] = fixture[4] = 8;
        unsigned block = kind == 1 ? 8 : 16;
        fixture[5] = block * 4;
        fixture[7] = 4;
        fixture[19] = 32;
        fixture[20] = 4;
        fixture[21] = 0x30545844 + (kind << 24);
        fixture[27] = 0x401008;
        auto raw = reinterpret_cast<unsigned char*>(fixture);
        const unsigned size = 128 + block * 7;
        for (unsigned i = 128; i < size; ++i)
            raw[i] = static_cast<unsigned char>(i);
        ImageInfo info{};
        assert(GetImageInfoFromFileInMemory(raw, size, &info) == S_OK);
        assert(info.Width == 8 && info.Height == 8 && info.Depth == 1 && info.MipLevels == 4);
        assert(info.ResourceType == 3 && info.ImageFileFormat == 4 && unsigned(info.Format) == fixture[21]);
        unsigned original[sizeof(fixture)/4];
        std::memcpy(original, fixture, sizeof(fixture));
        assert(SelectTextureMips(raw, size, info, 0, 1));
        assert(SelectTextureMips(raw, size, info, 1, 5));
        assert(!SelectTextureMips(raw, 127, info, 1, 1));
        assert(!SelectTextureMips(raw, 128 + block * 4 - 1, info, 1, 1));
        assert(!std::memcmp(fixture, original, sizeof(fixture)));
        for (unsigned skip : {1u, 2u, 4u, 9u})
        {
            std::memcpy(fixture, original, sizeof(fixture));
            const unsigned kept = skip == 1 ? 3 : 2;
            const unsigned width = skip == 1 ? 4 : 2;
            assert(SelectTextureMips(raw, size, info, skip, 2));
            assert(fixture[3] == width && fixture[4] == width && fixture[5] == width * width);
            assert(fixture[7] == kept && info.Width == 8 && info.Height == 8);
            assert(!std::memcmp(raw + 128, reinterpret_cast<unsigned char*>(original) + size - kept * block, kept * block));
            for (unsigned i = 128 + kept * block; i < size; ++i)
                assert(!raw[i]);
            ImageInfo reduced{};
            assert(GetImageInfoFromFileInMemory(raw, size, &reduced) == S_OK);
            assert(reduced.Width == width && reduced.Height == width && reduced.MipLevels == kept);
        }
    }
    ImageInfo bad{};
    const unsigned invalid = 0;
    assert(FAILED(GetImageInfoFromFileInMemory(&invalid, sizeof(invalid), &bad)));
    std::puts("Win32 D3DX9_38: DDS DXT1-5 metadata, mip selection, bounds and retained dimensions passed.");
}

int main()
{
    IDirect3DDevice9Vtbl methods{};
    methods.GetDeviceCaps = GetCaps;
    IDirect3DDevice9 device{ &methods };
    using namespace NiD3DX;
    if (!Library())
    {
        std::fputs("System d3dx9_38.dll is required for the Win32 profile test.\n", stderr);
        return 1;
    }
    assert(!GetVertexShaderProfile(nullptr) && !GetPixelShaderProfile(nullptr));
    auto vs = GetVertexShaderProfile(&device);
    auto ps = GetPixelShaderProfile(&device);
    assert(vs && !std::strcmp(vs, "vs_3_0"));
    assert(ps && !std::strcmp(ps, "ps_2_0"));
    assert(queries == 2);
    auto sentinel = reinterpret_cast<ID3DXConstantTable*>(&device);
    auto table = sentinel;
    assert(GetShaderConstantTable(nullptr, &table) == D3DERR_INVALIDCALL && !table);
    const DWORD empty[] = { 0, 0xffff };
    table = sentinel;
    assert(GetShaderConstantTable(empty, &table) == S_OK && !table);
    assert(GetShaderConstantTable(empty, nullptr) == D3DERR_INVALIDCALL);
    CheckCompilation();
    CheckTextureInput();
    std::printf("Win32 D3DX9_38: %s, %s, absent table and invalid arguments passed.\n", vs, ps);
}
