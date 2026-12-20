#pragma once

// PC 00ee81e0 forwards the DirectSound 8 interface request to DSOUND.
long __stdcall DirectSoundCreate8_00ee81e0(const void* device, void** result, void* outer);
