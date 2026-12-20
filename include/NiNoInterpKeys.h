#pragma once

#include "NiAnimationKey.h"
#include "NiTrackRecords.h"
#include "fnv_animation_keys.h"
#include <cstring>

class NiQuaternion;
class TimedRotationKey;

namespace NiNoInterp
{
    // PC 00E7CD40 (zero return) and 00A29680 (ret) are folded across
    // different signatures. A callable that does nothing is not a null slot.
    inline void* __cdecl Create(NiStream&, unsigned) { return nullptr; }
    inline void* __cdecl Allocate(unsigned) { return nullptr; }
    inline void __cdecl Save(NiStream&, const void*, unsigned) {}
    inline void __cdecl Copy(void*, const void*) {}
    inline void __cdecl Delete(void*) {}
    inline void __cdecl Fill(void*, unsigned, unsigned char) {}
    inline void __cdecl Float(float, const void*, const void*, float*) {}

    void __cdecl Position(float, const NiAnimationKey*, const NiAnimationKey*, void*);
    void __cdecl Rotation(float, const TimedRotationKey*, const TimedRotationKey*, NiQuaternion*);
    void __cdecl Color(float, const char*, const char*, void*);
    void __cdecl Boolean(float, const NiAnimationKey*, const NiAnimationKey*, void*);
    float __cdecl Curvature(const void*, unsigned);
    bool __cdecl EqualFloat(const void*, const void*);
    bool __cdecl EqualPosition(const void*, const void*);
    bool __cdecl EqualRotation(const void*, const void*);
    bool __cdecl EqualColor(const void*, const void*);
    bool __cdecl EqualBool(const void*, const void*);

    // Numeric comparison, not memcmp: signed zero compares equal, NaN does
    // not. A longer track can share this prefix without sharing its C++ type.
    template<unsigned N>
    bool EqualPrefix(const void* left, const void* right)
    {
        for (unsigned i = 0; i < N; ++i) {
            float a, b;
            std::memcpy(&a, static_cast<const unsigned char*>(left) + i * sizeof(float), sizeof a);
            std::memcpy(&b, static_cast<const unsigned char*>(right) + i * sizeof(float), sizeof b);
            if (a != b)
                return false;
        }
        return true;
    }

    template<class Fn>
    inline void Set(unsigned slot, FnvKeys::Operation op, Fn function)
    {
        FnvKeys::registry.functions[op][slot] = reinterpret_cast<FnvKeys::Callback>(function);
    }

    inline bool RegisterStorage(unsigned slot, unsigned char size)
    {
        auto& table = FnvKeys::registry;
        if (table.registered[slot])
            return false;
        table.registered[slot] = true;
        table.sizes[slot] = size;
        Set(slot, FnvKeys::Create, Create);
        Set(slot, FnvKeys::Save, Save);
        Set(slot, FnvKeys::Copy, Copy);
        Set(slot, FnvKeys::Allocate, Allocate);
        Set(slot, FnvKeys::Delete, Delete);
        return true;
    }
}

void __cdecl Object_SetKeyFunctionTable(int content, int type);
void __cdecl RegisterCurveOps(int content, int type);
bool __cdecl Object_CompareHelpers_Thunk(const void*, const void*);
bool __cdecl Object_ForwardCall_00a2d680(const void*, const void*);
bool __cdecl NiBoolKey_Equal_ForwardCall_00a2cc30(const void*, const void*);
bool __cdecl Object_AreDataEqual_Thunk(const void*, const void*);
