#pragma once

#include "hkArray.h"
#include "hkReferencedObject.h"
#include "hkSingleton.h"

#include <deque>
#include <mutex>
#include <string>

class hkProcess;
class hkProcessContext;

// Retail hkProcessFactory methods at 0x00DD9240/70, 0x00DD92F0/330,
// and 0x00DD9380. The registry owns names, not the returned processes.
class hkProcessFactory : public hkReferencedObject, public hkSingleton<hkProcessFactory> {
public:
    using Contexts = hkArray<hkProcessContext*>;
    using Creator = hkProcess* (*)(const Contexts&);

    hkProcessFactory();
    int RegisterProcess(const char*, Creator);
    const char* GetProcessName(int tag) const;
    int GetProcessId(const char* name) const;
    hkProcess* CreateProcess(int tag, const Contexts&) const;
    hkProcess* CreateProcess(const char* name, const Contexts&) const;

private:
    struct Entry {
        std::string name;
        Creator creator;
    };
    mutable std::recursive_mutex guard_;
    std::deque<Entry> entries_; // addresses of existing names do not move
};

extern hkProcessFactory* DAT_01269cd0;

namespace FnvHavok {
hkReferencedObject* CreateProcessFactory();
void PublishProcessFactory(hkReferencedObject*) noexcept;
hkProcessFactory& ProcessFactory();
}
