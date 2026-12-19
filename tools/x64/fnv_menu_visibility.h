#pragma once
#include <atomic>

// PC 007027b0 indexes the bytes at 011f3478 by menu ID minus 1001.
// Tile updates and menu teardown publish to the same table that worker
// threads consult before attaching scene objects during a loading screen.
namespace FnvMenu {
constexpr int First = 1001, Last = 1084, Loading = 1007;
inline std::atomic_bool* Entries()
{
    static std::atomic_bool entries[Last - First + 1]{};
    return entries;
}

inline bool IsVisible(int id)
{
    return id >= First && id <= Last && Entries()[id - First].load(std::memory_order_relaxed);
}

inline void SetVisible(int id, bool value)
{
    if (id >= First && id <= Last)
        Entries()[id - First].store(value, std::memory_order_relaxed);
}
} // namespace FnvMenu
