#pragma once

#include "hkMemorySystem.h"

namespace FnvHavok {
// bhkWorld::InitSystem supplies a fixed 0x60000-byte stack, then initializes
// hkBaseSystem on the returned router. The matching quit releases the system
// only after hkBaseSystem and the workers have detached their TLS.
hkMemoryRouter* StartMemorySystem(int workerStackBytes = 0);
void StopMemorySystem();

// bhkTaskletManagerCallback's on-thread callback (retail 0x00C681B0).
// The same tasklet thread owns the external scratch and releases it at exit.
void AttachTaskletThread();

// The memory system can allocate thread stacks when threadInit flags include
// bit 1 and the configured size is nonzero. Bethesda callers using flags=1
// instead provide their own stack and own its release.
void SetStackMemory(hkStackMemory& stack, void* buffer, int bytes);
}
