#pragma once

// Cdecl functions stored in NiAnimationKey's (content, type) registry.
// The pointer and count are both in/out; a failed duplicate insertion changes neither.
namespace NiTrackSampling
{
    using InsertCallback = bool (__cdecl*)(float, void**, unsigned*);
    using FillCallback = void (__cdecl*)(void*, unsigned, unsigned char);

    bool __cdecl InsertLinearPosition(float, void**, unsigned*);
    bool __cdecl InsertBezierPosition(float, void**, unsigned*);
    bool __cdecl InsertTCBPosition(float, void**, unsigned*);
    bool __cdecl InsertStepPosition(float, void**, unsigned*);
    bool __cdecl InsertLinearRotation(float, void**, unsigned*);
    bool __cdecl InsertBezierRotation(float, void**, unsigned*);
    bool __cdecl InsertTCBRotation(float, void**, unsigned*);
    bool __cdecl InsertStepRotation(float, void**, unsigned*);
    bool __cdecl InsertLinearColor(float, void**, unsigned*);
    bool __cdecl InsertStepColor(float, void**, unsigned*);

    void __cdecl FillBezierPosition(void*, unsigned, unsigned char);
    void __cdecl FillTCBPosition(void*, unsigned, unsigned char);
    void __cdecl FillBezierRotation(void*, unsigned, unsigned char);
    void __cdecl FillTCBRotation(void*, unsigned, unsigned char);
    void __cdecl FillLinearOrStepRotation(void*, unsigned, unsigned char);
}
