#include "NiSourceTexture.h"
#include "NiImagePath.h"
#include "NiImageConverter.h"
#include "NiFile.h"
#include "NiPersistentSrcTextureRendererData.h"
#include "NiPixelData.h"
#include "NiRTTI.h"
#include "NiViewerStrings.h"
#include "fnv_native_stream_bytes.h"
#include "fnv_native_stream_lock.h"
#include <memory>
#include <utility>

extern bool DAT_011a9594; // source-texture preloading
extern "C" { unsigned char DAT_011f4448 = 0; } // one shared discard-pixels flag (PC 0x011f4448)
namespace FnvStartup { bool UploadSourceTextureOnCurrentRenderer(NiSourceTexture&); }
void AppendNativeViewerTitle(NiViewerStringsArray*, const NiRTTI&);

namespace {
void AssignTextureString(NiFixedString& destination, char* handle)
{
    if (destination.m_kHandle == handle)
        return;
    NiGlobalStringTable::IncRefCount(handle);
    NiGlobalStringTable::DecRefCount(destination.m_kHandle);
    destination.m_kHandle = handle;
}

template <class T> void AssignTextureObject(NiPointer<T>& destination, T* object)
{
    if (destination.m_pObject == object)
        return;
    if (object)
        object->NiRefObject::IncRefCount();
    if (auto* previous = std::exchange(destination.m_pObject, object))
        previous->NiRefObject::DecRefCount();
}
}

// NiPointer<NiSourceTexture> users outside NiMain need both entry points;
// the counter and zero-reference dispatch still belong to NiRefObject.
void NiSourceTexture::IncRefCount() { NiRefObject::IncRefCount(); }
void NiSourceTexture::DecRefCount() { NiRefObject::DecRefCount(); }

void NiSourceTexture::SetTexturePath(const NiFixedString& name)
{
    AssignTextureString(m_kFilename, name.m_kHandle);
    if (name.m_kHandle)
        NiStandardizeFilePath(&m_kFilename);
    NiImagePath::ConvertFilenameToPlatformSpecific(m_kFilename, m_kPlatformFilename);
}

const NiRTTI* NiSourceTexture::GetRTTI() const { return &ms_RTTI; }

NiSourceTexture::NiSourceTexture() throw() // PC 0x00a5fc10
    : m_bStatic(true), m_bLoadDirectToRendererHint(true), m_bSrcRendererDataIsPersistent(false), cLooked(0), m_pFile(nullptr)
{
    m_spPersistentSrcRendererData.m_pObject = nullptr;
    m_spSrcPixelData.m_pObject = nullptr;
}

NiSourceTexture::~NiSourceTexture()
{
    SetAppPixelData(nullptr);
    AssignTextureObject(m_spPersistentSrcRendererData, static_cast<NiPersistentSrcTextureRendererData*>(nullptr));
    delete m_pFile;
}

// @fnv 0x00a60070
NiObject* NiSourceTexture::CreateObject()
{
    return new NiSourceTexture;
}

// @fnv 0x00a5fe30
NiSourceTexture* NiSourceTexture::Create(NiFile* file, const char* name,
                                         const TextureFormatPreferences& prefs, bool directToRenderer)
{
    auto texture = std::make_unique<NiSourceTexture>();
    texture->m_kFormatPrefs = prefs;
    texture->m_bLoadDirectToRendererHint = directToRenderer;
    texture->m_pFile = file;
    if (name)
        texture->SetTexturePath(NiFixedString(name));
    if (DAT_011a9594 && !texture->CreateRendererData())
        return nullptr;
    return texture.release();
}

// @fnv 0x00a5ff10
NiSourceTexture* NiSourceTexture::Create(NiPixelData* pixels, const char* name, const TextureFormatPreferences& prefs)
{
    auto texture = std::make_unique<NiSourceTexture>();
    texture->m_kFormatPrefs = prefs;
    texture->SetAppPixelData(pixels);
    if (name)
        texture->SetTexturePath(NiFixedString(name));
    if (DAT_011a9594 && !texture->CreateRendererData())
        return nullptr;
    return texture.release();
}

NiSourceTexture* NiSourceTexture::Create(NiPixelData* pixels, const NiFixedString& name,
                                         const TextureFormatPreferences& prefs, bool preload)
{
    auto texture = std::make_unique<NiSourceTexture>();
    texture->m_kFormatPrefs = prefs;
    texture->SetAppPixelData(pixels);
    texture->SetTexturePath(name);
    if (preload && !texture->CreateRendererData())
        return nullptr;
    return texture.release();
}

NiSourceTexture* NiSourceTexture::Create(const NiFixedString& name, TextureFormatPreferences& prefs,
                                         bool directToRenderer, bool persistent)
{
    auto texture = std::make_unique<NiSourceTexture>();
    texture->m_kFormatPrefs = prefs;
    texture->m_bLoadDirectToRendererHint = directToRenderer;
    texture->m_bSrcRendererDataIsPersistent = persistent;
    texture->SetTexturePath(name);
    if (DAT_011a9594 && !texture->CreateRendererData())
        return nullptr;
    return texture.release();
}

void NiSourceTexture::SetAppPixelData(NiPixelData* pixels) { AssignTextureObject(m_spSrcPixelData, pixels); }
void NiSourceTexture::DestroyAppPixelData() { SetAppPixelData(nullptr); }

void NiSourceTexture::LoadPixelDataFromFile()
{
    if (!m_kFilename.m_kHandle || m_spSrcPixelData.m_pObject || m_spPersistentSrcRendererData.m_pObject)
        return;
    if (auto* converter = NiImageConverter::GetSharedImageConverter())
        SetAppPixelData(converter->ReadImage(m_kPlatformFilename.m_kHandle, nullptr, nullptr));
}

bool NiSourceTexture::CreateRendererData()
{
    std::unique_ptr<NiFile> sourceFile(std::exchange(m_pFile, nullptr));
    if (m_pkRendererData)
        return true;
    if (!FnvStartup::UploadSourceTextureOnCurrentRenderer(*this))
        return false;
    if (DAT_011f4448 && m_bStatic)
        DestroyAppPixelData();
    return true;
}

unsigned NiSourceTexture::GetWidth()
{
    if (m_pkRendererData)
        return NiTexture::GetWidth();
    if (auto* data = m_spPersistentSrcRendererData.m_pObject)
        return data->GetWidth();
    const auto* pixels = m_spSrcPixelData.m_pObject;
    return pixels && pixels->m_uiMipmapLevels ? pixels->GetWidth() : 0;
}

unsigned NiSourceTexture::GetHeight()
{
    if (m_pkRendererData)
        return NiTexture::GetHeight();
    if (auto* data = m_spPersistentSrcRendererData.m_pObject)
        return data->GetHeight();
    const auto* pixels = m_spSrcPixelData.m_pObject;
    return pixels && pixels->m_uiMipmapLevels ? pixels->GetHeight() : 0;
}

const NiFixedString& NiSourceTexture::GetPath() const { return m_kFilename; }
const NiFixedString& NiSourceTexture::GetFilename() { return m_kFilename; }
void NiSourceTexture::Unk_23() // PC 0x00a60090: upload on renderer data marked for deferred load
{
    if (m_pkRendererData && (m_pkRendererData->DegradePriorityRange[3] == 2 ||
                            m_pkRendererData->DegradePriorityRange[3] == 3))
        m_pkRendererData->ReloadFromSource(*this);
}
void NiSourceTexture::Unk_24() // PC 0x00a60100: upload when the asynchronous decode finishes
{
    if (m_pkRendererData && m_pkRendererData->DegradePriorityRange[3] == 4)
        m_pkRendererData->FinishSourceLoad(*this);
}

// @fnv 0x00a5f9a0
void NiSourceTexture::LinkObject(NiStream& stream)
{
    NiObjectNET::LinkObject(stream);
    if (!stream.GetLinkID())
        return;
    auto* object = stream.GetLoadedObject();
    if (stream.m_uiNifFileVersion >= 0x14020004 && m_bSrcRendererDataIsPersistent)
    {
        // 00a5f860 releases before storing, then retains the selected link.
        m_spPersistentSrcRendererData = static_cast<NiPersistentSrcTextureRendererData*>(object);
        m_spSrcPixelData = static_cast<NiPixelData*>(nullptr);
    }
    else
    {
        m_spSrcPixelData = static_cast<NiPixelData*>(object);
        m_spPersistentSrcRendererData = static_cast<NiPersistentSrcTextureRendererData*>(nullptr);
    }
}

// @fnv 0x00a5fa50
void NiSourceTexture::PostLinkObject(NiStream&)
{
    if (!DAT_011a9594)
        return;
    std::lock_guard<std::recursive_mutex> guard(FnvNif::StreamObjectLock());
    // Cube maps override this slot. A failed upload does not fail the stream.
    CreateRendererData();
}

// @fnv 0x00a5fa90
bool NiSourceTexture::RegisterStreamables(NiStream& stream)
{
    if (!NiTexture::RegisterStreamables(stream))
        return false;
    // PC 00a5fab2 ignores this result, then returns the selected child's.
    stream.RegisterFixedString(m_kFilename);
    if (auto* persistent = m_spPersistentSrcRendererData.m_pObject)
        return persistent->RegisterStreamables(stream);
    auto* pixels = m_spSrcPixelData.m_pObject;
    return !pixels || pixels->RegisterStreamables(stream);
}

// @fnv 0x00a60600
void NiSourceTexture::SaveBinary(NiStream& stream)
{
    using FnvStartup::WriteStreamValue;
    NiObjectNET::SaveBinary(stream);
    const auto* persistent = m_spPersistentSrcRendererData.m_pObject;
    const auto* pixels = m_spSrcPixelData.m_pObject;
    WriteStreamValue(stream, static_cast<unsigned char>(!persistent && !pixels));
    stream.WriteFixedString(m_kFilename);
    stream.SaveLinkID(m_bSrcRendererDataIsPersistent ? static_cast<const NiObject*>(persistent) : pixels);
    WriteStreamValue(stream, m_kFormatPrefs.m_ePreferredPixelLayout);
    WriteStreamValue(stream, m_kFormatPrefs.m_eMipFlag);
    WriteStreamValue(stream, m_kFormatPrefs.m_eAlphaFormat);
    WriteStreamValue(stream, static_cast<unsigned char>(m_bStatic));
    WriteStreamValue(stream, static_cast<unsigned char>(m_bLoadDirectToRendererHint));
    WriteStreamValue(stream, static_cast<unsigned char>(m_bSrcRendererDataIsPersistent));
}

bool NiSourceTexture::IsEqual(NiObject* object) const
{
    if (!NiTexture::IsEqual(object))
        return false;
    const auto& other = *static_cast<const NiSourceTexture*>(object);
    const auto equalObjects = [](NiObject* a, NiObject* b) { return a == b || (a && b && a->IsEqual(b)); };
    return m_kFilename.m_kHandle == other.m_kFilename.m_kHandle &&
        m_kFormatPrefs.m_ePreferredPixelLayout == other.m_kFormatPrefs.m_ePreferredPixelLayout &&
        m_kFormatPrefs.m_eAlphaFormat == other.m_kFormatPrefs.m_eAlphaFormat &&
        m_kFormatPrefs.m_eMipFlag == other.m_kFormatPrefs.m_eMipFlag && m_bStatic == other.m_bStatic &&
        m_bLoadDirectToRendererHint == other.m_bLoadDirectToRendererHint &&
        m_bSrcRendererDataIsPersistent == other.m_bSrcRendererDataIsPersistent &&
        equalObjects(m_spSrcPixelData.m_pObject, other.m_spSrcPixelData.m_pObject) &&
        equalObjects(m_spPersistentSrcRendererData.m_pObject, other.m_spPersistentSrcRendererData.m_pObject);
}

// @fnv 0x00a60770
void NiSourceTexture::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiTexture::GetViewerStrings(strings);
    AppendNativeViewerTitle(strings, ms_RTTI);
    AppendViewerString(*strings, NiGetViewerString_00a7d5e0("File:", m_kPlatformFilename.m_kHandle));
}
