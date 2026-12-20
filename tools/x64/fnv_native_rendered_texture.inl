// 0x00a7fc00, 0x00ee8330 and their DX9 resource owners. The two texture
// types use the same buffer operations, with one or six retained surfaces.
#ifndef FNV64_NIPOINTER_INLINE_BODIES
#define FNV64_NIPOINTER_INLINE_BODIES
#endif
#include "NiStream.h"
#include <algorithm>
#include "NiDX9Renderer.h"
#include "BSShaderStage.h"
#include "NiRenderedCubeMap.h"
#include "NiPersistentSrcTextureRendererData.h"
#include "NiDX92DBufferData.h"
#include "NiRTTI.h"
#include "fnv_dx9_render_texture.h"
#include "fnv_dx9_pixel_format.h"

NiRTTI NiRenderedTexture_ms_RTTI("NiRenderedTexture", &NiTexture::ms_RTTI);
NiRTTI NiRenderedCubeMap_ms_RTTI("NiRenderedCubeMap", &NiRenderedTexture_ms_RTTI);
bool NiRenderedTexture::ms_bUseMipMaps = true;
bool NiRenderedTexture::ms_bUseDepthBuffer = false;
D3DFORMAT NiRenderedTexture::ms_eDepthStencilFormat = D3DFMT_UNKNOWN;
NiRenderedTexture::NiRenderedTexture() throw()
    : uiAliasOffset(0), pAliasTexture(nullptr), eMSAA(Ni2DBuffer::MULTISAMPLE_NONE),
      bRenderedTexture(false), bForceD3DFormat(false), m_ePixelFormat(D3DFMT_UNKNOWN) {}
NiRenderedTexture::~NiRenderedTexture() = default;
const NiRTTI* NiRenderedTexture::GetRTTI() const { return &NiRenderedTexture_ms_RTTI; }
NiRTTI* NiRenderedTexture::GetType() { return &NiRenderedTexture_ms_RTTI; }
unsigned NiRenderedTexture::GetWidth() { return m_spRenderTargetBuffer.m_pObject ? m_spRenderTargetBuffer->GetWidth() : 0; }
unsigned NiRenderedTexture::GetHeight() { return m_spRenderTargetBuffer.m_pObject ? m_spRenderTargetBuffer->GetHeight() : 0; }
Ni2DBuffer* NiRenderedTexture::vf41() { return m_spRenderTargetBuffer.m_pObject; }

NiRenderedCubeMap::NiRenderedCubeMap() throw() : m_eFace(0), m_ppCubeMapFaces{} {}
NiRenderedCubeMap::~NiRenderedCubeMap() = default;
const NiRTTI* NiRenderedCubeMap::GetRTTI() const { return &NiRenderedCubeMap_ms_RTTI; }
unsigned NiRenderedCubeMap::GetWidth() { return m_ppCubeMapFaces[0].m_pObject ? m_ppCubeMapFaces[0]->GetWidth() : 0; }
unsigned NiRenderedCubeMap::GetHeight() { return m_ppCubeMapFaces[0].m_pObject ? m_ppCubeMapFaces[0]->GetHeight() : 0; }

namespace {
class NativeRenderData final : public NiTexture::RendererData
{
public:
    FnvStartup::DX9RenderTexture image;
    bool isCube = false;
    NativeRenderData(unsigned width, unsigned height, D3DFORMAT format)
    {
        unk08 = 0;
        unk0C = width;
        unk10 = height;
        FnvStartup::InitDX9PixelFormat(format, m_kPixelFormat);
        std::fill_n(DegradePriorityRange, sizeof(DegradePriorityRange), static_cast<unsigned char>(0));
        DegradePriorityRange[0] = DegradePriorityRange[1] = DegradePriorityRange[2] = 0xff;
    }
    const NiRTTI* GetRTTI() const override
    {
        static const NiRTTI type("NiDX9RenderedTextureData", &NiObject::ms_RTTI);
        static const NiRTTI cubeType("NiDX9RenderedCubeMapData", &type);
        return isCube ? &cubeType : &type;
    }
};

bool BindNativeTexture(IDirect3DDevice9& device, NiRenderedTexture* texture,
                       Ni2DBuffer::MultiSamplePreference preference, NiRenderedCubeMap* cube, D3DPOOL utilityPool)
{
    if (!texture || !texture->GetWidth() || !texture->GetHeight())
        return false;
    auto format = texture->bForceD3DFormat ? texture->m_ePixelFormat : D3DFMT_A8R8G8B8;
    auto data = std::make_unique<NativeRenderData>(texture->GetWidth(), texture->GetHeight(), format);
    data->isCube = cube != nullptr;
    auto& image = data->image;
    if (!image.Create(device, texture->GetWidth(), texture->GetHeight(), format,
                      cube != nullptr, texture->bRenderedTexture, preference, utilityPool == D3DPOOL_DEFAULT))
        return false;
    // Stage every face before changing an existing texture. A missing face
    // or allocation failure must leave the previous image and bindings intact.
    std::array<std::unique_ptr<NiDX92DBufferData>, 6> surfaces;
    const unsigned count = cube ? 6u : 1u;
    for (unsigned i = 0; i < count; ++i)
    {
        auto* buffer = cube ? cube->m_ppCubeMapFaces[i].m_pObject : texture->m_spRenderTargetBuffer.m_pObject;
        if (!buffer)
            return false;
        auto surface = std::make_unique<NiDX92DBufferData>();
        surface->m_pkPixelFormat = new NiPixelFormat(data->m_kPixelFormat);
        surface->m_pkBuffer = buffer;
        surface->m_eMSAAPref = preference;
        surface->m_uiMSAAType = preference ? 1u << preference : 0;
        surface->m_pkSurface = image.faces[i].release();
        surface->m_pkMSAASurface = image.multisample.release();
        surfaces[i] = std::move(surface);
    }
    for (unsigned i = 0; i < count; ++i)
    {
        auto* buffer = surfaces[i]->m_pkBuffer;
        buffer->SetRendererData(surfaces[i].release());
    }
    texture->SetRendererData(data.release());
    return true;
}
} // namespace

IDirect3DBaseTexture9* BSStageState::GetRenderTarget(NiTexture& texture)
{
    auto* data = dynamic_cast<NativeRenderData*>(texture.m_pkRendererData);
    return data ? data->image.texture.get() : nullptr;
}

bool NiDX9Renderer::CreateRenderedTexture(NiRenderedTexture* texture, Ni2DBuffer::MultiSamplePreference preference)
{
    const auto pool = m_useD3D9Ex ? D3DPOOL_DEFAULT : D3DPOOL_MANAGED;
    return pD3DDevice && BindNativeTexture(*pD3DDevice, texture, preference, nullptr, pool);
}

NiRenderedCubeMap* NiRenderedCubeMap::Create_00ee8330(unsigned side, NiRenderer* renderer,
                                                       NiTexture::TextureFormatPreferences& prefs)
{
    if (!renderer || !side || (side & (side - 1)))
        return nullptr;
    std::unique_ptr<NiRenderedCubeMap> cube(new NiRenderedCubeMap);
    cube->m_kFormatPrefs = prefs;
    for (auto& face : cube->m_ppCubeMapFaces)
        face = Ni2DBuffer::Create(side, side);
    cube->bForceD3DFormat = ms_bUseDepthBuffer;
    cube->m_ePixelFormat = ms_eDepthStencilFormat;
    cube->bRenderedTexture = ms_bUseMipMaps;
    auto* device = static_cast<NiDX9Renderer*>(renderer)->pD3DDevice;
    if (!device || !BindNativeTexture(*device, cube.get(), Ni2DBuffer::MULTISAMPLE_NONE,
                                      cube.get(), D3DPOOL_DEFAULT))
        return nullptr;
    return cube.release();
}
