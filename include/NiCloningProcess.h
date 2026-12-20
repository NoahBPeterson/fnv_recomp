#pragma once

#include <stddef.h>

class NiObject;
template <class Key, class Value> class NiTPointerMap;

// PC 0x004ad0c0 creates two different pointer maps. 0x00a5c290 uses the
// final byte as the suffix for COPY_UNIQUE, not as a type-check flag.
class CloningProcess
{
public:
    CloningProcess(unsigned int uiHashSize);

    NiTPointerMap<const NiObject*, NiObject*>* m_pCloneMap;
    NiTPointerMap<const NiObject*, bool>* m_pProcessMap;
    int m_eCloneCopyMode;
    char m_cAppendChar;
};

static_assert(offsetof(CloningProcess, m_pProcessMap) == sizeof(void*), "processed objects");
static_assert(offsetof(CloningProcess, m_eCloneCopyMode) == 2 * sizeof(void*), "copy mode");
static_assert(offsetof(CloningProcess, m_cAppendChar) == 2 * sizeof(void*) + 4, "name suffix");
static_assert(sizeof(CloningProcess) == 2 * sizeof(void*) + 8, "clone context");
