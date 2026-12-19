#include "../../../../include/BSRenderStateGroupPool.h"

void D3DRenderStateGroup::ReleaseEntries()
{
    for (auto* entry = ordinary; entry;)
    {
        auto* next = entry->older;
        DAT_0126f71c->Put(entry);
        entry = next;
    }
    ordinary = nullptr;
    ordinaryCount = 0;
    for (auto* entry = saved; entry;)
    {
        auto* next = entry->older;
        DAT_0126f71c->Put(entry);
        entry = next;
    }
    saved = nullptr;
    savedCount = 0;
}

// @fnv 0x00e7f6b0
void D3DRenderStateGroup::ReleaseRenderStateGroup(D3DRenderStateGroup* group)
{
    if (!group)
        return;
    if (!group->pooled)
    {
        delete group;
        return;
    }
    group->ReleaseEntries();
    DAT_0126f718->Put(group);
}
