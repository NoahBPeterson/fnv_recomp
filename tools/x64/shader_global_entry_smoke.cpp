#include "NiGlobalConstantEntry.h"
#include "NiShaderConstantRelease.h"
#include "NiShaderFactory.h"
#include "fnv_native_allocator.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cstdlib>

using Map = NiTFixedStringMap<NiGlobalConstantEntry*>;

// Test-only renderer: the PC base is abstract. Any attempt to reach a
// renderer-specific slot in this base lifecycle test is a failure.
struct FactoryAccess : NiShaderFactory
{
    static void Publish(NiShaderFactory* factory) { ms_pShaderFactory = factory; }
    unsigned GetPixelShaderMinor(unsigned) override { std::abort(); }
    unsigned GetPixelShaderMajor(unsigned) override { std::abort(); }
    unsigned MakePixelShaderVersion(unsigned, unsigned) override { std::abort(); }
    unsigned GetVertexShaderMinor(unsigned) override { std::abort(); }
    unsigned GetVertexShaderMajor(unsigned) override { std::abort(); }
    unsigned MakeVertexShaderVersion(unsigned, unsigned) override { std::abort(); }
    const char* GetPlatform() override { std::abort(); }
    const char* GetFirstProgramDirectory(void*&) override { std::abort(); }
    const char* GetNextProgramDirectory(void*&) override { std::abort(); }
    void AddProgramDirectory(const char*) override { std::abort(); }
    void RemoveProgramDirectory(const char*) override { std::abort(); }
    void RemoveAllProgramDirectories() override { std::abort(); }
};

struct Observer : FactoryAccess
{
    unsigned order = 0;
    void RemoveAllShaders() override { order = order * 100 + 8; }
    void RemoveAllLibraries() override { order = order * 100 + 13; }
};

static unsigned refs(const NiFixedString& key)
{
    unsigned count;
    std::memcpy(&count, NiGlobalStringTable::GetRealBufferStart(key.m_kHandle), sizeof(count));
    return count;
}

int main()
{
    assert(FnvMemory::Initialize());
    unsigned char data[] = {8, 6, 3, 1, 8, 4, 2, 9};
    NiFixedString key("FogColour"), same("FogColour"), other("Sunlight");
    using Entry = NiGlobalConstantEntry;
    const auto count = NiRefObject::ms_lObjectCount;
    const auto refsBefore = refs(key);
    assert(!NiShaderFactory_RegisterGlobalShaderConstant(key, 2, 4, data));
    assert(!NiShaderFactory_ReleaseGlobalShaderConstant(&key));

    NiShaderFactory* factory = new FactoryAccess;
    auto map = &factory->m_kGlobalConstantMap;
    assert(!NiShaderFactory::GetInstance() && !factory->m_uiRefCount);
    assert(map->m_uiHashSize == 37 && map->m_kItemCount.m_uiCount == 0);
    assert(!factory->m_pfnClassCreate && !factory->m_pfnRunParser && !factory->m_pfnErrorCallback);
    assert(!factory->RetrieveShader("x", 1, true) && !factory->FindShader("x", 1));
    assert(!factory->IsDefaultShader(nullptr) && !factory->ReleaseShader(nullptr));
    assert(!factory->ReleaseShaderByName("x", 1) && !factory->FindLibrary("lib"));
    assert(!factory->GetFirstLibrary() && !factory->GetNextLibrary());
    FactoryAccess::Publish(factory);
    assert(!NiShaderFactory_ReleaseGlobalShaderConstant(&key));
    assert(NiShaderFactory_RegisterGlobalShaderConstant(key, 2, 4, data));
    assert(NiRefObject::ms_lObjectCount == count + 2);
    Entry* entry = nullptr;
    assert(map->GetAt(same, entry) && entry && entry->m_uiRefCount == 1);
    assert(entry->m_kKey.m_kHandle == key.m_kHandle && entry->m_eType == 2);
    assert(entry->m_uiDataSize == 4 && entry->m_pvDataSource != data);
    assert(!std::memcmp(entry->m_pvDataSource, data, 4));

    // A second registration keeps the first payload, even if sizes differ.
    const auto initial = entry->m_pvDataSource;
    assert(refs(key) == refsBefore + 3); // key wrapper, entry, node
    assert(!NiShaderFactory_RegisterGlobalShaderConstant(same, 3, 4, nullptr));
    assert(entry->m_uiRefCount == 1 && map->m_kItemCount.m_uiCount == 1);
    assert(NiShaderFactory_RegisterGlobalShaderConstant(same, 2, 8, nullptr));
    assert(entry->m_uiRefCount == 2 && refs(key) == refsBefore + 3);
    assert(entry->m_uiDataSize == 4 && entry->m_pvDataSource == initial);
    assert(NiShaderFactory_ReleaseGlobalShaderConstant(&same));
    assert(entry->m_uiRefCount == 1 && map->m_kItemCount.m_uiCount == 1);
    assert(map->GetAt(key, entry) && entry->m_pvDataSource == initial);
    entry->ResizeAndCopy(2, data + 6);
    const unsigned char prefix[] = {2, 9, 3, 1};
    assert(entry->m_uiDataSize == 4 && entry->m_pvDataSource == initial);
    assert(!std::memcmp(initial, prefix, 4));
    entry->ResizeAndCopy(4, nullptr);
    assert(!std::memcmp(initial, prefix, 4));
    entry->ResizeAndCopy(8, data);
    assert(entry->m_uiDataSize == 8 && !std::memcmp(entry->m_pvDataSource, data, 8));

    assert(NiShaderFactory_RegisterGlobalShaderConstant(other, 3, 8, nullptr));
    Entry* second = nullptr;
    assert(map->GetAt(other, second) && second != entry && second->m_pvDataSource);
    assert(NiRefObject::ms_lObjectCount == count + 3);
    assert(NiShaderFactory_ReleaseGlobalShaderConstant(&entry->m_kKey));
    assert(!map->GetAt(key, entry) && !NiShaderFactory_ReleaseGlobalShaderConstant(&key));
    assert(NiRefObject::ms_lObjectCount == count + 2);
    assert(refs(key) == refsBefore + 1); // PC AA010C retains the wrapper reference
    assert(NiShaderFactory_ReleaseGlobalShaderConstant(&other));
    assert(NiRefObject::ms_lObjectCount == count + 1 && !map->GetFirstPos());
    // Leave two entries in the registry. AA05A0 walks and releases them.
    assert(NiShaderFactory_RegisterGlobalShaderConstant(key, 2, 4, data));
    assert(NiShaderFactory_RegisterGlobalShaderConstant(other, 2, 4, data));
    assert(NiRefObject::ms_lObjectCount == count + 3);
    factory->DeleteThis();
    assert(!NiShaderFactory::GetInstance() && NiRefObject::ms_lObjectCount == count);
    {
        Observer live;
        FactoryAccess::Publish(&live);
        FactoryAccess* unpublished = new FactoryAccess;
        assert(NiShaderFactory::GetInstance() == &live);
        unpublished->DeleteThis();
        assert(live.order == 813 && NiShaderFactory::GetInstance() == &live);
    }
    assert(!NiShaderFactory::GetInstance() && NiRefObject::ms_lObjectCount == count);
    std::puts("Win32 shader factory: creation, registration, update, reference counts and shutdown passed");
}
