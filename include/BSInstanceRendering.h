#pragma once

#include <stddef.h>

// One separately allocated stage buffer, shared by the batch and accumulator
// code paths. Each owner creates and destroys its own instance.
class BSInstanceRendering
{
public:
    BSInstanceRendering();
    ~BSInstanceRendering();

    BSInstanceRendering(const BSInstanceRendering&) = delete;
    BSInstanceRendering& operator=(const BSInstanceRendering&) = delete;
    static void* operator new(size_t bytes) noexcept;
    static void operator delete(void* memory) noexcept;

private:
    void* stageStorage;
};
