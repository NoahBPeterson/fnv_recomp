#pragma once

class NiAllocator;

// The PC image stores a pointer plus an ownership flag at 0x011f6118.
// An explicit option borrows its allocator for the SDM lifetime.
struct FnvNiInitOptions { NiAllocator* allocator = nullptr; };
struct FnvNiSystemDesc { unsigned processors; float performanceFrequency; };
using FnvSdmCallback = void (*)();

void NiStaticDataManager_Init(void* options);
void NiStaticDataManager_SetRootLibrary(FnvSdmCallback init, FnvSdmCallback shutdown);
void NiStaticDataManager_AddLibrary(FnvSdmCallback init, FnvSdmCallback shutdown);
namespace fnv_00aa2170 { void NiStaticDataManager_Shutdown(); }

namespace FnvSdm {
void RegisterGameLibraries();
bool Start(const FnvNiInitOptions* options = nullptr);
bool Running() noexcept;
const FnvNiSystemDesc* SystemDesc() noexcept;
NiAllocator& Allocator() noexcept;
}
