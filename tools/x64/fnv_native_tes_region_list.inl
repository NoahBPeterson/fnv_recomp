#include "TESRegion.h"
#include "TESRegionData.h"
#include <utility>

namespace {
struct DerivedRegionCache
{
    TESRegionData* data;
    TESRegionList* contributors;
};

DerivedRegionCache regionCache[9]{};
unsigned regionOwners = 0;

void ClearDerivedRegionCache()
{
    for (auto& entry : regionCache)
    {
        delete std::exchange(entry.data, nullptr);
        delete std::exchange(entry.contributors, nullptr);
    }
}
}

// 0x004f6320, 0x004f64b0. A temporary query list borrows its regions.
TESRegionList::TESRegionList(int ownsRegions) : m_ownsRegions(ownsRegions != 0)
{
    if (m_ownsRegions && regionOwners++ == 0)
        ClearDerivedRegionCache();
}

TESRegionList::~TESRegionList()
{
    Clear();
    if (m_ownsRegions && --regionOwners == 0)
        ClearDerivedRegionCache();
}

bool TESRegionList::AddRegion(TESRegion* region)
{
    if (!region)
        return false;
    for (auto* node = static_cast<BSSimpleList<TESRegion*>*>(this); node; node = node->m_pkNext)
        if (node->m_item == region)
            return true;
    AddHead(region);
    return true;
}

// 0x004f6640. Remove the link before releasing its owned form.
void TESRegionList::Clear()
{
    while (auto* region = GetItem())
    {
        RemoveHead();
        if (m_ownsRegions)
            delete region;
    }
}
