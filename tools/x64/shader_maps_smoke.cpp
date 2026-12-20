#include "fnv_native_allocator.h"
#include "fnv_native_pointer_pool.inl"
#include "BSCoreMessage.h"
#include "MessageHandler.h"
#include "MemoryManagerGlobals.h"
#include "NiShader.h"
#include "NiShaderRTTI.h"
#include "NiDX9Renderer.h"
#include "NiD3DShaderInterface.h"
#include "NiD3DShaderFactory.h"
#include "NiD3DShaderProgramFactory.h"
#include "NiFile.h"
#include "NiTListItem.h"
#include "NiTMapIteration.inl"
#include <cassert>
#include <cctype>
#include <initializer_list>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <io.h>

#include "NiD3DVertexShader.h"
#include "NiD3DPixelShader.h"
#include "NiD3DShaderProgramCreator.h"
#include "NiD3DXShader.h"

// Exercise the production NiFile_Access overloads with a read-only callback
// confined to the disposable test directory, without booting the archive system.
static bool DAT_011ac228(const char* path, NiFile::OpenMode mode)
{
    assert(mode == NiFile::READ_ONLY);
    return _access(path, 0) == 0;
}

extern "C" __declspec(dllimport) void __stdcall InitializeCriticalSection(void*);
extern "C" __declspec(dllimport) void __stdcall DeleteCriticalSection(void*);
extern "C" __declspec(dllimport) void __stdcall EnterCriticalSection(void*);
extern "C" __declspec(dllimport) void __stdcall LeaveCriticalSection(void*);
#include "NiD3DShaderMaps.inl"
// The real handler teardown may delete a 70-byte warning file. Record
// the request at the filesystem boundary; never access the user's files.
static int warningPath;
static int* MessageHandler_GetWarningFileName() { return &warningPath; }
static unsigned fileLow = 0, fileHigh = 0, deletes = 0;
static int GetFileSize(int* path, int* out)
{
    assert(path == &warningPath);
    out[0] = fileLow;
    out[1] = fileHigh;
    return 0;
}
static int BSSystemFile_DeleteFileA(const char* path)
{
    assert(path == reinterpret_cast<const char*>(&warningPath));
    ++deletes;
    return 0;
}

using NativeMessageBox = int (*)(const char*, const char*, unsigned);
static NativeMessageBox DAT_01202d5c;
static unsigned char DAT_011af49c, DAT_011af49d, DAT_011af49e, DAT_011af49f;
static unsigned char DAT_011f6370[24];
static int UnexpectedBox(const char*, const char*, unsigned) { std::abort(); }

#include "shader_map_methods.inl"

template<class Shader>
static void CheckBorrowedNames()
{
    NiTStringPointerMap<Shader*> map(59, false);
    unsigned a = 1, b = 2;
    auto first = reinterpret_cast<Shader*>(&a);
    auto second = reinterpret_cast<Shader*>(&b);
    char oldKey[] = "program", newKey[] = "program";
    map.SetAt(oldKey, first);
    auto slot = map.m_ppkHashTable[map.KeyToHashIndex(oldKey)];
    assert(slot->m_key == oldKey && slot->m_val == first);
    map.SetAt(newKey, second);
    oldKey[0] = 'x';
    Shader* value = nullptr;
    assert(slot->m_key == newKey && map.m_kItemCount.m_uiCount == 1);
    assert(map.GetAt("program", value) && value == second);
    assert(!map.RemoveAt(oldKey) && map.RemoveAt(newKey));
    assert(!map.GetAt(newKey, value) && value == second);
    map.SetAt(oldKey, first);
}

static void CheckCreators()
{
    using Factory = NiD3DShaderProgramFactory;
    // Opaque identities only: this table must never dereference or own its values.
    unsigned a = 1, b = 2;
    auto first = reinterpret_cast<NiD3DShaderProgramCreator*>(&a);
    auto second = reinterpret_cast<NiD3DShaderProgramCreator*>(&b);
    assert(!Factory::ms_pkShaderCreators);
    Factory::UnregisterShaderCreator(first);
    assert(!Factory::GetShaderCreator("foo.hlsl"));
    assert(!Factory::RegisterCreator(nullptr, first));
    assert(!Factory::RegisterCreator("foo.hlsl", first));
    assert(!Factory::ms_pkShaderCreators);

    char key[] = "HlSl";
    assert(Factory::RegisterCreator(key, first));
    key[1] = 'x';
    auto map = Factory::ms_pkShaderCreators;
    assert(map && map->m_bCopy && map->m_uiHashSize == 37);
    Factory::_SDMInit();
    assert(map == Factory::ms_pkShaderCreators && map->m_kItemCount.m_uiCount == 1);
    assert(!Factory::GetShaderCreator("") && !Factory::GetShaderCreator(nullptr));
    assert(Factory::GetShaderCreator("hlsl") == first);
    assert(Factory::GetShaderCreator("fx.tmp/box.HLSL") == first);
    auto item = map->m_ppkHashTable[map->KeyToHashIndex("hlsl")];
    const char* held = item->m_key;
    assert(held != key && !std::strcmp(held, "hlsl"));
    assert(Factory::RegisterCreator("HLSL", second));
    assert(item->m_key == held && Factory::GetShaderCreator("x.hlsl") == second);

    // Two adjacent entries and one non-adjacent entry in a single chain.
    for (const char* name : {"ai", "bm", "cq", "du"})
    {
        assert(map->KeyToHashIndex(name) == map->KeyToHashIndex("ai"));
        assert(Factory::RegisterCreator(name, *name == 'b' ? second : first));
    }
    assert(Factory::RegisterCreator("psh", first));
    assert(Factory::RegisterCreator("vsh", first));
    Factory::UnregisterShaderCreator(first);
    assert(map->m_kItemCount.m_uiCount == 2);
    for (const char* name : {"ai", "cq", "du", "psh", "vsh"})
        assert(!Factory::GetShaderCreator(name));
    assert(Factory::GetShaderCreator("bm") == second);
    Factory::_SDMShutdown();
    assert(!Factory::ms_pkShaderCreators && a == 1 && b == 2);

    Factory::_SDMInit();
    assert(Factory::ms_pkShaderCreators->m_kItemCount.m_uiCount == 0);
    assert(Factory::RegisterCreator("", nullptr));
    Factory::UnregisterShaderCreator(nullptr);
    assert(Factory::ms_pkShaderCreators->m_kItemCount.m_uiCount == 0);
    Factory::_SDMShutdown();
}

static void CheckPrograms()
{
    using Factory = NiD3DShaderProgramFactory;
    auto device = static_cast<IDirect3DDevice9*>(nullptr);
    assert(!Factory::GetInstance());
    Factory::Shutdown();
    unsigned bytes = 42;
    assert(!Factory::CreatePixelShaderFromBuffer(&bytes, sizeof(bytes), "none", "pair", "Main", "ps_3_0", true));
    auto programs = new Factory;
    Factory::ms_pkFactory = programs;
    assert(Factory::GetInstance() == programs && !programs->GetRefCount());
    assert(programs->m_pkVertexShaderMap->m_uiHashSize == 59 && !programs->m_pkVertexShaderMap->m_bCopy);
    assert(programs->m_pkPixelShaderMap->m_uiHashSize == 59 && !programs->m_pkPixelShaderMap->m_bCopy);
    programs->InsertVertexShaderIntoMap(nullptr);
    programs->InsertPixelShaderIntoMap(nullptr);
    assert(!programs->GetVertexShader("pair") && !programs->GetPixelShader("pair"));
    auto vertex = new NiD3DVertexShader(device);
    auto pixel = new NiD3DPixelShader(device);
    char name[] = "pair";
    vertex->SetName(name);
    pixel->SetName(name);
    programs->InsertVertexShaderIntoMap(vertex);
    programs->InsertPixelShaderIntoMap(pixel);
    vertex->UnloadShader();
    pixel->UnloadShader();
    assert(!vertex->GetRefCount() && !pixel->GetRefCount());
    assert(programs->GetVertexShader("pair") == vertex);
    assert(programs->GetPixelShader("pair") == pixel);
    assert(!Factory::CreatePixelShaderFromBuffer(nullptr, sizeof(bytes), "none", "pair", "Main", "ps_3_0", true));
    assert(!Factory::CreateVertexShaderFromBuffer(&bytes, 0, "none", "pair", "Main", "vs_3_0",
                                                  nullptr, 0, false, true));
    // Existing programs win before extension lookup, even with no compiler registered.
    assert(Factory::CreatePixelShaderFromBuffer(&bytes, sizeof(bytes), "none", "pair", "Main", "ps_3_0", true) == pixel);
    assert(Factory::CreateVertexShaderFromBuffer(&bytes, sizeof(bytes), "none", "pair", "Main", "vs_3_0",
                                                 nullptr, 0, false, true) == vertex);

    delete pixel;
    assert(!programs->GetPixelShader("pair") && programs->GetVertexShader("pair") == vertex);
    delete vertex;
    assert(!programs->GetVertexShader("pair"));

    auto delayed = new NiD3DPixelShader(device);
    delayed->SetName(name);
    programs->InsertPixelShaderIntoMap(delayed);
    programs->AddProgramDirectory("cache");
    // Exercise both kinds of directory cleanup, including null list entries.
    auto& list = programs->m_kProgramDirectories;
    auto empty = ::new (list.m_kItemCount.Allocate()) ProgramDirNode{list.m_pkHead, nullptr, nullptr};
    list.m_pkHead->m_pkPrev = empty;
    list.m_pkHead = empty;
    ++list.m_kItemCount.m_uiCount;
    Factory::Shutdown();
    assert(!Factory::GetInstance() && !std::strcmp(delayed->GetName(), "pair"));
    delete delayed;
}

static void CheckMessages()
{
    assert(!MessageHandler::pHandler && !BSCoreMessage::Get());
    static_assert(sizeof(MessageHandler) == 8);
    static_assert(offsetof(MessageHandler, bStatic) == 4);
    auto initial = new MessageHandler(true);
    assert(initial->bStatic && MessageHandler::pHandler == initial && !BSCoreMessage::Get());
    std::memset(DAT_011f6370, 0xff, sizeof(DAT_011f6370));
    MessageHandler_Init(1, 2, 3, 4, UnexpectedBox);
    auto selected = MessageHandler::pHandler;
    BSCoreMessage* published = BSCoreMessage::Get();
    assert(selected && selected != initial && !selected->bStatic && selected == published);
    assert(DAT_011af49c == 1 && DAT_011af49d == 2 && DAT_011af49e == 3 && DAT_011af49f == 4);
    assert(DAT_01202d5c == UnexpectedBox);
    for (auto byte : DAT_011f6370)
        assert(!byte);
    published->vf01(1);
    assert(!published->vf02(2) && !published->vf04(3));
    assert(!published->Report("file", 42, "message") && !published->vf05(4, "test", 0, 0, 0));
    deletes = 0;
    fileLow = 70;
    fileHigh = 1;
    delete initial;
    assert(!deletes && MessageHandler::pHandler == selected && BSCoreMessage::Get() == published);
    fileHigh = 0;
    delete published;
    assert(deletes == 1 && !MessageHandler::pHandler);
    // Teardown does not clear the separately published pointer on PC.
    assert(BSCoreMessage::Get() == published);
    BSCoreMessage::ms_pkMessage = nullptr;
    fileLow = 0;
}

struct TestLibrary : NiD3DShaderLibrary
{
    void ReservedSlot6() override { std::abort(); }
    void SetRenderer(NiDX9Renderer*) override { std::abort(); }
    explicit TestLibrary(char* key) { m_pcName = key; }
    NiShader* CreateShader(NiRenderer*, const char*, unsigned) override { std::abort(); }
    bool ReleaseShader(NiShader*) override { std::abort(); }
    bool ReleaseShaderByName(const char*, unsigned) override { std::abort(); }
    NiShaderLibraryDesc* GetLibraryDesc() override { std::abort(); }
};

static void CheckShaders()
{
    ShaderStringMap map(59, true);
    assert(map.KeyToHashIndex("\x80") == 41 && map.KeyToHashIndex("") == 0);
    char name[] = "aaaaaaa";
    int tags[2]{};
    auto x = reinterpret_cast<NiShader*>(&tags[0]);
    auto y = reinterpret_cast<NiShader*>(&tags[1]);
    map.SetAt(name, x);
    auto slot = map.m_ppkHashTable[16];
    assert(slot && slot->m_key != name && !std::strcmp(slot->m_key, name));
    const char* owned = slot->m_key;
    name[0] = 'z';
    map.SetAt("aAaaaaa", y);
    assert(map.m_kItemCount.m_uiCount == 1 && slot->m_key == owned);
    NiShader* result = nullptr;
    assert(map.GetAt("aaaaaaa", result) && result == y);
    assert(!map.GetAt(name, result) && result == y);
    assert(map.RemoveAt("aAaaaaa") && !map.RemoveAt("aaaaaaa"));
    assert(!map.GetFirstPos());
    map.SetAt("A", x);
    map.SetAt("a", y);
    assert(map.m_kItemCount.m_uiCount == 2);
    assert(map.GetAt("A", result) && result == x);
    assert(map.GetAt("a", result) && result == y);
    // Leave both keys to the string-map destructor.
}

static void CheckLibraries()
{
    ShaderLibraryStringMap map(37, false);
    assert(map.KeyToHashIndex("\x80") == 27);
    char key1[] = "aaaaaaa", key2[] = "AaAaaaa", key3[] = "A", key4[] = "f";
    auto old = new TestLibrary(key1);
    auto replacement = new TestLibrary(key2);
    auto tail = new TestLibrary(key3);
    auto head = new TestLibrary(key4);
    ShaderLibraryRef external(old);
    map.SetAt(key1, ShaderLibraryRef(old));
    assert(old->GetRefCount() == 2);
    map.SetAt(key2, ShaderLibraryRef(replacement));
    assert(old->GetRefCount() == 1 && replacement->GetRefCount() == 1);
    assert(map.m_kItemCount.m_uiCount == 1 && map.m_ppkHashTable[14]->m_key == key2);
    map.SetAt(key3, ShaderLibraryRef(tail));
    map.SetAt(key4, ShaderLibraryRef(head));
    void* pos = map.GetFirstPos();
    const char* key;
    ShaderLibraryRef found;
    map.GetNext(pos, key, found);
    assert(key == key2 && found.m_pObject == replacement);
    map.GetNext(pos, key, found);
    assert(key == key4 && found.m_pObject == head);
    assert(map.RemoveAt(key4) && head->GetRefCount() == 1);
    map.GetNext(pos, key, found);
    assert(!pos && key == key3 && found.m_pObject == tail);
    assert(!map.GetAt("unknown", found) && found.m_pObject == tail);
    assert(map.GetAt(key1, found) && found.m_pObject == replacement);
    assert(replacement->GetRefCount() == 2);
    map.RemoveAll();
    assert(!map.m_kItemCount.m_uiCount && !map.GetFirstPos());
    assert(replacement->GetRefCount() == 1 && external.m_pObject == old);
    map.SetAt(key2, found);
    assert(replacement->GetRefCount() == 2);
}

// Keep the test assertions on the real factory's allocated shader map.
static ShaderStringMap& ShaderMap(NiD3DShaderFactory& factory)
{
    return *static_cast<ShaderStringMap*>(factory.m_pkShaderMap);
}

struct Observer : TestLibrary
{
    using TestLibrary::TestLibrary;
    unsigned byName = 0, byPointer = 0;
    NiShader* accepted = nullptr;
    bool ReleaseShader(NiShader* shader) override
    {
        ++byPointer;
        return shader == accepted;
    }
    bool ReleaseShaderByName(const char* name, unsigned id) override
    {
        ++byName;
        return accepted && id == 7 && !std::strcmp(name, "Water");
    }
};

void CheckDevice(NiShaderFactory& api);

static void CheckCache()
{
    char keyA[] = "f", keyB[] = "A", keyC[] = "g";
    NiD3DShaderFactory cache;
    NiShaderFactory& api = cache;
    assert(!std::strcmp(api.GetPlatform(), "DX9"));
    for (unsigned v = 0; v <= 0xffff; ++v)
    {
        assert(api.GetPixelShaderMinor(v) == v % 256 && api.GetPixelShaderMajor(v) == v / 256);
        assert(api.GetVertexShaderMinor(v) == v % 256 && api.GetVertexShaderMajor(v) == v / 256);
    }
    assert(api.MakePixelShaderVersion(3, 0) == 0xffff0300);
    assert(api.MakeVertexShaderVersion(3, 0) == 0xfffe0300);
    assert(api.MakeVertexShaderVersion(0x101, 0x200) == 0xffff0300);
    CheckDevice(api);
    NiShader real, other;
    assert(!api.IsDefaultShader(nullptr) && !api.IsDefaultShader(&real));
    real.m_kName.m_kHandle = NiGlobalStringTable::AddString("Water");
    other.m_kName.m_kHandle = NiGlobalStringTable::AddString("Water");
    real.m_uiImplementation = other.m_uiImplementation = 7;
    auto yes = new Observer(keyA);
    auto no = new Observer(keyB);
    auto last = new Observer(keyC);
    yes->accepted = &real;
    api.InsertLibrary(yes);
    api.InsertLibrary(no);
    api.InsertLibrary(last);
    assert(api.FindLibrary(keyA) == yes && !api.FindLibrary("missing"));
    assert(api.GetFirstLibrary() == no && api.GetNextLibrary() == yes);
    assert(api.GetNextLibrary() == last && !api.GetNextLibrary());
    assert(yes->GetRefCount() == 1);
    api.InsertShader(&real, ~0u);
    NiShader* result = nullptr;
    assert(ShaderMap(cache).GetAt("Water-1", result) && result == &real);
    assert(!api.FindShader("Water", 7) && api.FindShader("Water", ~0u) == &real);
    assert(!api.ReleaseShader(nullptr) && !api.ReleaseShader(&other));
    assert(!api.ReleaseShaderByName(nullptr, 7) && !api.ReleaseShaderByName("", 7));
    assert(!api.ReleaseShaderByName("Water", 8));
    assert(!no->byPointer && !no->byName);
    assert(api.ReleaseShader(&real) && api.ReleaseShaderByName("Water", 7));
    assert(yes->byName == 1 && yes->byPointer == 1 && no->byPointer == 1 && no->byName == 1);
    assert(!last->byName && !last->byPointer);
    api.RemoveShader("Water", ~0u);
    assert(!api.ReleaseShader(&real));
    api.InsertShader(&real, 7);
    assert(api.ReleaseShader(&real) && api.ReleaseShaderByName("Water", 7));
    api.RemoveAllShaders();
    assert(!api.FindShader("Water", 7) && !real.GetRefCount());
    ShaderLibraryRef hold(yes);
    api.RemoveLibrary(keyA);
    assert(api.FindLibrary(keyA) == yes && yes->GetRefCount() == 2);
    api.RemoveLibrary(keyB);
    assert(!api.FindLibrary(keyB));
    api.RemoveAllLibraries();
    assert(!api.GetFirstLibrary() && yes->GetRefCount() == 1);
}

static void CheckDirectories()
{
    NiD3DShaderFactory cache;
    NiShaderFactory& api = cache;
    void* pos = &cache;
    char path[260]{};
    assert(!api.GetFirstProgramDirectory(pos) && pos == &cache);
    assert(!api.GetNextProgramDirectory(pos) && pos == &cache);
    api.AddProgramDirectory("ignored");
    api.RemoveProgramDirectory("ignored");
    api.RemoveAllProgramDirectories();
    assert(!NiD3DShaderProgramFactory_ResolveShaderFileName("missing.fx", path, sizeof(path)));
    assert(NiD3DShaderProgramFactory_ResolveShaderFileName("direct.fx", path, sizeof(path)));
    assert(!std::strcmp(path, "direct.fx"));

    NiD3DShaderProgramFactory programs{};
    NiD3DShaderProgramFactory::ms_pkFactory = &programs;
    auto& list = programs.m_kProgramDirectories;
    assert(!api.GetFirstProgramDirectory(pos) && !pos);
    api.AddProgramDirectory(nullptr);
    api.AddProgramDirectory("");
    char water[] = "Shaders/Water";
    api.AddProgramDirectory(water);
    api.AddProgramDirectory("shaders\\WATER");
    assert(!std::strcmp(water, "Shaders/Water"));
    api.AddProgramDirectory("Alpha/");
    api.AddProgramDirectory("Beta");
    assert(list.m_kItemCount.m_uiCount == 3);
    assert(!std::strcmp(api.GetFirstProgramDirectory(pos), "Beta"));
    auto alpha = api.GetNextProgramDirectory(pos);
    assert(!std::strcmp(alpha, "Alpha\\"));
    assert(!std::strcmp(api.GetNextProgramDirectory(pos), "Shaders\\Water"));
    assert(!pos && !api.GetNextProgramDirectory(pos));
    assert(NiD3DShaderProgramFactory_ResolveShaderFileName("old\\same.fx", path, sizeof(path)));
    assert(!std::strcmp(path, "Beta\\same.fx"));
    assert(NiD3DShaderProgramFactory_ResolveShaderFileName("old/other.fx", path, sizeof(path)));
    assert(!std::strcmp(path, "Alpha\\other.fx"));
    api.RemoveProgramDirectory("absent");
    api.RemoveProgramDirectory("ALPHA/");
    assert(list.m_kItemCount.m_uiCount == 2);
    assert(list.m_pkHead->m_pkNext == list.m_pkTail && list.m_pkTail->m_pkPrev == list.m_pkHead);
    // The PC's individual removal does not release the detached string.
    _NiFree_00aa10f0(const_cast<char*>(alpha));
    assert(NiD3DShaderProgramFactory_ResolveShaderFileName("other.fx", path, sizeof(path)));
    assert(!std::strcmp(path, "Shaders\\Water\\other.fx"));
    assert(!NiD3DShaderProgramFactory_ResolveShaderFileName("missing.fx", path, sizeof(path)));
    api.RemoveAllProgramDirectories();
    assert(!list.m_pkHead && !list.m_pkTail && !list.m_kItemCount.m_uiCount);
    api.RemoveAllProgramDirectories();
    NiD3DShaderProgramFactory::ms_pkFactory = nullptr;
}

struct RegistryShader : NiD3DShaderInterface
{
    unsigned tag;
    unsigned& order;
    NiDX9Renderer* renderer;
    RegistryShader* insertOnUnload = nullptr;
    unsigned restores = 0;
    RegistryShader(unsigned id, unsigned& trace, NiDX9Renderer* owner)
        : tag(id), order(trace), renderer(owner) {}
    void UnloadShader() override
    {
        order = order * 10 + tag;
        if (insertOnUnload)
        {
            renderer->RegisterD3DShader(insertOnUnload);
            insertOnUnload = nullptr;
        }
        m_bInitialized = false;
    }
    void RecreateRendererData() override
    {
        assert(m_pkD3DRenderer == reinterpret_cast<GraphicsRenderer*>(renderer));
        assert(!renderer->m_kShaderList.m_kItemCount.m_uiCount);
        ++restores;
        m_bInitialized = true;
    }
};

struct LookupFactory : NiD3DShaderFactory
{
    unsigned scans = 0;
    NiShader* inserted = nullptr;
    void Publish() { ms_pShaderFactory = this; }
    NiShaderLibrary* GetFirstLibrary() override
    {
        ++scans;
        if (inserted)
            InsertShader(inserted, 7);
        return NiD3DShaderFactory::GetFirstLibrary();
    }
};

struct Producer : TestLibrary
{
    using TestLibrary::TestLibrary;
    NiRenderer* owner = nullptr;
    unsigned calls = 0;
    NiShader* output = nullptr;
    NiShader* CreateShader(NiRenderer* renderer, const char* name, unsigned id) override
    {
        assert(renderer == owner && !std::strcmp(name, "Water") && id == 7);
        ++calls;
        return output;
    }
};

struct CaptureMessage : BSCoreMessage
{
    unsigned count = 0;
    BSCoreMessage* vf05(unsigned code, const char* text, unsigned a, unsigned b, unsigned c) override
    {
        assert(code == 4 && !a && !b && !c);
        assert(!std::strcmp(text, "Attempting to RetrieveShader w/out a valid renderer!\n"));
        ++count;
        return this;
    }
};

static unsigned reports;
static char reported[256];
static unsigned __cdecl CaptureError(const char* message, unsigned error, bool recoverable)
{
    assert(error == 1 && !recoverable);
    ++reports;
    strcpy_s(reported, message);
    return 0;
}

static bool loaderRecoverable;
static char loaderText[2048];
static unsigned __cdecl RecordLoaderError(const char* message, unsigned error, bool recoverable)
{
    assert(error == 1);
    loaderRecoverable = recoverable;
    strcpy_s(loaderText, message);
    return 0;
}

static void CheckAssemblyLoader()
{
    LookupFactory cache;
    cache.Publish();
    cache.m_pfnErrorCallback = RecordLoaderError;
    ShaderLoader file{};
    FUN_00e98080_shell memory{};
    const char assembly[] = "vs.1.1\ndcl_position v0\nmov oPos, v0\n";
    auto out = std::fopen("fixture.vsh", "wb");
    assert(out && std::fwrite(assembly, 1, sizeof(assembly)-1, out) == sizeof(assembly)-1);
    assert(!std::fclose(out));
    unsigned size = 1;
    void* code = &size;
    int extra = 1, extraSize = 1;
    assert(!file.AssembleShaderFile("", &code, &size, &extra, &extraSize, 1));
    assert(!code && !size && !extra && !extraSize && !loaderRecoverable);
    assert(!std::strcmp(loaderText, "Invalid shader file name\n"));
    assert(!file.AssembleShaderFile("missing.vsh", &code, &size, &extra, &extraSize, 1));
    assert(loaderRecoverable && std::strstr(loaderText, "missing.vsh"));
    NiD3DShaderProgramCreator::ms_uiShaderCreationFlags = 0x80000000;
    file.m_uiValue1 = memory.flags = 0x40000000;
    assert(file.AssembleShaderFile("fixture.vsh", &code, &size, &extra, &extraSize, 1));
    assert(!extra && !extraSize && size >= 8 && *static_cast<unsigned*>(code) == 0xfffe0101);
    NiD3DVertexShader vertex(static_cast<IDirect3DDevice9*>(nullptr));
    vertex.SetProgramCode(size, code);
    assert(vertex.GetCodeSize() == size && vertex.GetCode());
    void* constants = &size;
    unsigned constantBytes = 1;
    assert(memory.NiD3DShaderProgramCreatorAsm_LoadShaderCodeFromBuffer(
        assembly, sizeof(assembly)-1, &code, &size, &constants, &constantBytes, 1));
    assert(!constants && !constantBytes && size == vertex.GetCodeSize());
    assert(!std::memcmp(code, vertex.GetCode(), size));
    _NiFree_00aa10f0(code);
    NiD3DShaderProgramCreator::ms_uiShaderCreationFlags = 0;
    for (const char* source : {"", "invalid!!"})
    {
        code = constants = &size;
        size = constantBytes = 1;
        assert(!memory.NiD3DShaderProgramCreatorAsm_LoadShaderCodeFromBuffer(
            source, unsigned(std::strlen(source)), &code, &size, &constants, &constantBytes, 1));
        assert(!constants && !code && !size && !constantBytes && loaderRecoverable);
        assert(std::strstr(loaderText, *source ? "Failed to assemble shader from memory" : "Invalid shader buffer"));
    }
}

static void CheckLookup()
{
    alignas(NiDX9Renderer) unsigned char storage[sizeof(NiDX9Renderer)]{};
    auto renderer = reinterpret_cast<NiDX9Renderer*>(storage);
    unsigned order = 0;
    RegistryShader real(1, order, renderer);
    real.m_kName.m_kHandle = NiGlobalStringTable::AddString("Water");
    real.m_uiImplementation = 7;
    char key1[] = "A", key2[] = "f", key3[] = "g";
    LookupFactory cache;
    NiShaderFactory& api = cache;
    cache.Publish();
    cache.m_pfnErrorCallback = CaptureError;
    CaptureMessage capture;
    reports = 0;
    assert(!api.RetrieveShader("Water", 7, true));
    BSCoreMessage::ms_pkMessage = &capture;
    assert(!api.RetrieveShader(nullptr, 7, false) && capture.count == 1 && !reports);
    BSCoreMessage::ms_pkMessage = nullptr;
    cache.m_pkRenderer = renderer;
    assert(!api.RetrieveShader(nullptr, 7, false) && !api.RetrieveShader("", 7, true));
    assert(reports == 2 && !std::strcmp(reported, "Attempting to RetrieveShader w/out a valid name!\n"));
    assert(!cache.scans && !api.RetrieveShader("Water", 7, false) && reports == 2);
    assert(!api.RetrieveShader("Water", 7, true) && reports == 3);
    assert(!std::strcmp(reported, "Failed to find shader Water, Implementation 7\n"));
    auto miss = new Producer(key1);
    auto hit = new Producer(key2);
    auto after = new Producer(key3);
    hit->output = &real;
    miss->owner = hit->owner = renderer;
    // "A" and "f" collide (65 % 37 == 102 % 37). The newer node leads.
    api.InsertLibrary(hit);
    api.InsertLibrary(miss);
    api.InsertLibrary(after);
    cache.inserted = &real;
    assert(api.RetrieveShader("Water", 7, true) == &real);
    assert(cache.scans == 3 && !miss->calls && !hit->calls && !renderer->m_kShaderList.m_pkHead);
    cache.inserted = nullptr;
    api.RemoveShader("Water", 7);
    assert(api.RetrieveShader("Water", 7, true) == &real);
    assert(api.RetrieveShader("Water", 7, true) == &real && cache.scans == 4);
    // A4D6D0 hashes the original bytes. Only same-bucket comparisons ignore case.
    assert(ShaderMap(cache).KeyToHashIndex("Water7") != ShaderMap(cache).KeyToHashIndex("WATER7"));
    assert(!api.FindShader("WATER", 7));
    assert(miss->calls == 1 && hit->calls == 1 && !after->calls && reports == 3);
    assert(!real.GetRefCount() && real.m_pkD3DRenderer == reinterpret_cast<GraphicsRenderer*>(renderer));
    assert(renderer->m_kShaderList.m_kItemCount.m_uiCount == 1);
    renderer->ReleaseD3DShader(&real);
    assert(!order && !real.m_pkD3DRenderer);
}

static void CheckRegistry()
{
    static_assert(offsetof(NiDX9Renderer, m_kShaderList) == 0x90c);
    static_assert(offsetof(NiDX9Renderer, kD3DView) == 0x980);
    alignas(NiDX9Renderer) unsigned char storage[sizeof(NiDX9Renderer)]{};
    auto renderer = reinterpret_cast<NiDX9Renderer*>(storage);
    auto& list = renderer->m_kShaderList;
    unsigned order = 0;
    RegistryShader a(1, order, renderer), b(2, order, renderer), c(3, order, renderer);
    renderer->RegisterD3DShader(&a);
    auto first = list.m_pkHead;
    renderer->RegisterD3DShader(&b);
    renderer->RegisterD3DShader(&a);
    assert(list.m_kItemCount.m_uiCount == 3 && list.m_pkTail == first);
    assert(!a.GetRefCount() && !b.GetRefCount());
    renderer->ReleaseD3DShader(&a);
    assert(!order && list.m_pkTail == first && list.m_pkHead->m_element == &b);
    assert(list.m_pkHead->m_pkNext == first && first->m_pkPrev == list.m_pkHead);
    b.insertOnUnload = &c;
    renderer->PurgeAllD3DShaders();
    assert(order == 231 && !list.m_kItemCount.m_uiCount && !list.m_pkHead && !list.m_pkTail);
    renderer->ReleaseD3DShader(&c);
    renderer->PurgeD3DShader(&c);
    assert(order == 2313 && !list.m_kItemCount.m_uiCount);

    NiD3DShaderFactory cache;
    ShaderMap(cache).SetAt("active", &a);
    ShaderMap(cache).SetAt("ready", &b);
    ShaderMap(cache).SetAt("empty", nullptr);
    b.m_bInitialized = true;
    cache.RestoreAllShaderRendererData();
    assert(!a.restores && !b.restores);
    cache.m_pkRenderer = renderer;
    cache.RestoreAllShaderRendererData();
    cache.RestoreAllShaderRendererData();
    assert(a.restores == 1 && !b.restores && list.m_kItemCount.m_uiCount == 1);
    assert(list.m_pkHead->m_element == &a && !a.GetRefCount());
    cache.PurgeAllShaderRendererData();
    assert(!a.m_pkD3DRenderer && order == 23131 && !list.m_pkHead);
    assert(!list.m_kItemCount.m_uiCount && b.m_bInitialized);
}

struct Notification : TestLibrary
{
    unsigned id;
    unsigned& order;
    Notification(char* key, unsigned tag, unsigned& trace) : TestLibrary(key), id(tag), order(trace) {}
    void SetRenderer(NiDX9Renderer* renderer) override
    {
        assert(NiD3DShaderFactory::GetShaderFactory()->m_pkRenderer == renderer);
        assert(GetRefCount() == 1);
        order = order * 10 + id;
    }
    ~Notification() override
    {
        auto factory = NiD3DShaderFactory::GetShaderFactory();
        assert(factory && !ShaderMap(*factory).m_kItemCount.m_uiCount);
        order = order * 10 + id;
    }
};

static void CheckFactory()
{
    static_assert(sizeof(NiD3DShaderFactory) == 0x100);
    static_assert(offsetof(NiD3DShaderFactory, m_kShaderMapLock) == 0x80);
    assert(!NiShaderFactory::GetInstance() && !NiD3DShaderFactory::GetShaderFactory());
    NiD3DShaderFactory::_SDMInit();
    auto f = NiD3DShaderFactory::GetShaderFactory();
    assert(f && !f->m_pkRenderer && NiShaderFactory::GetInstance() == f);
    NiD3DShaderFactory::_SDMInit();
    assert(NiD3DShaderFactory::GetShaderFactory() == f && f->GetRefCount() == 0);
    auto libs = static_cast<ShaderLibraryStringMap*>(f->m_pkLibraryMap);
    assert(libs && libs->m_uiHashSize == 37 && !libs->m_bCopy);
    assert(ShaderMap(*f).m_uiHashSize == 59 && ShaderMap(*f).m_bCopy);
    char key1[] = "A", key2[] = "f";
    unsigned order = 0;
    f->InsertLibrary(new Notification(key1, 1, order));
    f->InsertLibrary(new Notification(key2, 2, order));
    alignas(NiDX9Renderer) unsigned char storage[2][sizeof(NiDX9Renderer)]{};
    auto first = reinterpret_cast<NiDX9Renderer*>(storage[0]);
    auto other = reinterpret_cast<NiDX9Renderer*>(storage[1]);
    f->SetRenderer(nullptr);
    assert(order == 0);
    f->SetRenderer(first);
    f->SetRenderer(first);
    assert(order == 21);
    f->SetRenderer(other);
    f->SetRenderer(nullptr);
    f->SetRenderer(nullptr);
    assert(order == 212121);
    NiShader raw;
    ShaderMap(*f).SetAt("StillRegistered", &raw);
    NiD3DShaderFactory__SDMShutdown();
    assert(order == 21212121 && !raw.GetRefCount());
    assert(!NiShaderFactory::GetInstance() && !NiD3DShaderFactory::GetShaderFactory());
}

struct ShutdownObserver : NiD3DShaderFactory
{
    ~ShutdownObserver() override
    {
        assert(NiD3DShaderFactory::GetShaderFactory() == this);
    }
};

static void CheckShutdown()
{
    assert(!NiD3DShaderFactory::GetShaderFactory());
    NiD3DShaderFactory::ms_pkD3DFactory = new ShutdownObserver;
    NiD3DShaderFactory__SDMShutdown();
    assert(!NiD3DShaderFactory::GetShaderFactory());
    NiD3DShaderFactory__SDMShutdown();
}

int main()
{
    assert(FnvMemory::Initialize());
    auto live = NiRefObject::ms_lObjectCount;
    for (unsigned i = 0; i < 3; ++i)
    {
        CheckBorrowedNames<NiD3DVertexShader>();
        CheckBorrowedNames<NiD3DPixelShader>();
        CheckCreators();
        CheckPrograms();
        CheckMessages();
        CheckShaders();
        CheckLibraries();
        CheckCache();
        CheckDirectories();
        CheckAssemblyLoader();
        CheckLookup();
        CheckRegistry();
        CheckFactory();
        CheckShutdown();
        assert(NiRefObject::ms_lObjectCount == live);
    }
    std::puts("Win32 shader maps: program caches and release, extension registration, ownership and removal, hashing, collision chains, ownership, teardown, message dispatch, cache recheck, shader creation, factory publication, renderer notification, map teardown, directory resolution and renderer registration passed");
}
