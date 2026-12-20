#include <windows.h>
#include <d3d9.h>
#include "../../../../include/NiDX9Renderer.h"
#include "../../../../include/NiShaderError.h"
#include "../../../../include/MemoryManagerGlobals.h"
#include "../../../../include/NiTListBase.h"
#include "../../../../include/NiTListItem.h"
// gamebryo2.2/corelibs/niconsolerenderer/nid3dshaderprogramfactory.cpp: NiD3DShaderProgramFactory, ProgFactoryDirs, ShaderEntryOwner (26 functions)

#include "../../../../include/NiD3DShaderProgramCreator.h"
#include "../../../../include/NiD3DPixelShader.h"
#include "../../../../include/NiD3DVertexShader.h"
#include "../../../../include/NiRefObject.h"
#include "../../../../include/NiD3DShaderProgramFactory.h"
#include "../../../../include/NiMemObject.h"
#include "../../../../include/NiTStringPointerMap.h"

#include "../../../../include/NiStringCompare.h"
#include "../../../../include/NiLayoutCheck.h"
#include <cstring>
#include <cctype>
#include <new>

void* _NiMalloc_00aa1070(unsigned);
void _NiFree_00aa10f0(void*);

using ProgramDirNode = NiTListItem<char*>;
using ProgramDirList = NiTPointerList<char*>;
FNV_NI_LAYOUT_CHECK(ProgramDirListOffset, offsetof(NiD3DShaderProgramFactory, m_kProgramDirectories), 8, 16);
FNV_NI_LAYOUT_CHECK(ProgramDirNodeSize, sizeof(ProgramDirNode), 12, 24);

// @fnv 0x00e93000
const char* NiD3DShaderProgramFactory::GetNextName(void*& pos)
{
    auto item = static_cast<ProgramDirNode*>(pos);
    if (!item)
        return nullptr;
    pos = item->m_pkNext;
    return item->m_element;
}

// @fnv 0x00e92fe0
const char* NiD3DShaderProgramFactory::GetFirstName(void*& pos)
{
    pos = m_kProgramDirectories.m_pkHead;
    return GetNextName(pos);
}

static ProgramDirNode* FindProgramDir(ProgramDirList& list, char (&path)[260], const char* dir)
{
    strcpy_s(path, sizeof(path), dir);
    for (char* p = path; *p; ++p)
        if (*p == '/')
            *p = '\\';
    for (auto item = list.m_pkHead; item; item = item->m_pkNext)
        if (item->m_element && !NiStricmp(item->m_element, path))
            return item;
    return nullptr;
}

static void UnlinkProgramDir(ProgramDirList& list, ProgramDirNode* item)
{
    if (item->m_pkPrev)
        item->m_pkPrev->m_pkNext = item->m_pkNext;
    else
        list.m_pkHead = item->m_pkNext;
    if (item->m_pkNext)
        item->m_pkNext->m_pkPrev = item->m_pkPrev;
    else
        list.m_pkTail = item->m_pkPrev;
    item->m_element = nullptr;
    item->~ProgramDirNode();
    list.m_kItemCount.Deallocate(item);
    --list.m_kItemCount.m_uiCount;
}

// @fnv 0x00e93960
void NiD3DShaderProgramFactory::AddProgramDirectory(const char* dir)
{
    if (!dir || !*dir)
        return;
    auto& list = m_kProgramDirectories;
    char path[260];
    if (FindProgramDir(list, path, dir))
        return;
    const auto bytes = std::strlen(path) + 1;
    auto copy = static_cast<char*>(_NiMalloc_00aa1070(static_cast<unsigned>(bytes)));
    strcpy_s(copy, bytes, path);
    auto node = ::new (list.m_kItemCount.Allocate()) ProgramDirNode{list.m_pkHead, nullptr, copy};
    if (list.m_pkHead)
        list.m_pkHead->m_pkPrev = node;
    else
        list.m_pkTail = node;
    ++list.m_kItemCount.m_uiCount;
    list.m_pkHead = node;
}

// @fnv 0x00e93bb0
void NiD3DShaderProgramFactory::RemoveProgramDirectory(const char* dir)
{
    if (!dir || !*dir)
        return;
    char path[260];
    // PC E93C9E returns the node only. Unlike E93CC0 it does not free the text.
    if (auto item = FindProgramDir(m_kProgramDirectories, path, dir))
        UnlinkProgramDir(m_kProgramDirectories, item);
}

// @fnv 0x00e93cc0
void NiD3DShaderProgramFactory::RemoveAllProgramDirectories()
{
    auto& list = m_kProgramDirectories;
    for (auto pos = list.m_pkHead; pos; )
    {
        auto item = pos;
        pos = item->m_pkNext;
        if (auto text = item->m_element)
        {
            UnlinkProgramDir(list, item);
            _NiFree_00aa10f0(text);
        }
    }
}

NiD3DShaderProgramFactory::CreatorMap* NiD3DShaderProgramFactory::ms_pkShaderCreators = nullptr;

// @fnv 0x00e93d80
void NiD3DShaderProgramFactory::CreateShaderCreatorMap()
{
    auto storage = MemoryManager::GetSingleton().Allocate(sizeof(CreatorMap));
    ms_pkShaderCreators = storage ? ::new (storage) CreatorMap(37, true) : nullptr;
}

// @fnv 0x00e93df0
void NiD3DShaderProgramFactory::_SDMInit()
{
    if (!ms_pkShaderCreators)
        CreateShaderCreatorMap();
}

// @fnv 0x00e933d0
void NiD3DShaderProgramFactory::_SDMShutdown()
{
    ms_pkShaderCreators->RemoveAll();
    ms_pkShaderCreators->~CreatorMap();
    MemoryManager::GetSingleton().Deallocate(ms_pkShaderCreators);
    ms_pkShaderCreators = nullptr;
}

static void LowerShaderExtension(char (&result)[256], const char* source)
{
    for (unsigned i = 0; i < sizeof(result); ++i)
    {
        result[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(source[i])));
        if (!result[i])
            break;
    }
}

// @fnv 0x00e93e70
bool NiD3DShaderProgramFactory::RegisterCreator(const char* extension, NiD3DShaderProgramCreator* creator)
{
    if (!extension || std::strchr(extension, '.'))
        return false;
    char key[256];
    LowerShaderExtension(key, extension);
    if (!ms_pkShaderCreators)
        CreateShaderCreatorMap();
    ms_pkShaderCreators->SetAt(key, creator);
    return true;
}

bool __cdecl NiD3DUtility_GetFileExtension(const char*, char*, unsigned);

// @fnv 0x00e932f0
NiD3DShaderProgramCreator* NiD3DShaderProgramFactory::GetShaderCreator(const char* filename)
{
    if (!ms_pkShaderCreators || !filename || !*filename)
        return nullptr;
    char key[256]{};
    NiD3DUtility_GetFileExtension(filename, key, sizeof(key));
    LowerShaderExtension(key, key[1] ? key + 1 : filename);
    NiD3DShaderProgramCreator* creator = nullptr;
    return ms_pkShaderCreators->GetAt(key, creator) ? creator : nullptr;
}

// @fnv 0x00e93260
void NiD3DShaderProgramFactory::UnregisterShaderCreator(NiD3DShaderProgramCreator* creator)
{
    if (!ms_pkShaderCreators)
        return;

    // A compiler can own multiple extensions. Advance before freeing a key.
    void* pos = ms_pkShaderCreators->GetFirstPos();
    while (pos)
    {
        const char* extension;
        NiD3DShaderProgramCreator* current;
        ms_pkShaderCreators->GetNext(pos, extension, current);
        if (current == creator)
            ms_pkShaderCreators->RemoveAt(extension);
    }
}

FNV_NI_LAYOUT_CHECK(ProgramFactorySize, sizeof(NiD3DShaderProgramFactory), 0x1c, 0x38);
FNV_NI_LAYOUT_CHECK(ProgramVertexMapOffset, offsetof(NiD3DShaderProgramFactory, m_pkVertexShaderMap), 0x14, 0x28);
FNV_NI_LAYOUT_CHECK(ProgramPixelMapOffset, offsetof(NiD3DShaderProgramFactory, m_pkPixelShaderMap), 0x18, 0x30);

template<class Map>
static Map* AllocateProgramMap()
{
    auto storage = MemoryManager::GetSingleton().Allocate(sizeof(Map));
    return storage ? ::new (storage) Map(59, false) : nullptr;
}

template<class Map>
static void FreeProgramMap(Map* map)
{
    if (!map)
        return;
    map->RemoveAll();
    map->~Map();
    MemoryManager::GetSingleton().Deallocate(map);
}

// @fnv 0x00e93ad0
NiD3DShaderProgramFactory::NiD3DShaderProgramFactory()
    : m_kProgramDirectories{},
      m_pkVertexShaderMap(AllocateProgramMap<VertexMap>()),
      m_pkPixelShaderMap(AllocateProgramMap<PixelMap>())
{
}

// @fnv 0x00e93e00
NiD3DShaderProgramFactory::~NiD3DShaderProgramFactory()
{
    FreeProgramMap(m_pkVertexShaderMap);
    FreeProgramMap(m_pkPixelShaderMap);
    RemoveAllProgramDirectories();
    // B71300 returns any null directory entries skipped by E93CC0.
    while (m_kProgramDirectories.m_pkHead)
        UnlinkProgramDir(m_kProgramDirectories, m_kProgramDirectories.m_pkHead);
}

// @fnv 0x00e92eb0
NiD3DShaderProgramFactory* NiD3DShaderProgramFactory::GetInstance()
{
    return ms_pkFactory;
}

// @fnv 0x00e92ec0
void NiD3DShaderProgramFactory::Shutdown()
{
    delete ms_pkFactory;
    ms_pkFactory = nullptr;
}

// @fnv 0x00e93020
NiD3DVertexShader* NiD3DShaderProgramFactory::GetVertexShader(const char* name)
{
    NiD3DVertexShader* value = nullptr;
    return m_pkVertexShaderMap && m_pkVertexShaderMap->GetAt(name, value) ? value : nullptr;
}

// @fnv 0x00e93060
NiD3DPixelShader* NiD3DShaderProgramFactory::GetPixelShader(const char* name)
{
    NiD3DPixelShader* value = nullptr;
    return m_pkPixelShaderMap && m_pkPixelShaderMap->GetAt(name, value) ? value : nullptr;
}

// @fnv 0x00e937f0
void NiD3DShaderProgramFactory::InsertVertexShaderIntoMap(NiD3DVertexShader* shader)
{
    if (shader && m_pkVertexShaderMap)
        m_pkVertexShaderMap->SetAt(shader->GetName(), shader);
}

// @fnv 0x00e93820
void NiD3DShaderProgramFactory::InsertPixelShaderIntoMap(NiD3DPixelShader* shader)
{
    if (shader && m_pkPixelShaderMap)
        m_pkPixelShaderMap->SetAt(shader->GetName(), shader);
}

// @fnv 0x00e93850
NiD3DVertexShader* NiD3DShaderProgramFactory::CreateVertexShaderFromBuffer(const void* data,
    unsigned size, const char* extension, const char* name, const char* entryPoint, const char* target,
    void* declaration, unsigned usage, bool softwareVP, bool recoverable)
{
    if (!ms_pkFactory || !data || !size)
        return nullptr;
    if (auto cached = ms_pkFactory->GetVertexShader(name))
        return cached;
    auto creator = GetShaderCreator(extension);
    if (!creator)
        return nullptr;
    auto shader = creator->CreateVertexShader(data, size, name, entryPoint, target,
                                             declaration, usage, softwareVP, recoverable);
    ms_pkFactory->InsertVertexShaderIntoMap(shader);
    return shader;
}

// @fnv 0x00e938e0
NiD3DPixelShader* NiD3DShaderProgramFactory::CreatePixelShaderFromBuffer(const void* data,
    unsigned size, const char* extension, const char* name, const char* entryPoint, const char* target,
    bool recoverable)
{
    if (!ms_pkFactory || !data || !size)
        return nullptr;
    if (auto cached = ms_pkFactory->GetPixelShader(name))
        return cached;
    auto creator = GetShaderCreator(extension);
    if (!creator)
        return nullptr;
    auto shader = creator->CreatePixelShader(data, size, name, entryPoint, target, recoverable);
    ms_pkFactory->InsertPixelShaderIntoMap(shader);
    return shader;
}

namespace fnv_00e92ee0 {
// If a global flag is set and pkVertexShader is non-null, returns true when already recreated, otherwise asks its creator to recreate it.
// @fnv 0x00e92ee0
// src: XBOX_PDB 0x00e92ee0
// pdb: NiD3DShaderProgramFactory::RecreateVertexShader | NiD3DShaderProgramFactory.obj | retail, upstream name already matches, high
// pdb params: pkVertexShader
// pdb locals: pkCreator
bool __cdecl NiD3DShaderProgramFactory_RecreateVertexShader(NiD3DVertexShader* pkVertexShader)
{
    NiD3DShaderProgramCreator* pkCreator;
    if (NiD3DShaderProgramFactory::GetInstance() && pkVertexShader)
    {
        if (pkVertexShader->IsRecreated())
            return true;
        pkCreator = pkVertexShader->GetCreator();
        if (pkCreator)
            return pkCreator->Recreate(pkVertexShader);
    }
    return false;
}
}  // namespace fnv_00e92ee0

namespace fnv_00e92f30 {
// Returns true if the pixel shader can be recreated or its creator successfully recreates it, otherwise false.
// @fnv 0x00e92f30
// src: XBOX_PDB 0x00e92f30
// pdb: NiD3DShaderProgramFactory::RecreatePixelShader | NiD3DShaderProgramFactory.obj | retail, upstream name already matches, high
// pdb params: pkPixelShader
// pdb locals: pkCreator
bool NiD3DShaderProgramFactory_RecreatePixelShader(NiD3DPixelShader* pkPixelShader)
{
    NiD3DShaderProgramCreator* pkCreator;
    if (NiD3DShaderProgramFactory::GetInstance() && pkPixelShader)
    {
        if (pkPixelShader->GetD3DPixelShader())
            return true;
        pkCreator = pkPixelShader->GetCreator();
        if (pkCreator)
            return pkCreator->Recreate(pkPixelShader);
    }
    return false;
}
}  // namespace fnv_00e92f30

IDirect3DDevice9* NiD3DShaderProgramFactory::ms_pkD3DDevice = nullptr;
NiDX9Renderer* NiD3DShaderProgramFactory::ms_pkD3DRenderer = nullptr;
FnvStartup::DX9RenderState* NiD3DShaderProgramFactory::ms_pkD3DRenderState = nullptr;

// @fnv 0x00e92f70
void NiD3DShaderProgramFactory::SetD3DRenderer(NiDX9Renderer* renderer)
{
    ms_pkD3DRenderer = renderer;
    auto next = renderer ? renderer->pD3DDevice : nullptr;
    if (!renderer)
        ms_pkD3DRenderState = nullptr;
    if (ms_pkD3DDevice)
        ms_pkD3DDevice->Release();
    ms_pkD3DDevice = next;
    if (next)
        next->AddRef();
    if (renderer)
        ms_pkD3DRenderState = ms_pkD3DRenderer->pRenderState;
}

bool __cdecl NiFile_Access(const char* pcName, int eMode);
bool __cdecl NiD3DUtility_GetSplitPath(const char*, char*, char*, char*, char*);
int __cdecl NiSprintf(char*, unsigned, const char*, ...);

// Resolves a shader program file path by checking registered directories and returns true if the file exists.
// @fnv 0x00e930a0
// src: XBOX_RETAIL_PDB 0x00e930a0
// pdb: NiD3DShaderProgramFactory::ResolveShaderFileName | NiD3DShaderProgramFactory.obj | retail, string-set bridge, high
// pdb params: pcOriginalName, pcTrueName, uiStringLen
// pdb locals: acFileExt, acDir, acFileName, pacProgDir, kIter, acDrive, bGood
bool NiD3DShaderProgramFactory_ResolveShaderFileName(const char* pcOriginalName, char* pcTrueName, unsigned int uiStringLen)
{
    if (NiFile_Access(pcOriginalName, 0))
    {
        strcpy_s(pcTrueName, uiStringLen, pcOriginalName);
        return true;
    }
    if (!NiD3DShaderProgramFactory::GetInstance())
    {
        NiShaderFactory_ReportError(1, false, "No valid shader program factory\n");
        return false;
    }
    char acDrive[4];
    char acDir[260];
    char acFileName[260];
    char acExt[256];
    NiD3DUtility_GetSplitPath(pcOriginalName, acDrive, acDir, acFileName, acExt);
    void* kIter;
    const char* pcDir = NiD3DShaderProgramFactory::GetInstance()->GetFirstName(kIter);
    while (pcDir)
    {
        char valid = pcDir[0];
        if (valid)
        {
            if (pcDir[strlen(pcDir) - 1] != '/' && pcDir[strlen(pcDir) - 1] != '\\')
                NiSprintf(pcTrueName, uiStringLen, "%s\\%s%s", pcDir, acFileName, acExt);
            else
                NiSprintf(pcTrueName, uiStringLen, "%s%s%s", pcDir, acFileName, acExt);
        }
        else
        {
            NiShaderFactory_ReportError(1, false, "Invalid or no shader program directory\n");
        }
        if (valid)
        {
            if (NiFile_Access(pcTrueName, 0))
                return true;
            NiShaderFactory_ReportError(1, true, "Shader program file not found %s in directory %s\n", pcOriginalName, pcDir);
        }
        pcDir = NiD3DShaderProgramFactory::GetInstance()->GetNextName(kIter);
    }
    return false;
}
