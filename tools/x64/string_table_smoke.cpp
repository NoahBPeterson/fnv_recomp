#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <new>
#include <thread>
#include <vector>
#include "fnv_native_string_table.inl"

class BipedNodeNames { public: static void FixedStrings_InitSDM(); };
#include "fnv_native_fixed_strings.inl"

static unsigned liveStrings;
void* NiFixedString::operator new(size_t bytes)
{
    void* memory = ::operator new(bytes);
    ++liveStrings;
    return memory;
}
void NiFixedString::operator delete(void* p)
{
    --liveStrings;
    ::operator delete(p);
}
void NiFixedString::operator delete(void* p, size_t) { NiFixedString::operator delete(p); }

namespace {
std::atomic<unsigned> allocations{0}, frees{0};
}

// Only the isolated test supplies an allocator. The game uses NiMemoryManager.
void* _NiMalloc_00aa1070(unsigned size)
{
    auto* data = std::malloc(size);
    if (data)
        ++allocations;
    return data;
}
void _NiFree_00aa10f0(void* address)
{
    ++frees;
    std::free(address);
}

int main()
{
    static_assert(sizeof(NiFixedString) == sizeof(void*), "expected a single native handle");
    NiGlobalStringTable__SDMInit();
    if (NiGlobalStringTable::AddString(nullptr) != nullptr || allocations != 0 ||
        NiGlobalStringTable_HashFunction("WorldRoot Node", 14) != 180 ||
        NiGlobalStringTable_HashFunction("\xe9", 1) != 458 ||
        NiGlobalStringTable_HashFunction("Key-6", 5) != 225 ||
        NiGlobalStringTable_HashFunction("Key-40", 6) != 225)
        return 1;

    auto first = NiGlobalStringTable::AddString("Key-6");
    auto second = NiGlobalStringTable::AddString("Key-40");
    auto empty = NiGlobalStringTable::AddString("");
    if (!first || !second || !empty || first == second || *empty || allocations != 3 ||
        StringRecord(first)->length != 5 || StringRecord(second)->length != 6 || StringRecord(empty)->length != 0)
        return 2;
    auto duplicate = NiGlobalStringTable::AddString(first);
    if (duplicate != first || StringRecord(first)->refs != 2 || allocations != 3)
        return 3;
    NiGlobalStringTable::DecRefCount(duplicate);
    NiGlobalStringTable::DecRefCount(second);
    NiGlobalStringTable::DecRefCount(empty);
    NiGlobalStringTable_FreeUnusedStrings();
    if (frees != 2 || std::strcmp(first, "Key-6") || StringRecord(first)->refs != 1)
        return 4;

    std::atomic<bool> shared{true};
    auto worker = [&] {
        for (unsigned i = 0; i < 300; ++i)
        {
            auto handle = NiGlobalStringTable::AddString("Key-6");
            if (handle != first)
                shared = false;
            NiGlobalStringTable::DecRefCount(handle);
            if (i % 31 == 0)
                NiGlobalStringTable_FreeUnusedStrings();
        }
    };
    std::thread a(worker), b(worker), c(worker);
    a.join(); b.join(); c.join();
    if (!shared || allocations != 3 || frees != 2 || StringRecord(first)->refs != 1)
        return 5;
    NiGlobalStringTable::DecRefCount(first);
    NiGlobalStringTable__SDMShutdown();
    if (allocations != frees)
        return 6;
    for (int cycle = 0; cycle < 2; ++cycle) {
        NiGlobalStringTable__SDMInit();
        BipedNodeNames::FixedStrings_InitSDM();
        auto* head = DAT_011c61ac;
        BipedNodeNames::FixedStrings_InitSDM();
        if (head != DAT_011c61ac || liveStrings != 54 || allocations - frees != 54)
            return 7;
        for (const auto& binding : FnvFixedStrings::names) {
            auto* value = *binding.slot;
            if (!value || std::strcmp(value->m_kHandle, binding.text) || StringRecord(value->m_kHandle)->refs != 1)
                return 8;
        }
        {
            NiFixedString held("Bip01 Spine");
            if (held.m_kHandle != DAT_011c61b4->m_kHandle || StringRecord(held.m_kHandle)->refs != 2)
                return 9;
            FreeNiNodeBlocks();
            FreeNiNodeBlocks();
            NiGlobalStringTable_FreeUnusedStrings();
            for (const auto& binding : FnvFixedStrings::names)
                if (*binding.slot) return 10;
            if (liveStrings || allocations - frees != 1 || StringRecord(held.m_kHandle)->refs != 1 ||
                std::strcmp(held.m_kHandle, "Bip01 Spine"))
                return 11;
        }
        NiGlobalStringTable__SDMShutdown();
        if (allocations != frees) return 12;
    }
    std::puts("Fixed strings: hash, collision, concurrency, 54 startup slots, held handle, release and restart passed.");
    return 0;
}
