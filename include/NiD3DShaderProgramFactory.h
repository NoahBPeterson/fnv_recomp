#pragma once

#include "NiRefObject.h"
#include "NiTPointerList.h"

class NiD3DShaderProgramCreator;
class NiDX9Renderer;
struct IDirect3DDevice9;
namespace FnvStartup { class DX9RenderState; }
class NiD3DVertexShader;
class NiD3DPixelShader;
template <class TVAL> class NiTStringPointerMap;

// pdb: class NiD3DShaderProgramFactory, size 0x1c, bases: NiRefObject, 3 members
class NiD3DShaderProgramFactory : public NiRefObject
{
public:
    NiTPointerList<char*> m_kProgramDirectories; // src: XBOX_RETAIL_PDB +0x8 (old: m_kDirectoryList)
    using VertexMap = NiTStringPointerMap<NiD3DVertexShader*>;
    using PixelMap = NiTStringPointerMap<NiD3DPixelShader*>;
    VertexMap* m_pkVertexShaderMap;
    PixelMap* m_pkPixelShaderMap;

    NiD3DShaderProgramFactory();
    ~NiD3DShaderProgramFactory() override;
    NiD3DShaderProgramFactory(const NiD3DShaderProgramFactory&) = delete;
    NiD3DShaderProgramFactory& operator=(const NiD3DShaderProgramFactory&) = delete;
    static NiD3DShaderProgramFactory* ms_pkFactory; // 0126FA10
    static void Shutdown();
    static void SetD3DRenderer(NiDX9Renderer*);
    static IDirect3DDevice9* ms_pkD3DDevice; // 0126FA18, retained
    static NiDX9Renderer* ms_pkD3DRenderer; // 0126FA1C, borrowed
    static FnvStartup::DX9RenderState* ms_pkD3DRenderState; // 0126FA20, borrowed

    static NiD3DShaderProgramFactory* GetInstance();
    const char* GetFirstName(void*&);
    const char* GetNextName(void*&);
    void AddProgramDirectory(const char* pacDirectory);
    void RemoveProgramDirectory(const char*);
    void RemoveAllProgramDirectories();
    NiD3DVertexShader* GetVertexShader(const char* name);
    NiD3DPixelShader* GetPixelShader(const char* name);
    void InsertVertexShaderIntoMap(NiD3DVertexShader*);
    void InsertPixelShaderIntoMap(NiD3DPixelShader*);
    static void ReleaseVertexShader(NiD3DVertexShader*);
    static void ReleasePixelShader(NiD3DPixelShader*);
    static NiD3DVertexShader* CreateVertexShaderFromBuffer(const void* data, unsigned size,
        const char* extension, const char* name, const char* entryPoint, const char* target,
        void* declaration, unsigned usage, bool softwareVP, bool recoverable);
    static NiD3DPixelShader* CreatePixelShaderFromBuffer(const void* data, unsigned size,
        const char* extension, const char* name, const char* entryPoint, const char* target, bool recoverable);

    static bool __cdecl RegisterCreator(const char*, NiD3DShaderProgramCreator*);
    static void UnregisterShaderCreator(NiD3DShaderProgramCreator*);
    static NiD3DShaderProgramCreator* GetShaderCreator(const char*);
    static void _SDMInit();
    static void _SDMShutdown();

    using CreatorMap = NiTStringPointerMap<NiD3DShaderProgramCreator*>;
    static CreatorMap* ms_pkShaderCreators; // 0126FA14
private:
    static void CreateShaderCreatorMap();
};
