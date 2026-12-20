#pragma once

#include "NiMemObject.h"

class NiDX9Renderer;
struct IDirect3DDevice9;
struct IDirect3DVertexShader9;
struct IDirect3DPixelShader9;
class NiD3DVertexShader;
class NiD3DPixelShader;

// pdb: class NiD3DShaderProgramCreator, size 0x4, 0 members
class NiD3DShaderProgramCreator : public NiMemObject
{
public:
    virtual ~NiD3DShaderProgramCreator();
    virtual void vf01();
    virtual void vf02();
    virtual void vf03();
    // Slots 4 and 6 consume source bytes. HLSL slots 9 and 10 take a D3DX buffer instead.
    virtual NiD3DVertexShader* CreateVertexShader(const void* data, unsigned size, const char* name,
        const char* entryPoint, const char* target, void* declaration, unsigned usage,
        bool softwareVP, bool recoverable);
    virtual void vf05();
    virtual NiD3DPixelShader* CreatePixelShader(const void* data, unsigned size, const char* name,
        const char* entryPoint, const char* target, bool recoverable);
    virtual bool Recreate(NiD3DPixelShader* pkPixelShader);
    virtual bool Recreate(NiD3DVertexShader* pkVertexShader);

    static unsigned ms_uiShaderCreationFlags; // 0126FA24, shared by HLSL and ASM
    static void SetD3DRenderer(NiDX9Renderer*);
    static IDirect3DDevice9* ms_pkD3DDevice; // 0126FA28, retained separately from factory
    static NiDX9Renderer* ms_pkD3DRenderer; // 0126FA2C, borrowed
    static IDirect3DVertexShader9* __stdcall CreateVertexHandle(const void* code, void* declaration,
        unsigned usage, void* constants, void* extra, unsigned softwareVP);
    static IDirect3DPixelShader9* __stdcall CreatePixelHandle(const void* code);

    void* __thiscall FUN_00e91be0(unsigned int);
};
