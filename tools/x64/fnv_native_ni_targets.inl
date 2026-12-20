#include "NiDepthStencilBuffer.h"
#include "NiRenderer.h"
#include "NiRenderTargetGroup.h"
#include "NiRTTI.h"
#include "NiTPrimitiveArray.h"
#include <utility>

void AppendNativeViewerTitle(NiViewerStringsArray*, const NiRTTI&);
const NiRTTI Ni2DBuffer::ms_RTTI("Ni2DBuffer", &NiObject::ms_RTTI);
NiRTTI NiDepthStencilBuffer_ms_RTTI("NiDepthStencilBuffer", &Ni2DBuffer::ms_RTTI);
NiRTTI NiRenderTargetGroup_ms_RTTI("NiRenderTargetGroup", &NiObject::ms_RTTI);

Ni2DBuffer::Ni2DBuffer() throw() : m_uiWidth(0), m_uiHeight(0), m_spRendererData(nullptr) {}
Ni2DBuffer::~Ni2DBuffer() { SetRendererData(nullptr); }
Ni2DBuffer::RendererData::RendererData() throw()
    : m_pkBuffer(nullptr), m_pkPixelFormat(nullptr), m_eMSAAPref(MULTISAMPLE_NONE) {}
Ni2DBuffer::RendererData::~RendererData() = default;
void* Ni2DBuffer::RendererData::vf02() { return nullptr; } // 0x00e7cd40
void Ni2DBuffer::RendererData::DecRefCount() { NiRefObject::DecRefCount(); }
const NiRTTI* Ni2DBuffer::GetRTTI() const { return &ms_RTTI; }
const NiRTTI* Ni2DBuffer::GetType() const { return GetRTTI(); }
bool Ni2DBuffer::IsKindOfType(const NiRTTI* target) const
{
    for (auto* type = GetRTTI(); type; type = type->m_pkBaseRTTI)
        if (type == target)
            return true;
    return false;
}
void Ni2DBuffer::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiObject::GetViewerStrings(strings);
    AppendNativeViewerTitle(strings, ms_RTTI);
}

void Ni2DBuffer::SetRendererData(RendererData* data)
{
    auto* previous = static_cast<RendererData*>(m_spRendererData);
    if (previous == data)
        return;
    if (data)
        data->IncRefCount();
    m_spRendererData = data;
    if (previous)
    {
        if (previous->m_pkBuffer == this)
            previous->m_pkBuffer = nullptr;
        previous->DecRefCount();
    }
}

Ni2DBuffer* Ni2DBuffer::Create(unsigned width, unsigned height)
{
    auto* buffer = new Ni2DBuffer;
    buffer->m_uiWidth = width;
    buffer->m_uiHeight = height;
    return buffer;
}

Ni2DBuffer* Ni2DBuffer::Create(unsigned width, unsigned height, RendererData* data)
{
    if (!data || !data->m_pkPixelFormat)
        return nullptr;
    auto* buffer = Create(width, height);
    buffer->SetRendererData(data);
    return buffer;
}

NiDepthStencilBuffer::NiDepthStencilBuffer() throw() = default;
NiDepthStencilBuffer::~NiDepthStencilBuffer() = default;
const NiRTTI* NiDepthStencilBuffer::GetRTTI() const { return &NiDepthStencilBuffer_ms_RTTI; }

NiDepthStencilBuffer* CreateDepthStencilBuffer(unsigned width, unsigned height, Ni2DBuffer::RendererData* data)
{
    auto* depth = new NiDepthStencilBuffer;
    depth->m_uiWidth = width;
    depth->m_uiHeight = height;
    depth->SetRendererData(data);
    return depth;
}

NiRenderTargetGroup::RendererData::~RendererData() = default;
NiRenderTargetGroup::NiRenderTargetGroup() = default; // 0x00ee8500
NiRenderTargetGroup::~NiRenderTargetGroup()
{
    delete m_pkRendererData;
    if (m_depth)
        m_depth->DecRefCount();
    for (unsigned slot = 4; slot > 0; --slot)
        if (m_colors[slot - 1])
            m_colors[slot - 1]->DecRefCount();
}
NiRenderTargetGroup* NiRenderTargetGroup::Create(unsigned count, unsigned maximum)
{
    if (count > maximum || count > 4)
        return nullptr;
    auto* group = new NiRenderTargetGroup;
    group->m_uiNumBuffers = count;
    return group;
}

const NiRTTI* NiRenderTargetGroup::GetRTTI() const { return &NiRenderTargetGroup_ms_RTTI; }
void NiRenderTargetGroup::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiObject::GetViewerStrings(strings);
    AppendNativeViewerTitle(strings, NiRenderTargetGroup_ms_RTTI);
}

Ni2DBuffer* NiRenderTargetGroup::GetBuffer_00ee84f0(unsigned slot) const
{
    return slot < 4 ? m_colors[slot] : nullptr;
}
unsigned NiRenderTargetGroup::GetWidth(unsigned slot) const
{
    auto* buffer = GetBuffer_00ee84f0(slot);
    return buffer ? buffer->GetWidth() : 0;
}
unsigned NiRenderTargetGroup::GetHeight(unsigned slot) const
{
    auto* buffer = GetBuffer_00ee84f0(slot);
    return buffer ? buffer->GetHeight() : 0;
}
int NiRenderTargetGroup::GetDepthStencilWidth() const { return m_depth ? m_depth->GetWidth() : 0; }
int NiRenderTargetGroup::GetDepthStencilHeight() const { return m_depth ? m_depth->GetHeight() : 0; }
const NiPixelFormat* NiRenderTargetGroup::vf39(unsigned slot)
{
    auto* data = static_cast<Ni2DBuffer::RendererData*>(GetBufferRendererData(slot));
    return data ? data->m_pkPixelFormat : nullptr;
}
const NiPixelFormat* NiRenderTargetGroup::GetPixelFormat() const
{
    auto* data = static_cast<Ni2DBuffer::RendererData*>(vf51());
    return data ? data->m_pkPixelFormat : nullptr;
}
unsigned NiRenderTargetGroup::vf41() { return m_uiNumBuffers; }
NiRenderTargetGroup::RendererData* NiRenderTargetGroup::vf45() { return m_pkRendererData; }
bool NiRenderTargetGroup::vf46() { return bResolveDepth; }
NiRenderTargetGroup::RendererData* NiRenderTargetGroup::vf48() { return m_pkRendererData; }
void NiRenderTargetGroup::SetResolveDepthBufferMode(bool value) { bResolveDepth = value; }
void NiRenderTargetGroup::SetRendererData_00ee8460(RendererData* data)
{
    if (data != m_pkRendererData)
        delete std::exchange(m_pkRendererData, data);
}
bool NiRenderTargetGroup::SetColorBuffer(Ni2DBuffer* buffer, unsigned slot)
{
    SetRendererData_00ee8460(nullptr); // the PC invalidates even an out-of-range bind
    if (slot >= m_uiNumBuffers)
        return false;
    if (buffer != m_colors[slot])
    {
        if (buffer)
            buffer->IncRefCount();
        if (auto* previous = std::exchange(m_colors[slot], buffer))
            previous->DecRefCount();
    }
    return true;
}
bool NiRenderTargetGroup::SetDepthStencilBuffer(NiDepthStencilBuffer* buffer)
{
    SetRendererData_00ee8460(nullptr);
    if (buffer != m_depth)
    {
        if (buffer)
            buffer->IncRefCount();
        if (auto* previous = std::exchange(m_depth, buffer))
            previous->DecRefCount();
    }
    return true;
}
void* NiRenderTargetGroup::GetBufferRendererData(unsigned slot) const
{
    const auto* buffer = GetBuffer_00ee84f0(slot);
    return buffer ? buffer->m_spRendererData : nullptr;
}
void* NiRenderTargetGroup::vf51() const { return m_depth ? m_depth->m_spRendererData : nullptr; }
void* NiRenderTargetGroup::FUN_00ee87e0(unsigned flags)
{
    if (flags & 1)
        delete this;
    else
        this->~NiRenderTargetGroup();
    return this;
}

NiRenderTargetGroup* CreateShaderLevel(unsigned count, NiRenderer* renderer)
{
    return renderer ? NiRenderTargetGroup::Create(count, renderer->GetMaxBuffersPerRenderTargetGroup()) : nullptr;
}
