#pragma once

// The PC callbacks share one storage format. Only numeric keys use this
// release function; Euler keys own their channel arrays separately.
void NiStepPosKey_DeleteArray(void* keys);

namespace NiTrackSampling
{
    bool __cdecl EqualBezierPosition(const void* left, const void* right);
    bool __cdecl EqualBezierRotation(const void* left, const void* right);
    bool __cdecl EqualTCBPosition(const void* left, const void* right);
    bool __cdecl EqualTCBRotation(const void* left, const void* right);

    void* __cdecl AllocateBasicPosition(unsigned count);
    void* __cdecl AllocateBezierPosition(unsigned count);
    void* __cdecl AllocateTCBPosition(unsigned count);
    void* __cdecl AllocateBasicRotation(unsigned count);
    void* __cdecl AllocateBezierRotation(unsigned count);
    void* __cdecl AllocateTCBRotation(unsigned count);
    void* __cdecl AllocateLinearColor(unsigned count);
    void* __cdecl AllocateStepColor(unsigned count);
    void* __cdecl AllocateStepBool(unsigned count);

    void __cdecl CopyBasicPosition(void* dest, const void* source);
    void __cdecl CopyBezierPosition(void* dest, const void* source);
    void __cdecl CopyTCBPosition(void* dest, const void* source);
    void __cdecl CopyFourComponentKey(void* dest, const void* source);
    void __cdecl CopyBezierRotation(void* dest, const void* source);
    void __cdecl CopyTCBRotation(void* dest, const void* source);
    void __cdecl CopyStepBool(void* dest, const void* source);
}
