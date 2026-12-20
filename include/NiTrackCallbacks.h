#pragma once

struct NiStream;

// The PC callbacks share one storage format. Only numeric keys use this
// release function; Euler keys own their channel arrays separately.
void NiStepPosKey_DeleteArray(void* keys);

namespace NiTrackSampling
{
    bool __cdecl EqualBezierPosition(const void* left, const void* right);
    bool __cdecl EqualBezierRotation(const void* left, const void* right);
    bool __cdecl EqualTCBPosition(const void* left, const void* right);
    bool __cdecl EqualTCBRotation(const void* left, const void* right);

    // Loaders allocate the array. The owner runs Fill separately, after reading.
    // Saving may snap rotation components in place, so storage must be mutable.
    void* __cdecl LoadBasicPosition(NiStream& stream, unsigned count);
    void* __cdecl LoadBezierPosition(NiStream& stream, unsigned count);
    void* __cdecl LoadTCBPosition(NiStream& stream, unsigned count);
    void* __cdecl LoadBasicRotation(NiStream& stream, unsigned count);
    void* __cdecl LoadBezierRotation(NiStream& stream, unsigned count);
    void* __cdecl LoadTCBRotation(NiStream& stream, unsigned count);
    void* __cdecl LoadLinearColor(NiStream& stream, unsigned count);
    void* __cdecl LoadStepColor(NiStream& stream, unsigned count);
    void* __cdecl LoadStepBool(NiStream& stream, unsigned count);
    void __cdecl SaveBasicPosition(NiStream& stream, void* data, unsigned count);
    void __cdecl SaveBezierPosition(NiStream& stream, void* data, unsigned count);
    void __cdecl SaveTCBPosition(NiStream& stream, void* data, unsigned count);
    void __cdecl SaveBasicRotation(NiStream& stream, void* data, unsigned count);
    void __cdecl SaveBezierRotation(NiStream& stream, void* data, unsigned count);
    void __cdecl SaveTCBRotation(NiStream& stream, void* data, unsigned count);
    void __cdecl SaveColor(NiStream& stream, void* data, unsigned count);
    void __cdecl SaveStepBool(NiStream& stream, void* data, unsigned count);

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
