#pragma once

// The frame loop advances the same clock used by all modifier instances.
// The script writes an entire byte (not a normalized boolean).
namespace ImageSpaceModifierState
{
    extern float currentTime;
    extern unsigned char enabled;
}
