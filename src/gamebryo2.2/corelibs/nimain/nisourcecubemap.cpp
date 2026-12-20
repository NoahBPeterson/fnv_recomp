// Gamebryo 2.2: NiSourceCubeMap. The six sources are in +X,-X,+Y,-Y,+Z,-Z order.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "../../../../include/NiSourceCubeMap.h"
#include "../../../../include/NiImageConverter.h"
#include "../../../../include/NiImagePath.h"
#include "../../../../include/NiPath.h"
#include "../../../../include/NiSearchPath.h"
#include "../../../../include/NiFile.h"
#include "../../../../include/NiPixelData.h"
#include "../../../../include/NiViewerStrings.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiRenderer.h"
#include "../../../../include/NiStream.h"
#include "fnv_native_allocator.h"
#include "fnv_native_stream_bytes.h"
#include <cstring>

extern bool DAT_011a9594;
bool __cdecl NiFile_Access(const char* pcName, int eMode);

#if defined(_M_IX86)
FNV_NI_LAYOUT_CHECK(CubeMapSize, sizeof(NiSourceCubeMap), 0x4c, 0);
FNV_NI_LAYOUT_CHECK(CubeMapPixels, offsetof(NiSourceCubeMap, m_spSrcPixelData), 0x3c, 0);
FNV_NI_LAYOUT_CHECK(CubeMapFile, offsetof(NiSourceCubeMap, m_pFile), 0x44, 0);
FNV_NI_LAYOUT_CHECK(CubeMapFace, offsetof(NiSourceCubeMap, m_eFace), 0x48, 0);
#endif

// The stock renderer's cube upload (slot 81) is not the 2D texture path.
static bool CreateCubeRendererData(NiRenderer* renderer, NiSourceCubeMap* cube)
{
    using CreateCubeFn = bool (__thiscall*)(NiRenderer*, NiSourceCubeMap*);
    return (*reinterpret_cast<CreateCubeFn**>(renderer))[81](renderer, cube);
}

// @fnv 0x00a60850
bool NiSourceCubeMap::RegisterStreamables(NiStream& stream)
{
    return NiSourceTexture::RegisterStreamables(stream);
}

// @fnv 0x00a60cb0
const NiRTTI* NiSourceCubeMap::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a60f30
NiObject* __cdecl CreateNiSourceCubeMap()
{
    return new NiSourceCubeMap;
}

// @fnv 0x00a60880
bool NiSourceCubeMap::IsEqual(NiObject* object) const
{
    if (!NiSourceTexture::IsEqual(object))
        return false;
    const auto& other = *static_cast<const NiSourceCubeMap*>(object);
    return m_kFormatPrefs.m_ePreferredPixelLayout == other.m_kFormatPrefs.m_ePreferredPixelLayout &&
           m_kFormatPrefs.m_eMipFlag == other.m_kFormatPrefs.m_eMipFlag &&
           m_kFormatPrefs.m_eAlphaFormat == other.m_kFormatPrefs.m_eAlphaFormat &&
           m_bStatic == other.m_bStatic;
}

// @fnv 0x00a60800
bool NiSourceCubeMap::CreateRendererData()
{
    auto* renderer = NiRenderer::ms_pRenderer;
    const bool result = !renderer || CreateCubeRendererData(renderer, this);
    delete m_pFile;
    m_pFile = nullptr;
    return result;
}

// @fnv 0x00a61480
void NiSourceCubeMap::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiSourceTexture::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
}

// @fnv 0x00a60ba0
void NiSourceCubeMap::LinkObject(NiStream& stream)
{
    if (stream.m_uiNifFileVersion >= 0x0A030006)
    {
        NiSourceTexture::LinkObject(stream);
        return;
    }

    NiObjectNET::LinkObject(stream);
    NiPointer<NiPixelData> faces[6];
    if (stream.GetLinkID() == 6)
    {
        for (auto& face : faces)
            face = static_cast<NiPixelData*>(stream.GetLoadedObject());
    }
    // Even a cube already populated from files consumes all six link IDs.
    if (!m_spSrcPixelData.m_pObject)
        LoadFromPixelData(faces[0], faces[1], faces[2], faces[3], faces[4], faces[5]);
}

// @fnv 0x00a60f60
NiSourceCubeMap* __cdecl CreateSpawnedCubeShell(const NiFixedString& name, NiRenderer* renderer,
                                              const NiTexture::TextureFormatPreferences& prefs)
{
    auto* cube = new NiSourceCubeMap;
    cube->m_kFormatPrefs = prefs;
    cube->SetTexturePath(name);
    if (DAT_011a9594)
    {
        cube->LoadPixelDataFromFile();
        if (renderer && !CreateCubeRendererData(renderer, cube))
        {
            delete cube;
            return nullptr;
        }
    }
    return cube;
}

// @fnv 0x00a61040
NiSourceCubeMap* __cdecl NiSourceCubeMap_Create(const NiFixedString& name, NiFile* file, NiRenderer* renderer,
                                               const NiTexture::TextureFormatPreferences& prefs)
{
    auto* cube = new NiSourceCubeMap;
    cube->m_kFormatPrefs = prefs;
    cube->SetTexturePath(name);
    cube->m_pFile = file;
    cube->LoadPixelDataFromFile();
    if (renderer && !CreateCubeRendererData(renderer, cube))
    {
        delete cube;
        return nullptr;
    }
    return cube;
}

// @fnv 0x00a61120
// pdb: NiXenonSourceCubeMapData::CreateCubeMap | NiXenonSourceCubeMapData.obj | retail, upstream name already matches, high, not renamed: the link is the existing name itself, so its spelling stays
// pdb locals: pkD3DDevice9, ulsize, uimipSize, eD3DFmt, pkD3DCubeTex, eD3DRet, ioverhead, uibaseSize
NiSourceCubeMap* __cdecl CreateCubeMap(char* a1, char* a2, char* a3, char* a4, char* a5, char* a6,
                                     NiRenderer* pkRenderer, const NiFixedString&,
                                     const NiTexture::TextureFormatPreferences& prefs)
{
    NiSourceCubeMap* pkMap = new NiSourceCubeMap;
    pkMap->m_kFormatPrefs = prefs;

    NiSearchPath search;
    pkMap->LoadResources(a1, a2, a3, a4, a5, a6, &search);

    if (pkMap->m_eFace)
        pkMap->m_eFace = 0;

    if (pkRenderer && (!pkMap->m_spSrcPixelData.m_pObject || !CreateCubeRendererData(pkRenderer, pkMap)))
    {
        delete pkMap;
        return 0;
    }

    return pkMap;
}

// @fnv 0x00a612a0
void NiSourceCubeMap::LoadBinary(NiStream& stream)
{
    if (stream.m_uiNifFileVersion >= 0x0A030006)
    {
        NiSourceTexture::LoadBinary(stream);
        return;
    }

    // A47350 tail-calls NiObjectNET, not the single-image source loader.
    NiObjectNET::LoadBinary(stream);
    NiRefObject::IncRefCount();
    using FnvStartup::ReadStreamValue;
    unsigned char external;
    ReadStreamValue(stream, external);
    char* names[6]{};
    for (auto& name : names)
        stream.ReadCString(name);

    stream.SetLinkIDCount(6);
    for (unsigned i = 0; i < 6; ++i)
        stream.ReadLinkID();

    if (external)
        LoadResources(names[0], names[1], names[2], names[3], names[4], names[5], stream.m_pkSearchPath);
    for (auto name : names)
        _NiFree_00aa10f0(name);

    ReadStreamValue(stream, m_kFormatPrefs.m_ePreferredPixelLayout);
    ReadStreamValue(stream, m_kFormatPrefs.m_eMipFlag);
    ReadStreamValue(stream, m_kFormatPrefs.m_eAlphaFormat);
    unsigned char isStatic;
    ReadStreamValue(stream, isStatic);
    m_bStatic = isStatic != 0;
    NiRefObject::DecRefCount();
}

// @fnv 0x00a60870
void NiSourceCubeMap::SaveBinary(NiStream& stream)
{
    NiSourceTexture::SaveBinary(stream);
}

// @fnv 0x00a608c0
void NiSourceCubeMap::LoadPixelDataFromFile()
{
    if (m_spSrcPixelData.m_pObject || !m_kPlatformFilename.m_kHandle)
        return;
    auto* converter = NiImageConverter::GetSharedImageConverter();
    m_spSrcPixelData = converter->ReadImage(m_kPlatformFilename.m_kHandle, nullptr, m_pFile);
    // The converter takes ownership of a supplied file, including on failure.
    m_pFile = nullptr;
}

// @fnv 0x00a60cc0
void NiSourceCubeMap::LoadResources(char* px, char* nx, char* py, char* ny, char* pz, char* nz,
                                    NiSearchPath* search)
{
    NiPointer<NiPixelData> faces[6];
    const char* names[] = {px, nx, py, ny, pz, nz};
    auto* converter = NiImageConverter::GetSharedImageConverter();
    char path[260];
    for (unsigned i = 0; i < 6; ++i)
    {
        const auto length = std::strlen(names[i]) + 1;
        auto* copy = static_cast<char*>(_NiMalloc_00aa1070(static_cast<unsigned>(length)));
        ::strcpy_s(copy, length, names[i]);
        NiPath_Standardize(copy);
        char* platformPath = NiImagePath::CreatePlatformPath(copy);
        search->SetPath(platformPath);
        search->Reset_00aa2500();
        while (search->ResolveSearchPath(path, sizeof(path)))
        {
            if (!NiFile_Access(path, 0))
                continue;
            // The PC only retries a missing path, never a failed decoder.
            faces[i] = converter->ReadImage(path, nullptr, nullptr);
            _NiFree_00aa10f0(platformPath);
            _NiFree_00aa10f0(copy);
            break;
        }
        if (!faces[i].m_pObject)
            return;
    }
    LoadFromPixelData(faces[0], faces[1], faces[2], faces[3], faces[4], faces[5]);
}

// The deleting destructor at A61250 releases the pixels before base cleanup.
// NiMemObject supplies the matching sized delete at AA1460.
NiSourceCubeMap::~NiSourceCubeMap()
{
    m_spSrcPixelData = nullptr;
}

// @fnv 0x00a60940
void NiSourceCubeMap::LoadFromPixelData(NiPixelData* px, NiPixelData* nx, NiPixelData* py,
                                        NiPixelData* ny, NiPixelData* pz, NiPixelData* nz)
{
    m_spSrcPixelData = new NiPixelData(px->GetWidth(), px->GetHeight(), px->m_kPixelFormat,
                                      px->m_uiMipmapLevels, 6);
    NiPointer<NiPixelData> faces[6] = {px, nx, py, ny, pz, nz};
    for (unsigned face = 0; face < 6; ++face)
    {
        const NiPixelData* source = faces[face];
        for (unsigned level = 0; level < source->m_uiMipmapLevels; ++level)
        {
            std::memcpy(m_spSrcPixelData->GetPixels(level, face),
                        source->GetPixels(level, 0), source->GetSizeInBytes(level));
        }
    }
}
