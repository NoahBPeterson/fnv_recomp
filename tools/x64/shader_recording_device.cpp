// Use the SDK's C vtable to exercise the real D3D9 call boundary without a GPU.
#define CINTERFACE
#include <d3d9.h>
#include <cassert>

namespace {
struct Recorder : IDirect3DDevice9
{
    unsigned refs = 1;
    unsigned trace = 0;
    const DWORD* expected = nullptr;
    HRESULT result = S_OK;
    unsigned creates[2]{};
};

ULONG STDMETHODCALLTYPE Retain(IDirect3DDevice9* device)
{
    auto& r = *static_cast<Recorder*>(device);
    r.trace = r.trace * 10 + 1;
    return ++r.refs;
}
ULONG STDMETHODCALLTYPE Drop(IDirect3DDevice9* device)
{
    auto& r = *static_cast<Recorder*>(device);
    assert(r.refs > 1);
    r.trace = r.trace * 10 + 2;
    return --r.refs;
}

template<typename Handle, unsigned Kind>
HRESULT STDMETHODCALLTYPE Create(IDirect3DDevice9* device, const DWORD* code, Handle** result)
{
    auto& r = *static_cast<Recorder*>(device);
    assert(code == r.expected && r.refs >= 2);
    ++r.creates[Kind];
    if (SUCCEEDED(r.result))
        *result = reinterpret_cast<Handle*>(&r.creates[Kind]);
    return r.result;
}
}

extern "C" void CheckProgramDevices(IDirect3DDevice9*, IDirect3DDevice9*, const DWORD*, void*, void*, HRESULT*);
void CheckRecordedDevices()
{
    IDirect3DDevice9Vtbl methods{};
    methods.AddRef = Retain;
    methods.Release = Drop;
    methods.CreateVertexShader = Create<IDirect3DVertexShader9, 0>;
    methods.CreatePixelShader = Create<IDirect3DPixelShader9, 1>;
    Recorder first{}, second{};
    first.lpVtbl = second.lpVtbl = &methods;
    DWORD code = 0x12345678;
    first.expected = &code;
    CheckProgramDevices(&first, &second, &code, &first.creates[0], &first.creates[1], &first.result);
    assert(first.refs == 1 && first.trace == 112122);
    assert(second.refs == 1 && second.trace == 12);
    assert(first.creates[0] == 2 && first.creates[1] == 2 && !second.creates[0] && !second.creates[1]);
}
