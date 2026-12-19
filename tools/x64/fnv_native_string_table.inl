// NiGlobalStringTable::AddString (0x00a5b690). Keep the existing handle
// format (reference count and byte length directly before the characters).
// The 513 native buckets own the same storage used by all game callers.
#include <cstddef>
#include <cstring>
#include <mutex>
#include <new>
#include <vector>
#if defined(_M_IX86)
#include <intrin.h>
#else
#include "fnv_x64.h"
#endif
#include "NiGlobalStringTable.h"

void* _NiMalloc_00aa1070(unsigned size);
void _NiFree_00aa10f0(void* address);
GlobalStringHandle NiGlobalStringTable::ms_pcEmptyString = nullptr; // PC 0x0109b220
const char* _EmptyFS = nullptr;
namespace {
struct StringHeader {
    volatile long refs;
    unsigned length;
};
static_assert(sizeof(StringHeader) == 8, "NiFixedString readers expect two 32-bit header words");

StringHeader* StringRecord(char* text) { return reinterpret_cast<StringHeader*>(text) - 1; }

class StringTable {
public:
    std::mutex lock;
    std::vector<char*> buckets[513];

    void Sweep()
    {
        const std::lock_guard<std::mutex> hold(lock);
        for (auto& bucket : buckets)
            for (size_t i = 0; i < bucket.size(); )
            {
                auto* entry = StringRecord(bucket[i]);
                if (_InterlockedCompareExchange(&entry->refs, 0, 0) == 0)
                {
                    _NiFree_00aa10f0(entry);
                    bucket.erase(bucket.begin() + static_cast<std::ptrdiff_t>(i));
                }
                else
                    ++i;
            }
    }
};

// The original SDM shuts down after releasing the graph and its fixed strings.
// Preserve any live handles on shutdown (e.g. global destructors that follow it)
// and reclaim zero-reference records during the game's normal purge calls.
StringTable& Table()
{
    static StringTable table;
    return table;
}
}

void NiGlobalStringTable__SDMInit() { (void)Table(); }
void NiGlobalStringTable__SDMShutdown() { Table().Sweep(); }
void NiGlobalStringTable_FreeUnusedStrings() { Table().Sweep(); }

// PC 0x00a5b270: 32-bit base-33 hash with signed character bytes, modulo 513.
unsigned NiGlobalStringTable_HashFunction(const char* text, unsigned length)
{
    unsigned hash = 0;
    const auto chunks = length & ~3u;
    for (unsigned i = 0; i < chunks; ++i)
        hash = hash * 33 + static_cast<unsigned>(static_cast<signed char>(*text++));
    while (*text)
        hash = hash * 33 + static_cast<unsigned>(static_cast<signed char>(*text++));
    return hash % 513;
}

char* NiGlobalStringTable::AddString(const char* text)
{
    if (!text)
        return ms_pcEmptyString;
    const auto length = ::strlen(text);
    if (length > 0xffffffffu - sizeof(StringHeader) - 4)
        throw std::bad_alloc();
    auto& table = Table();
    const std::lock_guard<std::mutex> hold(table.lock);
    auto& bucket = table.buckets[NiGlobalStringTable_HashFunction(text, static_cast<unsigned>(length))];
    for (auto* existing : bucket)
        if (existing == text || (StringRecord(existing)->length == length && ::memcmp(existing, text, length) == 0))
        {
            _InterlockedIncrement(&StringRecord(existing)->refs);
            return existing;
        }

    const auto roundedLength = static_cast<unsigned>(length + sizeof(StringHeader) + 4) & ~3u;
    auto* record = static_cast<StringHeader*>(_NiMalloc_00aa1070(roundedLength));
    if (!record)
        throw std::bad_alloc();
    ::new (record) StringHeader{1, static_cast<unsigned>(length)};
    auto* stored = reinterpret_cast<char*>(record + 1);
    ::memcpy(stored, text, length + 1);
    try
    {
        bucket.push_back(stored);
    }
    catch (...)
    {
        _NiFree_00aa10f0(record);
        throw;
    }
    return stored;
}
