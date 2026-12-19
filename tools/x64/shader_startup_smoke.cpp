#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <wrl/client.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "fnv_d3d9_device.h"
#include "fnv_dx9_render_state.h"
#include "fnv_dx9_program_factory.h"
#include "fnv_shader_package.h"
#include "NiD3DPixelShader.h"
#include "NiD3DVertexShader.h"
#pragma warning(push)
#pragma warning(disable: 4201)
#include "NiShaderConstantMapEntry.h"
#pragma warning(pop)
#include "fnv_native_nirtti.inl"
#include "fnv_native_nirefobject.inl"

// The actual program translation unit links against these isolated
// allocator/string/renderer fixtures; neither game startup nor mod DLLs run.
namespace { unsigned legacyCodeFrees; }
void* NiMemObject::operator new(size_t size) { return ::operator new(size); }
void NiMemObject::operator delete(void* address, size_t) { ::operator delete(address); }
IDirect3DDevice9* FnvStartup::ActiveProgramDevice() noexcept { std::abort(); }
void FnvStartup::FreeLegacyShaderCode(void* data) noexcept
{
    if (data)
    {
        ++legacyCodeFrees;
        std::free(data);
    }
}
char* NiGlobalStringTable::ms_pcEmptyString = nullptr;
NiShaderConstantMapEntry::NiShaderConstantMapEntry() throw()
    : m_bEnabled(1), m_uiInternal(0), m_uiFlags(0), m_uiExtra(0), m_uiShaderRegister(0), m_uiRegisterCount(0),
      m_uiDataSize(0), m_uiDataStride(0), m_pvDataSource(nullptr), m_bOwnData(false) {}
NiShaderConstantMapEntry::~NiShaderConstantMapEntry() = default;
__declspec(noalias) __declspec(nothrow) void NiShaderConstantMapEntry::DeleteThis() throw() { delete this; }

namespace {
using Microsoft::WRL::ComPtr;
using FnvStartup::ShaderPackage;
constexpr const char* vertexName = "ISCOPY.vso";
constexpr const char* pixelName = "ISCOPY.pso";

bool CheckPackageBounds()
{
    constexpr std::size_t header = 12, entry = 260, code = 8;
    std::array<unsigned char, header + 2 * (entry + code)> bytes{};
    auto put = [&](std::size_t offset, DWORD value) {
        for (unsigned i = 0; i < 4; ++i)
            bytes[offset + i] = static_cast<unsigned char>(value >> (i * 8));
    };
    put(0, 100);
    put(4, 2);
    put(8, static_cast<DWORD>(bytes.size() - header));
    const std::size_t second = header + entry + code;
    for (const auto start : {header, second})
    {
        std::memcpy(bytes.data() + start, start == header ? "duplicate" : "DUPLICATE", 9);
        put(start + 256, code);
        put(start + entry, start == header ? D3DVS_VERSION(3, 0) : D3DPS_VERSION(3, 0));
        put(start + entry + 4, D3DSIO_END);
    }
    ShaderPackage package;
    const auto status = package.Parse(bytes.data(), bytes.size());
    if (status != ShaderPackage::Status::Ready || package.RecordCount() != 2 || package.Size() != 1 ||
        package.Find("duplicate", ShaderPackage::Stage::Vertex) ||
        !package.Find("DuPliCate", ShaderPackage::Stage::Pixel) ||
        package.Parse(bytes.data(), bytes.size() - 1) != ShaderPackage::Status::Invalid)
        return false;
    put(second + 256, 0xffffffffu);
    if (package.Parse(bytes.data(), bytes.size()) != ShaderPackage::Status::Invalid)
        return false;
    put(second + 256, code);
    put(second + entry + 4, D3DSIO_COMMENT | (0x100u << D3DSI_COMMENTSIZE_SHIFT));
    return package.Parse(bytes.data(), bytes.size()) == ShaderPackage::Status::Invalid &&
           package.Size() == 1 && package.Find("duplicate", ShaderPackage::Stage::Pixel);
}

template<typename Shader>
bool CheckCode(Shader& shader, const std::vector<DWORD>& code)
{
    UINT size = 0;
    if (FAILED(shader.GetFunction(nullptr, &size)) || size != code.size() * sizeof(DWORD))
        return false;
    std::vector<DWORD> copy(size / sizeof(DWORD));
    return SUCCEEDED(shader.GetFunction(copy.data(), &size)) && copy == code;
}

bool CheckConstants(IDirect3DDevice9& device, NiD3DVertexShader& vertex, NiD3DPixelShader& pixel)
{
    NiShaderConstantMapEntry entry;
    float first[] = {.25f, .5f, .75f, 1};
    float read[4]{};
    entry.m_uiShaderRegister = 1;
    entry.m_pvDataSource = first;
    if (!vertex.SetShaderConstant(&entry, nullptr, 0) || !pixel.SetShaderConstant(&entry, first, 1) ||
        FAILED(device.GetVertexShaderConstantF(1, read, 1)) || std::memcmp(read, first, sizeof(first)) ||
        FAILED(device.GetPixelShaderConstantF(1, read, 1)) || std::memcmp(read, first, sizeof(first)))
        return false;
    BOOL logical = TRUE, gotBool = FALSE;
    entry.m_uiFlags = 1;
    if (!vertex.SetShaderConstant(&entry, &logical, 1) || !pixel.SetShaderConstant(&entry, &logical, 1) ||
        FAILED(device.GetVertexShaderConstantB(1, &gotBool, 1)) || !gotBool ||
        FAILED(device.GetPixelShaderConstantB(1, &gotBool, 1)) || !gotBool)
        return false;
    int integer[] = {-5, 7, 13, 42}, gotInt[4]{};
    entry.m_uiFlags = 3;
    if (!vertex.SetShaderConstant(&entry, integer, 1) || !pixel.SetShaderConstant(&entry, integer, 1) ||
        FAILED(device.GetVertexShaderConstantI(1, gotInt, 1)) || std::memcmp(gotInt, integer, sizeof(integer)) ||
        FAILED(device.GetPixelShaderConstantI(1, gotInt, 1)) || std::memcmp(gotInt, integer, sizeof(integer)))
        return false;
    float matrices[32]{};
    matrices[0] = 7.0f;
    matrices[16] = 13.0f;
    unsigned short order[] = {1, 0};
    float sorted[32]{};
    entry.m_uiFlags = 8;
    entry.m_uiShaderRegister = 4;
    if (!vertex.SetShaderConstantArray(&entry, matrices, 2, 4, order) ||
        !pixel.SetShaderConstantArray(&entry, matrices, 2, 4, order) ||
        FAILED(device.GetVertexShaderConstantF(4, sorted, 8)) || sorted[0] != 13 || sorted[16] != 7 ||
        FAILED(device.GetPixelShaderConstantF(4, sorted, 8)) || sorted[0] != 13 || sorted[16] != 7)
        return false;
    return true;
}

bool DrawCopy(IDirect3DDevice9& device, FnvStartup::DX9RenderState& state, D3DFORMAT format)
{
    static constexpr DWORD colors[] = {0xffbd3579u, 0xff49765bu, 0xff376dccu, 0xffcaa14du};
    static const D3DVERTEXELEMENT9 elements[] = {
        {0, 0, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0},
        {0, 16, D3DDECLTYPE_FLOAT2, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0},
        D3DDECL_END()
    };
    struct Vertex { float x, y, z, w, u, v; };
    static constexpr Vertex quad[] = {
        {-1,  1, .5f, 1, 0, 0}, { 1,  1, .5f, 1, 1, 0},
        {-1, -1, .5f, 1, 0, 1}, { 1, -1, .5f, 1, 1, 1}
    };
    ComPtr<IDirect3DTexture9> staging, texture;
    if (FAILED(device.CreateTexture(2, 2, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, staging.GetAddressOf(), nullptr)) ||
        FAILED(device.CreateTexture(2, 2, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, texture.GetAddressOf(), nullptr)))
        return false;
    D3DLOCKED_RECT mapped{};
    if (FAILED(staging->LockRect(0, &mapped, nullptr, 0)))
        return false;
    auto* data = static_cast<unsigned char*>(mapped.pBits);
    std::memcpy(data, colors, 2 * sizeof(DWORD));
    std::memcpy(data + mapped.Pitch, colors + 2, 2 * sizeof(DWORD));
    if (FAILED(staging->UnlockRect(0)) || FAILED(device.UpdateTexture(staging.Get(), texture.Get())))
        return false;

    ComPtr<IDirect3DVertexDeclaration9> declaration;
    const float offsets[8]{}; // geometryOffset c0 and texOffset0 c1
    if (FAILED(device.CreateVertexDeclaration(elements, declaration.GetAddressOf())) ||
        FAILED(device.SetVertexDeclaration(declaration.Get())) || FAILED(device.SetTexture(0, texture.Get())) ||
        FAILED(device.SetVertexShaderConstantF(0, offsets, 2)) || FAILED(state.SetCullMode(3)) ||
        FAILED(state.SetSampler(0, D3DSAMP_MINFILTER, D3DTEXF_POINT)) ||
        FAILED(state.SetSampler(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT)) ||
        FAILED(device.Clear(0, nullptr, D3DCLEAR_TARGET, 0xff000000, 1, 0)) || FAILED(device.BeginScene()))
        return false;
    const auto draw = device.DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, quad, sizeof(Vertex));
    const auto end = device.EndScene();
    if (FAILED(draw) || FAILED(end) || FAILED(device.SetTexture(0, nullptr)) ||
        FAILED(device.SetVertexDeclaration(nullptr)))
        return false;

    ComPtr<IDirect3DSurface9> target, readback;
    if (FAILED(device.GetRenderTarget(0, target.GetAddressOf())) ||
        FAILED(device.CreateOffscreenPlainSurface(64, 64, format, D3DPOOL_SYSTEMMEM, readback.GetAddressOf(), nullptr)) ||
        FAILED(device.GetRenderTargetData(target.Get(), readback.Get())) || FAILED(readback->LockRect(&mapped, nullptr, D3DLOCK_READONLY)))
        return false;
    bool copied = true;
    for (unsigned y = 0; y < 2; ++y)
    {
        const auto* row = static_cast<const unsigned char*>(mapped.pBits) + (16 + 32 * y) * mapped.Pitch;
        for (unsigned x = 0; x < 2; ++x)
        {
            DWORD got = 0;
            std::memcpy(&got, row + (16 + 32 * x) * sizeof(DWORD), sizeof(got));
            copied = ((got ^ colors[y * 2 + x]) & 0xffffffu) == 0 && copied;
        }
    }
    return SUCCEEDED(readback->UnlockRect()) && copied;
}

bool CheckDevice(HWND window, const ShaderPackage& package, const char* packagePath, bool useEx)
{
    FnvStartup::DeviceRequest request{64, 64, 8, window, window, D3DADAPTER_DEFAULT,
        1, 3, D3DFMT_UNKNOWN, 3, 0, 0, 0, 60, useEx};
    FnvStartup::NativeRenderDevice native;
    if (FAILED(FnvStartup::CreateD3D9Device(request, native)) || native.isEx != useEx ||
        (native.behavior & D3DCREATE_PUREDEVICE))
        return false;
    auto& device = *native.device;
    FnvStartup::DX9RenderState state(device);
    const auto hr = state.Initialize(native.caps);
    std::printf("D3D9%s state initialization 0x%08lX (%s)\n", useEx ? "Ex" : "",
                hr, native.adapterIdentity.Description);
    if (FAILED(hr))
        return false;
    auto rs = [&](D3DRENDERSTATETYPE id, DWORD expected) {
        DWORD driver = 0, cached = 0;
        return SUCCEEDED(device.GetRenderState(id, &driver)) && driver == expected &&
               state.ReadState(id, cached) && cached == driver;
    };
    DWORD stage = 0, sampler = 0;
    if (!rs(D3DRS_ZENABLE, D3DZB_TRUE) || !rs(D3DRS_ZFUNC, D3DCMP_ALWAYS) ||
        !rs(D3DRS_ZWRITEENABLE, FALSE) || !rs(D3DRS_CULLMODE, D3DCULL_CW) ||
        FAILED(device.GetTextureStageState(1, D3DTSS_COLOROP, &stage)) || stage != D3DTOP_DISABLE ||
        FAILED(device.GetSamplerState(0, D3DSAMP_ADDRESSU, &sampler)) || sampler != D3DTADDRESS_CLAMP)
        return false;
    if (FAILED(state.SetState(D3DRS_ZWRITEENABLE, TRUE, true, true)) ||
        state.SetState(D3DRS_ZWRITEENABLE, FALSE) != S_FALSE || !rs(D3DRS_ZWRITEENABLE, TRUE) ||
        FAILED(state.RestoreState(D3DRS_ZWRITEENABLE)) || !rs(D3DRS_ZWRITEENABLE, FALSE) ||
        SUCCEEDED(state.SetState(0xffffffff, 1)) || SUCCEEDED(state.SetSampler(16, D3DSAMP_ADDRESSU, 0)))
        return false;
    state.SetMirrored(true);
    if (FAILED(state.SetCullMode(2)) || !rs(D3DRS_CULLMODE, D3DCULL_CW) ||
        FAILED(state.SetCullMode(0)) || !rs(D3DRS_CULLMODE, D3DCULL_CCW))
        return false;

    const auto* vc = package.Find(vertexName, ShaderPackage::Stage::Vertex);
    const auto* pc = package.Find(pixelName, ShaderPackage::Stage::Pixel);
    if (!vc || !pc)
        return false;
    const auto objectsBefore = NiRefObject::ms_lObjectCount;
    std::unique_ptr<NiD3DVertexShader> vertex;
    std::unique_ptr<NiD3DPixelShader> pixel;
    {
        FnvStartup::DX9ProgramFactory programs(device);
        if (!programs.OpenPackage(packagePath))
            return false;
        const auto srcVS = programs.Lookup(vertexName, true);
        const auto srcPS = programs.Lookup(pixelName, false);
        programs.ClosePackage();
        const DWORD invalid[] = {D3DVS_VERSION(3, 0), D3DSIO_COMMENT | (0x100u << D3DSI_COMMENTSIZE_SHIFT)};
        if (!srcVS || !srcPS || programs.Lookup(vertexName, true) ||
            programs.CreateVertex(vertexName, "vs_1_1", {invalid, sizeof(invalid), {}}))
            return false;
        vertex.reset(programs.CreateVertex(vertexName, "vs_1_1", srcVS));
        pixel.reset(programs.CreatePixel(pixelName, "ps_2_b", srcPS));
        if (!vertex || !pixel || !vertex->NativeShader() || !pixel->NativeShader() ||
            vertex->GetVertexShaderHandle() != vertex->NativeShader() || !vertex->IsRecreated() ||
            vertex->GetCode() == srcVS.data || pixel->GetCode() == srcPS.data ||
            vertex->GetCodeSize() != srcVS.bytes || pixel->GetCodeSize() != srcPS.bytes ||
            std::strcmp(vertex->GetName(), vertexName) || std::strcmp(pixel->GetProgramProfile(), "ps_2_b"))
            return false;
        std::unique_ptr<NiD3DVertexShader> duplicate(programs.CreateVertex("iscopy.vso", "vs_1_1", srcVS));
        if (!duplicate || duplicate.get() == vertex.get() || duplicate->NativeShader() != vertex->NativeShader())
            return false;
        duplicate->UnloadShader();
        if (duplicate->NativeShader() || !vertex->NativeShader() || vertex->GetRTTI() != &NiD3DVertexShader::ms_kRTTI)
            return false;
    }
    // Neither the mapping nor the factory is alive now. Test rebuilding
    // from the owned bytes, then draw with the replacement SDK handles.
    const auto freesBefore = legacyCodeFrees;
    const auto bytes = vertex->GetCodeSize();
    void* transferred = std::malloc(bytes);
    if (!transferred)
        return false;
    std::memcpy(transferred, vertex->GetCode(), bytes);
    vertex->SetProgramCode(bytes, transferred);
    if (legacyCodeFrees != freesBefore + 1)
        return false;
    vertex->UnloadShader();
    pixel->UnloadShader();
    if (vertex->IsRecreated() || !vertex->EnsureNativeShader() || !pixel->EnsureNativeShader() ||
        !CheckCode(*vertex->NativeShader(), vc->code) || !CheckCode(*pixel->NativeShader(), pc->code) ||
        !CheckConstants(device, *vertex, *pixel) || FAILED(device.SetVertexShader(vertex->NativeShader())) ||
        FAILED(device.SetPixelShader(pixel->NativeShader())))
        return false;
    ComPtr<IDirect3DVertexShader9> boundVS;
    ComPtr<IDirect3DPixelShader9> boundPS;
    if (FAILED(device.GetVertexShader(boundVS.GetAddressOf())) || boundVS.Get() != vertex->NativeShader() ||
        FAILED(device.GetPixelShader(boundPS.GetAddressOf())) || boundPS.Get() != pixel->NativeShader())
        return false;
    if (!DrawCopy(device, state, native.presentation.BackBufferFormat))
    {
        std::printf("D3D9%s ISCOPY texture draw/readback failed\n", useEx ? "Ex" : "");
        return false;
    }
    if (FAILED(device.SetVertexShader(nullptr)) || FAILED(device.SetPixelShader(nullptr)))
        return false;
    boundVS.Reset();
    boundPS.Reset();
    vertex.reset();
    pixel.reset();
    if (NiRefObject::ms_lObjectCount != objectsBefore)
        return false;

    auto present = native.presentation;
    const auto reset = useEx ? static_cast<IDirect3DDevice9Ex*>(&device)->ResetEx(&present, nullptr)
                             : device.Reset(&present);
    if (FAILED(reset) || FAILED(state.Initialize(native.caps)) || !rs(D3DRS_CULLMODE, D3DCULL_CW) ||
        !rs(D3DRS_ZWRITEENABLE, FALSE))
        return false;
    std::printf("D3D9%s state/reset, shader factory reuse, wrapper lifetime/recreation, constants, ISCOPY draw/readback verified\n",
                useEx ? "Ex" : "");
    return true;
}

bool CheckPureDevice(HWND window, const char* packagePath, bool useEx)
{
    FnvStartup::DeviceRequest request{64, 64, 8, window, window, D3DADAPTER_DEFAULT,
        0, 3, D3DFMT_UNKNOWN, 3, 0, 0, 0, 60, useEx};
    FnvStartup::NativeRenderDevice native;
    if (FAILED(FnvStartup::CreateD3D9Device(request, native)) || !(native.behavior & D3DCREATE_PUREDEVICE))
        return false;
    FnvStartup::DX9RenderState state(*native.device);
    if (FAILED(state.Initialize(native.caps)))
        return false;
    FnvStartup::DX9ProgramFactory programs(*native.device);
    if (!programs.OpenPackage(packagePath))
        return false;
    std::unique_ptr<NiD3DVertexShader> vertex(programs.CreateVertex(vertexName, "vs_1_1", programs.Lookup(vertexName, true)));
    std::unique_ptr<NiD3DPixelShader> pixel(programs.CreatePixel(pixelName, "ps_2_b", programs.Lookup(pixelName, false)));
    if (!vertex || !pixel || FAILED(native.device->SetVertexShader(vertex->NativeShader())) ||
        FAILED(native.device->SetPixelShader(pixel->NativeShader())) ||
        !DrawCopy(*native.device, state, native.presentation.BackBufferFormat))
        return false;
    // In pure mode the pixel wrapper's unload path cannot depend on the
    // driver answering GetPixelShader. Verify that recreation and binding
    // still produce the same texels.
    vertex->UnloadShader();
    pixel->UnloadShader();
    if (vertex->NativeShader() || pixel->NativeShader() || !vertex->EnsureNativeShader() || !pixel->EnsureNativeShader() ||
        FAILED(native.device->SetVertexShader(vertex->NativeShader())) || FAILED(native.device->SetPixelShader(pixel->NativeShader())) ||
        !DrawCopy(*native.device, state, native.presentation.BackBufferFormat))
        return false;
    std::printf("Pure D3D9%s shader unload, recreation and texture readback verified\n", useEx ? "Ex" : "");
    return true;
}
}

int main(int argc, char** argv)
{
    if (argc < 2 || !CheckPackageBounds())
        return 1;
    ShaderPackage package;
    std::size_t records = 0, names = 0;
    for (int i = 1; i < argc; ++i)
    {
        if (package.Open(argv[i]) != ShaderPackage::Status::Ready)
        {
            std::printf("Failed to open shader package: %s\n", argv[i]);
            return 2;
        }
        if (!package.Find("iscopy.vso", ShaderPackage::Stage::Vertex) ||
            !package.Find(pixelName, ShaderPackage::Stage::Pixel) ||
            package.Find(vertexName, ShaderPackage::Stage::Pixel) ||
            package.Find("__not_a_shader__.pso", ShaderPackage::Stage::Pixel))
            return 3;
        records += package.RecordCount();
        names += package.Size();
    }
    std::printf("%d shader packages, %zu records, %zu names after duplicates; truncation and delimiters checked\n",
                argc - 1, records, names);
    const HWND window = ::CreateWindowExW(0, L"STATIC", L"FNV x64 Shader Smoke", WS_POPUP, 0, 0, 64, 64,
                                         nullptr, nullptr, ::GetModuleHandleW(nullptr), nullptr);
    if (!window)
        return 4;
    const bool ok = CheckDevice(window, package, argv[argc - 1], false) &&
                    CheckDevice(window, package, argv[argc - 1], true) &&
                    CheckPureDevice(window, argv[argc - 1], false) &&
                    CheckPureDevice(window, argv[argc - 1], true);
    ::DestroyWindow(window);
    return ok ? 0 : 5;
}
