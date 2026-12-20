#pragma once

class NiCamera;
class NiPoint3;

// The previous transform is independent of the borrowed current pass camera.
namespace BSPreviousCamera
{
    extern bool frozen;        // 0120045C, script
    extern bool toggled;       // 0120045D, console
    extern bool saved;         // 0120045E
    extern bool initial;       // 011ADCDC
    extern float view[16];     // 01200470
    extern float projection[16]; // 012004B0
    extern NiPoint3 forward;   // 012004F0, camera world rotation column 0

    void __cdecl SetFreeze(bool value);
    void __cdecl ToggleFreeze();
    void __cdecl Save(const NiCamera* camera);
}
