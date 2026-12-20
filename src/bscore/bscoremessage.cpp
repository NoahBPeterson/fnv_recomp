#include "../../include/MemoryManagerGlobals.h"
#include "../../include/BSCoreMessage.h"

BSCoreMessage* BSCoreMessage::ms_pkMessage = nullptr;

// @fnv 0x0043bd00
BSCoreMessage* BSCoreMessage::Get()
{
    return ms_pkMessage;
}

void* BSCoreMessage::operator new(size_t bytes) noexcept
{
    return g_memoryManager.Allocate(static_cast<unsigned>(bytes));
}

void BSCoreMessage::operator delete(void* memory) noexcept
{
    g_memoryManager.Deallocate(memory);
}

// @fnv 0x00aa4c60
BSCoreMessage::BSCoreMessage() = default;

// @fnv 0x00aa4c80
BSCoreMessage::~BSCoreMessage() = default;

// The retail table has an empty one-word handler and two folded zero
// returns. Keep the two virtual slots distinct even when their code folds.
// @fnv 0x00aa4a50
void BSCoreMessage::vf01(int) {}

// @fnv 0x00aa7890
unsigned BSCoreMessage::vf02(unsigned) { return 0; }

unsigned BSCoreMessage::vf04(unsigned) { return 0; }

// @fnv 0x00aa4d30
int __cdecl BSCoreMessage::Report(const char*, int, const char*)
{
    return 0;
}

// @fnv 0x00aa4d40
BSCoreMessage* BSCoreMessage::vf05(unsigned, const char*, unsigned, unsigned, unsigned)
{
    return nullptr;
}
