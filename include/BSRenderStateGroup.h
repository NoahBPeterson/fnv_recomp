#pragma once

#include "NiMemObject.h"

// A pass owns one group. Each render-state ID occurs in at most one of
// the two lists. The heads point at the newest entries; +8 walks older.
class D3DRenderStateGroup : public NiMemObject
{
public:
    struct NiD3DRenderStateEntry : NiMemObject
    {
        NiD3DRenderStateEntry();
        unsigned int state;
        unsigned int value;
        NiD3DRenderStateEntry* older;
        NiD3DRenderStateEntry* newer;
    };

    D3DRenderStateGroup();
    ~D3DRenderStateGroup();
    D3DRenderStateGroup(const D3DRenderStateGroup&) = delete;
    D3DRenderStateGroup& operator=(const D3DRenderStateGroup&) = delete;

    static D3DRenderStateGroup* GetCurrentRenderStateGroup();
    static void ReleaseRenderStateGroup(D3DRenderStateGroup* group);

    NiD3DRenderStateEntry* FindRenderStateEntry(unsigned int state, bool& saved);
    void SetRenderState(unsigned int state, unsigned int value, bool save);
    void RemoveRenderState(unsigned int state);
    unsigned int ApplyGroupEntries();
    unsigned int RestoreRenderStates();

    bool pooled;
    unsigned int ordinaryCount;
    NiD3DRenderStateEntry* ordinary;
    unsigned int savedCount;
    NiD3DRenderStateEntry* saved;

private:
    void ReleaseEntries();
    NiD3DRenderStateEntry* RemoveRSEntryFromSavedList(NiD3DRenderStateEntry* entry);
    NiD3DRenderStateEntry* RemoveRSEntryFromNoSaveList(NiD3DRenderStateEntry* entry);
};

static_assert(sizeof(D3DRenderStateGroup) == (sizeof(void*) == 4 ? 20 : 32), "render-state group");
static_assert(offsetof(D3DRenderStateGroup, ordinary) == 8, "ordinary list");
static_assert(offsetof(D3DRenderStateGroup, saved) == (sizeof(void*) == 4 ? 16 : 24), "saved list");
static_assert(sizeof(D3DRenderStateGroup::NiD3DRenderStateEntry) == 8 + 2 * sizeof(void*), "render-state entry");
static_assert(offsetof(D3DRenderStateGroup::NiD3DRenderStateEntry, older) == 8, "render-state traversal");

void __cdecl NiD3DRenderStateGroup_InitializePools();
void __cdecl NiD3DRenderStateGroup_ShutdownPools();
