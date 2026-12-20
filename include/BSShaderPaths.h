#pragma once

// PC 011F9200 and 011F9308 are zero-initialized path buffers, not flags.
// The manager resets their first bytes in B54280.
namespace BSShaderPaths
{
    extern char cache[260];
    extern char source[260];

    inline void Reset()
    {
        source[0] = '\0';
        cache[0] = '\0';
    }
}
