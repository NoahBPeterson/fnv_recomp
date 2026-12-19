#pragma once

#pragma pack(push, 8)
#include <cstddef>
#include <vector>
#pragma pack(pop)

namespace FnvStartup {

// The PC renderer has parallel arrays for callbacks and user data. A slot
// holds both here so they can't drift apart during growth or removal.
template<class Callback>
class DeviceNotifications {
public:
    unsigned Add(Callback callback, void* data)
    {
        const auto index = static_cast<unsigned>(entries.size());
        entries.push_back({callback, data});
        return index;
    }

    bool Remove(Callback callback) noexcept
    {
        for (std::size_t i = 0; i < entries.size(); ++i)
        {
            if (entries[i].callback != callback)
                continue;
            // 0x009e98d0 clears an interior slot and retracts only the tail.
            if (i + 1 == entries.size())
                entries.pop_back();
            else
                entries[i] = {};
            return true;
        }
        return false;
    }

    template<class... Args>
    bool Notify(Args... args) const
    {
        const auto count = entries.size();
        for (std::size_t i = 0; i < count && i < entries.size(); ++i)
        {
            const auto entry = entries[i];
            if (entry.callback && !entry.callback(args..., entry.data))
                return false;
        }
        return true;
    }

private:
    struct Entry { Callback callback; void* data; };
    std::vector<Entry> entries;
};

using LostDeviceCallback = bool (*)(void*);
using ResetDeviceCallback = bool (*)(bool beforeReset, void*);

} // namespace FnvStartup
