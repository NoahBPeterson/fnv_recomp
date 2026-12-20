#pragma once

#include <stddef.h>

// PC vtable 010A2708. MessageHandler overrides slots 0, 3 and 4.
class BSCoreMessage
{
public:
    BSCoreMessage();
    virtual ~BSCoreMessage();
    virtual void vf01(int);
    virtual unsigned vf02(unsigned);
    virtual int __cdecl Report(const char* file, int line, const char* message);
    virtual unsigned vf04(unsigned);
    virtual BSCoreMessage* vf05(unsigned code, const char* message, unsigned, unsigned, unsigned);

    static void* operator new(size_t bytes) noexcept;
    static void operator delete(void* memory) noexcept;
    static BSCoreMessage* Get();
    static BSCoreMessage* ms_pkMessage; // 011F6388, published separately from MessageHandler::pHandler

    void ProcessState_00aa4ce0();
    void ProcessState_00aa4ca0(unsigned, unsigned, float, unsigned, unsigned);
};

static_assert(sizeof(BSCoreMessage) == sizeof(void*), "BSCoreMessage must contain only its vptr");
