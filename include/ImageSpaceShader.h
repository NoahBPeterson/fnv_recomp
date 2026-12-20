#pragma once

#include "BSShader.h"
#include "ImageSpaceEffect.h"

// PC primary shader interface and secondary ImageSpaceEffect (+6C).
class ImageSpaceShader : public BSShader, public ImageSpaceEffect
{
public:
    using Descriptor = BSShaderManager::BSShaderMacro;
    void SetRenderPass(unsigned int type) override; // 60
    virtual void LoadShaders(const Descriptor& vertex, const Descriptor& pixel, const char* name,
                             const char* vertexProfile, const char* pixelProfile); // 79
    virtual void Func_80();
    virtual void Func_81();
    virtual void Func_82();
    virtual bool SetupPasses(); // 83
    virtual void SetPassStates(); // 84

    NiPointer<NiD3DVertexShader> m_vertex;
    NiPointer<NiD3DPixelShader> m_pixel;

protected:
    enum class AddressMode { Clamp, Wrap, WrapLast };
    bool BuildPass(AddressMode mode, bool publish);
};

// These PC vtables differ at setup (83) or the render-state hook (84).
class ImageSpaceShaderNoise : public ImageSpaceShader
{
public:
    bool SetupPasses() override;
};

class ImageSpaceShaderFFTWrap : public ImageSpaceShader
{
public:
    bool SetupPasses() override;
};

class ImageSpaceShaderFFTWrapLast : public ImageSpaceShader
{
public:
    bool SetupPasses() override;
};

class ImageSpaceShaderWading : public ImageSpaceShader
{
public:
    void SetPassStates() override;
};

#ifndef _WIN64
static_assert(sizeof(ImageSpaceShader::Descriptor) == 0x4c, "PC shader path and nine macro pairs");
static_assert(offsetof(ImageSpaceShader, spPass) == 0x5c, "PC shader pass");
static_assert(offsetof(ImageSpaceShader, pTextures) + offsetof(NiTPrimitiveArray<ImageSpaceTexture*>, m_usMaxSize) == 0x9c, "PC stage capacity");
static_assert(offsetof(ImageSpaceShader, m_vertex) == 0xc4, "PC image-space vertex program");
static_assert(offsetof(ImageSpaceShader, m_pixel) == 0xc8, "PC image-space pixel program");
static_assert(sizeof(ImageSpaceShader) == 0xcc, "PC image-space shader");
#endif
