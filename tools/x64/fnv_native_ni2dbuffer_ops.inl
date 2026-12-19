#include "NiDepthStencilBuffer.h"
#include "NiRenderer.h"
#include "NiRTTI.h"

extern NiRTTI NiDepthStencilBuffer_ms_RTTI;
namespace FnvStartup { bool CreateAdditionalDepthBuffer(NiDepthStencilBuffer&, const NiPixelFormat&, unsigned); }

// PC 0x00a8f200. Only a depth buffer without renderer data requests a
// standalone depth surface. Implicit surfaces attach their data directly.
bool Ni2DBuffer::CreateRendererData(const NiPixelFormat& format, MultiSamplePreference samples)
{
    if (!m_spRendererData)
    {
        if (!IsKindOfType(&NiDepthStencilBuffer_ms_RTTI))
            return false;
        if (NiRenderer::ms_pRenderer)
            return FnvStartup::CreateAdditionalDepthBuffer(*static_cast<NiDepthStencilBuffer*>(this), format, samples);
    }
    return true;
}
bool Ni2DBuffer::CreateRendererData(const NiPixelFormat& format, unsigned samples)
{
    return CreateRendererData(format, static_cast<MultiSamplePreference>(samples));
}

bool Ni2DBuffer::CopyRectTo(Ni2DBuffer* dest, void* rect, unsigned x, unsigned y)
{
    auto* renderer = NiRenderer::ms_pRenderer;
    return renderer && m_spRendererData && dest && dest->m_spRendererData &&
        renderer->FastCopy(this, dest, static_cast<const NiRect<unsigned>*>(rect), x, y);
}
bool Ni2DBuffer::CopySurface(Ni2DBuffer* dest, void* srcRect, void* destRect, int preference)
{
    auto* renderer = NiRenderer::ms_pRenderer;
    return renderer && m_spRendererData && dest && dest->m_spRendererData &&
        renderer->Copy(this, dest, static_cast<NiRect<unsigned>*>(srcRect),
                       static_cast<NiRect<unsigned>*>(destRect), static_cast<unsigned>(preference));
}
