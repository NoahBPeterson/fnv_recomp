// Steam-backed award queue. The DLC owner lives in BSSystemUtilities.
#include "fnv_native_content.h"
#include "fnv_native_steam.h"
#include "fnv_native_system_utility.h"

#include <cstdio>
#include <deque>
#include <new>

namespace {
struct Awards {
    std::deque<int> pending;
};
Awards* awards;

Awards& AwardsOwner()
{
    if (!awards)
        awards = new Awards;
    return *awards;
}
}

bool EnqueueNativeAward(int id)
{
    try {
        AwardsOwner().pending.push_back(id);
        return true;
    } catch (const std::bad_alloc&) {
        return false;
    }
}

namespace FnvStartup {
void InitializeAwardsUtility() { AwardsOwner(); }
void DestroyAwardsUtility()
{
    delete awards;
    awards = nullptr;
}
void UpdateAwardsUtility()
{
    auto& pending = AwardsOwner().pending;
    if (pending.empty())
        return;
    // PC 0x00af2480 uses A%02d and ignores IDs above 100. Its warning
    // target at 0x005b5e40 does nothing on retail PC.
    while (!pending.empty()) {
        const int id = pending.front();
        pending.pop_front();
        char name[4]{};
        if (id <= 100 && std::snprintf(name, sizeof name, "A%02d", id) >= 0)
            FnvSteam::SetAchievement(name);
    }
    FnvSteam::StoreStats();
}
}
