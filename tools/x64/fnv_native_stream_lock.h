#pragma once

#include <mutex>

namespace FnvNif {
// PC 011F4800 is one recursive critical section across streams. A renderer
// callback can release objects (or another stream) on the owning thread.
inline std::recursive_mutex& StreamObjectLock()
{
    static std::recursive_mutex lock;
    return lock;
}
} // namespace FnvNif
