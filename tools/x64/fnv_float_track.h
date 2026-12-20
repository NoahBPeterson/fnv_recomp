#pragma once

#include "fnv_animation_keys.h"
#include <stdexcept>

// In-memory float track layouts shared by the runtime and its Win32 probes.
// Registry storage and callback bodies belong to the scene provider only.
namespace FnvKeys {
struct Linear { float time, value; };
struct Bezier { float time, value, in, out; };
struct TCB { float time, value, tension, continuity, bias, in, out; };
static_assert(sizeof(Linear) == 8 && sizeof(Bezier) == 16 && sizeof(TCB) == 28, "float keys");

template<class Function> void Set(unsigned slot, Operation op, Function callback)
{
    registry.functions[op][slot] = reinterpret_cast<Callback>(callback);
}

inline void VerifyTrack(unsigned type)
{
    if (type == 0 || type >= Modes || type == 4 || !registry.registered[type])
        throw std::runtime_error("Unsupported float animation mode");
}

template<class Fn> Fn FloatOp(Operation op, unsigned type)
{
    VerifyTrack(type);
    return View<Fn>{op, 0}[type];
}
}
