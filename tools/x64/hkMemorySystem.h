#pragma once

#include "hkMemoryRouter.h"

// Overrides include/hkMemorySystem.h only in the AMD64 build. Slots 0–4
// of retail's memory-system vtable are the destructor and these lifecycle
// methods (PC 0x010CAD74). Do not call unverified slots on a native object.
class hkMemorySystem {
public:
    struct FrameInfo {
        FrameInfo();
        int m_stackSize;
        int m_solverBufferSize;
    };

    struct Flags {
        explicit Flags(int flags) : m_iFlags(flags) {}
        Flags(const Flags& other) : m_iFlags(other.m_iFlags) {}
        int m_iFlags;
    };

    virtual ~hkMemorySystem();
    virtual hkMemoryRouter* CreateMemoryRouter(const FrameInfo& info, Flags flags) = 0;
    virtual void MainQuit(Flags flags) = 0;
    virtual void InitializeThreadRouter(hkMemoryRouter* router, const char* name, Flags flags) = 0;
    virtual void ThreadQuit(hkMemoryRouter* router, Flags flags) = 0;

    static hkMemorySystem* GetMonitorStream(); // legacy name for getInstance, PC 0x00CBBFC0
    static void ReplaceInstance(hkMemorySystem* system);
};
