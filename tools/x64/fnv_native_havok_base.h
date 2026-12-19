#pragma once

#include <cstddef>

class hkError;
class hkFileSystem;
class hkMemoryRouter;
class hkReferencedObject;

namespace FnvHavok {
using ErrorReport = void (*)(const char*, void*);

// Nodes in the retail singleton chain are traversed in reverse registration
// order. A null factory result defers a node until its dependencies are ready.
struct Singleton {
    const char* name;
    hkReferencedObject* (*create)();
    hkReferencedObject* instance = nullptr;
    // Optional typed publication into the same slot read by the native users.
    void (*publish)(hkReferencedObject*) noexcept = nullptr;
};

int StartBaseSystem(hkMemoryRouter*, ErrorReport, void*, Singleton*, std::size_t,
                    void (*finish)() = nullptr) noexcept;
int StopBaseSystem() noexcept;
int StartRetailBaseSystem(hkMemoryRouter*);
bool BaseSystemRunning() noexcept;
void QuitBaseSingletons() noexcept;
void PrintHavokMessage(const char*, void*) noexcept;
}

extern hkError* DAT_01268360; // The retail default hkError slot.
extern hkFileSystem* DAT_01268364; // The retail default hkFileSystem slot.

// C and C++ spellings of the same retail export have native bridges; neither
// points at the x86 lock struct or the old hard-coded offsets.
extern "C" void hkReferencedObject_setLockMode(int);
