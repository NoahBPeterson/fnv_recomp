#pragma once

#include "NiShader.h"

class Direct3DDeviceInterface;
class GraphicsRenderer;
class ShaderPassRenderer;
class NiD3DShaderDeclaration;

// pdb: class NiD3DShaderInterface, size 0x24, bases: NiShader, 4 members
class NiD3DShaderInterface : public NiShader
{
  public:
    NiD3DShaderInterface() throw();
    virtual ~NiD3DShaderInterface();
    virtual bool Initialize();

    virtual NiD3DShaderDeclaration* SelectVertexDeclaration();
    virtual void UseShaderDeclaration(NiD3DShaderDeclaration* pkShaderDecl);
    virtual void HandleResetDevice(void* pkShaderDecl);
    virtual void HandleLostDevice();
    virtual void UnloadShader();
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

    Direct3DDeviceInterface* m_pkD3DDevice;
    GraphicsRenderer* m_pkD3DRenderer;
    ShaderPassRenderer* m_pkD3DRenderState;
    bool m_bIsBestImplementation;
    unsigned char _pad21[3];
};
