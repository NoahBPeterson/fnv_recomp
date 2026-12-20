// gamebryo2.2/corelibs/niconsolerenderer/nid3dshaderfactory.cpp: NiD3DShaderFactory and shader map helpers (46 functions)

#include "../../../../include/BSCoreMessage.h"
#include "../../../../include/NiShaderError.h"
#include "NiShaderRTTI.h"
#include "../../../../include/MemoryManager.h"
#include "../../../../include/NiMemObject.h"
#include "../../../../include/NiPointer.h"
#include "../../../../include/NiRefObject.h"
#include "../../../../include/NiD3DShaderFactory.h"
#include "../../../../include/NiD3DShaderInterface.h"
#include "../../../../include/NiD3DShaderProgramFactory.h"
#include "../../../../include/NiFixedString.h"
#include "../../../../include/NiShader.h"
#include "../../../../include/NiTMapBase.h"
#include "../../../../include/NiTMap.h"
#include "../../../../include/NiTPointerMap.h"
#include "../../../../include/NiTStringPointerMap.h"

#include "../../../../include/NiD3DShaderMaps.inl"

#include "NiMaterialProperty.h"
#include "../../../../include/NiDX9Renderer.h"
NiD3DShaderFactory* NiD3DShaderFactory::ms_pkD3DFactory = nullptr;
extern "C" __declspec(dllimport) void __stdcall InitializeCriticalSection(void*);

#if defined(_M_IX86)
FNV_NI_LAYOUT_CHECK(DX9ShaderFactorySize, sizeof(NiD3DShaderFactory), 0x100, 0);
FNV_NI_LAYOUT_CHECK(DX9ShaderRenderer, offsetof(NiD3DShaderFactory, m_pkRenderer), 0x24, 0);
FNV_NI_LAYOUT_CHECK(DX9ShaderCache, offsetof(NiD3DShaderFactory, m_pkShaderMap), 0x28, 0);
FNV_NI_LAYOUT_CHECK(DX9ShaderIterator, offsetof(NiD3DShaderFactory, m_kLibraryIter), 0x2C, 0);
FNV_NI_LAYOUT_CHECK(DX9ShaderLibraries, offsetof(NiD3DShaderFactory, m_pkLibraryMap), 0x30, 0);
FNV_NI_LAYOUT_CHECK(DX9ShaderLock, offsetof(NiD3DShaderFactory, m_kShaderMapLock), 0x80, 0);
#endif

template <class TAlloc, class TKEY, class TVAL>
__forceinline void* NiTMapBase<TAlloc, TKEY, TVAL>::GetFirstPos() const
{
    for (unsigned int i = 0; i < m_uiHashSize; ++i)
    {
        if (m_ppkHashTable[i])
            return m_ppkHashTable[i];
    }
    return 0;
}

// E91FD0 and B601A0 are shared by more than one map specialization.
// Unlink first: releasing a library can call back into the factory.
template<> bool ShaderLibraryMapBase::RemoveAt(const char* key)
{
    auto link = &m_ppkHashTable[KeyToHashIndex(key)];
    while (auto item = *link)
    {
        if (IsKeysEqual(key, item->m_key))
        {
            *link = item->m_pkNext;
            ClearValue(item);
            DeleteItem(item);
            --m_kItemCount.m_uiCount;
            return true;
        }
        link = &item->m_pkNext;
    }
    return false;
}

class ShaderMaterialCache;
// 0x00e94130 and 0x00e940d0 work on {current material cache at +0, dirty flag at +4}, not on NiD3DShaderFactory.
struct ShaderMaterialCacheSlot
{
    ShaderMaterialCache* m_pCurrent;
    bool m_bDirty;
    void ShutdownPoint3();
    void UpdateShaderMaterialCache(void*);
};

// @fnv 0x00e94130
void ShaderMaterialCacheSlot::ShutdownPoint3()
{
    m_pCurrent = 0;
    UpdateShaderMaterialCache(NiMaterialProperty::GetDefault());
    m_bDirty = true;
}

// @fnv 0x00e92e60
void NiD3DShaderFactory::_SDMInit()
{
    if (!ms_pkD3DFactory)
    {
        ms_pkD3DFactory = new NiD3DShaderFactory;
        ms_pShaderFactory = ms_pkD3DFactory;
    }
    // The PC failure diagnostic at A29680 returns without side effects.
}

// @fnv 0x00e92cf0
NiD3DShaderFactory::NiD3DShaderFactory() : m_pkRenderer(nullptr)
{
    InitializeCriticalSection(m_kShaderMapLock);
    auto& manager = MemoryManager::GetSingleton();
    auto shaders = manager.Allocate(sizeof(ShaderStringMap));
    m_pkShaderMap = shaders ? ::new (shaders) ShaderStringMap(59, true) : nullptr;
    auto libraries = manager.Allocate(sizeof(ShaderLibraryStringMap));
    m_pkLibraryMap = libraries ? ::new (libraries) ShaderLibraryStringMap(37, false) : nullptr;
}

// @fnv 0x00e91f20
const char* NiD3DShaderFactory::GetFirstProgramDirectory(void*& pos)
{
    auto programs = NiD3DShaderProgramFactory::GetInstance();
    return programs ? programs->GetFirstName(pos) : nullptr;
}

// @fnv 0x00e91f40
const char* NiD3DShaderFactory::GetNextProgramDirectory(void*& pos)
{
    auto programs = NiD3DShaderProgramFactory::GetInstance();
    return programs ? programs->GetNextName(pos) : nullptr;
}

// @fnv 0x00e91f60
void NiD3DShaderFactory::AddProgramDirectory(const char* path)
{
    auto programs = NiD3DShaderProgramFactory::GetInstance();
    if (programs)
        programs->AddProgramDirectory(path);
}

// @fnv 0x00e91f80
void NiD3DShaderFactory::RemoveProgramDirectory(const char* path)
{
    auto programs = NiD3DShaderProgramFactory::GetInstance();
    if (programs)
        programs->RemoveProgramDirectory(path);
}

// @fnv 0x00e91fa0
void NiD3DShaderFactory::RemoveAllProgramDirectories()
{
    auto programs = NiD3DShaderProgramFactory::GetInstance();
    if (programs)
        programs->RemoveAllProgramDirectories();
}

// @fnv 0x00e91ea0
void NiD3DShaderFactory::PurgeAllShaderRendererData()
{
    if (m_pkRenderer)
        m_pkRenderer->PurgeAllD3DShaders();
}

// Slots 16/19 and 17/20 are folded in the PC table. Version assembly
// preserves the high bits of both arguments instead of masking to bytes.
// @fnv 0x00e91eb0
unsigned NiD3DShaderFactory::GetPixelShaderMinor(unsigned version) { return version & 0xff; }
unsigned NiD3DShaderFactory::GetVertexShaderMinor(unsigned version) { return version & 0xff; }

// @fnv 0x00e91ee0
unsigned NiD3DShaderFactory::GetPixelShaderMajor(unsigned version) { return (version >> 8) & 0xff; }
unsigned NiD3DShaderFactory::GetVertexShaderMajor(unsigned version) { return (version >> 8) & 0xff; }

// @fnv 0x00e91ec0
unsigned NiD3DShaderFactory::MakePixelShaderVersion(unsigned major, unsigned minor)
{
    return ((0xffffff00u | major) << 8) | minor;
}

// @fnv 0x00e91ef0
unsigned NiD3DShaderFactory::MakeVertexShaderVersion(unsigned major, unsigned minor)
{
    return ((0xfffffe00u | major) << 8) | minor;
}

// @fnv 0x00e91fc0
const char* NiD3DShaderFactory::GetPlatform() { return "DX9"; }

// @fnv 0x00e91f10
// src: XBOX_PDB 0x00e91f10
NiD3DShaderFactory* NiD3DShaderFactory::GetShaderFactory()
{
    return ms_pkD3DFactory;
}

extern int __cdecl NiSprintf(char*, unsigned, const char*, ...);

// 01094C50 is "%s%d": ~0u is the signed -1 key in the PC cache.
static void ShaderCacheKey(char (&buffer)[260], const char* name, unsigned implementation)
{
    NiSprintf(buffer, sizeof(buffer), "%s%d", name, static_cast<int>(implementation));
}

// @fnv 0x00e921d0
NiShader* NiD3DShaderFactory::FindShader(const char* name, unsigned implementation)
{
    if (!m_pkShaderMap)
        return nullptr;
    NiShader* shader = nullptr;
    char key[260];
    ShaderCacheKey(key, name, implementation);
    return static_cast<ShaderMapBase*>(m_pkShaderMap)->GetAt(key, shader) ? shader : nullptr;
}

// @fnv 0x00e929c0
void NiD3DShaderFactory::InsertShader(NiShader* shader, unsigned implementation)
{
    if (shader)
    {
        char key[260];
        ShaderCacheKey(key, shader->GetName().m_kHandle, implementation);
        if (m_pkShaderMap)
            static_cast<ShaderMapBase*>(m_pkShaderMap)->SetAt(key, shader);
    }
}

// @fnv 0x00e923f0
void NiD3DShaderFactory::RemoveShader(const char* name, unsigned implementation)
{
    if (m_pkShaderMap)
    {
        char key[260];
        ShaderCacheKey(key, name, implementation);
        static_cast<ShaderMapBase*>(m_pkShaderMap)->RemoveAt(key);
    }
}

// @fnv 0x00e92460
void NiD3DShaderFactory::RemoveAllShaders()
{
    if (m_pkShaderMap)
        static_cast<ShaderMapBase*>(m_pkShaderMap)->RemoveAll();
}

// @fnv 0x00e92730
bool NiD3DShaderFactory::IsDefaultShader(NiShader* shader)
{
    if (!shader)
        return false;
    auto d3d = static_cast<NiD3DShaderInterface*>(shader->DynamicCast(&NiShaderTypes::NiD3DShaderInterface));
    return d3d && d3d->IsShaderEnabled();
}

// @fnv 0x00e91e60
void NiD3DShaderFactory::SetRenderer(NiDX9Renderer* renderer)
{
    if (m_pkRenderer == renderer)
        return;
    m_pkRenderer = renderer;
    for (auto library = GetFirstLibrary(); library; library = GetNextLibrary())
        static_cast<NiD3DShaderLibrary*>(library)->SetRenderer(renderer);
}

// @fnv 0x00b57f20
// pdb: NiTMapBase<NiTPointerAllocator<unsigned int>,NiNode *,unsigned int>::GetAt | NiBSBoneLODController.obj | debug, object-file run extension, low
// pdb params: key, val
// pdb locals: pkItem, uiIndex
template <>
void ShaderMapBase::GetNext(void*& pos, const char*& key, NiShader*& val) const
{
    EntryType* item = static_cast<EntryType*>(pos);
    key = item->m_key;
    val = item->m_val;
    EntryType* next = item->m_pkNext;
    if (next)
    {
        pos = next;
        return;
    }
    unsigned int i = KeyToHashIndex(item->m_key);
    i = i + 1;
    while (i < m_uiHashSize)
    {
        EntryType* p = m_ppkHashTable[i];
        if (p)
        {
            pos = p;
            return;
        }
        i++;
    }
    pos = 0;
}

// Advances the library-map iterator, retaining the returned library.
// @fnv 0x00e6e630
template <>
void ShaderLibraryMapBase::GetNext(void*& pos, const char*& key, NiPointer<NiShaderLibrary>& val) const
{
    EntryType* pNode = static_cast<EntryType*>(pos);
    key = pNode->m_key;
    val = pNode->m_val;
    if (pNode->m_pkNext != 0)
    {
        pos = pNode->m_pkNext;
        return;
    }
    unsigned int uiIndex = KeyToHashIndex(pNode->m_key) + 1;
    if (uiIndex >= m_uiHashSize)
    {
        pos = 0;
        return;
    }
    EntryType** p = m_ppkHashTable + uiIndex;
    do
    {
        pNode = *p;
        if (pNode != 0)
        {
            pos = pNode;
            return;
        }
        ++uiIndex;
        ++p;
    } while (uiIndex < m_uiHashSize);
    pos = 0;
}

extern "C" __declspec(dllimport) void __stdcall EnterCriticalSection(void*);
extern "C" __declspec(dllimport) void __stdcall LeaveCriticalSection(void*);

// @fnv 0x00e92270
bool NiD3DShaderFactory::ReleaseShaderByName(const char* name, unsigned implementation)
{
    if (!name || !*name)
        return false;
    if (!FindShader(name, implementation))
    {
        auto fallback = FindShader(name, ~0u);
        if (!fallback || fallback->GetImplementation() != implementation)
            return false;
    }
    EnterCriticalSection(m_kShaderMapLock);
    bool released = false;
    for (auto library = GetFirstLibrary(); library; library = GetNextLibrary())
    {
        if (library->ReleaseShaderByName(name, implementation))
        {
            released = true;
            break;
        }
    }
    LeaveCriticalSection(m_kShaderMapLock);
    return released;
}

// @fnv 0x00e92330
bool NiD3DShaderFactory::ReleaseShader(NiShader* shader)
{
    if (!shader)
        return false;
    if (FindShader(shader->GetName().m_kHandle, shader->GetImplementation()) != shader &&
        FindShader(shader->GetName().m_kHandle, ~0u) != shader)
        return false;
    EnterCriticalSection(m_kShaderMapLock);
    bool released = false;
    for (auto library = GetFirstLibrary(); library; library = GetNextLibrary())
    {
        if (library->ReleaseShader(shader))
        {
            released = true;
            break;
        }
    }
    LeaveCriticalSection(m_kShaderMapLock);
    return released;
}

// @fnv 0x00e92470
void NiD3DShaderFactory::RestoreAllShaderRendererData()
{
    if (!m_pkRenderer || !m_pkShaderMap)
        return;
    void* pos = static_cast<ShaderMapBase*>(m_pkShaderMap)->GetFirstPos();
    while (pos)
    {
        const char* name;
        NiShader* shader;
        static_cast<ShaderMapBase*>(m_pkShaderMap)->GetNext(pos, name, shader);
        if (!shader || shader->IsInitialized())
            continue;
        auto d3d = static_cast<NiD3DShaderInterface*>(shader);
        d3d->SetShaderObject(reinterpret_cast<GraphicsRenderer*>(m_pkRenderer));
        d3d->RecreateRendererData();
        m_pkRenderer->RegisterD3DShader(d3d);
    }
}

// @fnv 0x00e92c40
void NiD3DShaderFactory::RemoveAllLibraries()
{
    if (!m_pkLibraryMap)
        return;
    auto current = NiD3DShaderFactory::GetFirstLibrary();
    while (current)
    {
        static_cast<ShaderLibraryMapBase*>(m_pkLibraryMap)->RemoveAt(current->GetName());
        current = NiD3DShaderFactory::GetNextLibrary();
    }
    static_cast<ShaderLibraryMapBase*>(m_pkLibraryMap)->RemoveAll();
}

extern "C" __declspec(dllimport) void __stdcall DeleteCriticalSection(void* criticalSection);

// @fnv 0x00e92dc0
NiD3DShaderFactory::~NiD3DShaderFactory()
{
    NiD3DShaderFactory::RemoveAllShaders();
    NiD3DShaderFactory::RemoveAllLibraries();

    // The maps were placement-constructed on the game heap. Their buckets
    // and the outer factory use separate Gamebryo allocation paths.
    auto& manager = MemoryManager::GetSingleton();
    if (auto shaders = static_cast<ShaderStringMap*>(m_pkShaderMap))
    {
        shaders->~ShaderStringMap();
        manager.Deallocate(shaders);
    }
    if (auto libraries = static_cast<ShaderLibraryStringMap*>(m_pkLibraryMap))
    {
        libraries->~ShaderLibraryStringMap();
        manager.Deallocate(libraries);
    }
    m_pkShaderMap = nullptr;
    m_pkLibraryMap = nullptr;
    m_pkRenderer = nullptr;
    DeleteCriticalSection(m_kShaderMapLock);
}

// @fnv 0x00e92a40
void NiD3DShaderFactory::InsertLibrary(NiShaderLibrary* library)
{
    if (library)
        static_cast<ShaderLibraryMapBase*>(m_pkLibraryMap)->SetAt(library->GetName(), ShaderLibraryRef(library));
}

// @fnv 0x00e92a70
NiShaderLibrary* NiD3DShaderFactory::FindLibrary(const char* name)
{
    ShaderLibraryRef ref;
    return static_cast<ShaderLibraryMapBase*>(m_pkLibraryMap)->GetAt(name, ref) ? ref.m_pObject : nullptr;
}

// @fnv 0x00e92ae0
void NiD3DShaderFactory::RemoveLibrary(const char* name)
{
    auto map = static_cast<ShaderLibraryMapBase*>(m_pkLibraryMap);
    ShaderLibraryRef ref;
    // The map and this temporary must be the only two owners.
    if (map->GetAt(name, ref) && ref.m_pObject->GetRefCount() == 2)
        map->RemoveAt(name);
}

// @fnv 0x00e92b50
NiShaderLibrary* NiD3DShaderFactory::GetFirstLibrary()
{
    if (!m_pkLibraryMap)
        return nullptr;
    m_kLibraryIter = static_cast<ShaderLibraryMapBase*>(m_pkLibraryMap)->GetFirstPos();
    return NiD3DShaderFactory::GetNextLibrary();
}

// @fnv 0x00e92be0
NiShaderLibrary* NiD3DShaderFactory::GetNextLibrary()
{
    if (!m_pkLibraryMap || !m_kLibraryIter)
        return nullptr;
    const char* key;
    ShaderLibraryRef ref;
    static_cast<ShaderLibraryMapBase*>(m_pkLibraryMap)->GetNext(m_kLibraryIter, key, ref);
    return ref.m_pObject;
}

struct ShaderRGB
{
    float r, g, b;
};
struct ShaderRGBA
{
    float r, g, b, a;
};
class ShaderMaterialCache;
struct ShaderMaterialSource
{
    unsigned int unk00, unk04, unk08, unk0C, unk10, unk14, unk18;
    ShaderRGB diffuse;
    ShaderRGB specular;
    ShaderRGB* specularOverride;
    float glossiness;
    float alpha;
    unsigned int unk40;
    unsigned int revision;
    ShaderMaterialCache* cache;
};
extern ShaderRGB DAT_011f4998;

class ShaderMaterialCache : public NiMemObject
{
  public:
    ShaderRGBA ambient, emissive, diffuse, specular;
    float glossiness;
    unsigned int revision;
    ShaderMaterialCache(ShaderMaterialSource* material) : revision(0)
    {
        CopyColorIfChanged(material);
    }
    __declspec(noinline) bool CopyColorIfChanged(ShaderMaterialSource* material);
};

bool ShaderMaterialCache::CopyColorIfChanged(ShaderMaterialSource* material)
{
    if (revision == material->revision)
        return false;
    revision = material->revision;
    ShaderRGB* spec = material->specularOverride;
    if (!spec)
        spec = &material->specular;
    float alpha = material->alpha;
    specular.r = spec->r;
    specular.g = spec->g;
    specular.b = spec->b;
    specular.a = alpha;
    emissive.r = DAT_011f4998.r;
    emissive.g = DAT_011f4998.g;
    emissive.b = DAT_011f4998.b;
    emissive.a = alpha;
    ambient.r = DAT_011f4998.r;
    ambient.g = DAT_011f4998.g;
    ambient.b = DAT_011f4998.b;
    ambient.a = alpha;
    diffuse.r = material->diffuse.r;
    diffuse.g = material->diffuse.g;
    diffuse.b = material->diffuse.b;
    diffuse.a = alpha;
    glossiness = material->glossiness;
    return true;
}

// Creates or updates the ShaderMaterialCache for the material, copying colors if the revision changed, and sets m_shutdown when state changes.
// @fnv 0x00e940d0
void ShaderMaterialCacheSlot::UpdateShaderMaterialCache(void* parameter)
{
    ShaderMaterialSource* material = (ShaderMaterialSource*)parameter;
    ShaderMaterialCache* object = material->cache;
    if (!object)
    {
        object = new ShaderMaterialCache(material);
        material->cache = object;
        m_bDirty = true;
    }
    if (object->CopyColorIfChanged(material))
        m_bDirty = true;
    if (object != m_pCurrent)
    {
        m_bDirty = true;
        m_pCurrent = object;
    }
}

// @fnv 0x00e920a0
// pdb: NiD3DShaderFactory::RetrieveShader | NiD3DShaderFactory.obj
NiShader* NiD3DShaderFactory::RetrieveShader(const char* name, unsigned implementation, bool reportNotFound)
{
    if (!m_pkRenderer)
    {
        if (auto message = BSCoreMessage::Get())
            message->vf05(4, "Attempting to RetrieveShader w/out a valid renderer!\n", 0, 0, 0);
        return nullptr;
    }
    if (!name || !*name)
    {
        NiShaderFactory_ReportError(1, 0, "Attempting to RetrieveShader w/out a valid name!\n");
        return nullptr;
    }

    auto shader = FindShader(name, implementation);
    if (!shader)
    {
        EnterCriticalSection(m_kShaderMapLock);
        // The PC resets library iteration before rechecking the cache under the lock.
        auto library = GetFirstLibrary();
        shader = FindShader(name, implementation);
        if (!shader)
        {
            for (; library; library = GetNextLibrary())
            {
                shader = library->CreateShader(m_pkRenderer, name, implementation);
                if (shader)
                {
                    InsertShader(shader, implementation);
                    auto d3d = static_cast<NiD3DShaderInterface*>(shader);
                    m_pkRenderer->RegisterD3DShader(d3d);
                    d3d->SetShaderObject(reinterpret_cast<GraphicsRenderer*>(m_pkRenderer));
                    break;
                }
            }
        }
        LeaveCriticalSection(m_kShaderMapLock);
    }
    if (reportNotFound && !shader)
        NiShaderFactory_ReportError(1, 0, "Failed to find shader %s, Implementation %d\n", name, implementation);
    return shader;
}
