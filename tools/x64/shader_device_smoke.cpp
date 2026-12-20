// Production interface and callbacks with a recorded IUnknown boundary.
#include <windows.h>
#include <d3d9.h>
#include <cassert>
#include <cstdlib>
#include "NiD3DShaderInterface.h"
#include "NiDX9Renderer.h"
#include "NiShaderFactory.h"
#include "NiShaderRTTI.h"
#include "NiD3DShaderProgramFactory.h"
#include "NiD3DShaderProgramCreator.h"
#include "NiShaderError.h"
#include "shader_device_methods.inl"

NiRenderer* NiRenderer::ms_pRenderer = nullptr;
static_assert(offsetof(NiDX9Renderer, pD3DDevice) == 0x288);
static_assert(offsetof(NiDX9Renderer, pRenderState) == 0x8b8);
static_assert(offsetof(NiD3DShaderInterface, m_pkD3DDevice) == 0x14);
static_assert(offsetof(NiD3DShaderInterface, m_pkD3DRenderer) == 0x18);
static_assert(offsetof(NiD3DShaderInterface, m_pkD3DRenderState) == 0x1c);

namespace {
struct Device : IUnknown
{
    NiD3DShaderInterface* owner;
    unsigned count = 1;
    unsigned trace = 0;
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID, void**) override { std::abort(); }
    ULONG STDMETHODCALLTYPE AddRef() override
    {
        assert(owner->m_pkD3DDevice == asD3D());
        trace = trace * 10 + 1;
        return ++count;
    }
    ULONG STDMETHODCALLTYPE Release() override
    {
        assert(owner->m_pkD3DDevice == asD3D());
        if (!owner->m_pkD3DRenderer)
            assert(!owner->m_pkD3DRenderState);
        assert(count == 2);
        trace = trace * 10 + 2;
        return --count;
    }
    IDirect3DDevice9* asD3D() { return reinterpret_cast<IDirect3DDevice9*>(static_cast<IUnknown*>(this)); }
};
}

void CheckRecordedDevices();

extern "C" void CheckProgramDevices(IDirect3DDevice9* first, IDirect3DDevice9* second,
    const DWORD* code, void* vs, void* ps, HRESULT* result)
{
    using Factory = NiD3DShaderProgramFactory;
    using Creator = NiD3DShaderProgramCreator;
    alignas(NiDX9Renderer) unsigned char bytes[sizeof(NiDX9Renderer)]{};
    auto renderer = reinterpret_cast<NiDX9Renderer*>(bytes);
    int state;
    renderer->pRenderState = reinterpret_cast<decltype(renderer->pRenderState)>(&state);
    renderer->pD3DDevice = first;
    Factory::SetD3DRenderer(renderer);
    Creator::SetD3DRenderer(renderer);
    Factory::SetD3DRenderer(renderer);
    assert(Factory::ms_pkD3DDevice == first && Creator::ms_pkD3DDevice == first);
    assert(Factory::ms_pkD3DRenderState == renderer->pRenderState);
    renderer->pD3DDevice = second;
    Factory::SetD3DRenderer(renderer);
    assert(Factory::ms_pkD3DDevice == second && Creator::ms_pkD3DDevice == first);
    Factory::SetD3DRenderer(nullptr);
    assert(!Factory::ms_pkD3DRenderer && !Factory::ms_pkD3DRenderState && !Factory::ms_pkD3DDevice);
    assert(Creator::ms_pkD3DRenderer == renderer);
    unsigned decl = 0x1234;
    assert(Creator::CreateVertexHandle(code, &decl, 2, nullptr, nullptr, 1) == vs && decl == 0x1234);
    assert(Creator::CreatePixelHandle(code) == ps);
    *result = E_FAIL;
    assert(!Creator::CreateVertexHandle(code, &decl, 0, nullptr, nullptr, 0) && decl == 0x1234);
    assert(!Creator::CreatePixelHandle(code));
    Creator::SetD3DRenderer(nullptr);
    assert(!Creator::ms_pkD3DRenderer && !Creator::ms_pkD3DDevice);
    renderer->pD3DDevice = nullptr;
    Factory::SetD3DRenderer(renderer);
    assert(!Factory::ms_pkD3DDevice && Factory::ms_pkD3DRenderState == renderer->pRenderState);
    Factory::SetD3DRenderer(nullptr);
}

void CheckDevice(NiShaderFactory& api)
{
    CheckRecordedDevices();
    // Only these two renderer fields are read by E818D0.
    alignas(NiDX9Renderer) unsigned char bytes[sizeof(NiDX9Renderer)]{};
    auto renderer = reinterpret_cast<NiDX9Renderer*>(bytes);
    int state;
    renderer->pRenderState = reinterpret_cast<decltype(renderer->pRenderState)>(&state);
    Device first, second;
    auto shader = new NiD3DShaderInterface;
    first.owner = second.owner = shader;
    assert(!shader->m_pkD3DDevice && !shader->m_pkD3DRenderer && !shader->m_pkD3DRenderState);
    assert(!api.IsDefaultShader(shader));
    shader->SetIsBest(true);
    assert(api.IsDefaultShader(shader));
    shader->SetIsBest(false);
    assert(!api.IsDefaultShader(shader));
    assert(!shader->Initialize() && !shader->IsInitialized());
    renderer->pD3DDevice = first.asD3D();
    NiRenderer::ms_pRenderer = renderer;
    assert(shader->Initialize() && shader->IsInitialized());
    assert(first.trace == 1 && first.count == 2);
    assert(shader->m_pkD3DRenderState == reinterpret_cast<ShaderPassRenderer*>(&state));
    auto target = reinterpret_cast<GraphicsRenderer*>(renderer);
    shader->SetShaderObject(target);
    assert(first.trace == 121 && first.count == 2);
    renderer->pD3DDevice = second.asD3D();
    shader->SetShaderObject(target);
    assert(first.trace == 1212 && first.count == 1 && second.trace == 1);
    shader->SetShaderObject(nullptr);
    assert(!shader->m_pkD3DDevice && !shader->m_pkD3DRenderer && !shader->m_pkD3DRenderState);
    assert(second.trace == 12 && second.count == 1);
    shader->SetShaderObject(target);
    NiRenderer::ms_pRenderer = nullptr;
    delete static_cast<NiShader*>(shader);
    assert(second.trace == 1212 && second.count == 1);
}
