#pragma once

#include <stddef.h>

// Retail BSNiAllocator vtable (PC 0x010a2528), with pointer-sized addresses
// and sizes for the unknown-size sentinel on AMD64. Do not add a second
// deleting destructor or insert extra virtual slots in the middle.
class NiAllocator {
public:
    virtual ~NiAllocator();
    virtual void* vfn_04(unsigned& bytes, unsigned& alignment, int event, bool accurate,
                         const char* file, int line, const char* function);
    virtual void vf02(void* memory, int event, size_t bytes);
    virtual void* vf03(void* memory, unsigned& bytes, unsigned& alignment, int event, bool accurate,
                       unsigned oldSize, const char* file, int line, const char* function);
    virtual void* Allocate(unsigned& bytes, unsigned& alignment, int event, bool accurate,
                           const char* file, int line, const char* function);
    virtual void Free(void* memory, int event, size_t bytes);
    virtual void* Realloc(void* memory, unsigned& bytes, unsigned& alignment, int event, bool accurate,
                          unsigned oldSize, const char* file, int line, const char* function);
    virtual void vf07();
    virtual void vf08();
    virtual bool vf09(const void* address);

    void* Allocate(unsigned bytes);
    void Deallocate(void* memory);
};
