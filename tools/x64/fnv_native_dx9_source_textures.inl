// The source-data path shared by the native renderer and the component test.
#include "fnv_dx9_texture_upload.h"
#include "fnv_dx9_texture_formats.h"
#include "NiPersistentSrcTextureRendererData.h"
#include "NiSourceTexture.h"
#include "NiRTTI.h"
#include <algorithm>
#include <memory>

namespace FnvStartup {
template <class T> struct ReleaseNiReference {
    void operator()(T* value) const { value->NiRefObject::DecRefCount(); }
};
template <class T> using TextureReference = std::unique_ptr<T, ReleaseNiReference<T>>;

template <class T> TextureReference<T> RetainTextureObject(T* value)
{
    if (value)
        value->NiRefObject::IncRefCount();
    return TextureReference<T>(value);
}

class NativeDX9SourceTextureData final : public NiTexture::RendererData
{
public:
    NativeDX9SourceTextureData(const NiPixelData& source, DX9Texture&& texture)
        : m_texture(std::move(texture)), m_revision(source.m_uiRevID),
          m_palette(RetainTextureObject(static_cast<NiPalette*>(source.m_spPalette.value))),
          m_paletteRevision(m_palette ? m_palette->m_uiRevID : 0)
    {
        unk08 = 0;
        unk0C = source.GetWidth();
        unk10 = source.GetHeight();
        m_kPixelFormat = source.m_kPixelFormat;
        std::fill_n(DegradePriorityRange, sizeof(DegradePriorityRange), static_cast<unsigned char>(0));
        DegradePriorityRange[0] = DegradePriorityRange[1] = DegradePriorityRange[2] = 0xff;
    }
    const NiRTTI* GetRTTI() const override { return &ms_RTTI; }
    IDirect3DTexture9* Texture() const { return m_texture.get(); }

    // PC 00e90b10 -> NiDX9SourceTextureData vslot 45 (00e689d0).
    // Keep the original texture object: pass caches may still hold it.
    bool Refresh(IDirect3DDevice9& device, const NiSourceTexture& source)
    {
        const auto* pixels = source.m_spSrcPixelData.m_pObject;
        if (source.m_bStatic || !pixels)
            return true;
        auto* palette = static_cast<NiPalette*>(pixels->m_spPalette.value);
        const bool paletteChanged = palette &&
            (palette != m_palette.get() || palette->m_uiRevID != m_paletteRevision);
        if (pixels->m_uiRevID == m_revision && !paletteChanged)
            return true;

        // Only native-format 2D uploads are supported here. A converted image
        // or a resized resource must go through the creation path.
        D3DSURFACE_DESC desc{};
        if (!m_texture || FAILED(m_texture->GetLevelDesc(0, &desc)) || !pixels->m_pucPixels ||
            pixels->m_uiFaces != 1 || pixels->m_uiMipmapLevels != m_texture->GetLevelCount() ||
            desc.Width != pixels->GetWidth() || desc.Height != pixels->GetHeight() ||
            desc.Format != static_cast<D3DFORMAT>(pixels->m_kPixelFormat.m_uiRendererHint))
            return false;
        if (desc.Pool == D3DPOOL_DEFAULT)
        {
            auto stage = NewDX9Texture(device, *pixels, D3DPOOL_SYSTEMMEM);
            if (!stage || !WriteDX9Levels(*stage, *pixels) ||
                FAILED(device.UpdateTexture(stage.get(), m_texture.get())))
                return false;
        }
        else if (desc.Pool != D3DPOOL_MANAGED || !WriteDX9Levels(*m_texture, *pixels))
            return false;

        // Don't mark a failed transfer as synchronized.
        if (paletteChanged)
        {
            m_palette = RetainTextureObject(palette);
            m_paletteRevision = palette->m_uiRevID;
        }
        m_revision = pixels->m_uiRevID;
        return true;
    }

private:
    const static NiRTTI ms_RTTI;
    DX9Texture m_texture;
    unsigned m_revision;
    TextureReference<NiPalette> m_palette;
    unsigned m_paletteRevision;
};

const NiRTTI NativeDX9SourceTextureData::ms_RTTI("NiDX9SourceTextureData", &NiObject::ms_RTTI);

bool AttachDX9SourceTexture(IDirect3DDevice9& device, bool useEx, NiSourceTexture& source)
{
    const auto* pixels = source.m_spSrcPixelData.m_pObject;
    if (!pixels)
        return false;
    auto texture = UploadDX9Texture(device, useEx, *pixels);
    if (!texture)
        return false;
    source.SetRendererData(new NativeDX9SourceTextureData(*pixels, std::move(texture)));
    return true;
}

struct RendererTextureDefaults {
    DX9TextureFormats formats;
    std::array<TextureReference<NiPixelData>, 4> white;
    TextureReference<NiSourceTexture> clipper;
    unsigned fallbackSlot = 0;
};

std::unique_ptr<RendererTextureDefaults> CreateRendererTextureDefaults(IDirect3D9& api,
    IDirect3DDevice9& device, unsigned adapter, D3DDEVTYPE type, D3DFORMAT frameFormat, bool useEx)
{
    auto defaults = std::make_unique<RendererTextureDefaults>();
    if (!defaults->formats.Initialize(api, adapter, type, frameFormat))
        return nullptr;
    // 0x00e6c550: one 4x4 all-white image for each supported table.
    for (unsigned table = 0; table < defaults->white.size(); ++table)
        if (const auto* format = defaults->formats.Preferred(table))
        {
            auto white = RetainTextureObject(new NiPixelData(4, 4, *format, 1, 1));
            std::memset(white->GetPixels(), 0xff, white->GetSizeInBytes(0));
            defaults->white[table] = std::move(white);
        }
    // 0x00e6ec90: default 2D format and the black/white "Clipper Image".
    const auto& format = defaults->white[0]->m_kPixelFormat;
    defaults->fallbackSlot = format.m_uiExtraData;
    auto pixels = RetainTextureObject(new NiPixelData(2, 1, format, 1, 1));
    if (pixels->m_uiPixelStride != 2 && pixels->m_uiPixelStride != 4)
        return nullptr;
    auto* data = pixels->GetPixels();
    std::memset(data, 0, pixels->m_uiPixelStride);
    std::memset(data + pixels->m_uiPixelStride, 0xff, pixels->m_uiPixelStride);
    using Prefs = NiTexture::TextureFormatPreferences;
    // The renderer is not published yet. Never preload onto an older device.
    auto source = RetainTextureObject(NiSourceTexture::Create(pixels.get(), NiFixedString("Clipper Image"),
        {Prefs::PIX_DEFAULT, Prefs::NONE, Prefs::NO}, false));
    if (!source || !AttachDX9SourceTexture(device, useEx, *source))
        return nullptr;
    defaults->clipper = std::move(source);
    return defaults;
}

}

class NiDX9TextureManager : public NiRefObject // PC 0x00e90a80 constructor/0x00e90ac0 teardown
{
public:
    NiDX9TextureManager(IDirect3DDevice9& device, bool useEx) : m_device(device), m_useEx(useEx) { device.AddRef(); }
    ~NiDX9TextureManager() override { m_device.Release(); }
    bool Prepare(NiSourceTexture& source)
    {
        return source.m_pkRendererData || FnvStartup::AttachDX9SourceTexture(m_device, m_useEx, source);
    }

private:
    IDirect3DDevice9& m_device;
    bool m_useEx;
};
