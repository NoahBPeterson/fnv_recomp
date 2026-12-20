"""Replace the Xbox/pointer-width buffer views with the PC Gamebryo types."""

import re

from x64_startup_objects import drop_functions

def port_targets(source, path):
    if path in {'src/bsshader/imagespaceeffectwaterfft.cpp', 'src/bsshader/imagespaceeffectsunbeams.cpp'}:
        return re.sub(r'reinterpret_cast<unsigned int>\((.*->vf36\(0\))\)', r'\1', source)
    if path == 'include/NiRenderTargetGroup.h':
        return '''#pragma once

#include "NiObject.h"
#include "NiMemObject.h"
#include "NiAVObject.h"

class Ni2DBuffer;
class NiDepthStencilBuffer;
class NiPixelFormat;

// PC class, not the Xbox texture-resolve layout. Slots 35-51 follow
// the game's table at 0x011010ec; member addresses are native.
class NiRenderTargetGroup : public NiObject
{
public:
    class RendererData;
    NiRenderTargetGroup();
    ~NiRenderTargetGroup() override;
    NiRenderTargetGroup(const NiRenderTargetGroup&) = delete;
    NiRenderTargetGroup& operator=(const NiRenderTargetGroup&) = delete;
    const NiRTTI* GetRTTI() const override;
    void GetViewerStrings(NiViewerStringsArray*) override;
    static NiRenderTargetGroup* Create(unsigned count, unsigned maximum);
    void* FUN_00ee87e0(unsigned flags);

    virtual unsigned GetWidth(unsigned slot) const;
    virtual unsigned GetHeight(unsigned slot) const;
    unsigned Unk_23(unsigned slot) const { return GetWidth(slot); }
    unsigned vf36(unsigned slot) const { return GetHeight(slot); }
    virtual int GetDepthStencilWidth() const;
    virtual int GetDepthStencilHeight() const;
    virtual const NiPixelFormat* vf39(unsigned slot);
    virtual const NiPixelFormat* GetPixelFormat() const;
    virtual unsigned vf41();
    virtual bool SetColorBuffer(Ni2DBuffer*, unsigned slot);
    virtual bool SetDepthStencilBuffer(NiDepthStencilBuffer*);
    virtual Ni2DBuffer* GetBuffer_00ee84f0(unsigned slot) const;
    virtual RendererData* vf45();
    virtual bool vf46();
    virtual void SetResolveDepthBufferMode(bool);
    virtual RendererData* vf48();
    virtual void SetRendererData_00ee8460(RendererData*);
    virtual void* GetBufferRendererData(unsigned slot) const;
    virtual void* vf51() const;

    NiDepthStencilBuffer* GetDepthStencilBuffer() const { return m_depth; }

private:
    bool bResolveDepth = false;
    Ni2DBuffer* m_colors[4]{};
    unsigned m_uiNumBuffers = 0;
    NiDepthStencilBuffer* m_depth = nullptr;
    RendererData* m_pkRendererData = nullptr;
};

#include "NiRenderTargetGroup_RendererData.h"
'''
    if path == 'include/Ni2DBuffer.h':
        return source.replace('    Ni2DBuffer() throw();', '''    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    void GetViewerStrings(NiViewerStringsArray*) override;

    Ni2DBuffer() throw();''')
    if path == 'include/NiDepthStencilBuffer.h':
        return source.replace('    virtual ~NiDepthStencilBuffer();', '''    virtual ~NiDepthStencilBuffer();
    const NiRTTI* GetRTTI() const override;''')
    if path == 'include/NiDX92DBufferData.h':
        return source.replace(': m_pkSurface(0)', ': m_pkSurface(nullptr), m_pkMSAASurface(nullptr), m_uiMSAAType(0)')
    if path == 'include/NiDX9OnscreenBufferData.h':
        start = source.index('struct _D3DPRESENT_PARAMETERS_')
        end = source.index('// Abstract base', start)
        return source[:start] + '''#ifndef _d3d9TYPES_H_
''' + source[start:end] + '#endif\n\n' + source[end:]
    if path == 'src/gamebryo2.2/corelibs/nimain/nirendertargetgroup.cpp':
        return '#include "fnv_native_ni_targets.inl"\n'
    if path == 'src/gamebryo2.2/corelibs/nimain/nipixelformat.cpp':
        return drop_functions(source, r'(?m)^NiPixelFormat::NiPixelFormat\(\)\s*\{') + '\n#include "fnv_native_nipixelformat.inl"\n'
    if path == 'src/gamebryo2.2/corelibs/nimain/nidepthstencilbuffer.cpp':
        return source.replace('extern const NiRTTI NiDepthStencilBuffer_ms_RTTI;',
                              'extern NiRTTI NiDepthStencilBuffer_ms_RTTI;')
    if path == 'src/gamebryo2.2/corelibs/nimain/ni2dbuffer.cpp':
        return '#include "fnv_native_ni2dbuffer_ops.inl"\n'
    if path == 'src/staging/blk_00a80000_o2.cpp':
        return drop_functions(source, r'(?m)^(?:void Ni2DBuffer::SetRendererData\(|Ni2DBuffer\* Ni2DBuffer::Create\('
                              r'|NiDepthStencilBuffer\* CreateDepthStencilBuffer\(|__forceinline NiDepthStencilBuffer::'
                              r'NiDepthStencilBuffer\()[^{};]+\{')
    if path == 'src/gamebryo2.2/corelibs/nimain/nisingleshadermaterial.cpp':
        return drop_functions(source, r'(?m)^inline NiDepthStencilBuffer::NiDepthStencilBuffer\(\) throw\(\)\s*\{')
    if path == 'src/gamebryo2.2/corelibs/nimain/nitexturingproperty.cpp':
        return drop_functions(source, r'(?m)^bool NiDX92DBufferData::SetRenderTarget\([^{};]+\{')
    if path == 'src/gamebryo2.2/corelibs/niconsolerenderer/nid3dpass.cpp':
        return drop_functions(source, r'(?m)^inline Ni2DBuffer::RendererData::RendererData\(\)[^{};]+\{')
    if path == 'src/staging/blk_00e60000_o2.cpp':
        return drop_functions(source, r'(?m)^(?:inline Ni2DBuffer::RendererData::RendererData\(\)|'
                              r'NiDX9Implicit(?:DepthStencil)?BufferData\* __cdecl NiDX9Implicit(?:DepthStencil)?'
                              r'BufferData::Create\()[^{};]+\{')
    return source
