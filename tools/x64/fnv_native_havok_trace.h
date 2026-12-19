#pragma once

#include "hkReferencedObject.h"
#include "hkSingleton.h"

#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_set>

class hkStreamWriter;

// Native version of the retail trace singleton (0x00D87B90).
class hkTraceStream : public hkReferencedObject, public hkSingleton<hkTraceStream> {
public:
    hkTraceStream();
    ~hkTraceStream() override;

    // The PC singleton starts with no output. Use a real Havok writer when
    // diagnostic tracing is requested, and hold a reference until detached.
    void SetWriter(hkStreamWriter*);
    void SetSuppressed(const char* title, bool suppressed);
    void Print(const char* title, const char* format, ...);
    std::uint32_t EntryCount() const;

private:
    mutable std::mutex guard_;
    hkStreamWriter* writer_ = nullptr;
    std::unordered_set<std::string> suppressed_;
    std::uint32_t entries_ = 0;
};

namespace FnvHavok {
hkReferencedObject* CreateTraceStream();
void PublishTraceStream(hkReferencedObject*) noexcept;
}
