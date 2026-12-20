#include "NiPersistentSrcTextureRendererData.h"
#include "NiTextureRTTI.inl"
#include "NiViewerStrings.h"
#include <mutex>
#include <utility>

void AppendNativeViewerTitle(NiViewerStringsArray*, const NiRTTI&);

namespace {
std::mutex& TextureListLock() { static std::mutex lock; return lock; }
NiTexture* firstTexture;
NiTexture* lastTexture;
}

// @fnv 0x00a5fc00
const NiRTTI* NiTexture::GetRTTI() const { return &ms_RTTI; }

NiTexture::NiTexture() // 0x00a5fc19 and 0x00a5f7b0
    : m_kFormatPrefs{TextureFormatPreferences::PIX_DEFAULT, TextureFormatPreferences::ALPHA_DEFAULT,
          TextureFormatPreferences::MIP_DEFAULT}, m_pkRendererData(nullptr), m_pkPrev(nullptr), m_pkNext(nullptr)
{
    const std::lock_guard<std::mutex> lock(TextureListLock());
    m_pkPrev = lastTexture;
    if (lastTexture)
        lastTexture->m_pkNext = this;
    else
        firstTexture = this;
    lastTexture = this;
}

NiTexture::~NiTexture() // 0x00a5f800, native intrusive list
{
    SetRendererData(nullptr);
    const std::lock_guard<std::mutex> lock(TextureListLock());
    if (m_pkPrev)
        m_pkPrev->m_pkNext = m_pkNext;
    else
        firstTexture = m_pkNext;
    if (m_pkNext)
        m_pkNext->m_pkPrev = m_pkPrev;
    else
        lastTexture = m_pkPrev;
}

NiTexture* NiTexture::GetFirstTexture()
{
    // Borrowed snapshot only. Callers must separately keep the object alive.
    const std::lock_guard<std::mutex> lock(TextureListLock());
    return firstTexture;
}
void NiTexture::DeleteThis() { delete this; }
bool NiTexture::RegisterStreamables(NiStream& stream) { return NiObjectNET::RegisterStreamables(stream); }
void NiTexture::Unk_23() {} // PC 0x00a29680 (two inherited no-op file hooks)
void NiTexture::Unk_24() {}
unsigned NiTexture::GetWidth() { return m_pkRendererData ? m_pkRendererData->unk0C : 0; }
unsigned NiTexture::GetHeight() { return m_pkRendererData ? m_pkRendererData->unk10 : 0; }
const NiFixedString& NiTexture::GetPath() const { return m_kName; }
unsigned NiTexture::vf40()
{
    return m_pkRendererData ? m_pkRendererData->unk0C * m_pkRendererData->unk10 *
        (m_pkRendererData->m_kPixelFormat.m_ucBitsPerPixel / 8) : 0;
}
// @fnv 0x00a62a40
void NiTexture::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiObjectNET::GetViewerStrings(strings);
    AppendNativeViewerTitle(strings, ms_RTTI);
    const int state = m_pkRendererData ? m_pkRendererData->DegradePriorityRange[3] : 0;
    AppendViewerString(*strings, NiGetViewerString_00a7d4d0("State", state));
}
void NiTexture::SetRendererData(RendererData* data)
{
    if (data != m_pkRendererData)
        delete std::exchange(m_pkRendererData, data); // renderer data is owned, not an alias of the source's pixels
}

NiTexture::RendererData::~RendererData() = default;
void NiTexture::RendererData::vf35() {} // 0x00a89af0, shared renderer-data base hook
void NiTexture::RendererData::ReloadFromSource(NiSourceTexture&) {} // 0x00a89af0
void* NiTexture::RendererData::FinishSourceLoad(NiSourceTexture&) { return nullptr; } // 0x00e7cd40
