// In-memory PC legacy cube records. Use production stream, object, pixel,
// texture and search implementations; never substitute an image decoder.
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <mutex>
#include <thread>
#include <vector>
#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiStream.h"
#include "NiNode.h"
#include "NiCamera.h"
#include "BSShaderCamera.h"
#include "BSPreviousCamera.inl"
#include "NiDX9Renderer.h"
#include "BSShaderRenderer.h"
#include "SpeedTreeLeafConstants.h"
#include "ImageSpaceBlur.h"
#include "ScreenCustomSplatter.h"
#include "NiSourceCubeMap.h"
#include "NiPixelData.h"
#include "NiTextureTransform.h"
#include "NiTrigTables.h"
#include "NiTexturingProperty.h"
#include "BSShaderTextureDefaults.h"
#include "MemoryManager.h"
#include "NiFile.h"
#include "NiImageConverter.h"
#include "NiImagePath.h"
#include "NiFilename.h"
#include "NiSearchPath.h"
#include "NiPersistentSrcTextureRendererData.h"
#include "ni_controller_fixture.inl"
#include "ni_clone_maps_smoke.inl"
#include "NiExtraData.h"
#include "NiRTTI.h"
#include "NiViewerStrings.h"
#include "fnv_startup_scene.h"
#include <fnv_native_allocator.h>
#include "fnv_native_nistream.h"
#include "archive_nif_test_stream.inl"
#include "fnv_native_nipixelformat.inl"
#include "../../src/gamebryo2.2/corelibs/nimain/nipixelformat.inl"
#include "fnv_native_pixel_storage.inl"
#include "fnv_native_pixel_stream.inl"
#include "fnv_native_nitexture.inl"
#include "fnv_native_nisourcetexture.inl"

class BSShaderAccumulator;
class AnimIdle;
class NiCamera;
extern MemoryManager g_memoryManager;

// Only the save-file input is synthetic. The screenshot path uses the
// game reader's seek and read signatures, pixel layout and texture factory.
struct SaveLoadFile
{
    unsigned char bytes[25]{};
    unsigned position = 0;
    void SeekSet(int offset) { assert(offset == 7); position = offset; }
    unsigned Read(void* dst, unsigned n)
    {
        assert(position == 7 && n == 18);
        std::memcpy(dst, bytes + position, n);
        position += n;
        return n;
    }
};

void* _NiMalloc(unsigned);
NiRenderer* DAT_011f9508 = nullptr;
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include "../src/bsshader/imagespaceshaderparam_types_ImageSpaceShaderParam.h"
#include "ImageSpaceBlurTable.h"
#include "cube_stream_bodies.inl"

void CheckTextureViewer(NiObject*, NiTexture*, NiTexture*, NiTexture*);

// These operations are not part of an embedded, pre-10.3 cube.
bool DAT_011a9594 = false;
NiFixedString* DAT_011f34cc = nullptr;
void NiSourceTexture::LoadBinary(NiStream&) { std::abort(); }
NiImageConverter* NiImageConverter::GetSharedImageConverter() { std::abort(); }
unsigned NiPersistentSrcTextureRendererData::GetWidth(unsigned) const { std::abort(); }
unsigned NiPersistentSrcTextureRendererData::GetHeight(unsigned) const { std::abort(); }
namespace FnvStartup { bool UploadSourceTextureOnCurrentRenderer(NiSourceTexture&) { std::abort(); } }
#include "NiImagePath.inl"

struct Input final : NiBinaryStream
{
    std::vector<unsigned char> bytes;
    template<class T> void put(T value)
    {
        const auto* p = reinterpret_cast<const unsigned char*>(&value);
        bytes.insert(bytes.end(), p, p + sizeof(value));
    }
    Input()
    {
        m_pfnRead = [](NiBinaryStream* io, void* dst, unsigned bytes, unsigned* width, unsigned count)
        {
            auto& s = *static_cast<Input*>(io);
            assert(count == 1 && bytes % *width == 0 && s.GetPosition() + bytes <= s.bytes.size());
            std::memcpy(dst, s.bytes.data() + s.GetPosition(), bytes);
            return bytes;
        };
        m_pfnWrite = [](NiBinaryStream* io, const void* data, unsigned bytes, unsigned* width, unsigned count)
        {
            auto& s = *static_cast<Input*>(io);
            assert(count == 1 && bytes == *width && s.GetPosition() == s.bytes.size());
            const auto* p = static_cast<const unsigned char*>(data);
            s.bytes.insert(s.bytes.end(), p, p + bytes);
            return bytes;
        };
    }
};

static void CheckPixelStreamVersions()
{
    for (unsigned version : {0x0a00010au, 0x0a00010bu, 0x0a030002u, 0x0a030003u})
    {
        NiStream stream;
        stream.m_uiNifFileVersion = version;
        Input input;
        if (version < 0x0a030003)
        {
            input.put(NiPixelFormat::FORMAT_RGBA);
            for (unsigned mask : {0x1fu, 0x3e0u, 0x7c00u, 0x8000u})
                input.put(mask);
            input.put(16u);
            input.put(0x11111111u);
            input.put(0x22222222u);
            if (version >= 0x0a00010b)
                input.put(0x33333333u);
        }
        else
        {
            Input output;
            stream.m_pkOstr = &output;
            WritePixelFormat(stream, DAT_011aa330);
            stream.m_pkOstr = nullptr;
            input.bytes.swap(output.bytes);
        }
        input.put(0xf00d55aau);
        stream.m_pkIstr = &input;
        NiPixelFormat loaded;
        ReadPixelFormat(stream, loaded);
        assert(!std::memcmp(&loaded, &DAT_011aa330, sizeof(loaded)));
        unsigned marker{};
        FnvStartup::ReadStreamValue(stream, marker);
        assert(marker == 0xf00d55aau && input.GetPosition() == input.bytes.size());
        stream.m_pkIstr = nullptr;
    }
    std::puts("Win32 legacy pixels: 4 versions, 5551 mask quirk and adjacent records passed.");
}

// Use six different faces and three different level sizes. A seventh link
// belongs to a following record and must survive both passes unconsumed.
static void CheckCube(bool prefilled)
{
    NiStream stream;
    stream.m_uiNifFileVersion = 0x0a030005;
    auto factory = FnvNif::FindFactory("NiSourceCubeMap");
    assert(factory == &CreateNiSourceCubeMap);
    NiPointer<NiObject> owner = factory();
    auto* cube = dynamic_cast<NiSourceCubeMap*>(owner.m_pObject);
    assert(cube && !cube->m_spSrcPixelData.m_pObject && !cube->m_eFace);
    NiPixelFormat format;
    NiPointer<NiPixelData> source[6];
    Input io;
    io.put(0u); // empty fixed string
    io.put(0u); // no extra data
    io.put(0xffffffffu); // no controller
    io.put<unsigned char>(0); // embedded faces
    for (unsigned i = 0; i != 6; ++i)
    {
        io.put(1u);
        io.put<unsigned char>('A' + i);
        source[i] = new NiPixelData(4, 4, format, 3, 1);
        assert(stream.RegisterSaveObject(source[i]));
        for (unsigned m = 0; m != 3; ++m)
            std::memset(source[i]->GetPixels(m, 0), 16*i + m + 1, source[i]->GetSizeInBytes(m));
    }
    for (unsigned i = 0; i != 6; ++i)
        io.put(5u - i);
    io.put(2u); // layout
    io.put(1u); // mip flag
    io.put(0u); // alpha
    io.put<unsigned char>(1);
    io.put(3u);
    if (prefilled)
    {
        auto* p = source[1].m_pObject;
        cube->LoadFromPixelData(p, p, p, p, p, p);
    }
    auto* original = cube->m_spSrcPixelData.m_pObject;
    stream.m_pkIstr = &io;
    owner->LoadBinary(stream);
    assert(io.GetPosition() + 4 == io.bytes.size());
    assert(stream.m_kObjects.m_uiSize == 6 && stream.m_kLinkIDs.m_uiUsed == 7);
    assert(stream.m_kLinkIDBlocks.m_uiUsed == 2 && stream.m_kLinkIDBlocks.m_pBase[1] == 6);
    assert(cube->m_bStatic && cube->m_kFormatPrefs.m_ePreferredPixelLayout == 2 &&
           cube->m_kFormatPrefs.m_eMipFlag == 1 && cube->m_kFormatPrefs.m_eAlphaFormat == 0);
    stream.ReadLinkID();
    stream.m_pkIstr = nullptr;
    owner->LinkObject(stream);
    assert(stream.m_uiLinkIndex == 7 && stream.m_uiLinkBlockIndex == 2);
    assert(stream.GetLoadedObject() == source[3].m_pObject);
    auto* dst = cube->m_spSrcPixelData.m_pObject;
    assert(dst && dst->m_uiFaces == 6 && dst->m_uiMipmapLevels == 3);
    assert(!prefilled || dst == original);
    for (unsigned i = 0; i != 6; ++i)
    {
        assert(source[i]->GetRefCount() == 2);
        auto* src = source[prefilled ? 1 : 5 - i].m_pObject;
        for (unsigned m = 0; m != 3; ++m)
            assert(!std::memcmp(dst->GetPixels(m, i), src->GetPixels(m, 0), src->GetSizeInBytes(m)));
    }
    assert(cube->CreateRendererData() && !cube->m_pFile);
    assert(owner->GetRefCount() == 1 && dst->GetRefCount() == 1);
}

static void CheckMapTransforms()
{
    using Map = NiTexturingProperty::Map;
    InitTrigTables();
    TextureMapTransform seed;
    assert(seed.dirty && seed.method == 2 && seed.translate.x == 0 && seed.translate.y == 0);
    assert(seed.rotate == 0 && seed.scale.x == 1 && seed.scale.y == 1);
    assert(seed.center.x == .5f && seed.center.y == .5f);
    const auto& unit = seed.GetMatrix();
    assert(!seed.dirty && unit.m[0][0] == 1 && unit.m[1][1] == -1 && unit.m[1][2] == 1);
    seed.SetTranslate(seed.translate);
    seed.SetRotate(-0.0f);
    seed.SetScale(seed.scale);
    assert(!seed.dirty);
    NiPoint2 shift, scale;
    shift.x = .25f; shift.y = -.5f;
    scale.x = 2.f; scale.y = 3.f;
    seed.SetTranslate(shift);
    seed.SetScale(seed.scale);
    assert(seed.dirty);
    seed.GetMatrix();
    seed.SetScale(scale);
    assert(seed.dirty);
    seed.GetMatrix();
    seed.SetRotate(-.5f);
    assert(seed.dirty);
    const int index = static_cast<int>(512.0 / 6.283185307179586f * -.5f) & 511;
    for (int method = 0; method != 3; ++method)
    {
        TextureMapTransform t(shift, -.5f, scale, seed.center, method);
        assert(!t.dirty && t.matrix.m[2][2] == 1);
        assert(t.matrix.m[0][0] == DAT_011f4ae0[index] * scale.x);
        const float factor = method == 0 ? scale.x : method == 1 ? -scale.y : -scale.x;
        assert(t.matrix.m[1][0] == DAT_011f52e0[index] * factor);
        assert(t.IsDifferent(seed) == (method != 2));
    }
    assert(seed.dirty);
    NiPointer<NiSourceTexture> texture = new NiSourceTexture;
    {
        auto* transform = new TextureMapTransform;
        transform->SetTranslate(shift);
        transform->SetRotate(-.5f);
        transform->SetScale(scale);
        Map original(texture.m_pObject, 0, NiTexturingProperty::WRAP_S_WRAP_T,
                     NiTexturingProperty::FILTER_BILERP, transform);
        assert(original.m_uFlags == 0x3100 && original.GetClassID() == 0 && texture->GetRefCount() == 2);
        {
            Map copy(original);
            auto* dup = copy.m_pkTextureTransform;
            assert(texture->GetRefCount() == 3 && copy.m_spTexture.m_pObject == texture.m_pObject);
            assert(dup && dup != transform && !dup->dirty && transform->dirty && !dup->IsDifferent(*transform));
            dup->SetRotate(1.f);
            assert(dup->IsDifferent(*transform) && transform->rotate == -.5f);
        }
        assert(texture->GetRefCount() == 2);
    }
    assert(texture->GetRefCount() == 1);
    std::puts("Win32 maps: flag packing, reference counts, deep copy and 3 transform modes passed.");
}

static void CheckMapIO(unsigned version, unsigned char present)
{
    using Map = NiTexturingProperty::Map;
    Input input, output;
    NiStream stream;
    stream.m_uiNifFileVersion = version;
    NiPointer<NiSourceTexture> tex = new NiSourceTexture;
    assert(stream.RegisterSaveObject(tex.m_pObject));
    input.put(0xffffffffu);
    input.put(0u);
    if (version < 0x14010002)
    {
        input.put(2u); input.put(3u); input.put(7u);
    }
    else
        input.put<unsigned short>(0x2307);
    if (version < 0x0a030004)
    {
        input.put<unsigned short>(11); input.put<unsigned short>(22);
    }
    if (version < 0x04010010) input.put<unsigned short>(33);
    if (version >= 0x0a00010a) input.put(present);
    const bool has = version >= 0x0a00010a && present == 1;
    if (has)
    {
        input.put(.25f); input.put(-.5f);
        input.put(2.f); input.put(3.f);
        input.put(.75f); input.put(1u);
        input.put(.1f); input.put(.2f);
    }
    input.put(0xffffffffu);
    stream.m_pkIstr = &input;
    stream.SetLinkIDCount(23);
    stream.ReadLinkID();
    Map map;
    map.LoadBinary(stream);
    assert(input.GetPosition() + 4 == input.bytes.size() && map.m_uFlags == 0x2307);
    assert(stream.m_kObjects.m_uiSize == 1 && stream.GetLinkID() == 23);
    stream.ReadLinkID();
    stream.m_pkIstr = nullptr;
    assert(stream.m_kLinkIDs.m_uiUsed == 3 && stream.m_uiLinkIndex == 0);
    assert(!stream.GetLoadedObject());
    assert(stream.GetLoadedObject() == tex.m_pObject);
    assert(!stream.GetLoadedObject());
    auto* xf = map.m_pkTextureTransform;
    assert(!!xf == has);
    if (has)
    {
        assert(xf->dirty && xf->method == 1 && xf->rotate == .75f);
        assert(xf->translate.x == .25f && xf->translate.y == -.5f);
        assert(xf->scale.x == 2.f && xf->scale.y == 3.f);
        assert(xf->center.x == .1f && xf->center.y == .2f);
    }
    if (version >= 0x14010002 && present <= 1)
    {
        stream.m_pkOstr = &output;
        Map saved(tex.m_pObject, 7, NiTexturingProperty::WRAP_S_CLAMP_T,
                  NiTexturingProperty::FILTER_NEAREST_MIPNEAREST, xf);
        map.m_pkTextureTransform = nullptr; // transfer the owned transform
        saved.SaveBinary(stream);
        stream.m_pkOstr = nullptr;
        assert(output.bytes.size() == (has ? 39 : 7));
        assert(!std::memcmp(input.bytes.data() + 4, output.bytes.data(), output.bytes.size()));
        assert(!has || xf->dirty);
    }
}

static void CheckMapExtensions()
{
    using Property = NiTexturingProperty;
    using Map = Property::Map;
    using Bump = Property::BumpMap;
    using Shader = Property::ShaderMap;
    using Parallax = Property::ParallaxMap;

    Bump bump;
    assert(bump.m_fLumaScale == 1 && bump.m_fLumaOffset == 0);
    assert(bump.m_fBumpMat00 == .5f && bump.m_fBumpMat11 == .5f);
    assert(bump.m_fBumpMat01 == 0 && bump.m_fBumpMat10 == 0);
    for (auto member : { &Bump::m_fLumaScale, &Bump::m_fLumaOffset, &Bump::m_fBumpMat00,
                         &Bump::m_fBumpMat01, &Bump::m_fBumpMat10, &Bump::m_fBumpMat11 })
    {
        Bump other;
        assert(bump.IsEquivalent(other));
        other.*member += .25f;
        assert(!bump.IsEquivalent(other));
        assert(bump.Map::IsEquivalent(other));
    }

    Shader first, second(0x80000000u);
    assert(first.m_uiID == 0 && !first.IsEquivalent(second));
    first.m_uiID = second.m_uiID;
    assert(first.IsEquivalent(second));
    first.m_uFlags ^= 1;
    assert(!first.IsEquivalent(second));
    Parallax a, b;
    assert(a.m_fOffset == .5f && a.IsEquivalent(b));
    a.m_fOffset = 0.f;
    b.m_fOffset = -0.f;
    assert(a.IsEquivalent(b));
    a.m_fOffset = b.m_fOffset = std::numeric_limits<float>::quiet_NaN();
    assert(!a.IsEquivalent(b));
    a.m_fOffset = b.m_fOffset = .75f;
    a.m_pkTextureTransform = new TextureMapTransform;
    assert(!a.IsEquivalent(b) && !b.IsEquivalent(a));
    b.m_pkTextureTransform = new TextureMapTransform;
    assert(a.IsEquivalent(b));
    b.m_pkTextureTransform->SetRotate(1);
    assert(!a.IsEquivalent(b));

    for (unsigned id : {1u, 2u, 3u})
    {
        for (bool has : {false, true})
        {
            Input input, output;
            NiStream stream;
            stream.m_uiNifFileVersion = 0x14020007;
            input.put(0xffffffffu);
            input.put<unsigned short>(0x2307);
            input.put<unsigned char>(has);
            if (has)
            {
                input.put(.25f); input.put(-.5f);
                input.put(2.f); input.put(3.f);
                input.put(.75f); input.put(1u);
                input.put(.1f); input.put(.2f);
            }
            if (id == 1)
                for (float v : {1.5f, -1.f, 2.f, 3.f, 4.f, 5.f}) input.put(v);
            else if (id == 2)
                input.put(-.75f);
            else
                input.put(0xff123456u);
            const unsigned size = (has ? 39 : 7) + (id == 1 ? 24 : 4);
            input.put(0x01234567u);
            Map* map = nullptr;
            if (id == 1) map = new Bump;
            if (id == 2) map = new Parallax;
            if (id == 3) map = new Shader;
            assert(map->GetClassID() == id && map->m_uFlags == 0x3100);
            stream.m_pkIstr = &input;
            map->LoadBinary(stream);
            stream.m_pkIstr = nullptr;
            assert(input.GetPosition() == size && stream.m_kLinkIDs.m_uiUsed == 1);
            assert(!stream.GetLoadedObject() && map->m_uFlags == 0x2307);
            if (id == 1)
            {
                auto& m = *static_cast<Bump*>(map);
                assert(m.m_fLumaScale == 1.5f && m.m_fLumaOffset == -1.f);
                assert(m.m_fBumpMat00 == 2 && m.m_fBumpMat01 == 3);
                assert(m.m_fBumpMat10 == 4 && m.m_fBumpMat11 == 5);
            }
            if (id == 2) assert(static_cast<Parallax*>(map)->m_fOffset == -.75f);
            if (id == 3) assert(static_cast<Shader*>(map)->m_uiID == 0xff123456u);
            stream.m_pkOstr = &output;
            map->SaveBinary(stream);
            stream.m_pkOstr = nullptr;
            assert(output.bytes.size() == size && !std::memcmp(input.bytes.data(), output.bytes.data(), size));
            delete map;
        }
    }
    std::puts("Win32 map extensions: 4 slots, 6 round trips, float and ID equality passed.");
}

// Before 20.2.0.5 the normal/parallax slots are ordinary decals.
// The two extra slots are capacity at load, not extra input link blocks.
static void TextureVersionRecord(Input& data, bool legacy, bool migrated, unsigned char marker)
{
    const unsigned count = migrated ? 11 : 9;
    data.put(0xffffffffu);
    data.put(0u);
    data.put(0xffffffffu);
    data.put<unsigned short>(legacy ? 0x35 : 0x15);
    data.put(count);
    auto record = [&](unsigned id, unsigned index)
    {
        data.put(marker);
        data.put(id);
        data.put<unsigned short>(0x3100 | index);
        data.put<unsigned char>(0);
    };
    for (unsigned i = 0; i < count; ++i)
    {
        if (i == 0)
            record(1, 0);
        else if (i == 5)
        {
            record(2, 5);
            for (float v : {1.5f, -1.f, 2.f, 3.f, 4.f, 5.f}) data.put(v);
        }
        else if (i >= (migrated ? 8u : 6u))
        {
            const unsigned original = migrated ? i - 2 : i;
            record(original == 7 ? 1 : 2, original);
            if (original == 7 && !legacy)
                data.put(-.75f);
        }
        else
            data.put<unsigned char>(0);
    }
    data.put(2u);
    data.put<unsigned char>(0);
    record(3, 4);
    data.put(0xff123456u);
}

static void CheckTextureVersion(unsigned version, unsigned char marker)
{
    const bool legacy = version < 0x14020005;
    using P = NiTexturingProperty;
    NiPointer<NiSourceTexture> red = new NiSourceTexture;
    NiPointer<NiSourceTexture> blue = new NiSourceTexture;
    NiPointer<NiSourceTexture> shader = new NiSourceTexture;
    {
        NiPointer<NiObject> owner = P::CreateObject();
        auto* p = static_cast<P*>(owner.m_pObject);
        Input input;
        TextureVersionRecord(input, legacy, false, marker);
        const auto length = input.bytes.size();
        assert(length == (legacy ? 103 : 107));
        input.put(1u); // first reference of the following record
        {
            NiStream stream;
            stream.m_uiNifFileVersion = version;
            for (NiObject* obj : {owner.m_pObject, static_cast<NiObject*>(red.m_pObject),
                                  static_cast<NiObject*>(blue.m_pObject), static_cast<NiObject*>(shader.m_pObject)})
                assert(stream.RegisterSaveObject(obj));
            stream.m_pkIstr = &input;
            owner->LoadBinary(stream);
            assert(input.GetPosition() == length);
            assert(p->m_uFlags == 5 && p->m_kMaps.m_usSize == 9);
            assert(p->m_kMaps.m_usMaxSize == (legacy ? 11 : 9));
            assert(stream.m_kLinkIDs.m_uiUsed == 7 && stream.m_kLinkIDBlocks.m_uiUsed == 14);
            auto* blocks = stream.m_kLinkIDBlocks.m_pBase;
            assert(blocks[1] == 9 && blocks[2] == marker && blocks[7] == marker);
            assert(blocks[9] == marker && blocks[11] == 2 && !blocks[12] && blocks[13] == marker);
            stream.ReadLinkID();
            stream.m_pkIstr = nullptr;
            owner->LinkObject(stream);
            assert(stream.m_uiLinkIndex == 7 && stream.m_uiLinkBlockIndex == 14);
            assert(stream.GetLoadedObject() == red.m_pObject);
        }
        assert(p->m_uFlags == (legacy ? 0x35 : 0x15));
        assert(p->m_kMaps.m_usESize == 5 && p->m_kMaps.m_usSize == (legacy ? 11 : 9));
        auto** slots = p->m_kMaps.m_pBase;
        if (legacy)
            assert(!slots[6] && !slots[7]);
        for (unsigned i = 6; i <= 8; ++i)
        {
            const auto* map = slots[legacy ? i + 2 : i];
            assert(map && map->m_uFlags == (0x3100 | i));
            assert(map->m_spTexture.m_pObject == (i == 7 ? red.m_pObject : blue.m_pObject));
        }
        if (legacy)
            assert(slots[9]->GetClassID() == 0);
        else
            assert(slots[7]->GetClassID() == 2 && static_cast<P::ParallaxMap*>(slots[7])->m_fOffset == -.75f);
        assert(red->GetRefCount() == 3 && blue->GetRefCount() == 4 && shader->GetRefCount() == 2);

        Input expected, output;
        TextureVersionRecord(expected, legacy, legacy, 1);
        assert(expected.bytes.size() == (legacy ? 105 : 107));
        NiStream saved;
        saved.m_uiNifFileVersion = 0x14020007;
        assert(owner->RegisterStreamables(saved) && saved.m_kObjects.m_uiSize == 4);
        saved.m_pkOstr = &output;
        owner->SaveBinary(saved);
        saved.m_pkOstr = nullptr;
        assert(output.bytes == expected.bytes);
    }
    assert(red->GetRefCount() == 1 && blue->GetRefCount() == 1 && shader->GetRefCount() == 1);
}

static void CheckMapClones(NiTexturingProperty& source)
{
    using P = NiTexturingProperty;
    using Map = P::Map;
    struct Controller final : ControllerFixture<>
    {
        NiObject* MakeClone(CloningProcess& context) override
        {
            auto* copy = new Controller;
            NiObject::CopyMemberData(copy, context);
            return copy;
        }
    };
    NiObject* base = &source;
    {
        TestContext context;
        NiPointer<NiObject> shared = base->MakeClone(context);
        assert(shared.m_pObject == base && context.m_pCloneMap->m_kItemCount.m_uiCount == 1);
        const auto* pair = context.m_pCloneMap->m_ppkHashTable[0];
        assert(pair && pair->m_key == base && pair->m_val == base);
    }

    auto* controller = new Controller;
    controller->IncRefCount();
    source.m_spControllers = controller;
    auto* transform = new TextureMapTransform;
    transform->SetRotate(.5f);
    source.m_kMaps.m_pBase[5]->m_pkTextureTransform = transform;
    const auto refs = source.m_kMaps.m_pBase[0]->m_spTexture.m_pObject->GetRefCount();
    {
        TestContext context;
        NiPointer<NiObject> cloned = base->MakeClone(context);
        auto* copy = dynamic_cast<P*>(cloned.m_pObject);
        assert(copy && copy != &source && context.m_pCloneMap->m_kItemCount.m_uiCount == 2);
        assert(copy->m_spControllers && copy->m_spControllers != controller);
        assert(copy->m_spControllers->GetRefCount() == 1 && controller->GetRefCount() == 1);
        assert(copy->m_uFlags == source.m_uFlags && copy->m_kMaps.m_usESize == 4);
        assert(copy->m_kMaps.m_usSize == 9 && copy->m_kMaps.m_pBase[1] == nullptr);
        for (unsigned i : {0u, 5u, 7u, 8u})
        {
            Map* src = source.m_kMaps.m_pBase[i];
            Map* dst = copy->m_kMaps.m_pBase[i];
            assert(src != dst && src->GetClassID() == dst->GetClassID());
            assert(src->m_spTexture.m_pObject == dst->m_spTexture.m_pObject);
        }
        assert(copy->m_kMaps.m_pBase[0]->m_spTexture.m_pObject->GetRefCount() == refs + 2);
        auto* bump = static_cast<P::BumpMap*>(copy->m_kMaps.m_pBase[5]);
        assert(bump->m_fBumpMat11 == 5.f && bump->m_pkTextureTransform != transform);
        assert(bump->m_pkTextureTransform && !bump->m_pkTextureTransform->IsDifferent(*transform));
        assert(static_cast<P::ParallaxMap*>(copy->m_kMaps.m_pBase[7])->m_fOffset == -.75f);
        assert(copy->m_pkShaderMaps != source.m_pkShaderMaps && !copy->m_pkShaderMaps->m_pBase[0]);
        auto* shader = copy->m_pkShaderMaps->m_pBase[1];
        assert(shader != source.m_pkShaderMaps->m_pBase[1] && shader->m_uiID == 0xff123456u);
        bump->m_pkTextureTransform->SetRotate(1.f);
        assert(transform->rotate == .5f && !bump->IsEquivalent(*static_cast<P::BumpMap*>(source.m_kMaps.m_pBase[5])));
    }
    assert(source.m_kMaps.m_pBase[0]->m_spTexture.m_pObject->GetRefCount() == refs);
    std::puts("Win32 texture clones: shared and controller paths, sparse maps, transform and reference checks passed.");
}

void NiTexturingProperty__SDMShutdown();

static void CheckTerrainTexture()
{
    using P = NiTexturingProperty;
    NiPointer<NiSourceTexture> texture = new NiSourceTexture;
    NiPointer<P> shared = new P;
    shared->SetApplyMode(P::APPLY_MODULATE);
    shared->SetBaseMap(new P::Map(texture.m_pObject, 0, P::WRAP_S_WRAP_T,
                                  P::FILTER_BILERP_MIPNEAREST, nullptr));
    auto* property = shared.m_pObject;
    assert(property->m_uFlags == 4 && property->m_kMaps.m_pBase[0]->m_uFlags == 0x3500);
    assert(texture->GetRefCount() == 2 && property->GetRefCount() == 1);
    {
        NiPointer<NiNode> first(new NiNode(0));
        first->AttachProperty(property);
        {
            NiPointer<NiNode> second(new NiNode(0));
            second->AttachProperty(property);
            assert(property->GetRefCount() == 3);
            shared = nullptr;
            assert(property->GetRefCount() == 2);
            assert(second->GetProperty(NiProperty::TEXTURING) == property);
        }
        assert(first->GetProperty(NiProperty::TEXTURING) == property);
        assert(property->GetRefCount() == 1 && texture->GetRefCount() == 2);
    }
    assert(texture->GetRefCount() == 1);
    std::puts("Win32 terrain property: two nodes, default release, owner teardown and filter passed.");
}

static void CheckBaseTexture()
{
    using P = NiTexturingProperty;
    NiPointer<NiSourceTexture> red = new NiSourceTexture;
    NiPointer<NiSourceTexture> blue = new NiSourceTexture;
    {
        P prop;
        prop.SetBaseTexture(nullptr);
        auto* base = prop.m_kMaps.m_pBase[0];
        assert(base && !base->m_spTexture.m_pObject && base->m_uFlags == 0x3100);
        assert(prop.m_kMaps.m_usESize == 1 && prop.m_uFlags == 4);
        prop.SetBaseTexture(red.m_pObject);
        prop.SetBaseMapClampMode(P::WRAP_S_WRAP_T);
        prop.SetBaseMapFilterMode(P::FILTER_TRILERP);
        prop.SetBaseTexture(red.m_pObject);
        assert(red->GetRefCount() == 2 && base->m_uFlags == 0x3200);
        prop.SetBaseTexture(blue.m_pObject);
        assert(red->GetRefCount() == 1 && blue->GetRefCount() == 2);
        assert(prop.m_kMaps.m_pBase[0] == base && base->m_spTexture.m_pObject == blue.m_pObject);
        prop.SetBaseMapFilterMode(P::FILTER_NEAREST);
        prop.SetBaseMapClampMode(P::CLAMP_S_CLAMP_T);
        prop.SetBaseTexture(nullptr);
        assert(blue->GetRefCount() == 1 && !base->m_spTexture.m_pObject);
        assert(prop.m_kMaps.m_pBase[0] == base && base->m_uFlags == 0);
        prop.SetDecalMap(0, new P::Map);
        prop.SetApplyMode(P::APPLY_REPLACE);
        assert(prop.m_uFlags == 0x11);
        prop.SetBaseTexture(red.m_pObject);
        prop.SetApplyMode(P::APPLY_MODULATE);
        assert(prop.m_uFlags == 0x15 && prop.m_kMaps.m_usESize == 2);
        assert(prop.m_kMaps.m_pBase[8] && !prop.m_kMaps.m_pBase[1]);
    }
    assert(red->GetRefCount() == 1 && blue->GetRefCount() == 1);
    std::puts("Win32 base texture: lazy map, replace, clear, mode masks and ownership passed.");
}

static void CheckTexturingDefaults()
{
    using P = NiTexturingProperty;
    const auto before = NiRefObject::ms_lObjectCount;
    assert(!P::GetDefault());
    for (int cycle = 0; cycle != 2; ++cycle)
    {
        P::SDMInit();
        NiPointer<P> held = P::GetDefault();
        assert(held && held->GetRefCount() == 2 && held->m_uFlags == 4);
        assert(!held->m_kMaps.m_pBase[0] && !held->m_kMaps.m_usESize);
        held->SetBaseMapFilterMode(P::FILTER_TRILERP);
        auto* base = held->m_kMaps.m_pBase[0];
        assert(base && base->m_uFlags == 0x3200 && held->m_kMaps.m_usESize == 1);
        held->SetBaseMapClampMode(P::CLAMP_S_CLAMP_T);
        assert(held->m_kMaps.m_pBase[0] == base && base->m_uFlags == 0x0200);
        assert(held->m_uFlags == 4);
        P::SDMInit();
        assert(P::GetDefault() && P::GetDefault() != held.m_pObject);
        assert(P::GetDefault()->GetRefCount() == 1 && held->GetRefCount() == 1);
        assert(!P::GetDefault()->m_kMaps.m_usESize);
        assert(!std::strcmp(P::ms_kTextureMapNames[0].m_kHandle, "Base"));
        assert(!std::strcmp(P::ms_kTextureMapNames[9].m_kHandle, "Shader"));
        NiTexturingProperty__SDMShutdown();
        assert(!P::GetDefault() && held->GetRefCount() == 1);
        for (const auto& name : P::ms_kTextureMapNames)
            assert(!name.m_kHandle);
    }
    assert(NiRefObject::ms_lObjectCount == before);
    std::puts("Win32 texture defaults: replacement, lazy base slot, filter and clamp, teardown passed.");
}

static void CheckDecals()
{
    using P = NiTexturingProperty;
    NiPointer<NiSourceTexture> image = new NiSourceTexture;
    P p;
    p.SetBaseMap(nullptr);
    p.SetDecalMap(0, nullptr);
    assert(p.m_uFlags == 4);
    p.SetDecalMap(0, new P::Map(image.m_pObject, 0, P::WRAP_S_WRAP_T, P::FILTER_BILERP, nullptr));
    assert(p.m_uFlags == 0x15 && image->GetRefCount() == 2);
    p.SetDecalMap(2, new P::Map);
    assert(p.m_uFlags == 0x25 && p.m_kMaps.m_usSize == 11);
    assert(p.m_kMaps.m_usESize == 2 && !p.m_kMaps.m_pBase[9]);
    p.SetDecalMap(0, new P::Map);
    assert(p.m_uFlags == 0x25 && image->GetRefCount() == 1);
    p.SetDecalMap(0, nullptr);
    assert(p.m_uFlags == 0x15);
    p.SetBaseMap(new P::Map);
    p.SetDecalMap(2, nullptr);
    assert(p.m_uFlags == 4 && p.m_kMaps.m_usESize == 1);
    p.m_kMaps.SetAt(5, new P::BumpMap);
    p.SetDecalMap(0, new P::Map);
    p.SetDecalMap(0, nullptr);
    assert(p.m_uFlags == 5 && p.m_kMaps.m_usESize == 2);
    std::puts("Win32 decals: sparse growth, replacement, release, count and multi-texture flags passed.");
}

// Exercise all property stream slots through NiObject. The two repeated
// texture IDs must acquire two references each but register only once.
static void CheckTexturingProperty()
{
    using P = NiTexturingProperty;
    auto factory = FnvNif::FindFactory("NiTexturingProperty");
    assert(factory == &P::CreateObject);
    NiPointer<NiSourceTexture> red = new NiSourceTexture;
    NiPointer<NiSourceTexture> blue = new NiSourceTexture;
    NiPointer<NiSourceTexture> shader = new NiSourceTexture;
    {
        NiPointer<NiObject> owner = factory();
        auto* p = dynamic_cast<P*>(owner.m_pObject);
        assert(p && p->GetRTTI() == &P::ms_RTTI && p->GetRTTI()->m_pkBaseRTTI == &NiProperty::ms_RTTI);
        assert(p->m_kMaps.m_usSize == 9 && p->m_kMaps.m_usMaxSize == 9 && p->m_kMaps.m_usESize == 0);
        assert(!p->m_pkShaderMaps && p->m_uFlags == 4 && !owner->IsEqual(red.m_pObject));
        for (unsigned i = 0; i < 9; ++i) assert(!p->m_kMaps.m_pBase[i]);
        CheckTextureViewer(owner.m_pObject, nullptr, nullptr, nullptr);

        Input input;
        input.put(0xffffffffu); input.put(0u); input.put(0xffffffffu);
        input.put<unsigned short>(0x15);
        input.put(9u);
        auto record = [&](unsigned link)
        {
            input.put<unsigned char>(1);
            input.put(link);
            input.put<unsigned short>(0x3100);
            input.put<unsigned char>(0);
        };
        for (unsigned i = 0; i < 9; ++i)
        {
            switch (i)
            {
            case 0: record(1); break;
            case 5:
                record(2);
                for (float v : {1.5f, -1.f, 2.f, 3.f, 4.f, 5.f}) input.put(v);
                break;
            case 7: record(1); input.put(-.75f); break;
            case 8: record(2); break;
            default: input.put<unsigned char>(0); break;
            }
        }
        input.put(2u);
        input.put<unsigned char>(0);
        record(3);
        input.put(0xff123456u);
        const auto wireSize = input.bytes.size();
        assert(wireSize == 100);
        input.put(3u);

        {
            NiStream stream;
            stream.m_uiNifFileVersion = 0x14020007;
            assert(stream.RegisterSaveObject(p));
            assert(stream.RegisterSaveObject(red.m_pObject));
            assert(stream.RegisterSaveObject(blue.m_pObject));
            assert(stream.RegisterSaveObject(shader.m_pObject));
            stream.m_pkIstr = &input;
            owner->LoadBinary(stream);
            assert(input.GetPosition() == wireSize && p->m_uFlags == 5);
            assert(stream.m_kLinkIDs.m_uiUsed == 6 && stream.m_kLinkIDBlocks.m_uiUsed == 14);
            stream.ReadLinkID();
            stream.m_pkIstr = nullptr;
            owner->LinkObject(stream);
            assert(stream.m_uiLinkIndex == 6 && stream.m_uiLinkBlockIndex == 14);
            assert(stream.GetLoadedObject() == shader.m_pObject);
        }
        assert(p->m_uFlags == 0x15 && p->m_kMaps.m_usESize == 4);
        auto** maps = p->m_kMaps.m_pBase;
        assert(maps[0]->m_spTexture.m_pObject == red.m_pObject);
        assert(maps[5]->m_spTexture.m_pObject == blue.m_pObject && maps[5]->GetClassID() == 1);
        assert(maps[7]->m_spTexture.m_pObject == red.m_pObject && maps[7]->GetClassID() == 2);
        assert(maps[8]->m_spTexture.m_pObject == blue.m_pObject);
        assert(p->m_pkShaderMaps->m_usSize == 2 && p->m_pkShaderMaps->m_usESize == 1);
        assert(!p->m_pkShaderMaps->m_pBase[0]);
        auto* mapped = p->m_pkShaderMaps->m_pBase[1];
        assert(mapped->m_uiID == 0xff123456u && mapped->m_spTexture.m_pObject == shader.m_pObject);
        CheckTextureViewer(owner.m_pObject, red.m_pObject, blue.m_pObject, shader.m_pObject);
        assert(red->GetRefCount() == 3 && blue->GetRefCount() == 3 && shader->GetRefCount() == 2);
        assert(owner->IsEqual(p));

        Input output;
        NiStream saved;
        saved.m_uiNifFileVersion = 0x14020007;
        assert(owner->RegisterStreamables(saved));
        assert(!owner->RegisterStreamables(saved) && saved.m_kObjects.m_uiSize == 4);
        saved.m_pkOstr = &output;
        owner->SaveBinary(saved);
        saved.m_pkOstr = nullptr;
        assert(output.bytes.size() == wireSize && !std::memcmp(input.bytes.data(), output.bytes.data(), wireSize));
        CheckMapClones(*p);
    }
    assert(red->GetRefCount() == 1 && blue->GetRefCount() == 1 && shader->GetRefCount() == 1);

    {
        P a, b;
        assert(a.IsEqual(&b));
        b.m_pkShaderMaps = new NiTPrimitiveArray<P::ShaderMap*>;
        assert(!a.IsEqual(&b) && !b.IsEqual(&a));
        P::Map item;
        a.m_kMaps.SetAt(8, &item);
        a.m_kMaps.SetSize(11);
        assert(a.m_kMaps.m_usSize == 9 && a.m_kMaps.m_usESize == 1);
        assert(a.m_kMaps.m_pBase[8] == &item && !a.m_kMaps.m_pBase[9] && !a.m_kMaps.m_pBase[10]);
        a.m_kMaps.SetSize(6);
        assert(a.m_kMaps.m_usSize == 6 && !a.m_kMaps.m_usESize && item.m_uFlags == 0x3100);
        a.m_kMaps.SetSize(0);
        assert(!a.m_kMaps.m_pBase && !a.m_kMaps.m_usSize);
    }
    std::puts("Win32 texturing: factory, sparse arrays, 14 blocks, 6 IDs, 100 bytes and ownership passed.");
}

static unsigned Handles(NiFixedString& value)
{
    unsigned count;
    std::memcpy(&count, NiGlobalStringTable::GetRealBufferStart(value.m_kHandle), sizeof(count));
    return count;
}

static void CheckTextureInputs()
{
    NiFixedString name("ConvertedTexture"), back("BackgroundConvertedTexture");
    for (unsigned cycle = 0; cycle != 2; ++cycle)
    {
        assert(!DAT_011fa050 && !DAT_011fa054 && !DAT_011a9594);
        BSShaderUtil::InitSDM();
        assert(DAT_011fa050->m_kHandle == name.m_kHandle && Handles(name) == 2);
        assert(DAT_011fa054->m_kHandle == back.m_kHandle && Handles(back) == 2);
        NiPointer<NiPixelData> pixels = new NiPixelData(3, 2, DAT_011aa2e8, 1, 1);
        {
            NiPointer<NiSourceTexture> tex = NiSourceTexture::Create(
                pixels.m_pObject, DAT_011fa050->m_kHandle, DAT_011a9598);
            assert(tex && tex->m_spSrcPixelData.m_pObject == pixels.m_pObject);
            ReleaseStringHolders();
            ReleaseStringHolders();
            assert(!DAT_011fa050 && !DAT_011fa054 && Handles(back) == 1);
            assert(tex->m_kFilename.m_kHandle == name.m_kHandle && Handles(name) == 3);
            const unsigned expected[]{6, 3, 2};
            assert(!std::memcmp(&tex->m_kFormatPrefs, expected, sizeof(expected)));
        }
        assert(pixels->GetRefCount() == 1 && Handles(name) == 1);
    }
    SaveLoadFile file;
    for (unsigned i = 0; i != sizeof(file.bytes); ++i) file.bytes[i] = i;
    NiPointer<NiSourceTexture> src = dynamic_cast<NiSourceTexture*>(
        BGSSaveLoadHeader_LoadHeaderScreenshot(&file, 7, 3, 2));
    assert(src && file.position == sizeof(file.bytes));
    assert(!std::strcmp(src->m_kFilename.m_kHandle, "BGSSaveLoadHeader_Screenshot"));
    const unsigned expected[]{2, 0, 0};
    assert(!std::memcmp(&src->m_kFormatPrefs, expected, sizeof(expected)));
    auto* data = src->m_spSrcPixelData.m_pObject;
    assert(data && data->m_puiWidth[0] == 3 && data->m_puiHeight[0] == 2);
    assert(data->m_uiPixelStride == 3 && data->m_puiOffsetInBytes[1] == 18);
    assert(!std::memcmp(data->GetPixels(0, 0), file.bytes + 7, 18));
    std::puts("Win32 texture inputs: converted names, holder cleanup, RGB24 save image passed.");
}

struct TrackedFile final : NiFile
{
    static inline unsigned closes;
    ~TrackedFile() override { ++closes; }
};

static bool StreamLockAvailableToWorker()
{
    bool acquired = false;
    std::thread worker([&] {
        std::unique_lock<std::recursive_mutex> lock(FnvNif::StreamObjectLock(), std::try_to_lock);
        acquired = lock.owns_lock();
    });
    worker.join();
    return acquired;
}

template<class T> struct PreloadProbe final : T
{
    unsigned calls = 0;
    bool CreateRendererData() override
    {
        ++calls;
        assert(!StreamLockAvailableToWorker());
        // Releasing another stream inside the upload must be reentrant.
        NiStream nested;
        return calls != 1;
    }
};

static void CheckTexturePostLink()
{
    struct Cleanup final : NiSourceTexture
    {
        unsigned& releases;
        explicit Cleanup(unsigned& count) : releases(count) {}
        ~Cleanup() override
        {
            assert(!StreamLockAvailableToWorker());
            ++releases;
        }
    };

    assert(!DAT_011a9594 && StreamLockAvailableToWorker());
    NiStream stream;
    PreloadProbe<NiSourceTexture> flat;
    PreloadProbe<NiSourceCubeMap> cube;
    for (bool enabled : {false, true, true, false})
    {
        DAT_011a9594 = enabled;
        const auto expected = flat.calls + unsigned(enabled);
        for (NiObject* object : {static_cast<NiObject*>(&flat), static_cast<NiObject*>(&cube)})
        {
            const auto refs = object->GetRefCount();
            object->PostLinkObject(stream);
            assert(object->GetRefCount() == refs && StreamLockAvailableToWorker());
        }
        assert(flat.calls == expected && cube.calls == expected);
    }
    unsigned released = 0;
    stream.InsertObject(new Cleanup(released));
    assert(stream.RegisterSaveObject(new Cleanup(released)));
    stream.ClearTopLevelObjects();
    assert(released == 1 && StreamLockAvailableToWorker());
    stream.ResetStreamState();
    assert(released == 2 && StreamLockAvailableToWorker());
    std::puts("Win32 texture post-link: preload gate, virtual dispatch and shared cleanup lock passed.");
}

static void CheckTextureLinks()
{
    using Prefs = NiTexture::TextureFormatPreferences;
    const unsigned none = 0xffffffffu;
    NiPixelFormat format;
    NiPointer<NiPixelData> pixels = new NiPixelData(2, 2, format, 1, 1);
    for (unsigned version : {0x14020003u, 0x14020004u})
    for (bool persistent : {false, true})
    for (bool hasLink : {false, true})
    {
        NiPointer<NiSourceTexture> texture = new NiSourceTexture;
        texture->m_bSrcRendererDataIsPersistent = persistent;
        texture->m_bLoadDirectToRendererHint = false;
        texture->m_kFormatPrefs = {Prefs::COMPRESSED, Prefs::SMOOTH, Prefs::YES};
        NiStream stream;
        stream.m_uiNifFileVersion = version;
        assert(stream.RegisterSaveObject(pixels.m_pObject));
        const bool usePersistent = persistent && version >= 0x14020004u;
        // A null persistent link must clear any previous app pixels.
        if (usePersistent || !hasLink)
            texture->SetAppPixelData(pixels.m_pObject);
        Input links;
        links.put(none);
        if (hasLink)
            links.put(usePersistent ? none : 0u);
        links.put(none);
        stream.m_pkIstr = &links;
        stream.SetLinkIDCount(0); // no extra data
        stream.ReadLinkID();      // no controller
        stream.SetLinkIDCount(hasLink ? 1 : 0);
        if (hasLink)
            stream.ReadLinkID();
        stream.ReadLinkID();      // sentinel belongs to next record
        stream.m_pkIstr = nullptr;
        texture->LinkObject(stream);
        assert(stream.m_uiLinkIndex == (hasLink ? 2u : 1u) && !stream.GetLoadedObject());
        const bool retainsPixels = !hasLink || !usePersistent;
        assert(texture->m_spSrcPixelData.m_pObject == (retainsPixels ? pixels.m_pObject : nullptr));
        assert(!texture->m_spPersistentSrcRendererData.m_pObject);
        assert(pixels->GetRefCount() == (retainsPixels ? 3u : 2u));

        Input written, expected;
        stream.m_pkOstr = &written;
        texture->SaveBinary(stream);
        stream.m_pkOstr = nullptr;
        expected.put(none); expected.put(0u); expected.put(none);
        expected.put<unsigned char>(!retainsPixels);
        expected.put(none); // no filename
        expected.put(!persistent && retainsPixels ? 0u : none);
        expected.put(3u); expected.put(1u); expected.put(2u); // layout, mip, alpha
        expected.put<unsigned char>(1);
        expected.put<unsigned char>(0);
        expected.put<unsigned char>(persistent);
        assert(written.bytes == expected.bytes);
    }
    assert(pixels->GetRefCount() == 1);
    std::puts("Win32 texture links: version cutoff, absent/null IDs, references and saved bytes passed.");
}

static void CheckTextureRegistration()
{
    // PC 00a5fa90 checks the parent and the selected child, not the
    // filename registration result. Reject one step at a time.
    struct Probe final : NiStream
    {
        const NiFixedString* reject = nullptr;
        unsigned calls = 0;
        bool RegisterFixedString(const NiFixedString& value) override
        {
            ++calls;
            return &value != reject && NiStream::RegisterFixedString(value);
        }
    };
    NiPointer<NiSourceTexture> texture = new NiSourceTexture;
    texture->NiObjectNET::SetName(NiFixedString("object-name"));
    texture->SetTexturePath(NiFixedString("filename.dds"));
    NiPixelFormat format;
    NiPointer<NiPixelData> pixels = new NiPixelData(2, 2, format, 1, 1);
    {
        Probe stream;
        stream.reject = &texture->m_kName;
        assert(!texture->RegisterStreamables(stream) && stream.calls == 1);
    }
    {
        Probe stream;
        stream.reject = &texture->m_kFilename;
        assert(texture->RegisterStreamables(stream) && stream.calls == 2);
        assert(stream.m_kObjects.m_uiSize == 1);
    }
    texture->SetAppPixelData(pixels.m_pObject);
    for (bool visited : {false, true})
    {
        Probe stream;
        if (visited)
            assert(stream.RegisterSaveObject(pixels.m_pObject));
        stream.reject = &texture->m_kFilename;
        assert(texture->RegisterStreamables(stream) == !visited);
        assert(stream.calls == 2 && stream.m_kObjects.m_uiSize == 2);
    }
    assert(texture->GetRefCount() == 1 && pixels->GetRefCount() == 2);
    std::puts("Win32 texture registration: base rejection, filename failure and child result passed.");
}

static void CheckSourceTextures(const char* input)
{
    using Prefs = NiTexture::TextureFormatPreferences;
    const Prefs prefs{Prefs::TRUE_COLOR_32, Prefs::BINARY, Prefs::YES};
    static_assert(sizeof(NiSourceTexture) == 0x48);
    static_assert(offsetof(NiSourceTexture, m_spSrcPixelData) == 0x3c);
    static_assert(offsetof(NiSourceTexture, m_bLoadDirectToRendererHint) == 0x41);
    static_assert(offsetof(NiSourceTexture, m_pFile) == 0x44);
    assert(!DAT_011a9594);
    assert(!NiStream::RegisterObjectLoader("NiSourceTexture", NiSourceTexture::CreateObject));
    auto factory = FnvNif::FindFactory("NiSourceTexture");
    assert(factory == &NiSourceTexture::CreateObject);
    NiPointer<NiObject> entry = factory();
    auto* texture = dynamic_cast<NiSourceTexture*>(entry.m_pObject);
    assert(texture && !texture->m_kFilename.m_kHandle && !texture->m_kPlatformFilename.m_kHandle);
    NiStream::UnregisterObjectLoader("NiSourceTexture");
    assert(!FnvNif::FindFactory("NiSourceTexture"));

    NiFixedString raw("//Server//share/sky///a.dds");
    NiFixedString clean("\\\\Server\\share\\sky\\a.dds");
    NiFixedString pc("\\\\Server\\share\\sky\\PC\\a.dds");
    texture->SetTexturePath(raw);
    assert(texture->m_kFilename.m_kHandle == clean.m_kHandle);
    assert(texture->m_kPlatformFilename.m_kHandle == clean.m_kHandle);
    assert(Handles(raw) == 1 && Handles(clean) == 3);
    char directory[] = "PC";
    NiImagePath::platformDirectory = directory;
    for (unsigned i = 0; i != 2; ++i)
    {
        texture->SetTexturePath(texture->m_kFilename);
        assert(texture->m_kFilename.m_kHandle == clean.m_kHandle);
        assert(texture->m_kPlatformFilename.m_kHandle == pc.m_kHandle);
        assert(Handles(clean) == 2 && Handles(pc) == 2);
    }
    NiImagePath::platformDirectory = nullptr;
    NiImagePath::ConvertFilenameToPlatformSpecific(raw, texture->m_kPlatformFilename);
    assert(texture->m_kPlatformFilename.m_kHandle == raw.m_kHandle && Handles(raw) == 2);
    assert(Handles(pc) == 1);
    texture->SetTexturePath(NiFixedString());
    assert(!texture->m_kFilename.m_kHandle && !texture->m_kPlatformFilename.m_kHandle);
    assert(Handles(raw) == 1 && Handles(clean) == 1);

    NiPixelFormat format;
    NiPointer<NiPixelData> pixels = new NiPixelData(2, 2, format, 1, 1);
    for (bool named : {false, true})
    {
        const char* name = named ? raw.m_kHandle : nullptr;
        NiImagePath::platformDirectory = directory;
        {
            auto* created = NiSourceTexture::Create(pixels.m_pObject, name, prefs);
            assert(created && created->GetRefCount() == 0 && pixels->GetRefCount() == 2);
            NiPointer<NiSourceTexture> held = created;
            assert(held->m_spSrcPixelData.m_pObject == pixels.m_pObject);
            assert(held->m_kPlatformFilename.m_kHandle == (named ? pc.m_kHandle : nullptr));
            assert(!std::memcmp(&held->m_kFormatPrefs, &prefs, sizeof(prefs)));
        }
        assert(pixels->GetRefCount() == 1);
        {
            auto* file = new TrackedFile;
            file->m_eMode = NiFile::READ_ONLY;
            assert(file->OpenNativeFile(input, false, false));
            NiPointer<NiSourceTexture> held = NiSourceTexture::Create(file, name, prefs, !named);
            assert(held && held->m_pFile == file && held->m_pFile->IsGood());
            assert(held->m_kFilename.m_kHandle == (named ? clean.m_kHandle : nullptr));
            assert(held->m_kPlatformFilename.m_kHandle == (named ? pc.m_kHandle : nullptr));
            assert(!std::memcmp(&held->m_kFormatPrefs, &prefs, sizeof(prefs)));
            assert(held->m_bLoadDirectToRendererHint == !named && !held->m_spSrcPixelData.m_pObject);
        }
        NiImagePath::platformDirectory = nullptr;
        assert(Handles(raw) == 1 && Handles(clean) == 1 && Handles(pc) == 1);
    }
    assert(TrackedFile::closes == 2);
    std::puts("Win32 source texture: factory, UNC interned paths, platform, null, pixels and file ownership passed.");
}

// Exercise the same static owners, accessors and shutdown method as startup.
// No renderer, texture files or in-game scene are needed for teardown.
static void CheckShaderCamera()
{
    using BSShaderCamera::current;
    using fnv_00b8bb70::ImageSpaceManager_GetDepthOfFieldParamsFromPoint;
    assert(current == nullptr);
    NiCamera a, b;
    const auto refsA = a.GetRefCount(), refsB = b.GetRefCount();
    a.m_kWorld.m_Translate = NiPoint3(7, 11, -30);
    b.m_kWorld.m_Translate = NiPoint3(10, 15, -30);
    NiPoint3 point = a.m_kWorld.m_Translate;
    float bounds[] = {-7, -1, -2, 99};
    const auto check = [&](float expected) {
        ImageSpaceManager_GetDepthOfFieldParamsFromPoint(&point, bounds + 1);
        assert(bounds[1] == expected && bounds[2] == expected);
        assert(bounds[0] == -7 && bounds[3] == 99);
    };
    current = &a;
    check(0);
    current = &b;
    check(5);
    current = &a;
    point = NiPoint3(60, 30, 4067);
    check(4097.38720703125f); // (53,19,4097); rounded products would yield 4097.38671875
    assert(point.x == 60 && point.y == 30 && point.z == 4067);
    current = nullptr;
    assert(a.GetRefCount() == refsA && b.GetRefCount() == refsB);
}

void CheckShaderLifetime(NiTexture* texture);

static void CheckShaderConstants()
{
    using Param = ImageSpaceShaderParam;
    static_assert(offsetof(Param, m_pfVertexShaderConstants) == 0x3c);
    static_assert(offsetof(Param, m_pfPixelShaderConstants) == 0x44);
    NiPointer<NiSourceTexture> texture = new NiSourceTexture;
    CheckShaderLifetime(texture.m_pObject);

    Param constructed;
    auto* param = &constructed;
    float vs[24], ps[24];
    param->m_pfVertexShaderConstants = vs;
    param->m_pfPixelShaderConstants = ps;
    for (int i = 0; i < 24; ++i) {
        vs[i] = float(-100 - i);
        ps[i] = float(100 + i);
    }
    param->SetVertexConstantVector4(0, 2, 3, 4, 5);
    param->SetVertexConstantVector4(1, 6, 7, 8, 9);
    param->SetShaderConstantVector4(0, -1, -2, -3, -4);
    for (int i = 0; i < 24; ++i) {
        assert(vs[i] == (i >= 12 && i < 20 ? i - 10 : -100 - i));
        assert(ps[i] == (i < 4 ? -1 - i : 100 + i));
    }
    param->SetShaderConstantVector4(2, ps + 7);
    param->SetShaderConstantVector4(4, ps + 17);
    for (int i = 4; i < 24; ++i) {
        int delta = i >= 8 && i < 12 ? -1 : (i >= 16 && i < 20 ? 1 : 0);
        assert(ps[i] == 100 + i + delta);
    }
    unsigned char expected[sizeof(ps)];
    std::memcpy(expected, ps, sizeof(ps));
    std::memcpy(expected + 16, ps + 3, 19);
    param->CopyParamData(1, ps + 3, 19);
    assert(std::memcmp(ps, expected, sizeof(ps)) == 0);

    float constants[24 * 4];
    float data[16];
    for (float& c : constants) c = -1.0f;
    for (int i = 0; i < 16; ++i) data[i] = float(i);
    param->m_pfPixelShaderConstants = constants;
    param->CopyParamData(3, data, 0x40);
    for (int i = 0; i < 24 * 4; ++i)
        assert(constants[i] == (i >= 12 && i < 28 ? float(i - 12) : -1.0f));
    auto& table = g_imageSpaceBlurTable;
    assert(table.textureDimension == 256 && table.shaderToneA == 1.0f &&
           table.shaderToneB == 1.0f && table.brightPassScale == 1.0f);
    for (int i = 0; i < 15; ++i) {
        const auto& row = table.kernel[i];
        assert(row[0] == i - 7 && row[1] == i - 7 && row[2] == 0 && row[3] == 0);
    }
    const auto before = table;
    table.shaderToneA = 0.25f;
    table.shaderToneB = -2.5f;
    table.brightPassScale = 3.0f;
    for (int i = 0; i < 15; ++i) table.kernel[i][2] = float(30 + i);
    for (int radius = 1; radius <= 7; ++radius) {
        std::memset(constants, 0xa5, sizeof(constants));
        unsigned char bytes[sizeof(constants)];
        std::memcpy(bytes, constants, sizeof(bytes));
        // PC 00BA470D: the initial copy starts at 011ADC28 minus (radius-1) rows.
        const auto* start = reinterpret_cast<const unsigned char*>(&table) + 0x60 - 16 * (radius - 1);
        std::memcpy(bytes + 16, start, 32 * (radius - 1) + 16);
        param->CopyParamData(1, table.SetupData(radius), table.SetupBytes(radius));
        assert(std::memcmp(constants, bytes, sizeof(bytes)) == 0);
    }
    table = before;
    // These two buffers are borrowed from the stack for the byte comparisons.
    param->m_pfVertexShaderConstants = nullptr;
    param->m_pfPixelShaderConstants = nullptr;
    std::puts("Win32 shader constants: vertex reserve, overlaps, water and seven blur spans passed.");
}

static void CheckPreviousCamera()
{
    using namespace BSPreviousCamera;
    static_assert(offsetof(NiDX9Renderer, kD3DView) == 0x980);
    static_assert(offsetof(NiDX9Renderer, kD3DProj) == 0x9c0);
    static_assert(sizeof(view) == 64 && sizeof(projection) == 64);
    assert(initial && !saved && !frozen && !toggled);
    SetFreeze(true);
    Save(nullptr); // no camera or renderer access while frozen
    ToggleFreeze();
    Save(nullptr);
    SetFreeze(false);
    Save(nullptr);
    assert(toggled && initial && !saved);
    ToggleFreeze();

    // Byte fixture for the renderer fields only. No graphics device or virtual calls.
    alignas(NiDX9Renderer) unsigned char bytes[sizeof(NiDX9Renderer)]{};
    float v[16], p[16];
    for (int i = 0; i < 16; ++i) {
        v[i] = float(i) * -0.25f;
        p[i] = 90.0f + float(i);
    }
    std::memcpy(bytes + 0x980, v, sizeof(v));
    std::memcpy(bytes + 0x9c0, p, sizeof(p));
    DAT_011f9508 = reinterpret_cast<NiDX9Renderer*>(bytes);
    NiCamera camera;
    auto& r = camera.m_kWorld.m_Rotate.m_pEntry;
    r[0][0] = 3; r[1][0] = -5; r[2][0] = 7;
    r[0][1] = 2; r[1][1] = 4; r[2][1] = -1;
    r[0][2] = -3; r[1][2] = 1; r[2][2] = 6;
    camera.m_kWorld.m_Translate = NiPoint3(12, 23, 34);
    Save(&camera);
    assert(!initial && saved && !frozen && !toggled && !BSShaderCamera::current);
    DAT_011f9508 = nullptr;
    std::memset(bytes, 0, sizeof(bytes));
    SetFreeze(true);
    Save(nullptr);
    SetFreeze(false);
    assert(!std::memcmp(v, view, sizeof(v)) && !std::memcmp(p, projection, sizeof(p)));
    assert(forward.x == 3 && forward.y == -5 && forward.z == 7);
    Axes axes(camera);
    r[0][2] = 0;
    float x, y;
    axes.Project(x, y);
    assert(x == 28 && y == 21);
    std::puts("Win32 previous camera: freezes, two 64-byte copies, forward column and projected axes passed.");
}

static void CheckLeafRows()
{
    using namespace SpeedTreeLeafConstants;
    using SpeedTreeLeafConstants::offsetU;
    using SpeedTreeLeafConstants::offsetV;
    assert(!std::strcmp(BSShaderConstantNames::grouped, "grouped constants"));
    const Group clear{};
    assert(!std::memcmp(&group, &clear, sizeof(group)) && offsetU == 0 && offsetV == 0);
    group.direction = {1, -2, 3, -4};
    group.light = {5, -6, 7, -8};
    group.first = group.light;
    group.second = group.direction;
    group.ResetLeafRows();
    Group expected = {{1, -2, 3, -4}, {5, -6, 7, -8}, {1, 1, 1, 1}, {1, 1, 1, 1}, {}, {}};
    assert(!std::memcmp(&group, &expected, sizeof(group)));

    NiCamera camera;
    auto& r = camera.m_kWorld.m_Rotate.m_pEntry;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r[i][j] = float(i * 10 + j);
    BSShaderCamera::current = &camera;
    SpeedTreeLeafShader_UpdateScaleAdjustment();
    BSShaderCamera::current = nullptr;
    expected.billboardRight = {2, 12, 22, 0};
    expected.billboardUp = {1, 11, 21, 0};
    assert(!std::memcmp(&group, &expected, sizeof(group)));

    expected.first = group.first = {9, 10, 11, 12};
    expected.second = group.second = {13, 14, 15, 16};
    Runtime_UpdateState_00bb1390(5, -6, 0.5f, -1.0f);
    Runtime_UpdateState_00bb1390(7, 8, 2.0f, 0.25f);
    expected.first.x = 7;
    expected.second.x = 8;
    assert(!std::memcmp(&group, &expected, sizeof(group)));
    assert(offsetU == 2.5f && offsetV == -0.75f);
    group.ResetLeafRows();
    assert(offsetU == 2.5f && offsetV == -0.75f);
    std::puts("Win32 leaf: shared six-row block, selective reset, billboard columns and offset accumulation passed.");
}

static void CheckBlurCamera()
{
    using namespace ImageSpaceBlur;
    assert(!enabled && !cameraChanged && !amount && !hdrScale);
    assert(!direction.x && !direction.y && !direction.z);
    assert(!location.x && !location.y && !location.z);
    NiCamera camera;
    const auto update = [&] { ImageSpaceEffectFullScreenBlur_CheckCamera(&camera); };
    auto& p = camera.m_kWorld.m_Translate;
    auto& r = camera.m_kWorld.m_Rotate.m_pEntry;
    p.x = 100; p.y = 200; p.z = 400;
    r[0][0] = 50; r[1][0] = 25; r[2][0] = 10;
    r[0][1] = -3; r[0][2] = -4;
    camera.m_kWorld.m_fScale = 7;
    update(); // positive values over an initially zero history
    assert(cameraChanged && !ImageSpaceEffectFullScreenBlur_IsActive());
    assert(location.x == 100 && location.y == 200 && location.z == 400);
    assert(direction.x == 50 && direction.y == 25 && direction.z == 10);
    enabled = 1;
    assert(ImageSpaceEffectFullScreenBlur_IsActive());
    update();
    assert(!cameraChanged && !ImageSpaceEffectFullScreenBlur_IsActive());
    p.x = 101; // 1/100 rounded to float is just below double 0.01
    update();
    assert(!cameraChanged);
    p.x = 50; // signed change, not absolute
    update();
    assert(!cameraChanged);
    for (float* part : {&p.x, &p.y, &p.z, &r[0][0], &r[1][0], &r[2][0]})
    {
        *part *= 1.25f;
        update();
        assert(cameraChanged && ImageSpaceEffectFullScreenBlur_IsActive());
        update();
        assert(!cameraChanged);
    }
    p.y = 0;
    update();
    update(); // 0/0 is unordered, not a change
    assert(!cameraChanged);
    const auto last = location;
    amount = -1;
    hdrScale = 9;
    cameraChanged = true;
    ImageSpaceEffectFullScreenBlur_CheckCamera(nullptr);
    assert(!cameraChanged && direction.x == 1 && direction.y == 1 && direction.z == 1);
    assert(!std::memcmp(&last, &location, sizeof(last)) && amount == -1 && hdrScale == 9);
    cameraChanged = true;
    assert(!ImageSpaceEffectFullScreenBlur_IsActive()); // reset direction blocks motion
    enabled = 0;
    amount = 0.25f;
    assert(ImageSpaceEffectFullScreenBlur_IsActive()); // independent blur amount
    amount = hdrScale = 0;
    cameraChanged = false;
    std::puts("Win32 blur: six signed camera ratios, motion gate, reset and independent strength passed.");
}

static void CheckCustomSplatter()
{
    using Effect = ScreenCustomSplatter;
    struct Root final : NiNode {
        unsigned& order;
        explicit Root(unsigned& trace) : NiNode(0), order(trace) {}
        ~Root() override
        {
            assert(!GetNumChildren() && !NiNode_GetChildCount());
            order = 10 * order + 1;
        }
    };
    struct Camera final : NiCamera {
        unsigned& order;
        explicit Camera(unsigned& trace) : order(trace) {}
        ~Camera() override { order = 10 * order + 2; }
    };
    struct Texture final : NiTexture {
        unsigned& order;
        unsigned slot;
        Texture(unsigned& trace, unsigned n) : order(trace), slot(n) {}
        ~Texture() override { order = 10 * order + slot; }
    };
    const auto live = NiRefObject::ms_lObjectCount;
    for (unsigned run = 0; run < 2; ++run)
    {
        unsigned order = 0;
        assert(!Effect::GetCurrentRoot() && !Effect::GetCamera() && !Effect::IsActiveSplatter());
        Effect::camera = new Camera(order);
        Effect::root = new Root(order);
        assert(Effect::GetCamera()->GetRefCount() == 1 && Effect::GetCurrentRoot()->GetRefCount() == 1);
        for (unsigned i = 0; i < 3; ++i)
            Effect::textures[i] = new Texture(order, i + 3);
        Effect::enabled = 0;
        Effect::Shutdown();
        assert(order == 345 && Effect::GetCamera() && Effect::GetCurrentRoot());
        order = 0;
        Effect::enabled = 1;
        Effect::root->ReplaceNthObject(3, new NiNode(0));
        assert(Effect::IsActiveSplatter());
        Effect::root->RemoveNthObject(3);
        assert(Effect::root->GetNumChildren() == 3 && !Effect::IsActiveSplatter());
        Effect::root->AttachChildInAvailableSlot(new NiNode(0), true);
        for (unsigned i = 0; i < 3; ++i)
            Effect::textures[i] = new Texture(order, i + 3);
        Effect::Shutdown();
        assert(order == 12345 && !Effect::enabled && !Effect::IsActiveSplatter());
        assert(!Effect::GetCamera() && !Effect::GetCurrentRoot());
        for (const auto& slot : Effect::textures)
            assert(!slot.m_pObject);
        Effect::Shutdown();
        assert(order == 12345 && NiRefObject::ms_lObjectCount == live);
    }
    std::puts("Win32 custom splatter: sparse activation, disabled cleanup, root/camera/texture order and restart passed.");
}

#include "texture_queue_smoke.inl"

int main(int argc, char** argv)
{
    assert(argc == 2);
    assert(FnvMemory::Initialize());
    assert(!NiStream::RegisterObjectLoader("NiSourceCubeMap", CreateNiSourceCubeMap));
    const auto before = NiRefObject::ms_lObjectCount;
    CheckShaderCamera();
    CheckShaderConstants();
    CheckPreviousCamera();
    CheckLeafRows();
    CheckBlurCamera();
    CheckCustomSplatter();
    CheckTextureRegistration();
    CheckTextureLinks();
    CheckTexturePostLink();
    CheckPixelStreamVersions();
    CheckSourceTextures(argv[1]);
    CheckTextureQueue();
    CheckTextureInputs();
    CheckMapTransforms();
    CheckMapExtensions();
    assert(!NiStream::RegisterObjectLoader("NiTexturingProperty", NiTexturingProperty::CreateObject));
    CheckTexturingProperty();
    CheckDecals();
    CheckTexturingDefaults();
    CheckBaseTexture();
    CheckTerrainTexture();
    for (unsigned version : {0x14020004u, 0x14020005u})
        for (unsigned char marker : {1, 2, 255})
            CheckTextureVersion(version, marker);
    std::puts("Win32 texture versions: decal migration, parallax boundary, presence bytes and adjacent links passed.");
    NiStream::UnregisterObjectLoader("NiTexturingProperty");
    assert(!FnvNif::FindFactory("NiTexturingProperty"));
    for (unsigned v : {0x0401000fu, 0x04010010u, 0x0a000109u, 0x0a00010au, 0x0a030003u,
                       0x0a030004u, 0x14010001u, 0x14010002u, 0x14020007u})
        for (unsigned char presence : {0, 1, 2}) CheckMapIO(v, presence);
    std::puts("Win32 map streams: 27 version/transform cases, adjacent links and exact bytes passed.");
    CheckCube(false);
    CheckCube(true);
    assert(NiRefObject::ms_lObjectCount == before);
    NiStream::UnregisterObjectLoader("NiSourceCubeMap");
    assert(!FnvNif::FindFactory("NiSourceCubeMap"));
    std::puts("Win32 cube: factory, embedded and prefilled faces, 3 mips, next link and ownership passed.");
}
