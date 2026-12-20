// gamebryo2.2/corelibs/niconsolerenderer/nid3dshaderinterface.cpp: NiD3DShaderInterface (11 functions)

#include <windows.h>
#include <d3d9.h>
#include "NiShaderRTTI.h"
#include "nid3dshaderinterface_decls.h"
#include "../../../../include/NiDX9Renderer.h"

FnvStartup::DX9RenderState* BSStageState::groupRenderer = nullptr;

// @fnv 0x00e81a90
// pdb: NiD3DShaderInterface::Initialize | NiD3DShaderInterface.obj | retail, upstream name already matches, high
// pdb locals: pkRenderer
bool NiD3DShaderInterface::Initialize()
{
    if (!NiRenderer::ms_pRenderer)
        return false;
    SetShaderObject((GraphicsRenderer*)NiRenderer::ms_pRenderer);
    return NiShader::Initialize();
}

// @fnv 0x00e818d0
// pdb: NiD3DShaderInterface::SetD3DRenderer | NiD3DShaderInterface.obj | retail, call graph, high
// pdb params: pkD3DRenderer
void NiD3DShaderInterface::SetShaderObject(GraphicsRenderer* pkD3DRenderer)
{
    m_pkD3DRenderer = pkD3DRenderer;
    auto renderer = reinterpret_cast<NiDX9Renderer*>(pkD3DRenderer);
    // E818D0 borrows the state but holds a COM reference to the device.
    // Snapshot the incoming device before releasing the previous one, even
    // on a repeated bind. A null bind clears both observers before Release.
    auto next = renderer ? renderer->pD3DDevice : nullptr;
    if (!renderer)
        m_pkD3DRenderState = nullptr;
    if (m_pkD3DDevice)
        m_pkD3DDevice->Release();
    m_pkD3DDevice = next;
    if (next)
        next->AddRef();
    if (renderer)
        m_pkD3DRenderState = reinterpret_cast<ShaderPassRenderer*>(renderer->pRenderState);
}

// @fnv 0x00e81940
// src: XBOX_RETAIL_PDB 0x00e81940
// pdb: NiD3DShaderInterface::InitializeShaderSystem | NiD3DShaderInterface.obj | retail, string-set bridge, high
// pdb params: pkD3DRenderer
// pdb locals: pkShaderFactory, pkD3DDevice, pkRS, pkShaderProgramFactory
unsigned int NiD3DShaderInterface::InitializeShaderSystem(GraphicsRenderer* pkD3DRenderer)
{
    Direct3DDeviceInterface* device = pkD3DRenderer->m_pD3DDevice;
    NiD3DPass_SetD3DRenderer(pkD3DRenderer);
    auto* renderer = reinterpret_cast<NiDX9Renderer*>(pkD3DRenderer);
    NiD3DTextureStage_SetD3DRenderer(renderer);
    BSStageState::groupRenderer = renderer->pRenderState;
    NiD3DShaderProgramFactory::SetD3DRenderer(renderer);
    NiD3DShaderProgramCreator::SetD3DRenderer(renderer);
    NiD3DPass::SetActiveRenderer(pkD3DRenderer);
    device->vfn_100();
    NiD3DShaderFactory* factory = NiD3DShaderFactory::GetShaderFactory();
    if (factory)
        factory->SetRenderer(renderer);
    if (!NiD3DShaderProgramFactory::GetInstance())
    {
        NiD3DShaderProgramFactory::ms_pkFactory = new NiD3DShaderProgramFactory;
        if (!NiD3DShaderProgramFactory::GetInstance())
            NiD3DDefaultShader::SetShaderName("Failed to create shader program factory!");
    }
    return 0;
}

extern const char* const g_011f603c_arg1;
// @fnv 0x00a8f1b0
// src: COMMUNITY 0x00a8f1b0
const char* const* __fastcall Ni2DBuffer_GetRTTI(void* p, int)
{
    return &g_011f603c_arg1;
}

void NiShaderFactory_ReleaseAllShaders();
// @fnv 0x00e819f0
// src: XBOX_PDB 0x00e819f0
// pdb: NiD3DShaderInterface::ShutdownShaderSystem | NiD3DShaderInterface.obj | retail, upstream name already matches, high
// pdb locals: pkShaderFactory
int NiD3DShaderInterface_ShutdownShaderSystem()
{
    NiD3DShaderFactory* pShaderFactory = NiD3DShaderFactory::GetShaderFactory();
    if (pShaderFactory)
    {
        NiShaderFactory_ReleaseAllShaders();
        pShaderFactory->SetRenderer(nullptr);
    }
    NiD3DPass_SetD3DRenderer(0);
    NiD3DTextureStage_SetD3DRenderer(nullptr);
    BSStageState::groupRenderer = nullptr;
    NiD3DShaderProgramFactory::Shutdown();
    NiD3DShaderProgramFactory::SetD3DRenderer(nullptr);
    NiD3DShaderProgramCreator::SetD3DRenderer(nullptr);
    NiD3DPass::SetActiveRenderer(0);
    return 0;
}

// @fnv 0x00e81a50
// The scalar deleting destructor at E81AB0 uses NiMemObject's sized delete.
NiD3DShaderInterface::~NiD3DShaderInterface()
{
    SetShaderObject(nullptr);
}

IDirect3DDevice9* NiD3DShaderProgramCreator::ms_pkD3DDevice = nullptr;
NiDX9Renderer* NiD3DShaderProgramCreator::ms_pkD3DRenderer = nullptr;

// @fnv 0x00e93f50
void NiD3DShaderProgramCreator::SetD3DRenderer(NiDX9Renderer* renderer)
{
    ms_pkD3DRenderer = renderer;
    auto next = renderer ? renderer->pD3DDevice : nullptr;
    if (ms_pkD3DDevice)
        ms_pkD3DDevice->Release();
    ms_pkD3DDevice = next;
    if (next)
        next->AddRef();
}

// Ni2DBuffer constructor: base constructor and initial state.
extern int DAT_0109f4dc;

struct FUN_00a8f190_cls
{
    void* m_pVTable;  // +0x00
    int m_i04;        // +0x04
    int m_i08;        // +0x08
    int m_i0C;        // +0x0C
    int m_i10;        // +0x10

    void Init();  // base constructor (external)

    FUN_00a8f190_cls();
};

// @fnv 0x00a8f190
// pdb: Ni2DBuffer::Ni2DBuffer | Ni2DBuffer.obj | retail, call graph, medium
FUN_00a8f190_cls::FUN_00a8f190_cls()
{
    Init();
    m_i08 = 0;
    m_i0C = 0;
    *(void* volatile*)&m_pVTable = &DAT_0109f4dc;
    *(int volatile*)&m_i10 = 0;
}
