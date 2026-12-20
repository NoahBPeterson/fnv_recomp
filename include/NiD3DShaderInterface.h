#pragma once

#include "NiShader.h"

struct IDirect3DDevice9;
class GraphicsRenderer;
class ShaderPassRenderer;
class NiD3DShaderDeclaration;

// pdb: class NiD3DShaderInterface, size 0x24, bases: NiShader, 4 members
class NiD3DShaderInterface : public NiShader
{
  public:
    NiD3DShaderInterface() throw();
    virtual ~NiD3DShaderInterface();
    const NiRTTI* GetRTTI() const override;
    virtual bool Initialize();

    // PC 010EF39C: 47 returns null, 48 consumes a pointer (ret 4);
    // 49 through 52 are bare returns. Only the D3D subclass owns a declaration.
    virtual NiD3DShaderDeclaration* SelectVertexDeclaration() { return nullptr; }
    virtual void UseShaderDeclaration(NiD3DShaderDeclaration*) {}
    virtual void HandleResetDevice() {}
    virtual void HandleLostDevice() {}
    virtual void UnloadShader() {}
    // Slot 52: the PC interface returns immediately (00a29680).
    // Shader programs have their own separate BuildVertexShader method.
    virtual void RecreateRendererData() {}
    virtual bool IsShaderAvailable();
    virtual bool CanRenderGeometry();
    virtual bool IsShaderSupported();
    virtual bool IsShaderValid();
    virtual bool IsShaderEnabled();
    virtual void SetIsBest(bool bIsBest);

    bool IsExactKindOf(const NiRTTI* type);
    bool IsDefault();
    void SetShaderObject(GraphicsRenderer* pkD3DRenderer);
    static unsigned int InitializeShaderSystem(GraphicsRenderer* pkD3DRenderer);

    IDirect3DDevice9* m_pkD3DDevice;
    GraphicsRenderer* m_pkD3DRenderer;
    ShaderPassRenderer* m_pkD3DRenderState;
    bool m_bIsBestImplementation;
    unsigned char _pad21[3];
};
