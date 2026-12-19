// bssystemutilities/bssystemutilitiesstrings.cpp: BSSystemUtilitiesStrings (4 functions)

#include "../../include/BSSystemUtilitiesStrings.h"
#include "../../include/MemoryManager.h"
#include <climits>
#include <cstring>

extern MemoryManager g_memoryManager;

// Frees each of the 8 stored string pointers via g_memoryManager.Deallocate and clears the slots.
// @fnv 0x00af3680
// pdb: BSSystemUtilitiesStrings::Destroy | BSSystemUtilitiesStrings.obj | retail, upstream name already matches, high
// pdb locals: i
void BSSystemUtilitiesStrings::Destroy()
{
    for (unsigned int i = 0; i < 8; ++i)
    {
        if (pcStrings[i])
        {
            void* ptr = pcStrings[i];
            g_memoryManager.Deallocate(ptr);
            pcStrings[i] = 0;
        }
    }
}

// @fnv 0x00af3660
// pdb: BSSystemUtilitiesStrings::Initialize | BSSystemUtilitiesStrings.obj | debug, object-file gap fill, medium
void BSSystemUtilitiesStrings::CallVTableMethod()
{
    Destroy();
}

// @fnv 0x00af37a0
// pdb: BSSystemUtilitiesStrings::`scalar deleting destructor' | BSSystemUtilitiesStrings.obj | debug, object-file run extension, low
void* BSSystemUtilitiesStrings::DestroyIfFlagged(unsigned int flags)
{
    SetVirtualTable_00af35c0();
    if (flags & 1)
        g_memoryManager.Deallocate(this);
    return this;
}

// Copy before releasing the slot: the input may point into its old string.
// @fnv 0x00af36e0
// pdb: BSSystemUtilitiesStrings::SetString | BSSystemUtilitiesStrings.obj | debug, object-file run extension, low
// pdb params: aeType, apcString
// pdb locals: isize
void BSSystemUtilitiesStrings::SetStringAt(unsigned int index, const char* pcStr)
{
    if (index >= sizeof(pcStrings) / sizeof(*pcStrings))
        return;
    char*& slot = pcStrings[index];
    if (slot == pcStr)
        return;
    char* replacement = nullptr;
    if (pcStr)
    {
        const size_t length = std::strlen(pcStr);
        if (length >= UINT_MAX)
            return;
        replacement = static_cast<char*>(g_memoryManager.Allocate(static_cast<unsigned>(length + 1)));
        if (!replacement)
            return;
        std::memcpy(replacement, pcStr, length + 1);
    }
    if (slot)
        g_memoryManager.Deallocate(slot);
    slot = replacement;
}
